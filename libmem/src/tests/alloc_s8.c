#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Wunused-function"
#endif

#include "s8/s8.h"
#include "alloc.h"

#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic pop
#endif

#include "s8.h"

static void
s8a_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, s8allocerr_tos((ErrorS8Alloc)a),
	        (unsigned int)b);
	exit(1);
}

static sv8
s8a_view(const char *lit)
{
	sv8 v;
	usz n;

	n = 0;
	if (lit != (const char *)0) {
		while (lit[n] != '\0') {
			n++;
		}
	}
	v.data.cstr = lit;
	v.len = n;
	return v;
}

static u32
s8a_rng(u32 *state)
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
test_s8_alloc_basic(void)
{
	static u8    mem[65536];
	FAlloc       fa;
	Allocator    a;
	s8           str;
	char         *cstr = (char *)0;
	sv8          *parts = (sv8 *)0;
	usz          count = 0;
	ErrorS8Alloc err;

	/* 1. s8allocerr_tos & uninitialized allocator guards */
	if (s8allocerr_tos(S8ALLOC_OK_OR_NEQ) == (const char *)0 ||
	    s8allocerr_tos(S8ALLOC_ERROR_COUNT) == (const char *)0 ||
	    s8allocerr_tos((ErrorS8Alloc)9999) == (const char *)0) {
		s8a_fail("s8allocerr_tos", "null string returned", 0, 0);
	}

	memset(&a, 0, sizeof(a));
	err = s8_alloc(&str, a, 16);
	if (err != S8ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED) {
		s8a_fail("s8_alloc uninit",
		         "expected ALLOCATOR_NOT_INITIALIZED", (u32)err, 0);
	}

	falloc_init(&fa, mem, sizeof(mem), 16);
	a = falloc_allocator(&fa);

	if (s8_alloc((s8 *)0, a, 16) != S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL ||
	    s8_alloc(&str, a, 0) != S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO ||
	    s8_free((s8 *)0, a) != S8ALLOC_ERROR_PARAMETER_STRING_IS_NULL) {
		s8a_fail("s8_alloc params", "null/zero check failed", 0, 0);
	}

	/* 2. s8_alloc, s8_append_sv8_alloc, s8_append_c8_alloc, & s8_grow */
	if (s8_alloc(&str, a, 4) != S8ALLOC_OK_OR_NEQ ||
	    str.view.len != 0 || str.maxlen != 4 ||
	    str.view.data.str[0] != '\0') {
		s8a_fail("s8_alloc init", "initial state invalid", 0, 0);
	}

	if (s8_append_sv8_alloc(&str, a, s8a_view("Hello")) !=
	    S8ALLOC_OK_OR_NEQ ||
	    s8_append_c8_alloc(&str, a, (c8)',') != S8ALLOC_OK_OR_NEQ ||
	    s8_append_sv8_alloc(&str, a, s8a_view(" World!")) !=
	    S8ALLOC_OK_OR_NEQ) {
		s8a_fail("s8_append", "append failed", 0, 0);
	}

	if (str.view.len != 13 || str.maxlen < 13 ||
	    str.view.data.str[13] != '\0' ||
	    memcmp(str.view.data.str, "Hello, World!", 13) != 0) {
		s8a_fail("s8_append verify", "content or NUL terminator wrong",
		         (u32)str.view.len, (u32)str.maxlen);
	}

	/* 3. s8_to_cstr_alloc & s8_dup_cstr */
	if (s8_to_cstr_alloc(&cstr, a, s8a_view("standalone")) !=
	    S8ALLOC_OK_OR_NEQ ||
	    cstr == (char *)0 || strcmp(cstr, "standalone") != 0) {
		s8a_fail("s8_to_cstr_alloc", "cstr conversion failed", 0, 0);
	}
	allocator_free(a, cstr);

	s8_free(&str, a);
	if (str.view.data.ptr != (void *)0 ||
	    str.view.len != 0 || str.maxlen != 0) {
		s8a_fail("s8_free", "s8 not zeroed on free", 0, 0);
	}

	if (s8_dup_cstr(&str, a, "alpha::beta::gamma::delta") !=
	    S8ALLOC_OK_OR_NEQ ||
	    str.view.len != 25 ||
	    strcmp(str.view.data.cstr, "alpha::beta::gamma::delta") != 0) {
		s8a_fail("s8_dup_cstr", "cstr duplication failed", 0, 0);
	}

	/* 4. sv8_split_alloc & s8_join_alloc round-trip */
	{
		s8 joined;

		err = sv8_split_alloc(&parts, &count, a, str.view,
		                      s8a_view("::"));
		if (err != S8ALLOC_OK_OR_NEQ || count != 4 ||
		    parts == (sv8 *)0 ||
		    parts[0].len != 5 ||
		    memcmp(parts[0].data.cstr, "alpha", 5) != 0 ||
		    parts[1].len != 4 ||
		    memcmp(parts[1].data.cstr, "beta", 4) != 0 ||
		    parts[2].len != 5 ||
		    memcmp(parts[2].data.cstr, "gamma", 5) != 0 ||
		    parts[3].len != 5 ||
		    memcmp(parts[3].data.cstr, "delta", 5) != 0) {
			s8a_fail("sv8_split_alloc", "split mismatch",
			         (u32)err, (u32)count);
		}

		err = s8_join_alloc(&joined, a, parts, count, s8a_view("-"));
		if (err != S8ALLOC_OK_OR_NEQ || joined.view.len != 22 ||
		    strcmp(joined.view.data.cstr,
		           "alpha-beta-gamma-delta") != 0) {
			s8a_fail("s8_join_alloc", "join mismatch",
			         (u32)err, (u32)joined.view.len);
		}

		s8_free(&joined, a);
		allocator_free(a, parts);
	}

	s8_free(&str, a);
}

static void
run_s8_engine_stress(const char *engine_name, Allocator a)
{
	s8  accum;
	sv8 *parts = (sv8 *)0;
	usz count = 0;
	s8  rejoined;
	usz i;

	if (s8_alloc(&accum, a, 8) != S8ALLOC_OK_OR_NEQ) {
		s8a_fail(engine_name, "stress init alloc failed", 0, 0);
	}

	for (i = 0; i < 200; i++) {
		if (s8_append_sv8_alloc(&accum, a, s8a_view("tok")) !=
		    S8ALLOC_OK_OR_NEQ) {
			s8a_fail(engine_name, "stress append tok failed",
			         (u32)i, 0);
		}
		if (i + 1 < 200) {
			if (s8_append_c8_alloc(&accum, a, (c8)'|') !=
			    S8ALLOC_OK_OR_NEQ) {
				s8a_fail(engine_name,
				         "stress append sep failed",
				         (u32)i, 0);
			}
		}
	}

	if (accum.view.len != 799 || accum.view.data.str[799] != '\0') {
		s8a_fail(engine_name, "stress final length wrong",
		         (u32)accum.view.len, 799);
	}

	if (sv8_split_alloc(&parts, &count, a, accum.view, s8a_view("|")) !=
	    S8ALLOC_OK_OR_NEQ || count != 200) {
		s8a_fail(engine_name, "stress split 200 failed",
		         (u32)count, 200);
	}

	if (s8_join_alloc(&rejoined, a, parts, count, s8a_view("|")) !=
	    S8ALLOC_OK_OR_NEQ || rejoined.view.len != accum.view.len ||
	    memcmp(rejoined.view.data.str,
	           accum.view.data.str, accum.view.len) != 0) {
		s8a_fail(engine_name, "stress join mismatch",
		         (u32)rejoined.view.len, (u32)accum.view.len);
	}

	allocator_free(a, parts);
	s8_free(&rejoined, a);
	s8_free(&accum, a);
}

static void
test_s8_alloc_stress(void)
{
	static u8 mem[1048576];
	u8        *raw;

	raw = mem + 262144 + TSTD_ALIGN_PAD((usz)(mem + 262144), 262144);

	{
		LAlloc la;

		lalloc_init(&la, raw, 262144, 16);
		run_s8_engine_stress("LAlloc", lalloc_allocator(&la));
	}
	{
		FAlloc fa;

		falloc_init(&fa, raw, 262144, 16);
		run_s8_engine_stress("FAlloc", falloc_allocator(&fa));
	}
	{
		BuddyAlloc ba;

		buddy_init(&ba, raw, 393216, 32);
		run_s8_engine_stress("BuddyAlloc", buddy_allocator(&ba));
	}
	{
		BuddyAlloc ba;
		BSlabAlloc bsa;

		buddy_init(&ba, raw, 393216, 32);
		bslab_init(&bsa, &ba, 16384);
		run_s8_engine_stress("BSlabAlloc", bslab_allocator(&bsa));
	}
	{
		VAlloc va;
		usz    ps;

		ps = vmem_page_size();
		valloc_init(&va, ps * 64, ps * 2);
		run_s8_engine_stress("VAlloc", valloc_allocator(&va));
		valloc_destroy(&va);
	}
}

static void
test_s8_alloc_fuzz(void)
{
	static u8  mem[1048576];
	u8         *raw;
	u32        seed;
	usz        iter;
	usz        ps;
	LAlloc     la;
	FAlloc     fa;
	BuddyAlloc ba;
	BSlabAlloc bsa;
	VAlloc     va;

	raw = mem + 262144 + TSTD_ALIGN_PAD((usz)(mem + 262144), 262144);
	ps = vmem_page_size();
	valloc_init(&va, ps * 64, ps * 2);
	seed = 0x58A110C2U;

	for (iter = 0; iter < 1000; iter++) {
		Allocator a;
		s8        str;
		char      oracle[2048];
		usz       oracle_len;
		usz       step;

		switch (iter % 5U) {
			case 0:
				lalloc_init(&la, raw, 262144, 16);
				a = lalloc_allocator(&la);
				break;
			case 1:
				falloc_init(&fa, raw, 262144, 16);
				a = falloc_allocator(&fa);
				break;
			case 2:
				buddy_init(&ba, raw, 393216, 32);
				a = buddy_allocator(&ba);
				break;
			case 3:
				buddy_init(&ba, raw, 393216, 32);
				bslab_init(&bsa, &ba, 16384);
				a = bslab_allocator(&bsa);
				break;
			default:
				valloc_reset(&va);
				a = valloc_allocator(&va);
				break;
		}

		s8_alloc(&str, a, 1 + (usz)(s8a_rng(&seed) % 32U));
		oracle_len = 0;
		oracle[0] = '\0';

		for (step = 0; step < 20; step++) {
			u32 op;

			op = s8a_rng(&seed) % 4U;

			if (op == 0 && oracle_len + 32 < sizeof(oracle)) {
				char chunk[32];
				usz  clen;
				usz  k;
				sv8  v;

				clen = 1 + (usz)(s8a_rng(&seed) % 24U);
				for (k = 0; k < clen; k++) {
					chunk[k] = (char)('a' +
					                  (s8a_rng(&seed) % 26U));
				}
				v.data.cstr = chunk;
				v.len = clen;

				if (s8_append_sv8_alloc(&str, a, v) !=
				    S8ALLOC_OK_OR_NEQ) {
					s8a_fail("s8_alloc fuzz",
					         "append_sv8 failed",
					         (u32)iter, (u32)step);
				}
				memcpy(oracle + oracle_len, chunk, clen);
				oracle_len += clen;
				oracle[oracle_len] = '\0';
			} else if (op == 1 && oracle_len + 2 < sizeof(oracle)) {
				if (s8_append_c8_alloc(&str, a, (c8)',') !=
				    S8ALLOC_OK_OR_NEQ) {
					s8a_fail("s8_alloc fuzz",
					         "append_c8 failed",
					         (u32)iter, (u32)step);
				}
				oracle[oracle_len++] = ',';
				oracle[oracle_len] = '\0';
			} else if (op == 2 && str.maxlen < 1024)
			{
				usz target;

				target = str.maxlen + 1 +
				         (usz)(s8a_rng(&seed) % 64U);
				if (s8_grow(&str, a, target) !=
				    S8ALLOC_OK_OR_NEQ || str.maxlen < target) {
					s8a_fail("s8_alloc fuzz",
					         "s8_grow failed",
					         (u32)iter, (u32)step);
				}
			}
			else if (oracle_len > 0) {
				sv8 *parts = (sv8 *)0;
				usz cnt = 0;
				s8  joined;

				if (sv8_split_alloc(&parts, &cnt, a, str.view,
				                    s8a_view(",")) !=
				    S8ALLOC_OK_OR_NEQ) {
					s8a_fail("s8_alloc fuzz",
					         "split failed",
					         (u32)iter, (u32)step);
				}
				if (s8_join_alloc(&joined, a, parts, cnt,
				                  s8a_view(",")) !=
				    S8ALLOC_OK_OR_NEQ ||
				    joined.view.len != oracle_len ||
				    memcmp(joined.view.data.str, oracle,
				           oracle_len + 1) != 0) {
					s8a_fail("s8_alloc fuzz",
					         "split+join oracle mismatch",
					         (u32)iter, (u32)step);
				}
				s8_free(&joined, a);
				allocator_free(a, parts);
			}

			if (str.view.len != oracle_len ||
			    str.view.data.str[str.view.len] != '\0' ||
				memcmp(str.view.data.str, oracle,
				oracle_len + 1) != 0) {
					s8a_fail("s8_alloc fuzz",
					"oracle mismatch",
					(u32)iter, (u32)step);
				}
			}

			s8_free(&str, a);
		}

		valloc_destroy(&va);
	}

int
main(void)
{
	test_s8_alloc_basic();
	test_s8_alloc_stress();
	test_s8_alloc_fuzz();
	printf("[PASS] All s8_alloc bridge tests (basic + stress + 1000-iter fuzz) passed.\n");
	return 0;
}

