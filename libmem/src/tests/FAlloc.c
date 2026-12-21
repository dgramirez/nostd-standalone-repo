#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/FAlloc.h"

static void
falloc_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, fallocerr_tos((ErrorFAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
falloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
falloc_rng(u32 *state)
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
test_falloc_basic(void)
{
	u8          mem[2048];
	u8          *raw;
	FAlloc      arena;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	void        *big = (void *)0;
	ErrorFAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 64 + TSTD_ALIGN_PAD((usz)(mem + 64), 64);

	/* 1. fallocerr_tos coverage */
	if (fallocerr_tos(FALLOC_OK_OR_NEQ) == (const char *)0 ||
	    fallocerr_tos(FALLOC_ERROR_COUNT) == (const char *)0 ||
	    fallocerr_tos((ErrorFAlloc)9999) == (const char *)0) {
		falloc_fail("fallocerr_tos", "null string returned", 0, 0);
	}

	/* 2. falloc_init validation, ZII enforcement, & warnings */
	if (falloc_init((FAlloc *)0, raw, 1024, 16) !=
	    FALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    falloc_init(&arena, (void *)0, 1024, 16) !=
	    FALLOC_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    falloc_init(&arena, raw, 0, 16) !=
	    FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		falloc_fail("falloc_init errors", "null/zero validation failed",
		            0, 0);
	}

	memset(raw, 0xFF, 1024);
	if (falloc_init(&arena, raw, 1024, 16) != FALLOC_OK_OR_NEQ ||
	    arena.blen != 1024 || arena.free_bitmap == 0 ||
	    !falloc_check_bytes(raw, sizeof(FAllocHeader),
	                        1024 - sizeof(usz), 0x00)) {
		falloc_fail("falloc_init ZII", "clean init or ZII failed", 0, 0);
	}

	/* 3. Allocate 3 contiguous blocks, verify ZII & alignment */
	if (falloc_alloc(&p1, &arena, 128, 16) != FALLOC_OK_OR_NEQ ||
	    falloc_alloc(&p2, &arena, 128, 16) != FALLOC_OK_OR_NEQ ||
	    falloc_alloc(&p3, &arena, 128, 16) != FALLOC_OK_OR_NEQ ||
	    TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    TSTD_ALIGN_OVER((usz)p2, 16) != 0 ||
	    TSTD_ALIGN_OVER((usz)p3, 16) != 0 ||
	    !falloc_check_bytes((const u8 *)p1, 0, 128, 0x00)) {
		falloc_fail("falloc_alloc 3 blocks", "alloc or ZII failed",
		            0, 0);
	}

	memset(p1, 0x11, 128);
	memset(p2, 0x22, 128);
	memset(p3, 0x33, 128);

	/* 4. Free p1, then p3, then p2 -> tests bidirectional coalescing! */
	if (falloc_free(&arena, (void *)0) != FALLOC_OK_OR_NEQ ||
	    falloc_free(&arena, p1) != FALLOC_OK_OR_NEQ ||
	    !falloc_check_bytes((const u8 *)p1 + sizeof(FAllocHeader),
	                        0, 64, 0x00)) {
		falloc_fail("falloc_free p1", "free p1 or ZII failed", 0, 0);
	}

	/* Double-free & interior pointer detection */
	err = falloc_free(&arena, p1);
	if (err != FALLOC_ERROR_DOUBLE_FREE) {
		falloc_fail("falloc_double_free", "expected DOUBLE_FREE",
		            (u32)err, 0);
	}
	err = falloc_free(&arena, (u8 *)p2 + 8);
	if (err != FALLOC_ERROR_INVALID_POINTER) {
		falloc_fail("falloc_interior_free", "expected INVALID_POINTER",
		            (u32)err, 0);
	}

	if (falloc_free(&arena, p3) != FALLOC_OK_OR_NEQ ||
	    falloc_free(&arena, p2) != FALLOC_OK_OR_NEQ) {
		falloc_fail("falloc_free coalesce", "free p3/p2 failed", 0, 0);
	}

	/* All 1024 bytes must now be coalesced into ONE single free block! */
	err = falloc_alloc(&big, &arena, 960, 16);
	if (err != FALLOC_OK_OR_NEQ || big == (void *)0 ||
	    !falloc_check_bytes((const u8 *)big, 0, 960, 0x00)) {
		falloc_fail("falloc_coalesce full",
		            "blocks failed to coalesce into 960B",
		            (u32)err, 0);
	}

	/* 5. falloc_realloc (shrink ZII + grow copy) & falloc_reset */
	memset(big, 0x5A, 960);
	err = falloc_realloc(&p1, &arena, big, 256, 16);
	if (err != FALLOC_OK_OR_NEQ || p1 != big ||
	    !falloc_check_bytes((const u8 *)p1, 0, 256, 0x5A) ||
	    !falloc_check_bytes((const u8 *)p1, 256, 960, 0x00)) {
		falloc_fail("falloc_realloc shrink", "shrink ZII failed",
		            (u32)err, 0);
	}

	if (falloc_reset(&arena) != FALLOC_OK_OR_NEQ ||
	    !falloc_check_bytes(raw, sizeof(FAllocHeader),
	                        1024 - sizeof(usz), 0x00)) {
		falloc_fail("falloc_reset", "reset ZII failed", 0, 0);
	}

	if (!falloc_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !falloc_check_bytes(mem, (usz)(raw - mem) + 1024,
	                        sizeof(mem), 0xCC)) {
		falloc_fail("falloc_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_falloc_stress(void)
{
	u8     mem[16384];
	FAlloc arena;
	usz    skew;
	usz    align_exp;

	/* Sweep unaligned base skews (0..31) x power-of-two alignments (8..64) */
	for (skew = 0; skew < 32; skew++) {
		for (align_exp = 3; align_exp <= 6; align_exp++) {
			usz         align;
			void        *ptrs[16];
			usz         i;
			void        *whole = (void *)0;
			ErrorFAlloc err;

			align = (usz)1 << align_exp;
			memset(mem, 0xEE, sizeof(mem));

			err = falloc_init(&arena, mem + 64 + skew, 12288, align);
			if (err != FALLOC_OK_OR_NEQ &&
			    err != FALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT) {
				falloc_fail("falloc stress init",
				            "init failed",
				            (u32)err, (u32)align);
			}

			/* Allocate 16 blocks of varying sizes & verify alignment */
			for (i = 0; i < 16; i++) {
				usz sz;

				sz = align * ((i % 4) + 1);
				ptrs[i] = (void *)0;
				err = falloc_alloc(&ptrs[i], &arena,
				                   sz, align);
				if (err != FALLOC_OK_OR_NEQ ||
				    ptrs[i] == (void *)0 ||
				    TSTD_ALIGN_OVER((usz)ptrs[i],
				                    align) != 0) {
					falloc_fail("falloc stress alloc",
					            "alloc or align failed",
					            (u32)align, (u32)i);
				}
				memset(ptrs[i], (int)(0x10 + i), sz);
			}

			/* Verify no block overlapped another */
			for (i = 0; i < 16; i++) {
				usz sz;

				sz = align * ((i % 4) + 1);
				if (!falloc_check_bytes((const u8 *)ptrs[i],
				                        0, sz,
				                        (u8)(0x10 + i))) {
					falloc_fail("falloc stress data",
					            "block overlap detected",
					            (u32)align, (u32)i);
				}
			}

			/* Checkerboard free: even indices first, then odd indices */
			for (i = 0; i < 16; i += 2) {
				if (falloc_free(&arena, ptrs[i]) !=
				    FALLOC_OK_OR_NEQ) {
					falloc_fail("falloc stress free even",
					            "even free failed",
					            (u32)align, (u32)i);
				}
			}
			for (i = 1; i < 16; i += 2) {
				if (falloc_free(&arena, ptrs[i]) !=
				    FALLOC_OK_OR_NEQ) {
					falloc_fail("falloc stress free odd",
					            "odd free failed",
					            (u32)align, (u32)i);
				}
			}

			/* Entire heap must coalesce back into one large block */
			err = falloc_alloc(&whole, &arena, 11008, align);
			if (err != FALLOC_OK_OR_NEQ || whole == (void *)0) {
				falloc_fail("falloc stress coalesce",
				            "full heap did not coalesce",
				            (u32)err, (u32)align);
			}

			if (!falloc_check_bytes(mem, 0, 64 + skew, 0xEE) ||
			    !falloc_check_bytes(mem, 64 + skew + 12288,
			                        sizeof(mem), 0xEE)) {
				falloc_fail("falloc stress canary",
				            "canary corrupted",
				            (u32)skew, (u32)align);
			}
		}
	}
}

static void
test_falloc_fuzz(void)
{
	u32 seed;
	usz iter;

	seed = 0xFA110C26U;

	for (iter = 0; iter < 2000; iter++) {
		static u8   mem[16384];
		usz         skew;
		usz         cap_bytes;
		FAlloc      arena;
		void        *live_ptr[48];
		usz         live_len[48];
		u8          live_tag[48];
		usz         live_cnt;
		usz         step;
		ErrorFAlloc err;

		memset(mem, 0xAA, sizeof(mem));
		skew = (usz)(falloc_rng(&seed) & 31U);
		cap_bytes = 2048 + (usz)(falloc_rng(&seed) % 12288U);

		err = falloc_init(&arena, mem + 64 + skew, cap_bytes, 16);
		if (err >= FALLOC_ERROR_LAST) {
			falloc_fail("falloc fuzz init", "unexpected init error",
			            (u32)err, (u32)iter);
		}

		live_cnt = 0;

		for (step = 0; step < 36; step++) {
			u32 op;

			op = falloc_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 48) {
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(falloc_rng(&seed) % 256U);
				ralign = (usz)1 << (falloc_rng(&seed) % 7U);
				ealign = falloc_next_pow2(ralign);

				err = falloc_alloc(&p, &arena, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !falloc_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						falloc_fail("falloc fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (falloc_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					live_ptr[live_cnt] = p;
					live_len[live_cnt] = rlen;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != FALLOC_ERROR_OUT_OF_MEMORY) {
					falloc_fail("falloc fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && live_cnt > 0) {
				usz idx;

				idx = (usz)(falloc_rng(&seed) % live_cnt);
				if (!falloc_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    live_len[idx], live_tag[idx])) {
					falloc_fail("falloc fuzz integrity",
					            "live block corrupted",
					            (u32)iter, (u32)idx);
				}

				err = falloc_free(&arena, live_ptr[idx]);
				if (err != FALLOC_OK_OR_NEQ) {
					falloc_fail("falloc fuzz free",
					            "free failed",
					            (u32)err, (u32)iter);
				}
				if (falloc_free(&arena, live_ptr[idx]) !=
				    FALLOC_ERROR_DOUBLE_FREE) {
					falloc_fail("falloc fuzz dblfree",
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

				idx = (usz)(falloc_rng(&seed) % live_cnt);
				nlen = 1 + (usz)(falloc_rng(&seed) % 320U);

				err = falloc_realloc(&np, &arena,
				                     live_ptr[idx],
				                     nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(live_len[idx], nlen);
					if (!falloc_check_bytes(
						    (const u8 *)np, 0, keep,
						    live_tag[idx])) {
						falloc_fail("falloc fuzz realloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)live_tag[idx], nlen);
					live_ptr[idx] = np;
					live_len[idx] = nlen;
				}
			} else {
				if (falloc_reset(&arena) != FALLOC_OK_OR_NEQ) {
					falloc_fail("falloc fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}
		}

		if (!falloc_check_bytes(mem, 0, 64 + skew, 0xAA) ||
		    !falloc_check_bytes(mem, 64 + skew + cap_bytes,
		                        sizeof(mem), 0xAA)) {
			falloc_fail("falloc fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, (u32)cap_bytes);
		}
	}
}

static void
fslab_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, fallocerr_tos((ErrorFAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
fslab_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
fslab_rng(u32 *state)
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
test_fslab_basic(void)
{
	static u8   mem[163840]; /* 160 KB backing buffer with canaries */
	u8          *raw;
	FAlloc      arena;
	FSlabAlloc  cache;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	ErrorFAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	/* 1. fslab_init validation & warnings */
	if (fslab_init((FSlabAlloc *)0, &arena, 16384) !=
	    FALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    fslab_init(&cache, (FAlloc *)0, 16384) !=
	    FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL) {
		fslab_fail("fslab_init errors", "null validation failed",
		           0, 0);
	}

	falloc_init(&arena, raw, 98304, 16);

	err = fslab_init(&cache, &arena, 4096);
	if (err != FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO ||
	    cache.slab_size != 16384) {
		fslab_fail("fslab_init min slab",
		            "expected 16384 slab_size + warning",
		            (u32)err, (u32)cache.slab_size);
	}

	if (fslab_init(&cache, &arena, 16384) != FALLOC_OK_OR_NEQ ||
	    cache.slab_size != 16384) {
		fslab_fail("fslab_init clean", "clean init failed", 0, 0);
	}

	/* 2. Alloc, ZII check, double-free, interior pointer, & slot reuse */
	if (fslab_alloc(&p1, &cache, 24, 16) != FALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    !fslab_check_bytes((const u8 *)p1, 0, 32, 0x00)) {
		fslab_fail("fslab_alloc p1", "alloc or ZII failed", 0, 0);
	}
	memset(p1, 0x11, 32);

	if (fslab_alloc(&p2, &cache, 20, 16) != FALLOC_OK_OR_NEQ ||
	    p2 == (void *)0 || p2 == p1) {
		fslab_fail("fslab_alloc p2", "p2 alloc failed", 0, 0);
	}
	memset(p2, 0x22, 32);

	if (fslab_free(&cache, p1) != FALLOC_OK_OR_NEQ) {
		fslab_fail("fslab_free p1", "free p1 failed", 0, 0);
	}
	err = fslab_free(&cache, p1);
	if (err != FALLOC_ERROR_DOUBLE_FREE) {
		fslab_fail("fslab_double_free", "expected DOUBLE_FREE",
		           (u32)err, 0);
	}
	err = fslab_free(&cache, (u8 *)p2 + 4);
	if (err != FALLOC_ERROR_INVALID_POINTER) {
		fslab_fail("fslab_interior_free", "expected INVALID_POINTER",
		           (u32)err, 0);
	}

	if (fslab_alloc(&p3, &cache, 24, 16) != FALLOC_OK_OR_NEQ ||
	    p3 != p1 || !fslab_check_bytes((const u8 *)p3, 0, 32, 0x00)) {
		fslab_fail("fslab_recycle", "slot reuse or ZII failed", 0, 0);
	}

	/* 3. Empty-slab reclamation & boundary-tag coalescing in backing FAlloc */
	if (fslab_free(&cache, p3) != FALLOC_OK_OR_NEQ ||
	    fslab_free(&cache, p2) != FALLOC_OK_OR_NEQ ||
	    cache.buckets[1] != (FSlabHeader *)0) {
		fslab_fail("fslab_reclaim",
		            "empty slab not returned to backing FAlloc", 0, 0);
	}

	/* Whole backing FAlloc heap must be coalesced back into ~90 KB+! */
	{
		void *big = (void *)0;

		err = falloc_alloc(&big, &arena, 90000, 16);
		if (err != FALLOC_OK_OR_NEQ || big == (void *)0) {
			fslab_fail("fslab_coalesce",
			            "reclaimed slab did not coalesce in FAlloc",
			            (u32)err, 0);
		}
		falloc_free(&arena, big);
	}

	/* 4. fslab_realloc (same-slot & cross-bucket promotion) */
	fslab_alloc(&p1, &cache, 24, 16);
	memset(p1, 0x5A, 32);
	err = fslab_realloc(&p2, &cache, p1, 100, 16);
	if (err != FALLOC_OK_OR_NEQ || p2 == p1 ||
	    !fslab_check_bytes((const u8 *)p2, 0, 32, 0x5A) ||
	    !fslab_check_bytes((const u8 *)p2, 32, 128, 0x00)) {
		fslab_fail("fslab_realloc promote",
		            "promotion failed", (u32)err, 0);
	}

	/* 5. Oversized pass-through (> 8192B) & fslab_reset */
	if (fslab_alloc(&p1, &cache, 12000, 32) != FALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 ||
	    fslab_free(&cache, p1) != FALLOC_OK_OR_NEQ ||
	    fslab_reset(&cache) != FALLOC_OK_OR_NEQ) {
		fslab_fail("fslab_passthrough_reset",
		            "oversized pass-through or reset failed", 0, 0);
	}

	if (!fslab_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !fslab_check_bytes(mem, (usz)(raw - mem) + 98304,
	                        sizeof(mem), 0xCC)) {
		fslab_fail("fslab_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_fslab_stress(void)
{
	static u8  mem[524288]; /* 512 KB backing buffer */
	u8         *raw;
	FAlloc     arena;
	FSlabAlloc cache;
	usz        b;

	memset(mem, 0xEE, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	falloc_init(&arena, raw, 393216, 16);
	fslab_init(&cache, &arena, 16384);

	/* Sweep all 10 size classes: fill multi-slab, verify data, drain & coalesce */
	for (b = 0; b < FSLAB_BUCKET_COUNT; b++) {
		usz         slot_sz;
		void        *ptrs[20];
		usz         count;
		usz         i;
		void        *whole = (void *)0;
		ErrorFAlloc err;

		slot_sz = (usz)1 << (FSLAB_MIN_SHIFT + b);
		count = (slot_sz <= 1024) ? 20 : 3;

		for (i = 0; i < count; i++) {
			ptrs[i] = (void *)0;
			err = fslab_alloc(&ptrs[i], &cache, slot_sz, slot_sz);
			if (err != FALLOC_OK_OR_NEQ || ptrs[i] == (void *)0 ||
			    TSTD_ALIGN_OVER((usz)ptrs[i], slot_sz) != 0) {
				fslab_fail("fslab stress alloc",
				            "bucket alloc or align failed",
				            (u32)b, (u32)i);
			}
			memset(ptrs[i], (int)(0x30 + b + i), slot_sz);
		}

		for (i = 0; i < count; i++) {
			if (!fslab_check_bytes((const u8 *)ptrs[i], 0,
			                       slot_sz,
			                       (u8)(0x30 + b + i))) {
				fslab_fail("fslab stress data",
				            "slot data corrupted",
				            (u32)b, (u32)i);
			}
		}

		for (i = count; i > 0; i--) {
			if (fslab_free(&cache, ptrs[i - 1]) !=
			    FALLOC_OK_OR_NEQ) {
				fslab_fail("fslab stress free",
				            "free failed",
				            (u32)b, (u32)(i - 1));
			}
		}

		if (cache.buckets[b] != (FSlabHeader *)0) {
			fslab_fail("fslab stress reclaim",
			            "bucket not empty after full drain",
			            (u32)b, 0);
		}

		/* Verify reclaimed slabs coalesced back into contiguous FAlloc space */
		err = falloc_alloc(&whole, &arena, 360000, 16);
		if (err != FALLOC_OK_OR_NEQ || whole == (void *)0) {
			fslab_fail("fslab stress coalesce",
			            "reclaimed slabs did not coalesce",
			            (u32)b, (u32)err);
		}
		falloc_free(&arena, whole);
	}

	if (!fslab_check_bytes(mem, 0, (usz)(raw - mem), 0xEE) ||
	    !fslab_check_bytes(mem, (usz)(raw - mem) + 393216,
	                        sizeof(mem), 0xEE)) {
		fslab_fail("fslab stress canary", "canary corrupted", 0, 0);
	}
}

static void
test_fslab_fuzz(void)
{
	static u8 mem[327680]; /* 320 KB buffer */
	u8        *raw;
	u32       seed;
	usz       iter;

	seed = 0xF51AB202U;
	memset(mem, 0xAA, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	for (iter = 0; iter < 2000; iter++) {
		FAlloc      arena;
		FSlabAlloc  cache;
		void        *live_ptr[32];
		usz         live_len[32];
		u8          live_tag[32];
		usz         live_cnt;
		usz         step;
		ErrorFAlloc err;

		falloc_init(&arena, raw, 262144, 16);
		fslab_init(&cache, &arena, 16384);
		live_cnt = 0;

		for (step = 0; step < 24; step++) {
			u32 op;

			op = fslab_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 32) {
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(fslab_rng(&seed) % 4096U);
				ralign = (usz)1 << (fslab_rng(&seed) % 7U);
				ealign = falloc_next_pow2(ralign);

				err = fslab_alloc(&p, &cache, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !fslab_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						fslab_fail("fslab fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (fslab_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					live_ptr[live_cnt] = p;
					live_len[live_cnt] = rlen;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != FALLOC_ERROR_OUT_OF_MEMORY) {
					fslab_fail("fslab fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && live_cnt > 0) {
				usz idx;

				idx = (usz)(fslab_rng(&seed) % live_cnt);
				if (!fslab_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    live_len[idx], live_tag[idx])) {
					fslab_fail("fslab fuzz integrity",
					            "live slot corrupted",
					            (u32)iter, (u32)idx);
				}

				if (fslab_free(&cache, live_ptr[idx]) !=
				    FALLOC_OK_OR_NEQ) {
					fslab_fail("fslab fuzz free",
					            "free failed",
					            (u32)iter, (u32)idx);
				}
				if (fslab_free(&cache, live_ptr[idx]) !=
				    FALLOC_ERROR_DOUBLE_FREE) {
					fslab_fail("fslab fuzz dblfree",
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

				idx = (usz)(fslab_rng(&seed) % live_cnt);
				nlen = 1 + (usz)(fslab_rng(&seed) % 4096U);

				err = fslab_realloc(&np, &cache,
				                    live_ptr[idx], nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(live_len[idx], nlen);
					if (!fslab_check_bytes(
						    (const u8 *)np, 0, keep,
						    live_tag[idx])) {
						fslab_fail("fslab fuzz realloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)live_tag[idx], nlen);
					live_ptr[idx] = np;
					live_len[idx] = nlen;
				}
			} else {
				if (fslab_reset(&cache) != FALLOC_OK_OR_NEQ) {
					fslab_fail("fslab fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}
		}

		if (!fslab_check_bytes(mem, 0, (usz)(raw - mem), 0xAA) ||
		    !fslab_check_bytes(mem, (usz)(raw - mem) + 262144,
		                        sizeof(mem), 0xAA)) {
			fslab_fail("fslab fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, 0);
		}
	}
}

int
main(void)
{
	test_falloc_basic();
	test_falloc_stress();
	test_falloc_fuzz();
	printf("[PASS] All FAlloc tests (basic + stress + fuzz) passed.\n");

	test_fslab_basic();
	test_fslab_stress();
	test_fslab_fuzz();
	printf("[PASS] All FSlabAlloc tests (basic + stress + fuzz) passed.\n");

	return 0;
}

