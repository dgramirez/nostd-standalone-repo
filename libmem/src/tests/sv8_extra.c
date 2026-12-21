#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic push
	#pragma GCC diagnostic ignored "-Wunused-function"
#endif

#include "s8/sv8.h"

#if defined(__GNUC__) || defined(__clang__)
	#pragma GCC diagnostic pop
#endif

#include "s8/sv8_extra.h"

static void
sv8x_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u, b=%u)\n",
	        test_name, reason, (unsigned int)a, (unsigned int)b);
	exit(1);
}

static u32
sv8x_rng(u32 *state)
{
	u32 x;

	x = *state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

/* =========================================================================
 * Tier 1: Basic Functional & Error-Code Suite
 * ========================================================================= */
static void
test_sv8_extra_basic(void)
{
	sv8     hay;
	sv8     ndl;
	sv8     sub;
	sv8     trm;
	sv8     toks[8];
	usz     idx = 0;
	usz     cnt = 0;
	ErrorSV8 err;

	sv8_init(&hay, &"###foo bar foo baz foo###"[3], 19);

	/* 1. sv8_substr & sv8_substr_cstr */
	if (sv8_substr((sv8 *)0, hay, 0, 3) != SV8_ERROR_PARAMETER_OUT_IS_NULL ||
	    sv8_substr(&sub, hay, 20, 1) !=
	    SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT ||
	    sv8_substr(&sub, hay, 4, 3) != SV8_OK_OR_NEQ ||
	    sub.len != 3 || memcmp(sub.data.cstr, "bar", 3) != 0) {
		sv8x_fail("sv8_substr", "slice or bounds mismatch",
		          (u32)sub.len, 0);
	}

	if (sv8_substr_cstr((sv8 *)0, "abcdef", 0, 2) !=
	    SV8_ERROR_PARAMETER_OUT_IS_NULL ||
	    sv8_substr_cstr(&sub, (cstr)0, 0, 2) !=
	    SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL ||
	    sv8_substr_cstr(&sub, "abc", 1, 5) !=
	    SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT ||
	    sv8_substr_cstr(&sub, "abcdef", 2, 3) != SV8_OK_OR_NEQ ||
	    sub.len != 3 || memcmp(sub.data.cstr, "cde", 3) != 0) {
		sv8x_fail("sv8_substr_cstr", "cstr slice or bounds mismatch",
		          (u32)sub.len, 0);
	}

	/* 2. sv8_find, sv8_find_cstr, sv8_rfind, sv8_rfind_cstr */
	sv8_init(&ndl, "foo", 3);
	if (sv8_find(&idx, hay, ndl, 0) != SV8_CMP_GT_OR_ISEQ || idx != 0 ||
	    sv8_find(&idx, hay, ndl, 1) != SV8_CMP_GT_OR_ISEQ || idx != 8 ||
	    sv8_find_cstr(&idx, hay, "foo", 9) != SV8_CMP_GT_OR_ISEQ ||
	    idx != 16 ||
	    sv8_find_cstr(&idx, hay, "qux", 0) != SV8_OK_OR_NEQ) {
		sv8x_fail("sv8_find*", "forward search mismatch", (u32)idx, 0);
	}

	if (sv8_rfind(&idx, hay, ndl, (usz)-1) != SV8_CMP_GT_OR_ISEQ ||
	    idx != 16 ||
	    sv8_rfind(&idx, hay, ndl, 15) != SV8_CMP_GT_OR_ISEQ || idx != 8 ||
	    sv8_rfind_cstr(&idx, hay, "foo", 7) != SV8_CMP_GT_OR_ISEQ ||
	    idx != 0 ||
	    sv8_rfind_cstr(&idx, hay, "qux", (usz)-1) != SV8_OK_OR_NEQ) {
		sv8x_fail("sv8_rfind*", "reverse search mismatch", (u32)idx, 0);
	}

	/* 3. sv8_contain*, sv8_starts_with*, sv8_ends_with* */
	sv8_init(&ndl, "baz", 3);
	if (sv8_contain(hay, ndl) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_contain_cstr(hay, "bar") != SV8_CMP_GT_OR_ISEQ ||
	    sv8_contain_cstr(hay, "nope") != SV8_OK_OR_NEQ) {
		sv8x_fail("sv8_contain*", "contain mismatch", 0, 0);
	}

	sv8_init(&ndl, "foo bar", 7);
	if (sv8_starts_with(hay, ndl) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_starts_with_cstr(hay, "foo") != SV8_CMP_GT_OR_ISEQ ||
	    sv8_starts_with_cstr(hay, "bar") != SV8_OK_OR_NEQ) {
		sv8x_fail("sv8_starts_with*", "prefix mismatch", 0, 0);
	}

	sv8_init(&ndl, "baz foo", 7);
	if (sv8_ends_with(hay, ndl) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_ends_with_cstr(hay, "foo") != SV8_CMP_GT_OR_ISEQ ||
	    sv8_ends_with_cstr(hay, "baz") != SV8_OK_OR_NEQ) {
		sv8x_fail("sv8_ends_with*", "suffix mismatch", 0, 0);
	}

	/* 4. sv8_trim, sv8_trim_left, sv8_trim_right (including in-place aliasing) */
	sv8_init(&hay, " \t\r\n  Trim Me! \v\f\n ", 18);
	if (sv8_trim_left(&trm, hay) != SV8_OK_OR_NEQ || trm.len != 12 ||
	    memcmp(trm.data.cstr, "Trim Me! \v\f\n ", 12) != 0) {
		sv8x_fail("sv8_trim_left", "left trim mismatch",
		          (u32)trm.len, 12);
	}
	if (sv8_trim_right(&trm, hay) != SV8_OK_OR_NEQ || trm.len != 14 ||
	    memcmp(trm.data.cstr, " \t\r\n  Trim Me!", 14) != 0) {
		sv8x_fail("sv8_trim_right", "right trim mismatch",
		          (u32)trm.len, 14);
	}
	trm = hay;
	if (sv8_trim(&trm, trm) != SV8_OK_OR_NEQ || trm.len != 8 ||
	    memcmp(trm.data.cstr, "Trim Me!", 8) != 0) {
		sv8x_fail("sv8_trim", "in-place trim mismatch",
		          (u32)trm.len, 8);
	}

	/* 5. sv8_split, sv8_split_sv8, sv8_split_cstr (Query & Fill states) */
	sv8_init(&hay, "alpha;beta;gamma", 16);
	if (sv8_split((sv8 *)0, (usz *)0, hay, ';') !=
	    SV8_ERROR_PARAMETER_OUT_IS_NULL ||
	    sv8_split(toks, (usz *)0, hay, ';') !=
	    SV8_ERROR_PARAMETER_OUT_IS_NULL) {
		sv8x_fail("sv8_split null", "null out_len not rejected", 0, 0);
	}

	cnt = 0;
	err = sv8_split((sv8 *)0, &cnt, hay, ';');
	if (err != SV8_OK_OR_NEQ || cnt != 3) {
		sv8x_fail("sv8_split query", "expected 3 tokens",
		          (u32)err, (u32)cnt);
	}

	cnt = 8;
	err = sv8_split(toks, &cnt, hay, ';');
	if (err != SV8_OK_OR_NEQ || cnt != 3 ||
	    toks[0].len != 5 || memcmp(toks[0].data.cstr, "alpha", 5) != 0 ||
	    toks[1].len != 4 || memcmp(toks[1].data.cstr, "beta", 4) != 0 ||
	    toks[2].len != 5 || memcmp(toks[2].data.cstr, "gamma", 5) != 0) {
		sv8x_fail("sv8_split fill", "token split mismatch",
		          (u32)err, (u32)cnt);
	}

	/* Multi-char delimiter split_cstr & split_sv8 with cap < total tokens */
	sv8_init(&hay, "Line1\r\nLine2\r\nLine3", 19);
	cnt = 2;
	err = sv8_split_cstr(toks, &cnt, hay, "\r\n");
	if (err != SV8_OK_OR_NEQ || cnt != 2 ||
	    toks[0].len != 5 || memcmp(toks[0].data.cstr, "Line1", 5) != 0 ||
	    toks[1].len != 12 ||
	    memcmp(toks[1].data.cstr, "Line2\r\nLine3", 12) != 0) {
		sv8x_fail("sv8_split_cstr capped", "capped multi-split failed",
		          (u32)err, (u32)cnt);
	}

	/* sv8_split_any & sv8_split_any_cstr (multi-delimiter set ",;") */
	sv8_init(&hay, "one,two;three,four", 18);
	cnt = 0;
	err = sv8_split_any_cstr((sv8 *)0, &cnt, hay, ",;");
	if (err != SV8_OK_OR_NEQ || cnt != 4) {
		sv8x_fail("sv8_split_any_cstr query", "expected 4 tokens",
		          (u32)err, (u32)cnt);
	}

	cnt = 8;
	err = sv8_split_any_cstr(toks, &cnt, hay, ",;");
	if (err != SV8_OK_OR_NEQ || cnt != 4 ||
	    toks[0].len != 3 || memcmp(toks[0].data.cstr, "one", 3) != 0 ||
	    toks[1].len != 3 || memcmp(toks[1].data.cstr, "two", 3) != 0 ||
	    toks[2].len != 5 || memcmp(toks[2].data.cstr, "three", 5) != 0 ||
	    toks[3].len != 4 || memcmp(toks[3].data.cstr, "four", 4) != 0) {
		sv8x_fail("sv8_split_any_cstr fill", "multi-delim tokens mismatch",
		          (u32)err, (u32)cnt);
	}

	/* Embedded '\0' inside src when '\0' is NOT in delimiter set */
	{
		sv8 bin_src;
		sv8 dset;

		sv8_init(&bin_src, "a\0b,c;d", 7);
		sv8_init(&dset, ",;", 2);
		cnt = 8;
		err = sv8_split_any(toks, &cnt, bin_src, dset);
		if (err != SV8_OK_OR_NEQ || cnt != 3 ||
		    toks[0].len != 3 ||
		    memcmp(toks[0].data.cstr, "a\0b", 3) != 0 ||
		    toks[1].len != 1 || toks[1].data.cstr[0] != 'c' ||
		    toks[2].len != 1 || toks[2].data.cstr[0] != 'd') {
			sv8x_fail("sv8_split_any embedded NUL",
			          "embedded NUL handling failed",
			          (u32)err, (u32)cnt);
		}
	}
}

/* =========================================================================
 * Tier 2: Advanced Stress Suite (Sliding Needles, Dirty Non-NUL Buffers)
 * ========================================================================= */
static void
test_sv8_extra_stress(void)
{
	usz align;
	usz len;
	usz pos;
	usz i;

	/* 1. Sliding-window needle across 0..31 alignments in 0xFF-poisoned memory */
	for (align = 0; align < 32; align++) {
		for (len = 4; len <= 40; len++) {
			c8  dirty[128];
			c8  *p;
			sv8 hay;
			sv8 ndl;

			memset(dirty, 0xFF, sizeof(dirty));
			p = dirty + align;
			sv8_init(&ndl, "XYZ", 3);

			for (pos = 0; pos + 3 <= len; pos++) {
				usz f_idx = 0;
				usz r_idx = 0;

				for (i = 0; i < len; i++) {
					p[i] = 'a';
				}
				/* Decoy at pos, second occurrence at end if room */
				p[pos + 0] = 'X';
				p[pos + 1] = 'Y';
				p[pos + 2] = 'Z';

				sv8_init(&hay, p, len);

				if (sv8_contain(hay, ndl) != SV8_CMP_GT_OR_ISEQ ||
				    sv8_find(&f_idx, hay, ndl, 0) !=
				    SV8_CMP_GT_OR_ISEQ || f_idx != pos ||
				    sv8_rfind(&r_idx, hay, ndl, (usz)-1) !=
				    SV8_CMP_GT_OR_ISEQ || r_idx != pos) {
					sv8x_fail("sv8_extra sliding find",
					          "needle position mismatch",
					          (u32)align, (u32)pos);
				}

				/* Verify starts_with / ends_with edge alignment */
				if ((sv8_starts_with(hay, ndl) ==
				     SV8_CMP_GT_OR_ISEQ) != (pos == 0)) {
					sv8x_fail("sv8_extra sliding prefix",
					          "starts_with mismatch",
					          (u32)align, (u32)pos);
				}
				if ((sv8_ends_with(hay, ndl) ==
				     SV8_CMP_GT_OR_ISEQ) != (pos + 3 == len)) {
					sv8x_fail("sv8_extra sliding suffix",
					          "ends_with mismatch",
					          (u32)align, (u32)pos);
				}
			}
		}
	}

	/* 2. All-whitespace & empty trim stress */
	{
		c8  ws[64];
		sv8 v;
		sv8 out;

		memset(ws, ' ', sizeof(ws));
		ws[0] = '\t';
		ws[31] = '\n';
		ws[63] = '\r';

		sv8_init(&v, ws, sizeof(ws));
		if (sv8_trim(&out, v) != SV8_OK_OR_NEQ || out.len != 0 ||
		    sv8_trim_left(&out, v) != SV8_OK_OR_NEQ || out.len != 0 ||
		    sv8_trim_right(&out, v) != SV8_OK_OR_NEQ || out.len != 0) {
			sv8x_fail("sv8_trim all-ws",
			          "all-whitespace did not trim to 0",
			          (u32)out.len, 0);
		}
	}

	/* 3. Large delimiter set (>= 64 bytes) forcing bitmap fallback in sv8_split_any */
	{
		c8      big_set[72];
		sv8     dset;
		sv8     src;
		sv8     out[4];
		usz     cnt = 0;
		ErrorSV8 err;

		memset(big_set, 'Z', sizeof(big_set));
		big_set[0] = ',';
		big_set[35] = ';';
		big_set[69] = ':';
		sv8_init(&dset, big_set, 70);
		sv8_init(&src, "aa,bb;cc:dd", 11);

		err = sv8_split_any((sv8 *)0, &cnt, src, dset);
		if (err != SV8_OK_OR_NEQ || cnt != 4) {
			sv8x_fail("sv8_split_any big set query",
			          "expected 4 tokens", (u32)err, (u32)cnt);
		}
		cnt = 4;
		err = sv8_split_any(out, &cnt, src, dset);
		if (err != SV8_OK_OR_NEQ || cnt != 4 ||
		    out[0].len != 2 || memcmp(out[0].data.cstr, "aa", 2) != 0 ||
		    out[3].len != 2 || memcmp(out[3].data.cstr, "dd", 2) != 0) {
			sv8x_fail("sv8_split_any big set fill",
			          "big set split mismatch",
			          (u32)err, (u32)cnt);
		}
	}
}

/* =========================================================================
 * Tier 3: 2,000-Iteration Differential PRNG Fuzzer
 * ========================================================================= */
static void
test_sv8_extra_fuzz(void)
{
	static const c8 pool[] = "abcde01234;:, \t\r\n";
	u32 seed;
	usz iter;

	seed = 0xE7A12026U;

	for (iter = 0; iter < 2000; iter++) {
		c8      buf[128];
		usz     off;
		usz     hlen;
		usz     k;
		sv8     hay;

		memset(buf, 0xEE, sizeof(buf));
		off = (usz)(sv8x_rng(&seed) & 31U);
		hlen = (usz)(sv8x_rng(&seed) % 64U);

		for (k = 0; k < hlen; k++) {
			buf[off + k] = pool[sv8x_rng(&seed) % 17U];
		}
		sv8_init(&hay, buf + off, hlen);

		/* 1. Fuzz sv8_find & sv8_rfind against linear reference oracle */
		{
			c8      ndl_buf[8];
			usz     nlen;
			sv8     ndl;
			usz     got_f = 0;
			usz     got_r = 0;
			usz     ref_f = 0;
			usz     ref_r = 0;
			int     has_f = 0;

			nlen = 1 + (usz)(sv8x_rng(&seed) % 4U);
			if (hlen >= nlen && (sv8x_rng(&seed) & 1U) == 0) {
				usz pick;

				pick = (usz)(sv8x_rng(&seed) %
				             (hlen - nlen + 1));
				memcpy(ndl_buf, hay.data.cstr + pick, nlen);
			} else {
				for (k = 0; k < nlen; k++) {
					ndl_buf[k] =
						pool[sv8x_rng(&seed) % 17U];
				}
			}
			sv8_init(&ndl, ndl_buf, nlen);

			if (nlen <= hlen) {
				for (k = 0; k <= hlen - nlen; k++) {
					if (memcmp(hay.data.cstr + k,
					           ndl_buf, nlen) == 0) {
						if (!has_f) {
							has_f = 1;
							ref_f = k;
						}
						ref_r = k;
					}
				}
			}

			if (has_f) {
				if (sv8_contain(hay, ndl) !=
				    SV8_CMP_GT_OR_ISEQ ||
				    sv8_find(&got_f, hay, ndl, 0) !=
				    SV8_CMP_GT_OR_ISEQ || got_f != ref_f ||
				    sv8_rfind(&got_r, hay, ndl, (usz)-1) !=
				    SV8_CMP_GT_OR_ISEQ || got_r != ref_r) {
					sv8x_fail("sv8_extra fuzz find/rfind",
					          "match index mismatch",
					          (u32)iter, (u32)got_f);
				}
			} else {
				if (sv8_contain(hay, ndl) != SV8_OK_OR_NEQ ||
				    sv8_find(&got_f, hay, ndl, 0) !=
				    SV8_OK_OR_NEQ ||
				    sv8_rfind(&got_r, hay, ndl, (usz)-1) !=
				    SV8_OK_OR_NEQ) {
					sv8x_fail("sv8_extra fuzz miss",
					          "false positive match",
					          (u32)iter, 0);
				}
			}
		}

		/* 2. Fuzz sv8_trim == trim_right(trim_left(hay)) */
		{
			sv8 t_both;
			sv8 t_step;

			sv8_trim(&t_both, hay);
			sv8_trim_left(&t_step, hay);
			sv8_trim_right(&t_step, t_step);

			if (t_both.data.cstr != t_step.data.cstr ||
			    t_both.len != t_step.len) {
				sv8x_fail("sv8_extra fuzz trim",
				          "trim vs trim_left+right mismatch",
				          (u32)iter, (u32)t_both.len);
			}
		}

		/* 3. Fuzz sv8_split query vs fill invariants */
		if (hlen > 0) {
			sv8 pieces[68];
			usz q_cnt = 0;
			usz f_cnt = 68;
			usz reassembled = 0;

			if (sv8_split((sv8 *)0, &q_cnt, hay, ';') !=
			    SV8_OK_OR_NEQ ||
			    sv8_split(pieces, &f_cnt, hay, ';') !=
			    SV8_OK_OR_NEQ ||
			    q_cnt != f_cnt) {
				sv8x_fail("sv8_extra fuzz split",
				          "query vs fill count mismatch",
				          (u32)q_cnt, (u32)f_cnt);
			}

			/* Sum of token lengths + (count - 1) delimiters == hlen */
			for (k = 0; k < f_cnt; k++) {
				reassembled += pieces[k].len;
			}
			if (reassembled + (f_cnt - 1) != hlen) {
				sv8x_fail("sv8_extra fuzz split sum",
				          "token length sum invariant broken",
				          (u32)reassembled, (u32)hlen);
			}
		}

		/* 4. Fuzz sv8_split_any_cstr query vs fill invariants */
		if (hlen > 0) {
			sv8 pieces[68];
			usz q_cnt = 0;
			usz f_cnt = 68;
			usz reassembled = 0;

			if (sv8_split_any_cstr((sv8 *)0, &q_cnt, hay, ";:,") !=
			    SV8_OK_OR_NEQ ||
			    sv8_split_any_cstr(pieces, &f_cnt, hay, ";:,") !=
			    SV8_OK_OR_NEQ ||
			    q_cnt != f_cnt) {
				sv8x_fail("sv8_extra fuzz split_any",
				          "query vs fill count mismatch",
				          (u32)q_cnt, (u32)f_cnt);
			}

			for (k = 0; k < f_cnt; k++) {
				reassembled += pieces[k].len;
			}
			if (reassembled + (f_cnt - 1) != hlen) {
				sv8x_fail("sv8_extra fuzz split_any sum",
				          "token length sum invariant broken",
				          (u32)reassembled, (u32)hlen);
			}
		}
	}
}

int
main(void)
{
	test_sv8_extra_basic();
	test_sv8_extra_stress();
	test_sv8_extra_fuzz();

	printf("[PASS] All sv8_extra tests (basic + stress + fuzz) passed.\n");
	return 0;
}

