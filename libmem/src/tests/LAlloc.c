#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/LAlloc.h"

static void
lalloc_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, lallocerr_tos((ErrorLAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
lalloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
lalloc_rng(u32 *state)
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
lslab_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, lallocerr_tos((ErrorLAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
lslab_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
lslab_rng(u32 *state)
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
test_lalloc_basic(void)
{
	u8          mem[256];
	u8          *raw;
	LAlloc      arena;
	TLAlloc     tmp;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	ErrorLAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	/* Guarantee 64-byte aligned raw base inside canary-padded mem */
	raw = mem + 32 + TSTD_ALIGN_PAD((usz)(mem + 32), 64);

	/* 1. lallocerr_tos coverage */
	if (lallocerr_tos(LALLOC_OK_OR_NEQ) == (const char *)0 ||
	    lallocerr_tos(LALLOC_ERROR_COUNT) == (const char *)0 ||
	    lallocerr_tos((ErrorLAlloc)9999) == (const char *)0) {
		lalloc_fail("lallocerr_tos", "null string returned", 0, 0);
	}

	/* 2. lalloc_init error & warning checks */
	if (lalloc_init((LAlloc *)0, raw, 128, 16) !=
	    LALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    lalloc_init(&arena, (void *)0, 128, 16) !=
	    LALLOC_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    lalloc_init(&arena, raw, 0, 16) !=
	    LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		lalloc_fail("lalloc_init", "null/zero validation failed", 0, 0);
	}

	/* Unaligned base pointer triggers KEEP_BUFFER_POINTER_FIXED_ALIGNMENT */
	err = lalloc_init(&arena, raw + 1, 127, 16);
	if (err != LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT ||
	    TSTD_ALIGN_OVER((usz)arena.data.ptr, 16) != 0 ||
	    arena.blen != 112) {
		lalloc_fail("lalloc_init align warn",
		            "expected KEEP_BUFFER_POINTER_FIXED_ALIGNMENT",
		            (u32)err, (u32)arena.blen);
	}

	/* Non-power-of-two alignment triggers ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO */
	err = lalloc_init(&arena, raw, 128, 12);
	if (err != LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO ||
	    arena.blen != 128) {
		lalloc_fail("lalloc_init pow2 warn",
		            "expected ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO",
		            (u32)err, 0);
	}

	/* Clean 16-byte aligned init */
	if (lalloc_init(&arena, raw, 128, 16) != LALLOC_OK_OR_NEQ ||
	    arena.blen != 128 || arena.coff != 0 || arena.poff != 0) {
		lalloc_fail("lalloc_init clean", "clean init failed", 0, 0);
	}

	/* 3. lalloc_alloc validation, zeroing, & alignment/length warnings */
	memset(raw, 0xFF, 128);
	if (lalloc_alloc((void **)0, &arena, 16, 16) !=
	    LALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    lalloc_alloc(&p1, (LAlloc *)0, 16, 16) !=
	    LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL ||
	    lalloc_alloc(&p1, &arena, 0, 16) !=
	    LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		lalloc_fail("lalloc_alloc errors", "param check failed", 0, 0);
	}

	/* Exact 16-byte aligned allocation -> zero-initialized */
	err = lalloc_alloc(&p1, &arena, 16, 16);
	if (err != LALLOC_OK_OR_NEQ || p1 != (void *)raw ||
	    !lalloc_check_bytes((const u8 *)p1, 0, 16, 0x00)) {
		lalloc_fail("lalloc_alloc exact", "alloc or zeroing failed",
		            (u32)err, (u32)arena.coff);
	}

	/* Length not multiple of alignment -> LENGTH_UPDATED_TO_MATCH_ALIGNMENT */
	err = lalloc_alloc(&p2, &arena, 5, 8);
	if (err != LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT ||
	    p2 != (void *)(raw + 16) || arena.coff != 24) {
		lalloc_fail("lalloc_alloc len warn", "expected length warning",
		            (u32)err, (u32)arena.coff);
	}

	/* Non-pow2 align + non-multiple len -> LENGTH_AND_ALIGNMENT_UPDATED */
	err = lalloc_alloc(&p3, &arena, 3, 6);
	if (err != LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED ||
	    TSTD_ALIGN_OVER((usz)p3, 8) != 0 || arena.coff != 32) {
		lalloc_fail("lalloc_alloc both warn", "expected both warning",
		            (u32)err, (u32)arena.coff);
	}

	/* 4. lalloc_realloc (NULL oldbuf, in-place last alloc, non-last copy) */
	{
		void *rp = (void *)0;

		/* NULL oldbuf -> allocates + OLD_BUFFER_IGNORED_HAS_ALLOCATED */
		err = lalloc_realloc(&rp, &arena, (void *)0, 16, 16);
		if (err != LALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED ||
		    rp != (void *)(raw + 32) || arena.coff != 48) {
			lalloc_fail("lalloc_realloc null old",
			            "expected OLD_BUFFER_IGNORED",
			            (u32)err, (u32)arena.coff);
		}

		/* Fill rp with pattern, then grow in-place */
		memset(rp, 0x5A, 16);
		err = lalloc_realloc(&p1, &arena, rp, 32, 16);
		if (err != LALLOC_OK_OR_NEQ || p1 != rp || arena.coff != 64 ||
		    !lalloc_check_bytes((const u8 *)p1, 0, 16, 0x5A) ||
		    !lalloc_check_bytes((const u8 *)p1, 16, 32, 0x00)) {
			lalloc_fail("lalloc_realloc in-place",
			            "in-place grow failed",
			            (u32)err, (u32)arena.coff);
		}

		/* Realloc an earlier non-last buffer -> allocates new + copies */
		memset(raw, 0x77, 16);
		err = lalloc_realloc(&p2, &arena, raw, 32, 16);
		if (err != LALLOC_OK_OR_NEQ || p2 != (void *)(raw + 64) ||
		    arena.coff != 96 ||
		    !lalloc_check_bytes((const u8 *)p2, 0, 16, 0x77)) {
			lalloc_fail("lalloc_realloc copy",
			            "non-last copy realloc failed",
			            (u32)err, (u32)arena.coff);
		}
	}

	/* 5. tlalloc_save & tlalloc_load + lalloc_reset */
	if (tlalloc_save(&tmp, &arena) != LALLOC_OK_OR_NEQ ||
	    tmp.cur != 96 || tmp.prev != 64) {
		lalloc_fail("tlalloc_save", "checkpoint save failed", 0, 0);
	}
	if (lalloc_alloc(&p1, &arena, 32, 16) != LALLOC_OK_OR_NEQ ||
	    arena.coff != 128) {
		lalloc_fail("tlalloc temp alloc", "post-save alloc failed", 0, 0);
	}
	if (tlalloc_load(&tmp) != LALLOC_OK_OR_NEQ ||
	    arena.coff != 96 || arena.poff != 64) {
		lalloc_fail("tlalloc_load", "checkpoint restore failed",
		            (u32)arena.coff, 96);
	}

	if (lalloc_reset(&arena) != LALLOC_OK_OR_NEQ ||
	    arena.coff != 0 || arena.poff != 0) {
		lalloc_fail("lalloc_reset", "reset failed",
		            (u32)arena.coff, 0);
	}

	/* Canary guard check */
	{
		usz ci;
		usz raw_off;

		raw_off = (usz)(raw - mem);
		for (ci = 0; ci < sizeof(mem); ci++) {
			if ((ci < raw_off || ci >= raw_off + 128) &&
			    mem[ci] != 0xCC) {
				lalloc_fail("lalloc_basic canary",
				            "corrupted byte at offset",
				            (u32)ci, (u32)raw_off);
			}
		}
	}
}

static void
test_lalloc_stress(void)
{
	u8     mem[4096];
	LAlloc arena;
	usz    skew;
	usz    align_exp;

	/* 1. Sweep unaligned base skews (0..31) x power-of-two alignments (1..64) */
	for (skew = 0; skew < 32; skew++) {
		for (align_exp = 0; align_exp <= 6; align_exp++) {
			usz         align;
			void        *ptrs[8];
			usz         i;
			ErrorLAlloc err;

			align = (usz)1 << align_exp;
			memset(mem, 0xEE, sizeof(mem));

			err = lalloc_init(&arena, mem + 32 + skew, 2560, align);
			if (err != LALLOC_OK_OR_NEQ &&
			    err != LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT) {
				lalloc_fail("lalloc stress init",
				            "unexpected init code",
				            (u32)err, (u32)align);
			}

			for (i = 0; i < 8; i++) {
				ptrs[i] = (void *)0;
				err = lalloc_alloc(&ptrs[i], &arena,
				                   align * (i + 1), align);
				if (err != LALLOC_OK_OR_NEQ ||
				    ptrs[i] == (void *)0 ||
				    TSTD_ALIGN_OVER((usz)ptrs[i], align) != 0) {
					lalloc_fail("lalloc stress align",
					            "returned unaligned ptr",
					            (u32)align, (u32)i);
				}
				memset(ptrs[i], (int)(0x10 + i),
				       align * (i + 1));
			}

			/* Verify no allocation overlapped a previous allocation */
			for (i = 0; i < 8; i++) {
				if (!lalloc_check_bytes((const u8 *)ptrs[i], 0,
				                        align * (i + 1),
				                        (u8)(0x10 + i))) {
					lalloc_fail("lalloc stress overlap",
					            "allocation overlap detected",
					            (u32)align, (u32)i);
				}
			}

			/* Verify surrounding canary bytes were untouched */
			if (!lalloc_check_bytes(mem, 0, 32 + skew, 0xEE) ||
			    !lalloc_check_bytes(mem, 32 + skew + 2560,
			                        sizeof(mem), 0xEE)) {
				lalloc_fail("lalloc stress canary",
				            "canary corrupted",
				            (u32)skew, (u32)align);
			}
		}
	}

	/* 2. Nested TLAlloc checkpoints (3 levels deep) */
	{
		TLAlloc t1;
		TLAlloc t2;
		TLAlloc t3;
		void    *p = (void *)0;

		lalloc_init(&arena, mem + 64, 512, 16);
		lalloc_alloc(&p, &arena, 32, 16);

		tlalloc_save(&t1, &arena);
		lalloc_alloc(&p, &arena, 64, 16);

		tlalloc_save(&t2, &arena);
		lalloc_alloc(&p, &arena, 128, 16);

		tlalloc_save(&t3, &arena);
		lalloc_alloc(&p, &arena, 64, 16);

		if (arena.coff != 288) {
			lalloc_fail("tlalloc nested", "expected coff=288",
			            (u32)arena.coff, 288);
		}
		tlalloc_load(&t3);
		if (arena.coff != 224) {
			lalloc_fail("tlalloc load t3", "expected coff=224",
			            (u32)arena.coff, 224);
		}
		tlalloc_load(&t2);
		if (arena.coff != 96) {
			lalloc_fail("tlalloc load t2", "expected coff=96",
			            (u32)arena.coff, 96);
		}
		tlalloc_load(&t1);
		if (arena.coff != 32 || arena.poff != 0) {
			lalloc_fail("tlalloc load t1", "expected coff=32",
			            (u32)arena.coff, 32);
		}
	}
}

static void
test_lalloc_fuzz(void)
{
	u32 seed;
	usz iter;

	seed = 0x1A110C26U;

	for (iter = 0; iter < 2000; iter++) {
		u8          mem[640];
		usz         skew;
		usz         cap;
		LAlloc      arena;
		TLAlloc     saved_cp;
		int         has_cp;
		void        *last_ptr;
		usz         last_len;
		u8          last_tag;
		usz         step;
		ErrorLAlloc err;

		memset(mem, 0xAA, sizeof(mem));
		skew = (usz)(lalloc_rng(&seed) & 31U);
		cap = 64 + (usz)(lalloc_rng(&seed) % 384U);

		err = lalloc_init(&arena, mem + 32 + skew, cap, 16);
		if (err != LALLOC_OK_OR_NEQ &&
		    err != LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT) {
			lalloc_fail("lalloc fuzz init", "init failed",
			            (u32)err, (u32)iter);
		}

		has_cp = 0;
		last_ptr = (void *)0;
		last_len = 0;
		last_tag = 0;

		for (step = 0; step < 12; step++) {
			u32 op;

			op = lalloc_rng(&seed) % 5U;

			if (op == 0 || op == 1) {
				/* Random lalloc_alloc with arbitrary len & align (1..64) */
				usz  req_len;
				usz  req_align;
				usz  eff_align;
				void *p = (void *)0;
				u8   tag;

				req_len = 1 + (usz)(lalloc_rng(&seed) % 48U);
				req_align = 1 + (usz)(lalloc_rng(&seed) % 64U);
				eff_align = lalloc_next_pow2(req_align);

				err = lalloc_alloc(&p, &arena,
				                   req_len, req_align);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    eff_align) != 0) {
						lalloc_fail("lalloc fuzz align",
						            "unaligned ptr",
						            (u32)eff_align,
						            (u32)iter);
					}
					if (!lalloc_check_bytes((const u8 *)p,
					                        0, req_len,
					                        0x00)) {
						lalloc_fail("lalloc fuzz zero",
						            "alloc not zeroed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (lalloc_rng(&seed) % 250U));
					memset(p, (int)tag, req_len);
					last_ptr = p;
					last_len = req_len;
					last_tag = tag;
				} else if (err != LALLOC_ERROR_OUT_OF_MEMORY) {
					lalloc_fail("lalloc fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && last_ptr != (void *)0) {
				/* Random lalloc_realloc on last_ptr */
				usz  new_len;
				void *np = (void *)0;

				new_len = 1 + (usz)(lalloc_rng(&seed) % 64U);
				err = lalloc_realloc(&np, &arena, last_ptr,
				                     new_len, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(last_len, new_len);
					if (!lalloc_check_bytes((const u8 *)np,
					                        0, keep,
					                        last_tag)) {
						lalloc_fail("lalloc fuzz realloc",
						            "data lost on realloc",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)last_tag, new_len);
					last_ptr = np;
					last_len = new_len;
				} else if (err != LALLOC_ERROR_OUT_OF_MEMORY) {
					lalloc_fail("lalloc fuzz realloc oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 3) {
				/* Save or restore TLAlloc checkpoint */
				if (!has_cp) {
					if (tlalloc_save(&saved_cp, &arena) ==
					    LALLOC_OK_OR_NEQ) {
						has_cp = 1;
					}
				} else {
					if (tlalloc_load(&saved_cp) !=
					    LALLOC_OK_OR_NEQ) {
						lalloc_fail("lalloc fuzz load",
						            "tlalloc_load failed",
						            (u32)iter,
						            (u32)step);
					}
					has_cp = 0;
					last_ptr = (void *)0;
					last_len = 0;
				}
			} else {
				/* Full lalloc_reset */
				if (lalloc_reset(&arena) != LALLOC_OK_OR_NEQ ||
				    arena.coff != 0 || arena.poff != 0) {
					lalloc_fail("lalloc fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				has_cp = 0;
				last_ptr = (void *)0;
				last_len = 0;
			}

			/* Invariant: 0 <= poff <= coff <= blen */
			if (arena.poff > arena.coff ||
			    arena.coff > arena.blen) {
				lalloc_fail("lalloc fuzz invariant",
				            "offset invariant violated",
				            (u32)arena.poff, (u32)arena.coff);
			}
		}

		/* Canary bytes outside [32 + skew, 32 + skew + cap) must remain 0xAA */
		if (!lalloc_check_bytes(mem, 0, 32 + skew, 0xAA) ||
		    !lalloc_check_bytes(mem, 32 + skew + cap,
		                        sizeof(mem), 0xAA)) {
			lalloc_fail("lalloc fuzz canary",
			            "out-of-bounds memory corruption",
			            (u32)iter, (u32)cap);
		}
	}
}

static void
test_lslab_basic(void)
{
	static u8   mem[131072]; /* 128 KB static backing buffer with canaries */
	u8          *raw;
	LAlloc      arena;
	LSlabAlloc  cache;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	usz         saved_coff;
	ErrorLAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	/* 1. lslab_init validation & warnings */
	if (lslab_init((LSlabAlloc *)0, &arena, 16384) !=
	    LALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    lslab_init(&cache, (LAlloc *)0, 16384) !=
	    LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL) {
		lslab_fail("lslab_init errors", "null validation failed",
		           0, 0);
	}

	memset(&arena, 0, sizeof(arena));
	if (lslab_init(&cache, &arena, 16384) !=
	    LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED) {
		lslab_fail("lslab_init uninit", "expected NOT_INITIALIZED",
		           0, 0);
	}

	lalloc_init(&arena, raw, 65536, 16);

	/* Too small or non-pow2 slab_size -> rounded up + warning */
	err = lslab_init(&cache, &arena, 4096);
	if (err != LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO ||
	    cache.slab_size != 16384) {
		lslab_fail("lslab_init min slab",
		            "expected 16384 slab_size + warning",
		            (u32)err, (u32)cache.slab_size);
	}

	if (lslab_init(&cache, &arena, 16384) != LALLOC_OK_OR_NEQ ||
	    cache.slab_size != 16384) {
		lslab_fail("lslab_init clean", "clean init failed", 0, 0);
	}

	/* 2. Basic alloc, ZII enforcement, & O(1) slot recycling */
	if (lslab_alloc(&p1, &cache, 24, 16) != LALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    !lslab_check_bytes((const u8 *)p1, 0, 32, 0x00)) {
		lslab_fail("lslab_alloc p1", "alloc or ZII failed", 0, 0);
	}
	memset(p1, 0x11, 32);

	if (lslab_alloc(&p2, &cache, 20, 16) != LALLOC_OK_OR_NEQ ||
	    p2 == (void *)0 || p2 == p1) {
		lslab_fail("lslab_alloc p2", "p2 alloc failed", 0, 0);
	}
	memset(p2, 0x22, 32);

	saved_coff = arena.coff;

	/* Free p1 (arbitrary order!) -> must recycle p1 on next 32B alloc without growing arena */
	if (lslab_free(&cache, p1) != LALLOC_OK_OR_NEQ) {
		lslab_fail("lslab_free p1", "free p1 failed", 0, 0);
	}

	/* Double-free p1 -> must return LALLOC_ERROR_DOUBLE_FREE */
	err = lslab_free(&cache, p1);
	if (err != LALLOC_ERROR_DOUBLE_FREE) {
		lslab_fail("lslab_double_free", "expected DOUBLE_FREE",
		           (u32)err, 0);
	}

	/* Invalid interior pointer -> LALLOC_ERROR_INVALID_POINTER */
	err = lslab_free(&cache, (u8 *)p2 + 4);
	if (err != LALLOC_ERROR_INVALID_POINTER) {
		lslab_fail("lslab_free interior", "expected INVALID_POINTER",
		           (u32)err, 0);
	}

	/* Re-allocate 28B -> pops p1 from free list, ZII wipes free-list header! */
	if (lslab_alloc(&p3, &cache, 28, 16) != LALLOC_OK_OR_NEQ ||
	    p3 != p1 || arena.coff != saved_coff ||
	    !lslab_check_bytes((const u8 *)p3, 0, 32, 0x00) ||
	    !lslab_check_bytes((const u8 *)p2, 0, 32, 0x22)) {
		lslab_fail("lslab_recycle", "slot reuse or ZII failed", 0, 0);
	}

	/* 3. lslab_realloc: same-bucket in-slot fast path vs cross-bucket promotion */
	memset(p3, 0x5A, 32);
	err = lslab_realloc(&p1, &cache, p3, 32, 16);
	if (err != LALLOC_OK_OR_NEQ || p1 != p3 ||
	    !lslab_check_bytes((const u8 *)p1, 0, 32, 0x5A)) {
		lslab_fail("lslab_realloc in-slot", "same-bucket realloc failed",
		            (u32)err, 0);
	}

	/* Promote 32B slot -> 128B bucket: copies 32B, frees old 32B slot */
	err = lslab_realloc(&p3, &cache, p1, 100, 16);
	if (err != LALLOC_OK_OR_NEQ || p3 == p1 ||
	    !lslab_check_bytes((const u8 *)p3, 0, 32, 0x5A) ||
	    !lslab_check_bytes((const u8 *)p3, 32, 128, 0x00)) {
		lslab_fail("lslab_realloc promote",
		            "cross-bucket promotion failed", (u32)err, 0);
	}

	/* Old 32B slot (p1) must now be back on the 32B free list! */
	if (lslab_alloc(&p2, &cache, 24, 16) != LALLOC_OK_OR_NEQ ||
	    p2 != p1) {
		lslab_fail("lslab_realloc old freed",
		            "old slot not recycled after promotion", 0, 0);
	}

	/* 4. Oversized pass-through (> 8192B) */
	if (lslab_alloc(&p1, &cache, 10016, 32) != LALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 32) != 0 ||
	    lslab_free(&cache, p1) != LALLOC_OK_OR_NEQ) {
		lslab_fail("lslab oversized", "pass-through >8KB failed",
		           0, 0);
	}

	/* 5. lslab_reset clears all buckets and resets backing LAlloc */
	if (lslab_reset(&cache) != LALLOC_OK_OR_NEQ ||
	    arena.coff != 0) {
		lslab_fail("lslab_reset", "reset failed",
		           (u32)arena.coff, 0);
	}

	if (!lslab_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !lslab_check_bytes(mem, (usz)(raw - mem) + 65536,
	                        sizeof(mem), 0xCC)) {
		lslab_fail("lslab_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_lslab_stress(void)
{
	static u8  mem[524288]; /* 512 KB backing buffer */
	u8         *raw;
	LAlloc     arena;
	LSlabAlloc cache;
	usz        b;

	memset(mem, 0xEE, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	lalloc_init(&arena, raw, 393216, 16);
	lslab_init(&cache, &arena, 16384);

	/* 1. Exercise all 10 size classes (16B .. 8192B) + multi-slab expansion */
	for (b = 0; b < LSLAB_BUCKET_COUNT; b++) {
		usz         slot_sz;
		void        *ptrs[20];
		usz         count;
		usz         i;
		usz         peak_coff;
		ErrorLAlloc err;

		slot_sz = (usz)1 << (LSLAB_MIN_SHIFT + b);
		/* Allocate enough items to force multiple slabs in smaller buckets */
		count = (slot_sz <= 1024) ? 20 : 3;

		for (i = 0; i < count; i++) {
			ptrs[i] = (void *)0;
			err = lslab_alloc(&ptrs[i], &cache, slot_sz, slot_sz);
			if (err != LALLOC_OK_OR_NEQ || ptrs[i] == (void *)0 ||
			    TSTD_ALIGN_OVER((usz)ptrs[i], slot_sz) != 0) {
				lslab_fail("lslab stress alloc",
				            "bucket alloc or align failed",
				            (u32)b, (u32)i);
			}
			memset(ptrs[i], (int)(0x30 + b + i), slot_sz);
		}

		peak_coff = arena.coff;

		/* Verify every slot kept its unique byte pattern without overlap */
		for (i = 0; i < count; i++) {
			if (!lslab_check_bytes((const u8 *)ptrs[i], 0,
			                       slot_sz,
			                       (u8)(0x30 + b + i))) {
				lslab_fail("lslab stress integrity",
				            "slot data corrupted",
				            (u32)b, (u32)i);
			}
		}

		/* Free all slots in reverse / interleaved order */
		for (i = count; i > 0; i--) {
			if (lslab_free(&cache, ptrs[i - 1]) !=
			    LALLOC_OK_OR_NEQ) {
				lslab_fail("lslab stress free",
				            "free failed",
				            (u32)b, (u32)(i - 1));
			}
		}

		/* Re-allocate the exact same count -> arena.coff MUST NOT grow! */
		for (i = 0; i < count; i++) {
			ptrs[i] = (void *)0;
			if (lslab_alloc(&ptrs[i], &cache, slot_sz, slot_sz) !=
			    LALLOC_OK_OR_NEQ ||
			    !lslab_check_bytes((const u8 *)ptrs[i], 0,
			                       slot_sz, 0x00)) {
				lslab_fail("lslab stress reuse",
				            "re-alloc or ZII failed",
				            (u32)b, (u32)i);
			}
		}

		if (arena.coff != peak_coff) {
			lslab_fail("lslab stress leak",
			            "arena grew despite free slots",
			            (u32)arena.coff, (u32)peak_coff);
		}
	}

	if (!lslab_check_bytes(mem, 0, (usz)(raw - mem), 0xEE) ||
	    !lslab_check_bytes(mem, (usz)(raw - mem) + 393216,
	                        sizeof(mem), 0xEE)) {
		lslab_fail("lslab stress canary", "canary corrupted", 0, 0);
	}
}

static void
test_lslab_fuzz(void)
{
	static u8 mem[262144]; /* 256 KB buffer */
	u8        *raw;
	u32       seed;
	usz       iter;

	seed = 0x51AB2026U;
	memset(mem, 0xAA, sizeof(mem));
	raw = mem + 16384 + TSTD_ALIGN_PAD((usz)(mem + 16384), 16384);

	for (iter = 0; iter < 2000; iter++) {
		LAlloc      arena;
		LSlabAlloc  cache;
		void        *live_ptr[32];
		usz         live_len[32];
		u8          live_tag[32];
		usz         live_cnt;
		usz         step;
		ErrorLAlloc err;

		lalloc_init(&arena, raw, 196608, 16);
		lslab_init(&cache, &arena, 16384);
		live_cnt = 0;

		for (step = 0; step < 24; step++) {
			u32 op;

			op = lslab_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && live_cnt < 32) {
				/* Random alloc across size classes 1B .. 4096B */
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(lslab_rng(&seed) % 4096U);
				ralign = (usz)1 << (lslab_rng(&seed) % 7U);
				ealign = lalloc_next_pow2(ralign);

				err = lslab_alloc(&p, &cache, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !lslab_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						lslab_fail("lslab fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (lslab_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					live_ptr[live_cnt] = p;
					live_len[live_cnt] = rlen;
					live_tag[live_cnt] = tag;
					live_cnt++;
				} else if (err != LALLOC_ERROR_OUT_OF_MEMORY) {
					lslab_fail("lslab fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && live_cnt > 0) {
				/* Random arbitrary-order free + double-free check */
				usz idx;

				idx = (usz)(lslab_rng(&seed) % live_cnt);
				if (!lslab_check_bytes(
					    (const u8 *)live_ptr[idx], 0,
					    live_len[idx], live_tag[idx])) {
					lslab_fail("lslab fuzz integrity",
					            "live slot corrupted",
					            (u32)iter, (u32)idx);
				}

				if (lslab_free(&cache, live_ptr[idx]) !=
				    LALLOC_OK_OR_NEQ) {
					lslab_fail("lslab fuzz free",
					            "free failed",
					            (u32)iter, (u32)idx);
				}
				if (lslab_free(&cache, live_ptr[idx]) !=
				    LALLOC_ERROR_DOUBLE_FREE) {
					lslab_fail("lslab fuzz dblfree",
					            "double-free not caught",
					            (u32)iter, (u32)idx);
				}

				live_cnt--;
				live_ptr[idx] = live_ptr[live_cnt];
				live_len[idx] = live_len[live_cnt];
				live_tag[idx] = live_tag[live_cnt];
			} else if (op == 3 && live_cnt > 0) {
				/* Random lslab_realloc (shrink, same-bucket, or promote) */
				usz  idx;
				usz  nlen;
				void *np = (void *)0;

				idx = (usz)(lslab_rng(&seed) % live_cnt);
				nlen = 1 + (usz)(lslab_rng(&seed) % 4096U);

				err = lslab_realloc(&np, &cache,
				                    live_ptr[idx], nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(live_len[idx], nlen);
					if (!lslab_check_bytes(
						    (const u8 *)np, 0, keep,
						    live_tag[idx])) {
						lslab_fail("lslab fuzz realloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)live_tag[idx], nlen);
					live_ptr[idx] = np;
					live_len[idx] = nlen;
				}
			} else {
				/* Full lslab_reset */
				if (lslab_reset(&cache) != LALLOC_OK_OR_NEQ) {
					lslab_fail("lslab fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				live_cnt = 0;
			}
		}

		if (!lslab_check_bytes(mem, 0, (usz)(raw - mem), 0xAA) ||
		    !lslab_check_bytes(mem, (usz)(raw - mem) + 196608,
		                        sizeof(mem), 0xAA)) {
			lslab_fail("lslab fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, 0);
		}
	}
}

int
main(void)
{
	test_lalloc_basic();
	test_lalloc_stress();
	test_lalloc_fuzz();

	printf("[PASS] All LAlloc & TLAlloc tests (basic + stress + fuzz) passed.\n");

	test_lslab_basic();
	test_lslab_stress();
	test_lslab_fuzz();

	printf("[PASS] All LSlabAlloc tests (basic + stress + fuzz) passed.\n");

	return 0;
}

