#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/PAlloc.h"

static void
palloc_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, pallocerr_tos((ErrorPAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
palloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
palloc_rng(u32 *state)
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
test_palloc_basic(void)
{
	u8          mem[512];
	u8          *raw;
	PAlloc      pool;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	void        *p4 = (void *)0;
	ErrorPAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 32 + TSTD_ALIGN_PAD((usz)(mem + 32), 64);

	/* 1. pallocerr_tos coverage */
	if (pallocerr_tos(PALLOC_OK_OR_NEQ) == (const char *)0 ||
	    pallocerr_tos(PALLOC_ERROR_COUNT) == (const char *)0 ||
	    pallocerr_tos((ErrorPAlloc)9999) == (const char *)0) {
		palloc_fail("pallocerr_tos", "null string returned", 0, 0);
	}

	/* 2. palloc_init validation, ZII enforcement, & warnings */
	if (palloc_init((PAlloc *)0, raw, 128, 32, 16) !=
	    PALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    palloc_init(&pool, (void *)0, 128, 32, 16) !=
	    PALLOC_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    palloc_init(&pool, raw, 0, 32, 16) !=
	    PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO ||
	    palloc_init(&pool, raw, 128, 0, 16) !=
	    PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		palloc_fail("palloc_init errors", "null/zero validation failed",
		            0, 0);
	}

	/* Unaligned base pointer -> KEEP_BUFFER_POINTER_FIXED_ALIGNMENT */
	err = palloc_init(&pool, raw + 1, 127, 32, 16);
	if (err != PALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT ||
	    TSTD_ALIGN_OVER((usz)pool.data.ptr, 16) != 0 ||
	    pool.capacity != 3) {
		palloc_fail("palloc_init ptr warn",
		            "expected KEEP_BUFFER_POINTER_FIXED_ALIGNMENT",
		            (u32)err, (u32)pool.capacity);
	}

	/* Non-pow2 align + unaligned chunk_size -> LENGTH_AND_ALIGNMENT_UPDATED */
	err = palloc_init(&pool, raw, 128, 20, 12);
	if (err != PALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED ||
	    pool.align != 16 || pool.slot_size != 32 || pool.capacity != 4) {
		palloc_fail("palloc_init both warn",
		            "expected LENGTH_AND_ALIGNMENT_UPDATED",
		            (u32)err, (u32)pool.slot_size);
	}

	/* Clean 4-slot pool (128 bytes / 32-byte slots) */
	memset(raw, 0xFF, 128);
	if (palloc_init(&pool, raw, 128, 32, 16) != PALLOC_OK_OR_NEQ ||
	    pool.capacity != 4 || pool.used_count != 0) {
		palloc_fail("palloc_init ZII", "clean init failed", 0, 0);
	}

	/* 3. Exhaust pool (4 slots), verify OOM on 5th, & ZII on every slot */
	if (palloc_alloc(&p1, &pool) != PALLOC_OK_OR_NEQ ||
	    !palloc_check_bytes((const u8 *)p1, 0, 32, 0x00) ||
	    palloc_alloc(&p2, &pool) != PALLOC_OK_OR_NEQ ||
	    palloc_alloc(&p3, &pool) != PALLOC_OK_OR_NEQ ||
	    palloc_alloc(&p4, &pool) != PALLOC_OK_OR_NEQ ||
	    pool.used_count != 4) {
		palloc_fail("palloc_alloc 4 slots", "failed filling 4 slots",
		            (u32)pool.used_count, 4);
	}

	memset(p1, 0x11, 32);
	memset(p2, 0x22, 32);
	memset(p3, 0x33, 32);
	memset(p4, 0x44, 32);

	/* 5th allocation must fail with PALLOC_ERROR_OUT_OF_MEMORY */
	{
		void *extra = (void *)0;

		err = palloc_alloc(&extra, &pool);
		if (err != PALLOC_ERROR_OUT_OF_MEMORY || extra != (void *)0) {
			palloc_fail("palloc_alloc OOM",
			            "expected OUT_OF_MEMORY", (u32)err, 0);
		}
	}

	/* 4. Arbitrary-order free (p2), double-free detection, & interior pointer rejection */
	if (palloc_free(&pool, (void *)0) != PALLOC_OK_OR_NEQ ||
	    palloc_free(&pool, p2) != PALLOC_OK_OR_NEQ ||
	    pool.used_count != 3) {
		palloc_fail("palloc_free p2", "free p2 failed",
		            (u32)pool.used_count, 3);
	}

	err = palloc_free(&pool, p2);
	if (err != PALLOC_ERROR_DOUBLE_FREE) {
		palloc_fail("palloc_free double", "expected DOUBLE_FREE",
		            (u32)err, 0);
	}

	err = palloc_free(&pool, (u8 *)p1 + 8);
	if (err != PALLOC_ERROR_INVALID_POINTER) {
		palloc_fail("palloc_free interior", "expected INVALID_POINTER",
		            (u32)err, 0);
	}

	/* Next alloc must recycle p2 and wipe its free-list node (ZII) */
	{
		void *recycled = (void *)0;

		if (palloc_alloc(&recycled, &pool) != PALLOC_OK_OR_NEQ ||
		    recycled != p2 ||
		    !palloc_check_bytes((const u8 *)recycled, 0, 32, 0x00)) {
			palloc_fail("palloc recycle", "p2 recycle or ZII failed",
			            0, 0);
		}
	}

	/* 5. palloc_realloc (shrink ZII, OOM above slot_size, NULL oldbuf) */
	err = palloc_realloc(&p1, &pool, p1, 16);
	if (err != PALLOC_OK_OR_NEQ ||
	    !palloc_check_bytes((const u8 *)p1, 0, 16, 0x11) ||
	    !palloc_check_bytes((const u8 *)p1, 16, 32, 0x00)) {
		palloc_fail("palloc_realloc shrink", "shrink ZII failed",
		            (u32)err, 0);
	}

	{
		void *big = (void *)0;

		err = palloc_realloc(&big, &pool, p1, 33);
		if (err != PALLOC_ERROR_OUT_OF_MEMORY || big != (void *)0) {
			palloc_fail("palloc_realloc OOM",
			            "expected OUT_OF_MEMORY > slot_size",
			            (u32)err, 0);
		}
	}

	/* 6. palloc_reset restores full capacity */
	if (palloc_reset(&pool) != PALLOC_OK_OR_NEQ ||
	    pool.used_count != 0) {
		palloc_fail("palloc_reset", "reset failed", 0, 0);
	}

	if (!palloc_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !palloc_check_bytes(mem, (usz)(raw - mem) + 128,
	                        sizeof(mem), 0xCC)) {
		palloc_fail("palloc_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_palloc_stress(void)
{
	u8     mem[4096];
	PAlloc pool;
	usz    skew;
	usz    align_exp;

	/* Sweep unaligned base skews (0..31) x alignments (1..64) */
	for (skew = 0; skew < 32; skew++) {
		for (align_exp = 0; align_exp <= 6; align_exp++) {
			usz         align;
			void        *slots[16];
			usz         i;
			ErrorPAlloc err;

			align = (usz)1 << align_exp;
			memset(mem, 0xEE, sizeof(mem));

			err = palloc_init(&pool, mem + 64 + skew, 2048,
			                  align, align);
			if (err != PALLOC_OK_OR_NEQ &&
			    err != PALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT &&
			    err != PALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT &&
			    err != PALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED) {
				palloc_fail("palloc stress init",
				            "unexpected init error",
				            (u32)err, (u32)align);
			}

			/* Allocate 16 slots, verify alignment, stamp unique byte */
			for (i = 0; i < 16; i++) {
				slots[i] = (void *)0;
				if (palloc_alloc(&slots[i], &pool) !=
				    PALLOC_OK_OR_NEQ ||
				    slots[i] == (void *)0 ||
				    TSTD_ALIGN_OVER((usz)slots[i],
				                    align) != 0) {
					palloc_fail("palloc stress alloc",
					            "alloc or align failed",
					            (u32)align, (u32)i);
				}
				memset(slots[i], (int)(0x10 + i),
				       pool.slot_size);
			}

			/* Verify no slot overlapped another */
			for (i = 0; i < 16; i++) {
				if (!palloc_check_bytes((const u8 *)slots[i],
				                        0, pool.slot_size,
				                        (u8)(0x10 + i))) {
					palloc_fail("palloc stress data",
					            "slot data corrupted",
					            (u32)align, (u32)i);
				}
			}

			/* Free even slots first, then odd slots */
			for (i = 0; i < 16; i += 2) {
				if (palloc_free(&pool, slots[i]) !=
				    PALLOC_OK_OR_NEQ) {
					palloc_fail("palloc stress free even",
					            "even free failed",
					            (u32)align, (u32)i);
				}
			}
			for (i = 1; i < 16; i += 2) {
				if (palloc_free(&pool, slots[i]) !=
				    PALLOC_OK_OR_NEQ) {
					palloc_fail("palloc stress free odd",
					            "odd free failed",
					            (u32)align, (u32)i);
				}
			}

			if (pool.used_count != 0) {
				palloc_fail("palloc stress count",
				            "used_count != 0 after freeing all",
				            (u32)pool.used_count, 0);
			}

			if (!palloc_check_bytes(mem, 0, 64 + skew, 0xEE) ||
			    !palloc_check_bytes(mem, 64 + skew + 2048,
			                        sizeof(mem), 0xEE)) {
				palloc_fail("palloc stress canary",
				            "canary corrupted",
				            (u32)skew, (u32)align);
			}
		}
	}
}

static void
test_palloc_fuzz(void)
{
	u32 seed;
	usz iter;

	seed = 0x9A110C26U;

	for (iter = 0; iter < 2000; iter++) {
		u8          mem[2048];
		usz         skew;
		usz         cap_bytes;
		usz         chunk_sz;
		usz         align;
		PAlloc      pool;
		void        *live_ptr[64];
		u8          live_tag[64];
		usz         live_cnt;
		usz         step;
		ErrorPAlloc err;

		memset(mem, 0xAA, sizeof(mem));
		skew = (usz)(palloc_rng(&seed) & 31U);
		cap_bytes = 256 + (usz)(palloc_rng(&seed) % 1536U);
		chunk_sz = 8 + (usz)(palloc_rng(&seed) % 64U);
		align = (usz)1 << (palloc_rng(&seed) % 6U);

		err = palloc_init(&pool, mem + 32 + skew, cap_bytes,
		                  chunk_sz, align);
		if (err >= PALLOC_ERROR_LAST) {
			palloc_fail("palloc fuzz init", "unexpected init error",
			            (u32)err, (u32)iter);
		}

		live_cnt = 0;

		for (step = 0; step < 32; step++) {
			u32 op;

			op = palloc_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 64) {
				/* Random palloc_alloc */
				void *p = (void *)0;
				u8   tag;

				err = palloc_alloc(&p, &pool);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    pool.align) != 0 ||
					    !palloc_check_bytes((const u8 *)p,
					                        0,
					                        pool.slot_size,
					                        0x00)) {
						palloc_fail("palloc fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (palloc_rng(&seed) % 250U));
					memset(p, (int)tag, pool.slot_size);
					live_ptr[live_cnt] = p;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != PALLOC_ERROR_OUT_OF_MEMORY ||
				           pool.used_count != pool.capacity) {
					palloc_fail("palloc fuzz oom",
					            "unexpected OOM state",
					            (u32)pool.used_count,
					            (u32)pool.capacity);
				}
			} else if (op == 2 && live_cnt > 0) {
				/* Random arbitrary-order free + double-free check */
				usz idx;

				idx = (usz)(palloc_rng(&seed) % live_cnt);
				if (!palloc_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    pool.slot_size, live_tag[idx])) {
					palloc_fail("palloc fuzz integrity",
					            "live slot corrupted",
					            (u32)iter, (u32)idx);
				}

				if (palloc_free(&pool, live_ptr[idx]) !=
				    PALLOC_OK_OR_NEQ) {
					palloc_fail("palloc fuzz free",
					            "free failed",
					            (u32)iter, (u32)idx);
				}
				if (palloc_free(&pool, live_ptr[idx]) !=
				    PALLOC_ERROR_DOUBLE_FREE) {
					palloc_fail("palloc fuzz dblfree",
					            "double-free not caught",
					            (u32)iter, (u32)idx);
				}

				live_cnt--;
				live_ptr[idx] = live_ptr[live_cnt];
				live_tag[idx] = live_tag[live_cnt];
			} else if (op == 3 && live_cnt > 0) {
				/* Random palloc_realloc (shrink vs OOM) */
				usz  idx;
				usz  rlen;
				void *np = (void *)0;

				idx = (usz)(palloc_rng(&seed) % live_cnt);
				rlen = 1 + (usz)(palloc_rng(&seed) %
				                 (pool.slot_size + 16));

				err = palloc_realloc(&np, &pool,
				                     live_ptr[idx], rlen);
				if (rlen <= pool.slot_size) {
					if (err != PALLOC_OK_OR_NEQ ||
					    np != live_ptr[idx] ||
					    !palloc_check_bytes(
						    (const u8 *)np, 0, rlen,
						    live_tag[idx]) ||
					    !palloc_check_bytes(
						    (const u8 *)np, rlen,
						    pool.slot_size, 0x00)) {
						palloc_fail("palloc fuzz realloc",
						            "realloc ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)live_tag[idx],
					       pool.slot_size);
				} else if (err != PALLOC_ERROR_OUT_OF_MEMORY ||
				           np != (void *)0) {
					palloc_fail("palloc fuzz realloc oom",
					            "expected OOM > slot_size",
					            (u32)err, (u32)iter);
				}
			} else {
				/* Full palloc_reset */
				if (palloc_reset(&pool) != PALLOC_OK_OR_NEQ ||
				    pool.used_count != 0) {
					palloc_fail("palloc fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}

			if (pool.used_count != live_cnt ||
			    pool.used_count > pool.capacity) {
				palloc_fail("palloc fuzz invariant",
				            "used_count != live_cnt",
				            (u32)pool.used_count,
				            (u32)live_cnt);
			}
		}

		if (!palloc_check_bytes(mem, 0, 32 + skew, 0xAA) ||
		    !palloc_check_bytes(mem, 32 + skew + cap_bytes,
		                        sizeof(mem), 0xAA)) {
			palloc_fail("palloc fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, (u32)cap_bytes);
		}
	}
}

static void
pslab_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, pallocerr_tos((ErrorPAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
pslab_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
pslab_rng(u32 *state)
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
test_pslab_basic(void)
{
	static u8   mem[131072]; /* 128 KB backing buffer with canaries */
	u8          *raw;
	PAlloc      pool;
	PSlabAlloc  cache;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	ErrorPAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	/* 1. pslab_init validation */
	if (pslab_init((PSlabAlloc *)0, &pool) !=
	    PALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    pslab_init(&cache, (PAlloc *)0) !=
	    PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL) {
		pslab_fail("pslab_init errors", "null validation failed",
		           0, 0);
	}

	/* 4 x 16 KB page frames in backing PAlloc */
	palloc_init(&pool, raw, 65536, 16384, 16384);
	if (pslab_init(&cache, &pool) != PALLOC_OK_OR_NEQ ||
	    cache.slab_size != 16384 || pool.used_count != 0) {
		pslab_fail("pslab_init clean", "clean init failed", 0, 0);
	}

	/* 2. Alloc, ZII check, double-free, interior pointer, & slot reuse */
	if (pslab_alloc(&p1, &cache, 24, 16) != PALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    !pslab_check_bytes((const u8 *)p1, 0, 32, 0x00) ||
	    pool.used_count != 1) {
		pslab_fail("pslab_alloc p1", "alloc or ZII failed",
		           (u32)pool.used_count, 1);
	}
	memset(p1, 0x11, 32);

	if (pslab_alloc(&p2, &cache, 20, 16) != PALLOC_OK_OR_NEQ ||
	    p2 == (void *)0 || p2 == p1 || pool.used_count != 1) {
		pslab_fail("pslab_alloc p2", "p2 alloc failed", 0, 0);
	}
	memset(p2, 0x22, 32);

	/* Free p1 while p2 keeps slab alive -> slot recycles inside same slab */
	if (pslab_free(&cache, p1) != PALLOC_OK_OR_NEQ || pool.used_count != 1) {
		pslab_fail("pslab_free p1", "free p1 failed", 0, 0);
	}
	err = pslab_free(&cache, p1);
	if (err != PALLOC_ERROR_DOUBLE_FREE) {
		pslab_fail("pslab_double_free", "expected DOUBLE_FREE",
		           (u32)err, 0);
	}
	err = pslab_free(&cache, (u8 *)p2 + 4);
	if (err != PALLOC_ERROR_INVALID_POINTER) {
		pslab_fail("pslab_interior_free", "expected INVALID_POINTER",
		           (u32)err, 0);
	}

	if (pslab_alloc(&p3, &cache, 24, 16) != PALLOC_OK_OR_NEQ ||
	    p3 != p1 || !pslab_check_bytes((const u8 *)p3, 0, 32, 0x00)) {
		pslab_fail("pslab_recycle", "slot reuse or ZII failed", 0, 0);
	}

	/* 3. Cross-size-class empty-slab reclamation back to PAlloc! */
	if (pslab_free(&cache, p3) != PALLOC_OK_OR_NEQ ||
	    pslab_free(&cache, p2) != PALLOC_OK_OR_NEQ ||
	    pool.used_count != 0 || cache.buckets[1] != (PSlabHeader *)0) {
		pslab_fail("pslab_reclaim",
		            "empty slab not returned to backing PAlloc",
		            (u32)pool.used_count, 0);
	}

	/* 4. pslab_realloc (same-slot & cross-bucket promotion) */
	pslab_alloc(&p1, &cache, 24, 16);
	memset(p1, 0x5A, 32);
	err = pslab_realloc(&p2, &cache, p1, 100, 16);
	if (err != PALLOC_OK_OR_NEQ || p2 == p1 ||
	    !pslab_check_bytes((const u8 *)p2, 0, 32, 0x5A) ||
	    !pslab_check_bytes((const u8 *)p2, 32, 128, 0x00) ||
	    pool.used_count != 1) {
		pslab_fail("pslab_realloc promote",
		            "promotion or old slab reclamation failed",
		            (u32)err, (u32)pool.used_count);
	}

	/* 5. Whole-frame pass-through (> 8192B) & pslab_reset */
	if (pslab_alloc(&p1, &cache, 12000, 32) != PALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || pool.used_count != 2 ||
	    pslab_free(&cache, p1) != PALLOC_OK_OR_NEQ ||
	    pool.used_count != 1) {
		pslab_fail("pslab_passthrough", "whole-frame alloc/free failed",
		           (u32)pool.used_count, 0);
	}

	if (pslab_reset(&cache) != PALLOC_OK_OR_NEQ || pool.used_count != 0) {
		pslab_fail("pslab_reset", "reset failed",
		           (u32)pool.used_count, 0);
	}

	if (!pslab_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !pslab_check_bytes(mem, (usz)(raw - mem) + 65536,
	                        sizeof(mem), 0xCC)) {
		pslab_fail("pslab_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_pslab_stress(void)
{
	static u8  mem[524288]; /* 512 KB backing buffer */
	u8         *raw;
	PAlloc     pool;
	PSlabAlloc cache;
	usz        b;

	memset(mem, 0xEE, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	/* 24 x 16 KB page frames = 393,216 bytes */
	palloc_init(&pool, raw, 393216, 16384, 16384);
	pslab_init(&cache, &pool);

	/* Sweep all 10 size classes: fill multi-slab, verify data, drain completely */
	for (b = 0; b < PSLAB_BUCKET_COUNT; b++) {
		usz         slot_sz;
		void        *ptrs[20];
		usz         count;
		usz         i;
		ErrorPAlloc err;

		slot_sz = (usz)1 << (PSLAB_MIN_SHIFT + b);
		count = (slot_sz <= 1024) ? 20 : 3;

		for (i = 0; i < count; i++) {
			ptrs[i] = (void *)0;
			err = pslab_alloc(&ptrs[i], &cache, slot_sz, slot_sz);
			if (err != PALLOC_OK_OR_NEQ || ptrs[i] == (void *)0 ||
			    TSTD_ALIGN_OVER((usz)ptrs[i], slot_sz) != 0) {
				pslab_fail("pslab stress alloc",
				            "bucket alloc or align failed",
				            (u32)b, (u32)i);
			}
			memset(ptrs[i], (int)(0x30 + b + i), slot_sz);
		}

		for (i = 0; i < count; i++) {
			if (!pslab_check_bytes((const u8 *)ptrs[i], 0,
			                       slot_sz,
			                       (u8)(0x30 + b + i))) {
				pslab_fail("pslab stress data",
				            "slot data corrupted",
				            (u32)b, (u32)i);
			}
		}

		/* Drain all slots -> EVERY slab must be reclaimed by backing PAlloc! */
		for (i = count; i > 0; i--) {
			if (pslab_free(&cache, ptrs[i - 1]) !=
			    PALLOC_OK_OR_NEQ) {
				pslab_fail("pslab stress free",
				            "free failed",
				            (u32)b, (u32)(i - 1));
			}
		}

		if (pool.used_count != 0 ||
		    cache.buckets[b] != (PSlabHeader *)0) {
			pslab_fail("pslab stress reclaim",
			            "slabs not reclaimed after full drain",
			            (u32)b, (u32)pool.used_count);
		}
	}

	if (!pslab_check_bytes(mem, 0, (usz)(raw - mem), 0xEE) ||
	    !pslab_check_bytes(mem, (usz)(raw - mem) + 393216,
	                        sizeof(mem), 0xEE)) {
		pslab_fail("pslab stress canary", "canary corrupted", 0, 0);
	}
}

static void
test_pslab_fuzz(void)
{
	static u8 mem[262144]; /* 256 KB buffer */
	u8        *raw;
	u32       seed;
	usz       iter;

	seed = 0x951AB202U;
	memset(mem, 0xAA, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	for (iter = 0; iter < 2000; iter++) {
		PAlloc      pool;
		PSlabAlloc  cache;
		void        *live_ptr[32];
		usz         live_len[32];
		u8          live_tag[32];
		usz         live_cnt;
		usz         step;
		ErrorPAlloc err;

		palloc_init(&pool, raw, 196608, 16384, 16384);
		pslab_init(&cache, &pool);
		live_cnt = 0;

		for (step = 0; step < 24; step++) {
			u32 op;

			op = pslab_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 32) {
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(pslab_rng(&seed) % 4096U);
				ralign = (usz)1 << (pslab_rng(&seed) % 7U);
				ealign = palloc_next_pow2(ralign);

				err = pslab_alloc(&p, &cache, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !pslab_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						pslab_fail("pslab fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (pslab_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					live_ptr[live_cnt] = p;
					live_len[live_cnt] = rlen;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != PALLOC_ERROR_OUT_OF_MEMORY) {
					pslab_fail("pslab fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && live_cnt > 0) {
				usz idx;

				idx = (usz)(pslab_rng(&seed) % live_cnt);
				if (!pslab_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    live_len[idx], live_tag[idx])) {
					pslab_fail("pslab fuzz integrity",
					            "live slot corrupted",
					            (u32)iter, (u32)idx);
				}

				if (pslab_free(&cache, live_ptr[idx]) !=
				    PALLOC_OK_OR_NEQ) {
					pslab_fail("pslab fuzz free",
					            "free failed",
					            (u32)iter, (u32)idx);
				}
				if (pslab_free(&cache, live_ptr[idx]) !=
				    PALLOC_ERROR_DOUBLE_FREE) {
					pslab_fail("pslab fuzz dblfree",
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

				idx = (usz)(pslab_rng(&seed) % live_cnt);
				nlen = 1 + (usz)(pslab_rng(&seed) % 4096U);

				err = pslab_realloc(&np, &cache,
				                    live_ptr[idx], nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(live_len[idx], nlen);
					if (!pslab_check_bytes(
						    (const u8 *)np, 0, keep,
						    live_tag[idx])) {
						pslab_fail("pslab fuzz realloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)live_tag[idx], nlen);
					live_ptr[idx] = np;
					live_len[idx] = nlen;
				}
			} else {
				if (pslab_reset(&cache) != PALLOC_OK_OR_NEQ ||
				    pool.used_count != 0) {
					pslab_fail("pslab fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}

			/* If no live objects exist, all slabs must be reclaimed */
			if (live_cnt == 0 && pool.used_count != 0) {
				pslab_fail("pslab fuzz leak",
				            "pool frames leaked when live_cnt == 0",
				            (u32)iter, (u32)pool.used_count);
			}
		}

		if (!pslab_check_bytes(mem, 0, (usz)(raw - mem), 0xAA) ||
		    !pslab_check_bytes(mem, (usz)(raw - mem) + 196608,
		                        sizeof(mem), 0xAA)) {
			pslab_fail("pslab fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, 0);
		}
	}
}

int
main(void)
{
	test_palloc_basic();
	test_palloc_stress();
	test_palloc_fuzz();

	printf("[PASS] All PAlloc tests (basic + stress + fuzz) passed.\n");

	test_pslab_basic();
	test_pslab_stress();
	test_pslab_fuzz();

	printf("[PASS] All PSlabAlloc tests (basic + stress + fuzz) passed.\n");
	return 0;
}

