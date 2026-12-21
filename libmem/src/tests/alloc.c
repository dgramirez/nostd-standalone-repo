#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alloc/LAlloc.h"
#include "alloc/SAlloc.h"
#include "alloc/PAlloc.h"
#include "alloc/FAlloc.h"
#include "alloc/BAlloc.h"
#include "alloc/VAlloc.h"
#include "alloc.h"

static void
alloc_fail(const char *engine, const char *test_name,
           const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] [%s] %s: %s (a=%u [%s], b=%u)\n",
	        engine, test_name, reason,
	        (unsigned int)a, allocerr_tos((ErrorAlloc)a),
	        (unsigned int)b);
	exit(1);
}

static int
alloc_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
alloc_rng(u32 *state)
{
	u32 x;

	x = *state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

/* Exercises ANY concrete allocator identically through the Allocator vtable */
static void
run_polymorphic_suite(const char *name, Allocator a, usz max_req_sz)
{
	void       *p1 = (void *)0;
	void       *p2 = (void *)0;
	void       *p3 = (void *)0;
	ErrorAlloc err;
	usz        sz1;
	usz        sz2;

	sz1 = (max_req_sz >= 64) ? 64 : max_req_sz;
	sz2 = (max_req_sz >= 128) ? 128 : max_req_sz;

	/* 1. Null / zero parameter checks via polymorphic dispatch */
	if (allocator_alloc((void **)0, a, sz1, 16) !=
	    ALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    allocator_alloc(&p1, a, 0, 16) !=
	    ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO ||
	    allocator_realloc((void **)0, a, (void *)0, sz1, 16) !=
	    ALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    allocator_realloc(&p1, a, (void *)0, 0, 16) !=
	    ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO) {
		alloc_fail(name, "param validation",
		           "null/zero check failed", 0, 0);
	}

	/* 2. Allocate p1 & p2, verify 16-byte alignment & ZII zero-init */
	err = allocator_alloc(&p1, a, sz1, 16);
	if (err != ALLOC_OK_OR_NEQ || p1 == (void *)0 ||
	    TSTD_ALIGN_OVER((usz)p1, 16) != 0 ||
	    !alloc_check_bytes((const u8 *)p1, 0, sz1, 0x00)) {
		alloc_fail(name, "alloc p1", "alloc, align, or ZII failed",
		           (u32)err, (u32)sz1);
	}
	memset(p1, 0x3A, sz1);

	err = allocator_alloc(&p2, a, sz1, 16);
	if (err != ALLOC_OK_OR_NEQ || p2 == (void *)0 || p2 == p1 ||
	    TSTD_ALIGN_OVER((usz)p2, 16) != 0 ||
	    !alloc_check_bytes((const u8 *)p2, 0, sz1, 0x00)) {
		alloc_fail(name, "alloc p2", "alloc, align, or ZII failed",
		           (u32)err, (u32)sz1);
	}
	memset(p2, 0x7B, sz1);

	/* Ensure p1 was untouched by p2 */
	if (!alloc_check_bytes((const u8 *)p1, 0, sz1, 0x3A)) {
		alloc_fail(name, "isolation", "p1 overwritten by p2", 0, 0);
	}

	/* 3. Realloc p2 (top-of-stack safe for SAlloc/DSAlloc too!) */
	err = allocator_realloc(&p3, a, p2, sz2, 16);
	if (err != ALLOC_OK_OR_NEQ || p3 == (void *)0 ||
	    TSTD_ALIGN_OVER((usz)p3, 16) != 0 ||
	    !alloc_check_bytes((const u8 *)p3, 0, sz1, 0x7B)) {
		alloc_fail(name, "realloc grow",
		           "realloc failed or lost data",
		           (u32)err, (u32)sz2);
	}
	memset(p3, 0x9C, sz2);

	/* Realloc shrink -> tail [sz1/2 .. sz2) must be ZII zeroed */
	err = allocator_realloc(&p2, a, p3, sz1 / 2, 16);
	if (err != ALLOC_OK_OR_NEQ || p2 == (void *)0 ||
	    !alloc_check_bytes((const u8 *)p2, 0, sz1 / 2, 0x9C) ||
	    !alloc_check_bytes((const u8 *)p2, sz1 / 2, sz2, 0x00)) {
		alloc_fail(name, "realloc shrink",
		           "shrink failed or tail not ZII zeroed",
		           (u32)err, 0);
	}

	/* 4. LIFO free (p2 then p1) + free(NULL) */
	if (allocator_free(a, (void *)0) != ALLOC_OK_OR_NEQ ||
	    allocator_free(a, p2) != ALLOC_OK_OR_NEQ ||
	    allocator_free(a, p1) != ALLOC_OK_OR_NEQ) {
		alloc_fail(name, "lifo free", "free failed", 0, 0);
	}

	/* 5. Full reset + post-reset allocation check */
	err = allocator_reset(a);
	if (err != ALLOC_OK_OR_NEQ) {
		alloc_fail(name, "reset", "allocator_reset failed",
		           (u32)err, 0);
	}

	p1 = (void *)0;
	err = allocator_alloc(&p1, a, sz2, 16);
	if (err != ALLOC_OK_OR_NEQ || p1 == (void *)0 ||
	    !alloc_check_bytes((const u8 *)p1, 0, sz2, 0x00)) {
		alloc_fail(name, "post-reset alloc",
		           "alloc after reset failed", (u32)err, 0);
	}
	allocator_reset(a);
}

static void
test_allocator_all_engines(void)
{
	static u8 mem[1048576]; /* 1 MB canary-guarded static backing buffer */
	u8        *raw;
	Allocator uninit;

	/* 1. Verify allocerr_tos & uninitialized Allocator guards */
	if (allocerr_tos(ALLOC_OK_OR_NEQ) == (const char *)0 ||
	    allocerr_tos(ALLOC_ERROR_COUNT) == (const char *)0 ||
	    allocerr_tos((ErrorAlloc)9999) == (const char *)0) {
		alloc_fail("VTable", "allocerr_tos", "null string", 0, 0);
	}

	memset(&uninit, 0, sizeof(uninit));
	{
		void *p = (void *)0;

		if (allocator_alloc(&p, uninit, 32, 16) !=
		    ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED ||
		    allocator_realloc(&p, uninit, (void *)0, 32, 16) !=
		    ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED ||
		    allocator_free(uninit, (void *)0) !=
		    ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED ||
		    allocator_reset(uninit) !=
		    ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED) {
			alloc_fail("VTable", "uninitialized guard",
			           "expected NOT_INITIALIZED", 0, 0);
		}
	}

	memset(mem, 0xCC, sizeof(mem));
	raw = mem + 262144 + TSTD_ALIGN_PAD((usz)(mem + 262144), 262144);

	/* Engine 1: LAlloc */
	{
		LAlloc la;

		lalloc_init(&la, raw, 262144, 16);
		run_polymorphic_suite("LAlloc", lalloc_allocator(&la), 256);
	}

	/* Engine 2: LSlabAlloc */
	{
		LAlloc     la;
		LSlabAlloc lsa;

		lalloc_init(&la, raw, 262144, 16);
		lslab_init(&lsa, &la, 16384);
		run_polymorphic_suite("LSlabAlloc", lslab_allocator(&lsa), 256);
	}

	/* Engine 3: SAlloc */
	{
		SAlloc sa;

		salloc_init(&sa, raw, 262144, 16);
		run_polymorphic_suite("SAlloc", salloc_allocator(&sa), 256);
	}

	/* Engine 4: DSAlloc */
	{
		DSAlloc dsa;

		dsalloc_init(&dsa, raw, 262144, 16);
		run_polymorphic_suite("DSAlloc", dsalloc_allocator(&dsa), 256);
	}

	/* Engine 5: PAlloc (256-byte fixed slots) */
	{
		PAlloc pa;

		palloc_init(&pa, raw, 262144, 256, 16);
		run_polymorphic_suite("PAlloc", palloc_allocator(&pa), 256);
	}

	/* Engine 6: PSlabAlloc */
	{
		PAlloc     pa;
		PSlabAlloc psa;

		palloc_init(&pa, raw, 262144, 16384, 16384);
		pslab_init(&psa, &pa);
		run_polymorphic_suite("PSlabAlloc", pslab_allocator(&psa), 256);
	}

	/* Engine 7: FAlloc */
	{
		FAlloc fa;

		falloc_init(&fa, raw, 262144, 16);
		run_polymorphic_suite("FAlloc", falloc_allocator(&fa), 256);
	}

	/* Engine 8: FSlabAlloc */
	{
		FAlloc     fa;
		FSlabAlloc fsa;

		falloc_init(&fa, raw, 262144, 16);
		fslab_init(&fsa, &fa, 16384);
		run_polymorphic_suite("FSlabAlloc", fslab_allocator(&fsa), 256);
	}

	/* Engine 9: BuddyAlloc */
	{
		BuddyAlloc ba;

		buddy_init(&ba, raw, 393216, 32);
		run_polymorphic_suite("BuddyAlloc", buddy_allocator(&ba), 256);
	}

	/* Engine 10: BSlabAlloc */
	{
		BuddyAlloc ba;
		BSlabAlloc bsa;

		buddy_init(&ba, raw, 393216, 32);
		bslab_init(&bsa, &ba, 16384);
		run_polymorphic_suite("BSlabAlloc", bslab_allocator(&bsa), 256);
	}

	/* Engine 11: VAlloc */
	{
		VAlloc va;
		usz    ps;

		ps = vmem_page_size();
		valloc_init(&va, ps * 64, ps * 2);
		run_polymorphic_suite("VAlloc", valloc_allocator(&va), 256);
		valloc_destroy(&va);
	}

	/* Verify surrounding canary bytes were untouched across all 10 buffer engines */
	if (!alloc_check_bytes(mem, 0, (usz)(raw - mem), 0xCC) ||
	    !alloc_check_bytes(mem, (usz)(raw - mem) + 393216,
	                       sizeof(mem), 0xCC)) {
		alloc_fail("VTable", "canary",
		           "out-of-bounds memory corruption", 0, 0);
	}
}

static void
test_allocator_fuzz(void)
{
	static u8 mem[1048576];
	u8        *raw;
	u32       seed;
	usz       iter;
	usz       ps;

	LAlloc     la;
	LSlabAlloc lsa;
	SAlloc     sa;
	DSAlloc    dsa;
	PAlloc     pa;
	PSlabAlloc psa;
	FAlloc     fa;
	FSlabAlloc fsa;
	BuddyAlloc ba;
	BSlabAlloc bsa;
	VAlloc     va;
	Allocator  engines[11];

	memset(mem, 0xAA, sizeof(mem));
	raw = mem + 262144 + TSTD_ALIGN_PAD((usz)(mem + 262144), 262144);
	ps = vmem_page_size();

	valloc_init(&va, ps * 64, ps * 2);
	seed = 0xA110C47EU;

	for (iter = 0; iter < 1100; iter++) {
		usz        eidx;
		Allocator  cur;
		void       *stk_ptr[16];
		usz        stk_len[16];
		u8         stk_tag[16];
		usz        cnt;
		usz        step;
		ErrorAlloc err;

		eidx = iter % 11U;

		/* Re-initialize target engine cleanly for this fuzz round */
		if (eidx == 0) {
			lalloc_init(&la, raw, 262144, 16);
			engines[0] = lalloc_allocator(&la);
		} else if (eidx == 1) {
			lalloc_init(&la, raw, 262144, 16);
			lslab_init(&lsa, &la, 16384);
			engines[1] = lslab_allocator(&lsa);
		} else if (eidx == 2) {
			salloc_init(&sa, raw, 262144, 16);
			engines[2] = salloc_allocator(&sa);
		} else if (eidx == 3) {
			dsalloc_init(&dsa, raw, 262144, 16);
			engines[3] = dsalloc_allocator(&dsa);
		} else if (eidx == 4) {
			palloc_init(&pa, raw, 262144, 256, 16);
			engines[4] = palloc_allocator(&pa);
		} else if (eidx == 5) {
			palloc_init(&pa, raw, 262144, 16384, 16384);
			pslab_init(&psa, &pa);
			engines[5] = pslab_allocator(&psa);
		} else if (eidx == 6) {
			falloc_init(&fa, raw, 262144, 16);
			engines[6] = falloc_allocator(&fa);
		} else if (eidx == 7) {
			falloc_init(&fa, raw, 262144, 16);
			fslab_init(&fsa, &fa, 16384);
			engines[7] = fslab_allocator(&fsa);
		} else if (eidx == 8) {
			buddy_init(&ba, raw, 393216, 32);
			engines[8] = buddy_allocator(&ba);
		} else if (eidx == 9) {
			buddy_init(&ba, raw, 393216, 32);
			bslab_init(&bsa, &ba, 16384);
			engines[9] = bslab_allocator(&bsa);
		} else {
			valloc_reset(&va);
			engines[10] = valloc_allocator(&va);
		}

		cur = engines[eidx];
		cnt = 0;

		/* LIFO discipline satisfies all 11 engines (including SAlloc/DSAlloc) */
		for (step = 0; step < 20; step++) {
			u32 op;

			op = alloc_rng(&seed) % 5U;

			if ((op == 0 || op == 1) && cnt < 16) {
				usz  rlen;
				void *p = (void *)0;
				u8   tag;

				rlen = 1 + (usz)(alloc_rng(&seed) % 192U);
				err = allocator_alloc(&p, cur, rlen, 16);
				if (p != (void *)0) {
					if (TSTD_ALIGN_OVER((usz)p, 16) != 0 ||
					    !alloc_check_bytes((const u8 *)p,
					                       0, rlen,
					                       0x00)) {
						alloc_fail("Fuzz", "alloc",
						           "align or ZII failed",
						           (u32)eidx,
						           (u32)iter);
					}
					tag = (u8)(1 + (alloc_rng(&seed) % 250U));
					memset(p, (int)tag, rlen);
					stk_ptr[cnt] = p;
					stk_len[cnt] = rlen;
					stk_tag[cnt] = tag;
					cnt++;
				} else if (err != ALLOC_ERROR_OUT_OF_MEMORY) {
					alloc_fail("Fuzz", "alloc oom",
					           "unexpected alloc error",
					           (u32)err, (u32)eidx);
				}
			} else if (op == 2 && cnt > 0) {
				cnt--;
				if (!alloc_check_bytes((const u8 *)stk_ptr[cnt],
				                       0, stk_len[cnt],
				                       stk_tag[cnt])) {
					alloc_fail("Fuzz", "integrity",
					           "payload corrupted",
					           (u32)eidx, (u32)iter);
				}
				err = allocator_free(cur, stk_ptr[cnt]);
				if (err != ALLOC_OK_OR_NEQ) {
					alloc_fail("Fuzz", "free",
					           "polymorphic free failed",
					           (u32)err, (u32)eidx);
				}
			} else if (op == 3 && cnt > 0 && cnt < 16) {
				usz  idx;
				usz  nlen;
				void *np = (void *)0;

				idx = cnt - 1;
				nlen = 1 + (usz)(alloc_rng(&seed) % 224U);
				err = allocator_realloc(&np, cur,
				                        stk_ptr[idx],
				                        nlen, 16);
				if (np != (void *)0) {
					usz keep;

					keep = TSTD_IMIN(stk_len[idx], nlen);
					if (!alloc_check_bytes(
						    (const u8 *)np, 0, keep,
						    stk_tag[idx])) {
						alloc_fail("Fuzz", "realloc",
						           "realloc data lost",
						           (u32)eidx,
						           (u32)iter);
					}
					memset(np, (int)stk_tag[idx], nlen);
					if (np != stk_ptr[idx] &&
					    (eidx == 2 || eidx == 3)) {
						/* SAlloc/DSAlloc pushed a new top block above old */
						stk_ptr[cnt] = np;
						stk_len[cnt] = nlen;
						stk_tag[cnt] = stk_tag[idx];
						cnt++;
					} else {
						/* Replaced old block in place or freed old block */
						stk_ptr[idx] = np;
						stk_len[idx] = nlen;
					}
				}
			} else {
				err = allocator_reset(cur);
				if (err != ALLOC_OK_OR_NEQ) {
					alloc_fail("Fuzz", "reset",
					           "polymorphic reset failed",
					           (u32)err, (u32)eidx);
				}
				cnt = 0;
			}
		}
	}

	valloc_destroy(&va);

	if (!alloc_check_bytes(mem, 0, (usz)(raw - mem), 0xAA) ||
	    !alloc_check_bytes(mem, (usz)(raw - mem) + 393216,
	                       sizeof(mem), 0xAA)) {
		alloc_fail("Fuzz", "canary",
		           "out-of-bounds memory corruption", 0, 0);
	}
}

int
main(void)
{
	/* Silence -Wunused-function for header utilities not exercised via VTable */
	(void)lallocerr_tos;
	(void)sallocerr_tos;
	(void)pallocerr_tos;
	(void)fallocerr_tos;
	(void)buddyerr_tos;
	(void)vallocerr_tos;
	(void)tlalloc_save;
	(void)tlalloc_load;
	(void)dsalloc_realloc_back;
	(void)vmem_guard;
	(void)tvalloc_save;
	(void)tvalloc_load;

	test_allocator_all_engines();
	test_allocator_fuzz();

	printf("[PASS] All 11 Allocator VTable engines (basic + stress + 1100-iter fuzz) passed.\n");
	return 0;
}

