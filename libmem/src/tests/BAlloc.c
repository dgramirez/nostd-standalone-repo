#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/BAlloc.h"

static void
buddy_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, buddyerr_tos((ErrorBuddy)a),
	        (unsigned int)b);
	exit(1);
}

static int
buddy_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
{
	usz i;

	for (i = start; i < end; i++) {
		if (buf[i] != expected) {
			return 0;
		}
	}
	return 1;
}

static u32
buddy_rng(u32 *state)
{
	u32 x;

	x = *state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

static void
test_buddy_basic(void)
{
	static u8  mem[16384];
	u8         *raw;
	BuddyAlloc arena;
	void       *p1 = (void *)0;
	void       *p2 = (void *)0;
	void       *p3 = (void *)0;
	void       *whole = (void *)0;
	ErrorBuddy err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 4096 + TSTD_ALIGN_PAD((usz)(mem + 4096), 4096);

	/* 1. buddyerr_tos & buddy_init validation */
	if (buddyerr_tos(BUDDY_OK_OR_NEQ) == (const char *)0 ||
	    buddyerr_tos(BUDDY_ERROR_COUNT) == (const char *)0 ||
	    buddyerr_tos((ErrorBuddy)9999) == (const char *)0) {
		buddy_fail("buddyerr_tos", "null string returned", 0, 0);
	}

	if (buddy_init((BuddyAlloc *)0, raw, 8192, 32) !=
	    BUDDY_ERROR_PARAMETER_OUT_IS_NULL ||
	    buddy_init(&arena, (void *)0, 8192, 32) !=
	    BUDDY_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    buddy_init(&arena, raw, 0, 32) !=
	    BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		buddy_fail("buddy_init errors", "null/zero validation failed",
		           0, 0);
	}

	/* 4096B heap + 256B bitfields fits inside 8192B cleanly */
	memset(raw, 0xFF, 8192);
	if (buddy_init(&arena, raw, 8192, 32) != BUDDY_OK_OR_NEQ ||
	    arena.blen != 4096 ||
	    !buddy_check_bytes(raw, sizeof(BuddyNode), 4096, 0x00)) {
		buddy_fail("buddy_init ZII", "clean init or ZII failed", 0, 0);
	}

	/* 2. Buddy splitting & ZII on allocated blocks */
	if (buddy_alloc(&p1, &arena, 128, 32) != BUDDY_OK_OR_NEQ ||
	    buddy_alloc(&p2, &arena, 128, 32) != BUDDY_OK_OR_NEQ ||
	    buddy_alloc(&p3, &arena, 256, 64) != BUDDY_OK_OR_NEQ ||
	    TSTD_ALIGN_OVER((usz)p1, 128) != 0 ||
	    TSTD_ALIGN_OVER((usz)p2, 128) != 0 ||
	    TSTD_ALIGN_OVER((usz)p3, 256) != 0 ||
	    !buddy_check_bytes((const u8 *)p1, 0, 128, 0x00)) {
		buddy_fail("buddy_alloc split", "split or ZII failed", 0, 0);
	}

	memset(p1, 0x11, 128);
	memset(p2, 0x22, 128);
	memset(p3, 0x33, 256);

	/* 3. Unknown-size buddy_free, double-free, interior ptr, & XOR coalescing */
	if (buddy_free(&arena, (void *)0) != BUDDY_OK_OR_NEQ ||
	    buddy_free(&arena, p1) != BUDDY_OK_OR_NEQ ||
	    !buddy_check_bytes((const u8 *)p1 + sizeof(BuddyNode),
	                       0, 128 - sizeof(BuddyNode), 0x00)) {
		buddy_fail("buddy_free p1", "free p1 or ZII failed", 0, 0);
	}

	err = buddy_free(&arena, p1);
	if (err != BUDDY_ERROR_DOUBLE_FREE) {
		buddy_fail("buddy_double_free", "expected DOUBLE_FREE",
		           (u32)err, 0);
	}
	err = buddy_free(&arena, (u8 *)p2 + 32);
	if (err != BUDDY_ERROR_INVALID_POINTER) {
		buddy_fail("buddy_interior_free", "expected INVALID_POINTER",
		           (u32)err, 0);
	}

	if (buddy_free(&arena, p2) != BUDDY_OK_OR_NEQ ||
	    buddy_free(&arena, p3) != BUDDY_OK_OR_NEQ) {
		buddy_fail("buddy_free buddies", "buddy free failed", 0, 0);
	}

	/* Full 4096B block must now be coalesced back at root order! */
	err = buddy_alloc(&whole, &arena, 4096, 32);
	if (err != BUDDY_OK_OR_NEQ || whole != (void *)raw) {
		buddy_fail("buddy_coalesce root",
		           "buddies failed to coalesce back to root",
		           (u32)err, 0);
	}

	/* 4. buddy_realloc (shrink ZII) & buddy_reset */
	memset(whole, 0x5A, 4096);
	err = buddy_realloc(&p1, &arena, whole, 512, 32);
	if (err != BUDDY_OK_OR_NEQ || p1 != whole ||
	    !buddy_check_bytes((const u8 *)p1, 0, 512, 0x5A) ||
	    !buddy_check_bytes((const u8 *)p1, 512, 4096, 0x00)) {
		buddy_fail("buddy_realloc shrink", "shrink ZII failed",
		           (u32)err, 0);
	}

	if (buddy_reset(&arena) != BUDDY_OK_OR_NEQ ||
	    !buddy_check_bytes(raw, sizeof(BuddyNode), 4096, 0x00)) {
		buddy_fail("buddy_reset", "reset ZII failed", 0, 0);
	}

	if (!buddy_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !buddy_check_bytes(mem, (usz)(raw - mem) + 8192,
	                       sizeof(mem), 0xCC)) {
		buddy_fail("buddy_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_bslab_basic(void)
{
	static u8  mem[196608]; /* 192 KB backing buffer */
	u8         *raw;
	BuddyAlloc arena;
	BSlabAlloc cache;
	void       *p1 = (void *)0;
	void       *p2 = (void *)0;
	void       *p3 = (void *)0;
	ErrorBuddy err;

	memset(mem, 0xDD, sizeof(mem));
	raw = mem + 65536 + TSTD_ALIGN_PAD((usz)(mem + 65536), 65536);

	/* 131072B buffer -> 65536B power-of-two BuddyAlloc + bitfields */
	buddy_init(&arena, raw, 131072, 32);
	if (bslab_init(&cache, &arena, 16384) != BUDDY_OK_OR_NEQ ||
	    cache.slab_size != 16384) {
		buddy_fail("bslab_init", "clean init failed", 0, 0);
	}

	/* 1. Alloc, ZII, double-free, interior pointer, & slot reuse */
	if (bslab_alloc(&p1, &cache, 24, 16) != BUDDY_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    !buddy_check_bytes((const u8 *)p1, 0, 32, 0x00)) {
		buddy_fail("bslab_alloc p1", "alloc or ZII failed", 0, 0);
	}
	memset(p1, 0x11, 32);

	if (bslab_alloc(&p2, &cache, 20, 16) != BUDDY_OK_OR_NEQ ||
	    p2 == (void *)0 || p2 == p1) {
		buddy_fail("bslab_alloc p2", "p2 alloc failed", 0, 0);
	}
	memset(p2, 0x22, 32);

	if (bslab_free(&cache, p1) != BUDDY_OK_OR_NEQ) {
		buddy_fail("bslab_free p1", "free p1 failed", 0, 0);
	}
	err = bslab_free(&cache, p1);
	if (err != BUDDY_ERROR_DOUBLE_FREE) {
		buddy_fail("bslab_double_free", "expected DOUBLE_FREE",
		           (u32)err, 0);
	}
	err = bslab_free(&cache, (u8 *)p2 + 4);
	if (err != BUDDY_ERROR_INVALID_POINTER) {
		buddy_fail("bslab_interior_free", "expected INVALID_POINTER",
		           (u32)err, 0);
	}

	if (bslab_alloc(&p3, &cache, 24, 16) != BUDDY_OK_OR_NEQ ||
	    p3 != p1 || !buddy_check_bytes((const u8 *)p3, 0, 32, 0x00)) {
		buddy_fail("bslab_recycle", "slot reuse or ZII failed", 0, 0);
	}

	/* 2. Empty-slab reclamation & XOR coalescing back to full 65536B root! */
	if (bslab_free(&cache, p3) != BUDDY_OK_OR_NEQ ||
	    bslab_free(&cache, p2) != BUDDY_OK_OR_NEQ ||
	    cache.buckets[1] != (BSlabHeader *)0) {
		buddy_fail("bslab_reclaim",
		           "empty slab not reclaimed by BuddyAlloc", 0, 0);
	}

	{
		void *full = (void *)0;

		err = buddy_alloc(&full, &arena, 65536, 32);
		if (err != BUDDY_OK_OR_NEQ || full != (void *)raw) {
			buddy_fail("bslab_coalesce_root",
			           "reclaimed slab did not coalesce to root",
			           (u32)err, 0);
		}
		buddy_free(&arena, full);
	}

	/* 3. bslab_realloc promotion, > 8KB pass-through, & bslab_reset */
	bslab_alloc(&p1, &cache, 24, 16);
	memset(p1, 0x5A, 32);
	err = bslab_realloc(&p2, &cache, p1, 100, 16);
	if (err != BUDDY_OK_OR_NEQ || p2 == p1 ||
	    !buddy_check_bytes((const u8 *)p2, 0, 32, 0x5A) ||
	    !buddy_check_bytes((const u8 *)p2, 32, 128, 0x00)) {
		buddy_fail("bslab_realloc promote", "promotion failed",
		           (u32)err, 0);
	}

	if (bslab_alloc(&p1, &cache, 16384, 32) != BUDDY_OK_OR_NEQ ||
	    p1 == (void *)0 ||
	    bslab_free(&cache, p1) != BUDDY_OK_OR_NEQ ||
	    bslab_reset(&cache) != BUDDY_OK_OR_NEQ) {
		buddy_fail("bslab_passthrough_reset",
		           "oversized pass-through or reset failed", 0, 0);
	}

	if (!buddy_check_bytes(mem, 0, (usz)(raw - mem), 0xDD) ||
	    !buddy_check_bytes(mem, (usz)(raw - mem) + 131072,
	                       sizeof(mem), 0xDD)) {
		buddy_fail("bslab_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_buddy_stress(void)
{
	static u8  mem[1310720]; /* 1.25 MB backing buffer */
	u8         *raw;
	BuddyAlloc arena;
	BSlabAlloc cache;
	void       *leaves[64];
	usz        i;
	usz        b;

	memset(mem, 0xEE, sizeof(mem));
	raw = mem + 524288 + TSTD_ALIGN_PAD((usz)(mem + 524288), 524288);

	/* 1. BuddyAlloc: split 2048B down into 64 x 32B leaves, then XOR coalesce all! */
	buddy_init(&arena, raw, 4096, 32);
	for (i = 0; i < 64; i++) {
		leaves[i] = (void *)0;
		if (buddy_alloc(&leaves[i], &arena, 32, 32) !=
		    BUDDY_OK_OR_NEQ || leaves[i] == (void *)0) {
			buddy_fail("buddy stress leaf alloc",
			           "leaf alloc failed", (u32)i, 0);
		}
		memset(leaves[i], (int)(0x10 + i), 32);
	}
	for (i = 0; i < 64; i++) {
		if (!buddy_check_bytes((const u8 *)leaves[i], 0, 32,
		                       (u8)(0x10 + i))) {
			buddy_fail("buddy stress leaf data",
			           "leaf overlap detected", (u32)i, 0);
		}
	}
	/* Free even leaves first, then odd leaves */
	for (i = 0; i < 64; i += 2) {
		if (buddy_free(&arena, leaves[i]) != BUDDY_OK_OR_NEQ) {
			buddy_fail("buddy stress free even",
			           "even free failed", (u32)i, 0);
		}
	}
	for (i = 1; i < 64; i += 2) {
		if (buddy_free(&arena, leaves[i]) != BUDDY_OK_OR_NEQ) {
			buddy_fail("buddy stress free odd",
			           "odd free failed", (u32)i, 0);
		}
	}
	{
		void *root = (void *)0;

		if (buddy_alloc(&root, &arena, 2048, 32) != BUDDY_OK_OR_NEQ ||
		    root != (void *)raw) {
			buddy_fail("buddy stress coalesce",
			           "64 leaves failed to coalesce to 2048B",
			           0, 0);
		}
	}

	/* 2. BSlabAlloc across all 10 size classes (524288B BuddyAlloc arena) */
	buddy_init(&arena, raw, 655360, 32);
	bslab_init(&cache, &arena, 16384);

	for (b = 0; b < BSLAB_BUCKET_COUNT; b++) {
		usz        slot_sz;
		void       *ptrs[20];
		usz        count;
		void       *root = (void *)0;
		ErrorBuddy err;

		slot_sz = (usz)1 << (BSLAB_MIN_SHIFT + b);
		count = (slot_sz <= 1024) ? 20 : 3;

		for (i = 0; i < count; i++) {
			ptrs[i] = (void *)0;
			err = bslab_alloc(&ptrs[i], &cache, slot_sz, slot_sz);
			if (err != BUDDY_OK_OR_NEQ || ptrs[i] == (void *)0 ||
			    TSTD_ALIGN_OVER((usz)ptrs[i], slot_sz) != 0) {
				buddy_fail("bslab stress alloc",
				           "bucket alloc failed",
				           (u32)b, (u32)i);
			}
			memset(ptrs[i], (int)(0x30 + b + i), slot_sz);
		}

		for (i = count; i > 0; i--) {
			if (bslab_free(&cache, ptrs[i - 1]) !=
			    BUDDY_OK_OR_NEQ) {
				buddy_fail("bslab stress free",
				           "free failed",
				           (u32)b, (u32)(i - 1));
			}
		}

		err = buddy_alloc(&root, &arena, 524288, 32);
		if (err != BUDDY_OK_OR_NEQ || root != (void *)raw) {
			buddy_fail("bslab stress coalesce",
			           "slabs did not coalesce to root",
			           (u32)b, (u32)err);
		}
		buddy_free(&arena, root);
	}

	if (!buddy_check_bytes(mem, 0, (usz)(raw - mem), 0xEE) ||
	    !buddy_check_bytes(mem, (usz)(raw - mem) + 655360,
	                       sizeof(mem), 0xEE)) {
		buddy_fail("buddy stress canary", "canary corrupted", 0, 0);
	}
}

static void
test_buddy_fuzz(void)
{
	static u8 mem[1048576]; /* 1 MB Buffer */
	u8        *raw;
	u32       seed;
	usz       iter;

	seed = 0xB0DD1202U;
	memset(mem, 0xAA, sizeof(mem));
	raw = mem + 262144 + TSTD_ALIGN_PAD((usz)(mem + 262144), 262144);

	for (iter = 0; iter < 2000; iter++) {
		BuddyAlloc arena;
		BSlabAlloc cache;
		void       *live_ptr[32];
		usz        live_len[32];
		u8         live_tag[32];
		usz        live_cnt;
		usz        step;
		ErrorBuddy err;

		buddy_init(&arena, raw, 393216, 32);
		bslab_init(&cache, &arena, 16384);
		live_cnt = 0;

		for (step = 0; step < 24; step++) {
			u32 op;

			op = buddy_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 32) {
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(buddy_rng(&seed) % 4096U);
				ralign = (usz)1 << (buddy_rng(&seed) % 7U);
				ealign = buddy_next_pow2(ralign);

				err = bslab_alloc(&p, &cache, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !buddy_check_bytes((const u8 *)p,
					                       0, rlen,
					                       0x00)) {
						buddy_fail("bslab fuzz alloc",
						           "align or ZII failed",
						           (u32)iter,
						           (u32)step);
					}
					tag = (u8)(1 + (buddy_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					live_ptr[live_cnt] = p;
					live_len[live_cnt] = rlen;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != BUDDY_ERROR_OUT_OF_MEMORY) {
					buddy_fail("bslab fuzz oom",
					           "expected OUT_OF_MEMORY",
					           (u32)err, (u32)iter);
				}
			} else if (op == 2 && live_cnt > 0) {
				usz idx;

				idx = (usz)(buddy_rng(&seed) % live_cnt);
				if (!buddy_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    live_len[idx], live_tag[idx])) {
					buddy_fail("bslab fuzz integrity",
					           "live slot corrupted",
					           (u32)iter, (u32)idx);
				}

				if (bslab_free(&cache, live_ptr[idx]) !=
				    BUDDY_OK_OR_NEQ) {
					buddy_fail("bslab fuzz free",
					           "free failed",
					           (u32)iter, (u32)idx);
				}
				if (bslab_free(&cache, live_ptr[idx]) !=
				    BUDDY_ERROR_DOUBLE_FREE) {
					buddy_fail("bslab fuzz dblfree",
					           "double-free not caught",
					           (u32)iter, (u32)idx);
				}

				live_cnt--;
				live_ptr[idx] = live_ptr[live_cnt];
				live_len[idx] = live_len[live_cnt];
				live_tag[idx] = live_tag[live_cnt];
			} else if (op == 3 && live_cnt > 0) {
				usz  idx;
				usz  nlen;
				void *np = (void *)0;

				idx = (usz)(buddy_rng(&seed) % live_cnt);
				nlen = 1 + (usz)(buddy_rng(&seed) % 4096U);

				err = bslab_realloc(&np, &cache,
				                    live_ptr[idx], nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(live_len[idx], nlen);
					if (!buddy_check_bytes(
						    (const u8 *)np, 0, keep,
						    live_tag[idx])) {
						buddy_fail("bslab fuzz realloc",
						           "data lost",
						           (u32)iter,
						           (u32)step);
					}
					memset(np, (int)live_tag[idx], nlen);
					live_ptr[idx] = np;
					live_len[idx] = nlen;
				}
			} else {
				if (bslab_reset(&cache) != BUDDY_OK_OR_NEQ) {
					buddy_fail("bslab fuzz reset",
					           "reset failed",
					           (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}
		}

		if (!buddy_check_bytes(mem, 0, (usz)(raw - mem), 0xAA) ||
		    !buddy_check_bytes(mem, (usz)(raw - mem) + 393216,
		                       sizeof(mem), 0xAA)) {
			buddy_fail("bslab fuzz canary",
			           "out-of-bounds write detected",
			           (u32)iter, 0);
		}
	}
}

int
main(void)
{
	test_buddy_basic();
	test_bslab_basic();
	test_buddy_stress();
	test_buddy_fuzz();

	printf("[PASS] All BuddyAlloc & BSlabAlloc tests (basic + stress + fuzz) passed.\n");
	return 0;
}

