#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/SAlloc.h"

static void
salloc_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, sallocerr_tos((ErrorSAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
salloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
salloc_rng(u32 *state)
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
test_salloc_basic(void)
{
	u8          mem[512];
	u8          *raw;
	SAlloc      arena;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	ErrorSAlloc err;

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 32 + TSTD_ALIGN_PAD((usz)(mem + 32), 64);

	/* 1. sallocerr_tos coverage */
	if (sallocerr_tos(SALLOC_OK_OR_NEQ) == (const char *)0 ||
	    sallocerr_tos(SALLOC_ERROR_COUNT) == (const char *)0 ||
	    sallocerr_tos((ErrorSAlloc)9999) == (const char *)0) {
		salloc_fail("sallocerr_tos", "null string returned", 0, 0);
	}

	/* 2. salloc_init validation, ZII enforcement, & warnings */
	if (salloc_init((SAlloc *)0, raw, 256, 16) !=
	    SALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    salloc_init(&arena, (void *)0, 256, 16) !=
	    SALLOC_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    salloc_init(&arena, raw, 0, 16) !=
	    SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		salloc_fail("salloc_init errors", "null/zero validation failed",
		            0, 0);
	}

	/* Unaligned base pointer -> KEEP_BUFFER_POINTER_FIXED_ALIGNMENT */
	err = salloc_init(&arena, raw + 1, 255, 16);
	if (err != SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT ||
	    TSTD_ALIGN_OVER((usz)arena.data.ptr, 16) != 0 ||
	    arena.blen != 240) {
		salloc_fail("salloc_init align warn",
		            "expected KEEP_BUFFER_POINTER_FIXED_ALIGNMENT",
		            (u32)err, (u32)arena.blen);
	}

	/* Non-power-of-two align -> ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO */
	err = salloc_init(&arena, raw, 256, 12);
	if (err != SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO) {
		salloc_fail("salloc_init pow2 warn",
		            "expected ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO",
		            (u32)err, 0);
	}

	/* Clean 16-byte aligned init + verify ZII wiped dirty buffer */
	memset(raw, 0xFF, 256);
	if (salloc_init(&arena, raw, 256, 16) != SALLOC_OK_OR_NEQ ||
	    !salloc_check_bytes(raw, 0, 256, 0x00)) {
		salloc_fail("salloc_init ZII", "clean init or ZII failed", 0, 0);
	}

	/* 3. LIFO push & pop with ZII wiping + out-of-order rejection */
	if (salloc_alloc(&p1, &arena, 16, 16) != SALLOC_OK_OR_NEQ ||
	    p1 == (void *)0 || TSTD_ALIGN_OVER((usz)p1, 16) != 0) {
		salloc_fail("salloc_alloc p1", "p1 alloc failed", 0, 0);
	}
	memset(p1, 0x11, 16);

	if (salloc_alloc(&p2, &arena, 32, 16) != SALLOC_OK_OR_NEQ ||
	    p2 == (void *)0 || TSTD_ALIGN_OVER((usz)p2, 16) != 0) {
		salloc_fail("salloc_alloc p2", "p2 alloc failed", 0, 0);
	}
	memset(p2, 0x22, 32);

	/* Out-of-order free(p1) while p2 is on top must fail with NOT_TOP_OF_STACK */
	err = salloc_free(&arena, p1);
	if (err != SALLOC_ERROR_NOT_TOP_OF_STACK) {
		salloc_fail("salloc_free out-of-order",
		            "expected NOT_TOP_OF_STACK", (u32)err, 0);
	}

	/* Free NULL is a safe no-op */
	if (salloc_free(&arena, (void *)0) != SALLOC_OK_OR_NEQ) {
		salloc_fail("salloc_free NULL", "expected OK", 0, 0);
	}

	/* Pop p2 -> ZII zeroes p2, restores p1 as top of stack */
	if (salloc_free(&arena, p2) != SALLOC_OK_OR_NEQ ||
	    !salloc_check_bytes((const u8 *)p2, 0, 32, 0x00) ||
	    !salloc_check_bytes((const u8 *)p1, 0, 16, 0x11)) {
		salloc_fail("salloc_free p2", "p2 pop or ZII wipe failed", 0, 0);
	}

	err = salloc_realloc(&p3, &arena, p1, 48, 16);
	if (err != SALLOC_OK_OR_NEQ || p3 != p1 ||
	    !salloc_check_bytes((const u8 *)p3, 0, 16, 0x11) ||
	    !salloc_check_bytes((const u8 *)p3, 16, 48, 0x00)) {
		salloc_fail("salloc_realloc grow", "in-place grow failed",
		            (u32)((u8 *)p1 - raw), (u32)((u8 *)p3 - raw));
	}

	/* 4. salloc_realloc (in-place grow/shrink on top p1 + general copy) */
	err = salloc_realloc(&p3, &arena, p1, 48, 16);
	if (err != SALLOC_OK_OR_NEQ || p3 != p1 ||
	    !salloc_check_bytes((const u8 *)p3, 0, 16, 0x11) ||
	    !salloc_check_bytes((const u8 *)p3, 16, 48, 0x00)) {
		salloc_fail("salloc_realloc grow", "in-place grow failed",
		            (u32)err, 0);
	}

	/* Shrink p1 in place -> shrunk tail [16..48) must be wiped to 0x00 (ZII) */
	memset((u8 *)p3 + 16, 0x99, 32);
	err = salloc_realloc(&p1, &arena, p3, 16, 16);
	if (err != SALLOC_OK_OR_NEQ || p1 != p3 ||
	    !salloc_check_bytes((const u8 *)p1, 0, 16, 0x11) ||
	    !salloc_check_bytes((const u8 *)p1, 16, 48, 0x00)) {
		salloc_fail("salloc_realloc shrink", "in-place shrink ZII failed",
		            (u32)err, 0);
	}

	/* Pop p1 -> arena is completely empty (coff == 0, poff == 0) */
	if (salloc_free(&arena, p1) != SALLOC_OK_OR_NEQ ||
	    arena.coff != 0 || arena.poff != 0) {
		salloc_fail("salloc_free p1", "stack not empty after final pop",
		            (u32)arena.coff, (u32)arena.poff);
	}

	/* salloc_reset wipes active bytes */
	salloc_alloc(&p1, &arena, 32, 16);
	memset(p1, 0xAB, 32);
	if (salloc_reset(&arena) != SALLOC_OK_OR_NEQ ||
	    arena.coff != 0 || !salloc_check_bytes(raw, 0, 256, 0x00)) {
		salloc_fail("salloc_reset", "reset ZII failed", 0, 0);
	}

	if (!salloc_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !salloc_check_bytes(mem, (usz)(raw - mem) + 256,
	                        sizeof(mem), 0xCC)) {
		salloc_fail("salloc_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_dsalloc_basic(void)
{
	u8          mem[512];
	u8          *raw;
	DSAlloc     arena;
	void        *f1 = (void *)0;
	void        *f2 = (void *)0;
	void        *b1 = (void *)0;
	void        *b2 = (void *)0;
	void        *tmp = (void *)0;
	ErrorSAlloc err;

	memset(mem, 0xDD, sizeof(mem));
	raw = mem + 32 + TSTD_ALIGN_PAD((usz)(mem + 32), 64);

	/* 1. dsalloc_init + ZII verification */
	memset(raw, 0xEE, 256);
	err = dsalloc_init(&arena, raw, 256, 16);
	if (err != SALLOC_OK_OR_NEQ || arena.blen != 256 ||
	    arena.front_coff != 0 || arena.back_coff != 256 ||
	    !salloc_check_bytes(raw, 0, 256, 0x00)) {
		salloc_fail("dsalloc_init", "init or ZII failed",
		            (u32)err, 0);
	}

	/* 2. Front & Back allocations growing toward each other */
	if (dsalloc_alloc_front(&f1, &arena, 16, 16) != SALLOC_OK_OR_NEQ ||
	    dsalloc_alloc_front(&f2, &arena, 32, 16) != SALLOC_OK_OR_NEQ ||
	    dsalloc_alloc_back(&b1, &arena, 16, 16) != SALLOC_OK_OR_NEQ ||
	    dsalloc_alloc_back(&b2, &arena, 32, 16) != SALLOC_OK_OR_NEQ) {
		salloc_fail("dsalloc_alloc_front/back", "allocs failed", 0, 0);
	}

	if (TSTD_ALIGN_OVER((usz)f1, 16) != 0 ||
	    TSTD_ALIGN_OVER((usz)f2, 16) != 0 ||
	    TSTD_ALIGN_OVER((usz)b1, 16) != 0 ||
	    TSTD_ALIGN_OVER((usz)b2, 16) != 0 ||
	    arena.front_coff > arena.back_coff) {
		salloc_fail("dsalloc alignment/bounds",
		            "alignment or collision invariant failed", 0, 0);
	}

	memset(f1, 0x11, 16);
	memset(f2, 0x22, 32);
	memset(b1, 0x33, 16);
	memset(b2, 0x44, 32);

	/* 3. Collision guard: requesting more than remaining gap must fail */
	err = dsalloc_alloc_front(&tmp, &arena, 200, 16);
	if (err != SALLOC_ERROR_OUT_OF_MEMORY || tmp != (void *)0) {
		salloc_fail("dsalloc front OOM", "expected OUT_OF_MEMORY",
		            (u32)err, 0);
	}
	err = dsalloc_alloc_back(&tmp, &arena, 200, 16);
	if (err != SALLOC_ERROR_OUT_OF_MEMORY || tmp != (void *)0) {
		salloc_fail("dsalloc back OOM", "expected OUT_OF_MEMORY",
		            (u32)err, 0);
	}

	/* 4. Out-of-order rejection on both ends */
	if (dsalloc_free_front(&arena, f1) != SALLOC_ERROR_NOT_TOP_OF_STACK ||
	    dsalloc_free_back(&arena, b1) != SALLOC_ERROR_NOT_TOP_OF_STACK ||
	    dsalloc_free(&arena, f1) != SALLOC_ERROR_NOT_TOP_OF_STACK ||
	    dsalloc_free(&arena, b1) != SALLOC_ERROR_NOT_TOP_OF_STACK) {
		salloc_fail("dsalloc out-of-order",
		            "expected NOT_TOP_OF_STACK", 0, 0);
	}

	/* 5. Realloc front & back + unified dsalloc_free LIFO pops */
	err = dsalloc_realloc_front(&tmp, &arena, f2, 48, 16);
	if (err != SALLOC_OK_OR_NEQ || tmp != f2 ||
	    !salloc_check_bytes((const u8 *)tmp, 0, 32, 0x22) ||
	    !salloc_check_bytes((const u8 *)tmp, 32, 48, 0x00)) {
		salloc_fail("dsalloc_realloc_front", "front in-place grow failed",
		            (u32)err, 0);
	}

	err = dsalloc_realloc_back(&tmp, &arena, b2, 48, 16);
	if (err != SALLOC_OK_OR_NEQ || tmp == (void *)0 ||
	    !salloc_check_bytes((const u8 *)tmp, 0, 32, 0x44) ||
	    !salloc_check_bytes((const u8 *)tmp, 32, 48, 0x00)) {
		salloc_fail("dsalloc_realloc_back", "back realloc copy failed",
		            (u32)err, 0);
	}

	/* Pop back top (tmp), then b2, then b1 -> back stack empty */
	if (dsalloc_free(&arena, tmp) != SALLOC_OK_OR_NEQ ||
	    dsalloc_free_back(&arena, b1) != SALLOC_OK_OR_NEQ ||
	    arena.back_coff != arena.blen) {
		salloc_fail("dsalloc back unwind", "back stack did not unwind",
		            (u32)arena.back_coff, (u32)arena.blen);
	}

	/* Pop front top (f2), then f1 -> front stack empty */
	if (dsalloc_free(&arena, f2) != SALLOC_OK_OR_NEQ ||
	    dsalloc_free_front(&arena, f1) != SALLOC_OK_OR_NEQ ||
	    arena.front_coff != 0) {
		salloc_fail("dsalloc front unwind",
		            "front stack did not unwind",
		            (u32)arena.front_coff, 0);
	}

	/* Full dsalloc_reset */
	dsalloc_alloc_front(&f1, &arena, 32, 16);
	dsalloc_alloc_back(&b1, &arena, 32, 16);
	memset(f1, 0x55, 32);
	memset(b1, 0x66, 32);
	if (dsalloc_reset(&arena) != SALLOC_OK_OR_NEQ ||
	    arena.front_coff != 0 || arena.back_coff != arena.blen ||
	    !salloc_check_bytes(raw, 0, 256, 0x00)) {
		salloc_fail("dsalloc_reset", "reset ZII failed", 0, 0);
	}

	if (!salloc_check_bytes(mem, 0, (usz)(raw - mem), 0xDD) ||
	    !salloc_check_bytes(mem, (usz)(raw - mem) + 256,
	                        sizeof(mem), 0xDD)) {
		salloc_fail("dsalloc_basic canary", "out-of-bounds write", 0, 0);
	}
}

static void
test_salloc_stress(void)
{
	u8      mem[8192];
	SAlloc  sa;
	DSAlloc dsa;
	usz     skew;
	usz     align_exp;

	/* Sweep unaligned base skews (0..31) x power-of-two alignments (1..64) */
	for (skew = 0; skew < 32; skew++) {
		for (align_exp = 0; align_exp <= 6; align_exp++) {
			usz         align;
			void        *f_ptrs[6];
			void        *b_ptrs[6];
			usz         i;
			ErrorSAlloc err;

			align = (usz)1 << align_exp;
			memset(mem, 0xEE, sizeof(mem));

			/* 1. SAlloc push 6 frames & LIFO pop all 6 frames */
			err = salloc_init(&sa, mem + 64 + skew, 4096, align);
			if (err != SALLOC_OK_OR_NEQ &&
			    err != SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT) {
				salloc_fail("salloc stress init",
				            "init failed",
				            (u32)err, (u32)align);
			}

			for (i = 0; i < 6; i++) {
				f_ptrs[i] = (void *)0;
				err = salloc_alloc(&f_ptrs[i], &sa,
				                   align * (i + 1), align);
				if (err != SALLOC_OK_OR_NEQ ||
				    f_ptrs[i] == (void *)0 ||
				    TSTD_ALIGN_OVER((usz)f_ptrs[i],
				                    align) != 0) {
					salloc_fail("salloc stress alloc",
					            "unaligned or OOM",
					            (u32)align, (u32)i);
				}
				memset(f_ptrs[i], (int)(0x20 + i),
				       align * (i + 1));
			}

			for (i = 6; i > 0; i--) {
				usz idx;

				idx = i - 1;
				if (!salloc_check_bytes(
					    (const u8 *)f_ptrs[idx], 0,
					    align * (idx + 1),
					    (u8)(0x20 + idx))) {
					salloc_fail("salloc stress data",
					            "payload corrupted",
					            (u32)align, (u32)idx);
				}
				if (salloc_free(&sa, f_ptrs[idx]) !=
				    SALLOC_OK_OR_NEQ) {
					salloc_fail("salloc stress free",
					            "LIFO pop failed",
					            (u32)align, (u32)idx);
				}
			}
			if (sa.coff != 0 || sa.poff != 0) {
				salloc_fail("salloc stress empty",
				            "arena not empty after pops",
				            (u32)sa.coff, 0);
			}

			/* 2. DSAlloc simultaneous front & back push/pop */
			dsalloc_init(&dsa, mem + 64 + skew, 6144, align);
			for (i = 0; i < 6; i++) {
				f_ptrs[i] = (void *)0;
				b_ptrs[i] = (void *)0;
				if (dsalloc_alloc_front(&f_ptrs[i], &dsa,
				                        align * (i + 1),
				                        align) !=
				    SALLOC_OK_OR_NEQ ||
				    dsalloc_alloc_back(&b_ptrs[i], &dsa,
				                       align * (i + 1),
				                       align) !=
				    SALLOC_OK_OR_NEQ) {
					salloc_fail("dsalloc stress alloc",
					            "front/back alloc failed",
					            (u32)align, (u32)i);
				}
				if (TSTD_ALIGN_OVER((usz)f_ptrs[i],
				                    align) != 0 ||
				    TSTD_ALIGN_OVER((usz)b_ptrs[i],
				                    align) != 0) {
					salloc_fail("dsalloc stress align",
					            "unaligned ptr",
					            (u32)align, (u32)i);
				}
				memset(f_ptrs[i], (int)(0x40 + i),
				       align * (i + 1));
				memset(b_ptrs[i], (int)(0x80 + i),
				       align * (i + 1));
			}

			for (i = 6; i > 0; i--) {
				usz idx;

				idx = i - 1;
				if (!salloc_check_bytes(
					    (const u8 *)f_ptrs[idx], 0,
					    align * (idx + 1),
					    (u8)(0x40 + idx)) ||
				    !salloc_check_bytes(
					    (const u8 *)b_ptrs[idx], 0,
					    align * (idx + 1),
					    (u8)(0x80 + idx))) {
					salloc_fail("dsalloc stress data",
					            "front/back data clobbered",
					            (u32)align, (u32)idx);
				}
				if (dsalloc_free(&dsa, f_ptrs[idx]) !=
				    SALLOC_OK_OR_NEQ ||
				    dsalloc_free(&dsa, b_ptrs[idx]) !=
				    SALLOC_OK_OR_NEQ) {
					salloc_fail("dsalloc stress free",
					            "LIFO pop failed",
					            (u32)align, (u32)idx);
				}
			}

			if (dsa.front_coff != 0 ||
			    dsa.back_coff != dsa.blen) {
				salloc_fail("dsalloc stress empty",
				            "dsalloc not empty after pops",
				            (u32)dsa.front_coff,
				            (u32)dsa.back_coff);
			}

			if (!salloc_check_bytes(mem, 0, 64 + skew, 0xEE) ||
			    !salloc_check_bytes(mem, 64 + skew + 6144,
			                        sizeof(mem), 0xEE)) {
				salloc_fail("salloc stress canary",
				            "canary corrupted",
				            (u32)skew, (u32)align);
			}
		}
	}
}

static void
test_salloc_fuzz(void)
{
	u32 seed;
	usz iter;

	seed = 0x5A110C26U;

	for (iter = 0; iter < 2000; iter++) {
		u8          mem[1536];
		usz         skew;
		usz         cap;
		DSAlloc     dsa;
		void        *f_stk[16];
		usz         f_len[16];
		u8          f_tag[16];
		usz         f_cnt;
		void        *b_stk[16];
		usz         b_len[16];
		u8          b_tag[16];
		usz         b_cnt;
		usz         step;
		ErrorSAlloc err;

		memset(mem, 0xAA, sizeof(mem));
		skew = (usz)(salloc_rng(&seed) & 31U);
		cap = 256 + (usz)(salloc_rng(&seed) % 1024U);

		err = dsalloc_init(&dsa, mem + 32 + skew, cap, 16);
		if (err != SALLOC_OK_OR_NEQ &&
		    err != SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT) {
			salloc_fail("dsalloc fuzz init", "init failed",
			            (u32)err, (u32)iter);
		}

		f_cnt = 0;
		b_cnt = 0;

		for (step = 0; step < 18; step++) {
			u32 op;

			op = salloc_rng(&seed) % 6U;

			if (op == 0 && f_cnt < 16) {
				/* Push front */
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(salloc_rng(&seed) % 48U);
				ralign = 1 + (usz)(salloc_rng(&seed) % 32U);
				ealign = salloc_next_pow2(ralign);

				err = dsalloc_alloc_front(&p, &dsa,
				                          rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !salloc_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						salloc_fail("dsalloc fuzz fpush",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (salloc_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					f_stk[f_cnt] = p;
					f_len[f_cnt] = rlen;
					f_tag[f_cnt] = tag;
					f_cnt++;
				} else if (err != SALLOC_ERROR_OUT_OF_MEMORY) {
					salloc_fail("dsalloc fuzz fpush oom",
					            "expected OOM",
					            (u32)err, (u32)iter);
				}
			} else if (op == 1 && b_cnt < 16) {
				/* Push back */
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(salloc_rng(&seed) % 48U);
				ralign = 1 + (usz)(salloc_rng(&seed) % 32U);
				ealign = salloc_next_pow2(ralign);

				err = dsalloc_alloc_back(&p, &dsa,
				                         rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !salloc_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						salloc_fail("dsalloc fuzz bpush",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (salloc_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					b_stk[b_cnt] = p;
					b_len[b_cnt] = rlen;
					b_tag[b_cnt] = tag;
					b_cnt++;
				} else if (err != SALLOC_ERROR_OUT_OF_MEMORY) {
					salloc_fail("dsalloc fuzz bpush oom",
					            "expected OOM",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && f_cnt > 0) {
				/* Pop front top */
				f_cnt--;
				if (!salloc_check_bytes(
					    (const u8 *)f_stk[f_cnt], 0,
					    f_len[f_cnt], f_tag[f_cnt])) {
					salloc_fail("dsalloc fuzz fdata",
					            "front payload corrupted",
					            (u32)iter, (u32)f_cnt);
				}
				if (dsalloc_free(&dsa, f_stk[f_cnt]) !=
				    SALLOC_OK_OR_NEQ) {
					salloc_fail("dsalloc fuzz fpop",
					            "front pop failed",
					            (u32)iter, (u32)f_cnt);
				}
			} else if (op == 3 && b_cnt > 0) {
				/* Pop back top */
				b_cnt--;
				if (!salloc_check_bytes(
					    (const u8 *)b_stk[b_cnt], 0,
					    b_len[b_cnt], b_tag[b_cnt])) {
					salloc_fail("dsalloc fuzz bdata",
					            "back payload corrupted",
					            (u32)iter, (u32)b_cnt);
				}
				if (dsalloc_free(&dsa, b_stk[b_cnt]) !=
				    SALLOC_OK_OR_NEQ) {
					salloc_fail("dsalloc fuzz bpop",
					            "back pop failed",
					            (u32)iter, (u32)b_cnt);
				}
			} else if (op == 4 && f_cnt > 0) {
				/* Realloc front top */
				usz  idx;
				usz  nlen;
				void *np = (void *)0;

				idx = f_cnt - 1;
				nlen = 1 + (usz)(salloc_rng(&seed) % 64U);
				err = dsalloc_realloc_front(&np, &dsa,
				                            f_stk[idx],
				                            nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(f_len[idx], nlen);
					if (!salloc_check_bytes(
						    (const u8 *)np, 0, keep,
						    f_tag[idx])) {
						salloc_fail("dsalloc fuzz frealloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)f_tag[idx], nlen);
					if (np == f_stk[idx]) {
						/* Resized in-place */
						f_len[idx] = nlen;
					} else if (f_cnt < 16) {
						/* Pushed new aligned block on top of old */
						f_stk[f_cnt] = np;
						f_len[f_cnt] = nlen;
						f_tag[f_cnt] = f_tag[idx];
						f_cnt++;
					}
				}
			} else {
				/* Full dsalloc_reset */
				if (dsalloc_reset(&dsa) != SALLOC_OK_OR_NEQ) {
					salloc_fail("dsalloc fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				f_cnt = 0;
				b_cnt = 0;
			}

			/* Invariant: 0 <= front_coff <= back_coff <= blen */
			if (dsa.front_coff > dsa.back_coff ||
			    dsa.back_coff > dsa.blen) {
				salloc_fail("dsalloc fuzz collision",
				            "front/back stacks collided",
				            (u32)dsa.front_coff,
				            (u32)dsa.back_coff);
			}
		}

		if (!salloc_check_bytes(mem, 0, 32 + skew, 0xAA) ||
		    !salloc_check_bytes(mem, 32 + skew + cap,
		                        sizeof(mem), 0xAA)) {
			salloc_fail("dsalloc fuzz canary",
			            "out-of-bounds write detected",
			            (u32)iter, (u32)cap);
		}
	}
}

int
main(void)
{
	test_salloc_basic();
	test_dsalloc_basic();
	test_salloc_stress();
	test_salloc_fuzz();

	printf("[PASS] All SAlloc & DSAlloc tests (basic + stress + fuzz) passed.\n");
	return 0;
}

