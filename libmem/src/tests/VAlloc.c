#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc/VAlloc.h"

static void
valloc_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, vallocerr_tos((ErrorVAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
valloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
valloc_rng(u32 *state)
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
test_valloc_basic(void)
{
	usz         ps;
	void        *raw_vmem = (void *)0;
	VAlloc      arena;
	TVAlloc     tmp;
	void        *p1 = (void *)0;
	void        *p2 = (void *)0;
	void        *p3 = (void *)0;
	ErrorVAlloc err;

	/* 1. vallocerr_tos & vmem_page_size */
	if (vallocerr_tos(VALLOC_OK_OR_NEQ) == (const char *)0 ||
	    vallocerr_tos(VALLOC_ERROR_COUNT) == (const char *)0 ||
	    vallocerr_tos((ErrorVAlloc)9999) == (const char *)0) {
		valloc_fail("vallocerr_tos", "null string returned", 0, 0);
	}

	ps = vmem_page_size();
	if (ps < 4096 || !TSTD_IS_POW2(ps)) {
		valloc_fail("vmem_page_size", "invalid OS page size",
		            (u32)ps, 0);
	}

	/* 2. Low-level vmem_reserve -> vmem_commit -> vmem_guard -> vmem_decommit -> vmem_release */
	if (vmem_reserve(&raw_vmem, ps * 4) != VALLOC_OK_OR_NEQ ||
	    raw_vmem == (void *)0 || TSTD_ALIGN_OVER((usz)raw_vmem, ps) != 0) {
		valloc_fail("vmem_reserve", "reserve failed", 0, 0);
	}
	if (vmem_commit(raw_vmem, ps * 2) != VALLOC_OK_OR_NEQ) {
		valloc_fail("vmem_commit", "commit failed", 0, 0);
	}
	memset(raw_vmem, 0x5A, ps * 2);
	if (!valloc_check_bytes((const u8 *)raw_vmem, 0, ps * 2, 0x5A)) {
		valloc_fail("vmem write", "committed memory read/write failed",
		            0, 0);
	}
	/* Lock page 2 as hardware guard page (PROT_NONE / PAGE_NOACCESS) */
	if (vmem_commit((u8 *)raw_vmem + (ps * 2), ps) != VALLOC_OK_OR_NEQ ||
		vmem_guard((u8 *)raw_vmem + (ps * 2), ps) != VALLOC_OK_OR_NEQ ||
	    vmem_decommit(raw_vmem, ps * 2) != VALLOC_OK_OR_NEQ ||
	    vmem_release(raw_vmem, ps * 4) != VALLOC_OK_OR_NEQ) {
		valloc_fail("vmem guard/decommit/release",
		            "page lifecycle failed", 0, 0);
	}

	/* 3. valloc_init validation & page-rounding warning */
	if (valloc_init((VAlloc *)0, ps * 16, ps * 2) !=
	    VALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    valloc_init(&arena, 0, ps * 2) !=
	    VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO) {
		valloc_fail("valloc_init errors", "null/zero validation failed",
		            0, 0);
	}

	err = valloc_init(&arena, (ps * 16) + 123, ps * 2);
	if (err != VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT ||
	    arena.reserved_len != ps * 17 ||
	    arena.committed_len != ps * 2) {
		valloc_fail("valloc_init round warn",
		            "expected page-aligned reserve length + warning",
		            (u32)err, (u32)arena.reserved_len);
	}
	valloc_destroy(&arena);

	/* Clean 16-page reserve with 2-page commit step */
	if (valloc_init(&arena, ps * 16, ps * 2) != VALLOC_OK_OR_NEQ ||
	    arena.reserved_len != ps * 16 ||
	    arena.committed_len != ps * 2 ||
	    !valloc_check_bytes(arena.data.cp8, 0, ps * 2, 0x00)) {
		valloc_fail("valloc_init clean", "clean init or ZII failed",
		            0, 0);
	}

	/* 4. On-demand page commit growth + pointer stability */
	if (valloc_alloc(&p1, &arena, 64, 16) != VALLOC_OK_OR_NEQ ||
	    p1 != arena.data.ptr) {
		valloc_fail("valloc_alloc p1", "first alloc failed", 0, 0);
	}
	memset(p1, 0x11, 64);

	/* Allocate past initial 2-page commit boundary -> auto-commits more pages! */
	if (valloc_alloc(&p2, &arena, ps * 5, 16) != VALLOC_OK_OR_NEQ ||
	    arena.committed_len < ps * 6 ||
	    !valloc_check_bytes((const u8 *)p2, 0, ps * 5, 0x00) ||
	    !valloc_check_bytes((const u8 *)p1, 0, 64, 0x11)) {
		valloc_fail("valloc_alloc auto-commit",
		            "auto-commit or pointer stability failed",
		            (u32)arena.committed_len, (u32)(ps * 6));
	}

	/* Exceeding reserved_len must return VALLOC_ERROR_OUT_OF_MEMORY */
	err = valloc_alloc(&p3, &arena, ps * 16, 16);
	if (err != VALLOC_ERROR_OUT_OF_MEMORY || p3 != (void *)0) {
		valloc_fail("valloc_alloc OOM", "expected OUT_OF_MEMORY",
		            (u32)err, 0);
	}

	/* 5. TVAlloc save/load (with ZII wipe) + valloc_reset (decommits extra pages) */
	if (tvalloc_save(&tmp, &arena) != VALLOC_OK_OR_NEQ) {
		valloc_fail("tvalloc_save", "save failed", 0, 0);
	}
	valloc_alloc(&p3, &arena, 128, 16);
	memset(p3, 0x77, 128);
	if (tvalloc_load(&tmp) != VALLOC_OK_OR_NEQ ||
	    !valloc_check_bytes((const u8 *)p3, 0, 128, 0x00)) {
		valloc_fail("tvalloc_load", "load or ZII wipe failed", 0, 0);
	}

	if (valloc_reset(&arena) != VALLOC_OK_OR_NEQ ||
	    arena.coff != 0 ||
	    arena.committed_len != arena.commit_step ||
	    !valloc_check_bytes(arena.data.cp8, 0, arena.commit_step, 0x00)) {
		valloc_fail("valloc_reset", "reset decommit or ZII failed",
		            (u32)arena.committed_len,
		            (u32)arena.commit_step);
	}

	if (valloc_destroy(&arena) != VALLOC_OK_OR_NEQ ||
	    arena.data.ptr != (void *)0) {
		valloc_fail("valloc_destroy", "destroy failed", 0, 0);
	}
}

static void
test_valloc_stress(void)
{
	usz         ps;
	VAlloc      arena;
	void        *anchors[32];
	usz         i;
	ErrorVAlloc err;

	ps = vmem_page_size();

	/* Reserve 64 pages, commit 1 page at a time as 32 chunks of 1.5 pages allocate */
	err = valloc_init(&arena, ps * 64, ps);
	if (err != VALLOC_OK_OR_NEQ) {
		valloc_fail("valloc stress init", "init failed", (u32)err, 0);
	}

	for (i = 0; i < 32; i++) {
		usz sz;

		sz = ps + (ps / 2);
		anchors[i] = (void *)0;
		err = valloc_alloc(&anchors[i], &arena, sz, 64);
		if (err != VALLOC_OK_OR_NEQ || anchors[i] == (void *)0 ||
		    TSTD_ALIGN_OVER((usz)anchors[i], 64) != 0) {
			valloc_fail("valloc stress alloc",
			            "alloc or alignment failed",
			            (u32)err, (u32)i);
		}
		memset(anchors[i], (int)(0x20 + i), sz);
	}

	/* Verify all 32 pointers stayed valid & intact across 48 incremental page commits! */
	for (i = 0; i < 32; i++) {
		usz sz;

		sz = ps + (ps / 2);
		if (!valloc_check_bytes((const u8 *)anchors[i], 0, sz,
		                        (u8)(0x20 + i))) {
			valloc_fail("valloc stress stability",
			            "earlier page corrupted on growth",
			            (u32)i, 0);
		}
	}

	/* Reset must shrink committed_len back down to 1 page */
	if (valloc_reset(&arena) != VALLOC_OK_OR_NEQ ||
	    arena.committed_len != ps || arena.coff != 0) {
		valloc_fail("valloc stress reset",
		            "reset did not decommit extra pages",
		            (u32)arena.committed_len, (u32)ps);
	}

	valloc_destroy(&arena);
}

static void
test_valloc_fuzz(void)
{
	usz    ps;
	u32    seed;
	usz    iter;
	VAlloc arena;

	ps = vmem_page_size();
	seed = 0x7A110C26U;

	/* Reserve one large virtual arena and exercise 500 randomized cycles */
	if (valloc_init(&arena, ps * 128, ps * 2) != VALLOC_OK_OR_NEQ) {
		valloc_fail("valloc fuzz init", "init failed", 0, 0);
	}

	for (iter = 0; iter < 500; iter++) {
		TVAlloc     cp;
		int         has_cp;
		void        *last_ptr;
		usz         last_len;
		u8          last_tag;
		usz         step;
		ErrorVAlloc err;

		valloc_reset(&arena);
		has_cp = 0;
		last_ptr = (void *)0;
		last_len = 0;
		last_tag = 0;

		for (step = 0; step < 16; step++) {
			u32 op;

			op = valloc_rng(&seed) % 5U;

			if (op == 0 || op == 1) {
				usz  rlen;
				usz  ralign;
				usz  ealign;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(valloc_rng(&seed) % (ps * 4));
				ralign = 1 + (usz)(valloc_rng(&seed) % 64U);
				ealign = valloc_next_pow2(ralign);

				err = valloc_alloc(&p, &arena, rlen, ralign);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p,
					                    ealign) != 0 ||
					    !valloc_check_bytes((const u8 *)p,
					                        0, rlen,
					                        0x00)) {
						valloc_fail("valloc fuzz alloc",
						            "align or ZII failed",
						            (u32)iter,
						            (u32)step);
					}
					tag = (u8)(1 + (valloc_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					last_ptr = p;
					last_len = rlen;
					last_tag = tag;
				} else if (err != VALLOC_ERROR_OUT_OF_MEMORY) {
					valloc_fail("valloc fuzz oom",
					            "expected OUT_OF_MEMORY",
					            (u32)err, (u32)iter);
				}
			} else if (op == 2 && last_ptr != (void *)0) {
				usz  nlen;
				void *np = (void *)0;

				nlen = 1 + (usz)(valloc_rng(&seed) % (ps * 4));
				err = valloc_realloc(&np, &arena, last_ptr,
				                     nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(last_len, nlen);
					if (!valloc_check_bytes(
						    (const u8 *)np, 0, keep,
						    last_tag)) {
						valloc_fail("valloc fuzz realloc",
						            "data lost",
						            (u32)iter,
						            (u32)step);
					}
					memset(np, (int)last_tag, nlen);
					last_ptr = np;
					last_len = nlen;
				}
			} else if (op == 3) {
				if (!has_cp) {
					if (tvalloc_save(&cp, &arena) ==
					    VALLOC_OK_OR_NEQ) {
						has_cp = 1;
					}
				} else {
					if (tvalloc_load(&cp) !=
					    VALLOC_OK_OR_NEQ) {
						valloc_fail("valloc fuzz load",
						            "tvalloc_load failed",
						            (u32)iter,
						            (u32)step);
					}
					has_cp = 0;
					last_ptr = (void *)0;
					last_len = 0;
				}
			} else {
				if (valloc_reset(&arena) != VALLOC_OK_OR_NEQ) {
					valloc_fail("valloc fuzz reset",
					            "reset failed",
					            (u32)iter, (u32)step);
				}
				has_cp = 0;
				last_ptr = (void *)0;
				last_len = 0;
			}

			if (arena.poff > arena.coff ||
			    arena.coff > arena.committed_len ||
			    arena.committed_len > arena.reserved_len) {
				valloc_fail("valloc fuzz invariant",
				            "virtual offset invariant violated",
				            (u32)arena.coff,
				            (u32)arena.committed_len);
			}
		}
	}

	valloc_destroy(&arena);
}

int
main(void)
{
	test_valloc_basic();
	test_valloc_stress();
	test_valloc_fuzz();

	printf("[PASS] All VAlloc & TVAlloc tests (basic + stress + fuzz) passed.\n");
	return 0;
}

