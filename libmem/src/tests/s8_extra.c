#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "s8/sv8.h"
#include "s8/sv8_extra.h"
#include "s8/s8.h"
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

#include "s8/s8_extra.h"

static void
s8x_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, s8err_tos((ErrorS8)a),
	        (unsigned int)b);
	exit(1);
}

static int
s8x_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
s8x_rng(u32 *state)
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
test_s8x_remove_and_replace(void)
{
	u8      mem[96];
	c8      *buf;
	c8      nb[16];
	c8      rb[16];
	s8      dst;
	s8      ndl_s8;
	s8      rep_s8;
	sv8     ndl_sv8;
	sv8     rep_sv8;
	usz     cnt = 0;
	ErrorS8 err;

	memset(mem, 0xCC, sizeof(mem));
	buf = (c8 *)(mem + 16);
	s8_init(&dst, buf, 64);
	s8_init(&ndl_s8, nb, sizeof(nb));
	s8_init(&rep_s8, rb, sizeof(rb));

	/* 1. Span s8_remove & clamped end removal */
	s8_set_cstr(&dst, "Hello Big World!");
	if (s8_remove(&dst, 6, 4) != S8_OK_OR_NEQ || dst.view.len != 12 ||
	    memcmp(buf, "Hello World!", 12) != 0) {
		s8x_fail("s8_remove", "middle remove failed",
		         (u32)dst.view.len, 12);
	}
	if (s8_remove(&dst, 5, 50) != S8_OK_OR_NEQ || dst.view.len != 5 ||
	    memcmp(buf, "Hello", 5) != 0) {
		s8x_fail("s8_remove clamp", "clamped end remove failed",
		         (u32)dst.view.len, 5);
	}

	/* 2. s8_find_and_remove_{cstr,sv8,s8} & s8_remove_{cstr,sv8,s8} */
	s8_set_cstr(&dst, "a--b--c--d");
	if (s8_find_and_remove_cstr(&cnt, &dst, "--", 0, 0) !=
	    S8_CMP_GT_OR_ISEQ || cnt != 1 ||
	    memcmp(buf, "ab--c--d", 8) != 0) {
		s8x_fail("s8_find_and_remove_cstr", "single remove failed",
		         (u32)cnt, 1);
	}

	sv8_init(&ndl_sv8, "--", 2);
	if (s8_find_and_remove_sv8(&cnt, &dst, ndl_sv8, 0, 1) !=
	    S8_CMP_GT_OR_ISEQ || cnt != 2 || dst.view.len != 4 ||
	    memcmp(buf, "abcd", 4) != 0) {
		s8x_fail("s8_find_and_remove_sv8", "remove_all failed",
		         (u32)cnt, 2);
	}

	s8_set_cstr(&dst, "x1x2x3");
	s8_set_cstr(&ndl_s8, "x");
	if (s8_find_and_remove(&cnt, &dst, ndl_s8, 0, 1) !=
	    S8_CMP_GT_OR_ISEQ || cnt != 3 ||
	    memcmp(buf, "123", 3) != 0) {
		s8x_fail("s8_find_and_remove", "s8 remove_all failed",
		         (u32)cnt, 3);
	}

	s8_set_cstr(&dst, "foo_foo_foo");
	if (s8_remove_cstr(&dst, "foo_", 0, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_remove_sv8(&dst, ndl_sv8, 0, 0) != S8_OK_OR_NEQ ||
	    s8_remove_s8(&dst, ndl_s8, 0, 0) != S8_OK_OR_NEQ ||
	    memcmp(buf, "foo_foo", 7) != 0) {
		s8x_fail("s8_remove_*", "wrapper remove mismatch", 0, 0);
	}

	/* 3. Span s8_replace + s8_find_and_replace_* + s8_replace_* */
	s8_set_cstr(&dst, "Hello World");
	sv8_init(&rep_sv8, "C89", 3);
	if (s8_replace(&dst, 6, 5, rep_sv8) != S8_OK_OR_NEQ ||
	    dst.view.len != 9 || memcmp(buf, "Hello C89", 9) != 0) {
		s8x_fail("s8_replace", "span replace failed",
		         (u32)dst.view.len, 9);
	}

	s8_set_cstr(&dst, "a-b-a");
	err = s8_find_and_replace_cstr(&cnt, &dst, "a", "XYZ", 0, 1);
	if (err != S8_CMP_GT_OR_ISEQ || cnt != 2 || dst.view.len != 9 ||
	    memcmp(buf, "XYZ-b-XYZ", 9) != 0) {
		s8x_fail("s8_find_and_replace_cstr", "replace_all failed",
		         (u32)err, (u32)cnt);
	}

	sv8_init(&ndl_sv8, "XYZ", 3);
	sv8_init(&rep_sv8, "1", 1);
	if (s8_find_and_replace_sv8(&cnt, &dst, ndl_sv8, rep_sv8, 0, 1) !=
	    S8_CMP_GT_OR_ISEQ || cnt != 2 ||
	    memcmp(buf, "1-b-1", 5) != 0) {
		s8x_fail("s8_find_and_replace_sv8", "sv8 replace_all failed",
		         (u32)cnt, 2);
	}

	s8_set_cstr(&ndl_s8, "1");
	s8_set_cstr(&rep_s8, "99");
	if (s8_find_and_replace(&cnt, &dst, ndl_s8, rep_s8, 0, 0) !=
	    S8_CMP_GT_OR_ISEQ || cnt != 1 ||
	    memcmp(buf, "99-b-1", 6) != 0) {
		s8x_fail("s8_find_and_replace", "s8 single replace failed",
		         (u32)cnt, 1);
	}

	if (s8_replace_cstr(&dst, "99", "A", 0, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_replace_sv8(&dst, rep_sv8, ndl_sv8, 0, 0) !=
	    S8_CMP_GT_OR_ISEQ ||
	    s8_replace_s8(&dst, ndl_s8, rep_s8, 0, 0) != S8_OK_OR_NEQ ||
	    memcmp(buf, "A-b-XYZ", 7) != 0) {
		s8x_fail("s8_replace_*", "wrapper replace mismatch", 0, 0);
	}

	if (!s8x_check_bytes(mem, 0, 16, 0xCC) ||
	    !s8x_check_bytes(mem, 80, sizeof(mem), 0xCC)) {
		s8x_fail("s8x_remove_replace canary", "canary corrupted", 0, 0);
	}
}

static void
test_s8x_manip(void)
{
	u8  mem[160];
	c8  *buf;
	c8  pb[16];
	s8  dst;
	s8  pad_s8;
	sv8 pad_sv8;
	c8  arr_b[3][8];
	s8  arr[3];

	memset(mem, 0xDD, sizeof(mem));
	buf = (c8 *)(mem + 16);
	s8_init(&dst, buf, 128);
	s8_init(&pad_s8, pb, sizeof(pb));

	/* 1. Physical s8_trim_left, s8_trim_right, s8_trim (pointer must NOT move!) */
	s8_set_cstr(&dst, " \t\r\nHello World!\v\f\n ");
	if (s8_trim_left(&dst) != S8_OK_OR_NEQ || dst.view.data.str != buf ||
	    dst.view.len != 16 ||
	    memcmp(buf, "Hello World!\v\f\n ", 16) != 0) {
		s8x_fail("s8_trim_left", "physical left trim failed",
		         (u32)dst.view.len, 16);
	}
	if (s8_trim_right(&dst) != S8_OK_OR_NEQ || dst.view.data.str != buf ||
	    dst.view.len != 12 || memcmp(buf, "Hello World!", 12) != 0) {
		s8x_fail("s8_trim_right", "physical right trim failed",
		         (u32)dst.view.len, 12);
	}
	s8_set_cstr(&dst, "  \tTrimBoth\r\n  ");
	if (s8_trim(&dst) != S8_OK_OR_NEQ || dst.view.data.str != buf ||
	    dst.view.len != 8 || memcmp(buf, "TrimBoth", 8) != 0) {
		s8x_fail("s8_trim", "physical both trim failed",
		         (u32)dst.view.len, 8);
	}

	/* 2. s8_pad* (s8, sv8, cstr, c8) */
	s8_set_cstr(&dst, "X");
	s8_set_cstr(&pad_s8, "[]");
	sv8_init(&pad_sv8, "()", 2);

	if (s8_pad_left(&dst, pad_s8) != S8_OK_OR_NEQ ||
	    s8_pad_right(&dst, pad_s8) != S8_OK_OR_NEQ ||
	    s8_pad(&dst, pad_s8) != S8_OK_OR_NEQ ||
	    dst.view.len != 9 ||
	    memcmp(buf, "[][]X[][]", 9) != 0) {
		s8x_fail("s8_pad/left/right", "s8 pad failed",
		         (u32)dst.view.len, 9);
	}

	s8_set_cstr(&dst, "Y");
	if (s8_pad_sv8_left(&dst, pad_sv8) != S8_OK_OR_NEQ ||
	    s8_pad_sv8_right(&dst, pad_sv8) != S8_OK_OR_NEQ ||
	    s8_pad_sv8(&dst, pad_sv8) != S8_OK_OR_NEQ ||
	    dst.view.len != 9 ||
	    memcmp(buf, "()()Y()()", 9) != 0) {
		s8x_fail("s8_pad_sv8*", "sv8 pad failed",
		         (u32)dst.view.len, 9);
	}

	s8_set_cstr(&dst, "Z");
	if (s8_pad_cstr_left(&dst, "<") != S8_OK_OR_NEQ ||
	    s8_pad_cstr_right(&dst, ">") != S8_OK_OR_NEQ ||
	    s8_pad_cstr(&dst, "*") != S8_OK_OR_NEQ ||
	    memcmp(buf, "*<Z>*", 5) != 0) {
		s8x_fail("s8_pad_cstr*", "cstr pad failed",
		         (u32)dst.view.len, 5);
	}

	s8_set_cstr(&dst, "M");
	if (s8_pad_c8_left(&dst, '-', 2) != S8_OK_OR_NEQ ||
	    s8_pad_c8_right(&dst, '+', 2) != S8_OK_OR_NEQ ||
	    s8_pad_c8(&dst, '=', 1) != S8_OK_OR_NEQ ||
	    memcmp(buf, "=--M++=", 7) != 0) {
		s8x_fail("s8_pad_c8*", "c8 pad failed",
		         (u32)dst.view.len, 7);
	}

	/* 3. Bounded s8_to_upper & s8_to_lower */
	s8_set_cstr(&dst, "aBcDeFgHiJ");
	if (s8_to_upper(&dst, 2, 4) != S8_OK_OR_NEQ ||
	    memcmp(buf, "aBCDEFgHiJ", 10) != 0 ||
	    s8_to_lower(&dst, 0, 5) != S8_OK_OR_NEQ ||
	    memcmp(buf, "abcdeFgHiJ", 10) != 0) {
		s8x_fail("s8_to_upper/lower", "bounded case flip failed",
		         0, 0);
	}

	/* 4. s8_join, s8_join_s8, s8_join_cstr, s8_join_sv8 */
	s8_init(&arr[0], arr_b[0], 8);
	s8_init(&arr[1], arr_b[1], 8);
	s8_init(&arr[2], arr_b[2], 8);
	s8_set_cstr(&arr[0], "one");
	s8_set_cstr(&arr[1], "two");
	s8_set_cstr(&arr[2], "three");

	s8_zero(&dst);
	if (s8_join(&dst, arr, 3, ',') != S8_OK_OR_NEQ ||
	    dst.view.len != 13 || memcmp(buf, "one,two,three", 13) != 0) {
		s8x_fail("s8_join", "char delimiter join failed",
		         (u32)dst.view.len, 13);
	}

	s8_zero(&dst);
	s8_set_cstr(&pad_s8, "::");
	if (s8_join_s8(&dst, arr, 3, pad_s8) != S8_OK_OR_NEQ ||
	    dst.view.len != 15 || memcmp(buf, "one::two::three", 15) != 0) {
		s8x_fail("s8_join_s8", "s8 delimiter join failed",
		         (u32)dst.view.len, 15);
	}

	s8_zero(&dst);
	sv8_init(&pad_sv8, " - ", 3);
	if (s8_join_cstr(&dst, arr, 2, "/") != S8_OK_OR_NEQ ||
	    memcmp(buf, "one/two", 7) != 0 ||
	    s8_join_sv8(&dst, arr + 1, 2, pad_sv8) != S8_OK_OR_NEQ ||
	    memcmp(buf, "one/twotwo - three", 18) != 0) {
		s8x_fail("s8_join_cstr/sv8", "cstr/sv8 join failed",
		         (u32)dst.view.len, 18);
	}

	if (!s8x_check_bytes(mem, 0, 16, 0xDD) ||
	    !s8x_check_bytes(mem, 144, sizeof(mem), 0xDD)) {
		s8x_fail("s8x_manip canary", "canary corrupted", 0, 0);
	}
}

static void
test_s8x_tok(void)
{
	S8Tok   tok;
	sv8     out;
	sv8     cur;
	sv8     prev;
	sv8     dv;
	c8      sb[64];
	s8      s_src;
	ErrorS8 err;

	/* 1. Uninitialized checks */
	memset(&tok, 0, sizeof(tok));
	if (s8tok_parse(&out, &tok, ';') != S8_ERROR_S8TOK_NOT_INITIALIZED ||
	    s8tok_get_current(&cur, &tok) != S8_ERROR_S8TOK_NOT_INITIALIZED ||
	    s8tok_get_previous(&prev, &tok) != S8_ERROR_S8TOK_NOT_INITIALIZED ||
	    s8tok_reset(&tok) != S8_ERROR_S8TOK_NOT_INITIALIZED) {
		s8x_fail("S8Tok uninit", "expected NOT_INITIALIZED", 0, 0);
	}

	/* 2. Pathway 1: s8tok_parse + full state machine progression */
	s8_init(&s_src, sb, sizeof(sb));
	s8_set_cstr(&s_src, "Item #1;This is Item #2;This is Item #3");
	if (s8tok_init(&tok, s_src) != S8_OK_OR_NEQ) {
		s8x_fail("s8tok_init", "init failed", 0, 0);
	}
	if (s8tok_get_current(&cur, &tok) != S8_ERROR_S8TOK_DIDNT_PARSE_YET ||
	    s8tok_get_previous(&prev, &tok) != S8_ERROR_S8TOK_DIDNT_PARSE_YET) {
		s8x_fail("S8Tok pre-parse", "expected DIDNT_PARSE_YET", 0, 0);
	}

	/* Parse 1 */
	err = s8tok_parse(&out, &tok, ';');
	if (err != S8_OK_OR_NEQ || out.len != 7 ||
	    memcmp(out.data.cstr, "Item #1", 7) != 0 ||
	    s8tok_get_current(&cur, &tok) != S8_OK_OR_NEQ || cur.len != 7 ||
	    s8tok_get_previous(&prev, &tok) != S8_ERROR_S8TOK_NO_PREVIOUS_STRING) {
		s8x_fail("S8Tok step 1", "step 1 state mismatch",
		         (u32)err, (u32)out.len);
	}

	/* Parse 2 */
	err = s8tok_parse(&out, &tok, ';');
	if (err != S8_OK_OR_NEQ || out.len != 15 ||
	    memcmp(out.data.cstr, "This is Item #2", 15) != 0 ||
	    s8tok_get_previous(&prev, &tok) != S8_OK_OR_NEQ ||
	    prev.len != 7 || memcmp(prev.data.cstr, "Item #1", 7) != 0) {
		s8x_fail("S8Tok step 2", "step 2 state mismatch",
		         (u32)err, (u32)out.len);
	}

	/* Parse 3 */
	err = s8tok_parse(&out, &tok, ';');
	if (err != S8_OK_OR_NEQ || out.len != 15 ||
	    memcmp(out.data.cstr, "This is Item #3", 15) != 0 ||
	    s8tok_get_previous(&prev, &tok) != S8_OK_OR_NEQ ||
	    prev.len != 15) {
		s8x_fail("S8Tok step 3", "step 3 state mismatch",
		         (u32)err, (u32)out.len);
	}

	/* Parse 4 (EOF token {NULL, 0}) & Parse 5 (PARSE_DONE) */
	if (s8tok_parse(&out, &tok, ';') != S8_OK_OR_NEQ ||
	    out.data.cstr != (cstr)0 || out.len != 0 ||
	    s8tok_parse(&out, &tok, ';') != S8_ERROR_S8TOK_PARSE_DONE) {
		s8x_fail("S8Tok EOF/DONE", "EOF or PARSE_DONE failed", 0, 0);
	}

	if (s8tok_reset(&tok) != S8_OK_OR_NEQ ||
	    s8tok_get_current(&cur, &tok) != S8_ERROR_S8TOK_DIDNT_PARSE_YET) {
		s8x_fail("s8tok_reset", "reset failed", 0, 0);
	}

	/* 3. Pathway 2: s8tok_parse_sv8 & s8tok_parse_cstr */
	s8tok_init_cstr(&tok, "Line1\r\nLine2\r\nLine3", (usz)-1);
	sv8_init(&dv, "\r\n", 2);
	if (s8tok_parse_sv8(&out, &tok, dv) != S8_OK_OR_NEQ ||
	    out.len != 5 || memcmp(out.data.cstr, "Line1", 5) != 0 ||
	    s8tok_parse_cstr(&out, &tok, "\r\n", 2) != S8_OK_OR_NEQ ||
	    out.len != 5 || memcmp(out.data.cstr, "Line2", 5) != 0 ||
	    s8tok_parse_cstr(&out, &tok, "\r\n", (usz)-1) != S8_OK_OR_NEQ ||
	    out.len != 5 || memcmp(out.data.cstr, "Line3", 5) != 0) {
		s8x_fail("S8Tok pathway 2", "multi-char delim failed", 0, 0);
	}

	/* 4. Pathway 3: s8tok_parse_any_sv8 & s8tok_parse_any_cstr */
	s8tok_init_cstr(&tok, "T1,T2;T3,T4", (usz)-1);
	sv8_init(&dv, ",;", 2);
	if (s8tok_parse_any_sv8(&out, &tok, dv) != S8_OK_OR_NEQ ||
	    out.len != 2 || memcmp(out.data.cstr, "T1", 2) != 0 ||
	    s8tok_parse_any_cstr(&out, &tok, ",;", 2) != S8_OK_OR_NEQ ||
	    out.len != 2 || memcmp(out.data.cstr, "T2", 2) != 0 ||
	    s8tok_parse_any_cstr(&out, &tok, ",;", (usz)-1) != S8_OK_OR_NEQ ||
	    out.len != 2 || memcmp(out.data.cstr, "T3", 2) != 0 ||
	    s8tok_parse_any_sv8(&out, &tok, dv) != S8_OK_OR_NEQ ||
	    out.len != 2 || memcmp(out.data.cstr, "T4", 2) != 0) {
		s8x_fail("S8Tok pathway 3", "any-char delim failed", 0, 0);
	}
}

static void
test_s8x_wrappers(void)
{
	c8      hb[32];
	c8      nb[16];
	c8      ob[32];
	c8      tok_b[4][16];
	s8      hay;
	s8      ndl;
	s8      out_s8;
	s8      toks[4];
	sv8     hay_v;
	sv8     ndl_v;
	sv8     out_v;
	usz     idx = 0;
	usz     cnt = 0;
	usz     i;

	s8_init(&hay, hb, sizeof(hb));
	s8_init(&ndl, nb, sizeof(nb));
	s8_init(&out_s8, ob, sizeof(ob));
	s8_set_cstr(&hay, "foo bar foo baz");

	/* 1. s8_* search wrappers (cstr & sv8) */
	if (s8_substr_cstr(&out_s8, "abcdef", 2, 3) != S8_OK_OR_NEQ ||
	    out_s8.view.len != 3 || memcmp(ob, "cde", 3) != 0 ||
	    s8_substr(&out_s8, hay.view, 4, 3) != S8_OK_OR_NEQ ||
	    out_s8.view.len != 3 || memcmp(ob, "bar", 3) != 0) {
		s8x_fail("s8_substr*", "substr wrapper failed", 0, 0);
	}

	sv8_init(&ndl_v, "foo", 3);
	if (s8_find_cstr(&idx, hay, "foo", 1) != S8_CMP_GT_OR_ISEQ || idx != 8 ||
	    s8_find(&idx, hay, ndl_v, 0) != S8_CMP_GT_OR_ISEQ || idx != 0 ||
	    s8_rfind_cstr(&idx, hay, "foo", (usz)-1) != S8_CMP_GT_OR_ISEQ ||
	    idx != 8 ||
	    s8_rfind(&idx, hay, ndl_v, 7) != S8_CMP_GT_OR_ISEQ || idx != 0 ||
	    s8_contain_cstr(hay, "bar") != S8_CMP_GT_OR_ISEQ ||
	    s8_contain(hay, ndl_v) != S8_CMP_GT_OR_ISEQ ||
	    s8_starts_with_cstr(hay, "foo") != S8_CMP_GT_OR_ISEQ ||
	    s8_starts_with(hay, ndl_v) != S8_CMP_GT_OR_ISEQ ||
	    s8_ends_with_cstr(hay, "baz") != S8_CMP_GT_OR_ISEQ) {
		s8x_fail("s8 search wrappers", "s8 search mismatch",
		         (u32)idx, 0);
	}
	sv8_init(&ndl_v, "baz", 3);
	if (s8_ends_with(hay, ndl_v) != S8_CMP_GT_OR_ISEQ) {
		s8x_fail("s8_ends_with", "suffix mismatch", 0, 0);
	}

	/* 2. sv8_*_s8 search wrappers */
	hay_v = hay.view;
	s8_set_cstr(&ndl, "foo");
	if (sv8_substr_s8(&out_v, hay, 4, 3) != S8_OK_OR_NEQ ||
	    out_v.len != 3 || memcmp(out_v.data.cstr, "bar", 3) != 0 ||
	    sv8_find_s8(&idx, hay_v, ndl, 1) != S8_CMP_GT_OR_ISEQ || idx != 8 ||
	    sv8_rfind_s8(&idx, hay_v, ndl, (usz)-1) != S8_CMP_GT_OR_ISEQ ||
	    idx != 8 ||
	    sv8_contain_s8(hay_v, ndl) != S8_CMP_GT_OR_ISEQ ||
	    sv8_starts_with_s8(hay_v, ndl) != S8_CMP_GT_OR_ISEQ) {
		s8x_fail("sv8_*_s8 wrappers", "sv8_s8 search mismatch",
		         (u32)idx, 0);
	}
	s8_set_cstr(&ndl, "baz");
	if (sv8_ends_with_s8(hay_v, ndl) != S8_CMP_GT_OR_ISEQ) {
		s8x_fail("sv8_ends_with_s8", "suffix mismatch", 0, 0);
	}

	/* 3. s8_split* wrappers (query & fill into s8 array) */
	for (i = 0; i < 4; i++) {
		s8_init(&toks[i], tok_b[i], sizeof(tok_b[i]));
	}

	sv8_init(&hay_v, "a;b;c", 5);
	cnt = 0;
	if (s8_split((s8 *)0, &cnt, hay_v, ';') != SV8_OK_OR_NEQ || cnt != 3) {
		s8x_fail("s8_split query", "expected 3", 0, (u32)cnt);
	}
	cnt = 4;
	if (s8_split(toks, &cnt, hay_v, ';') != SV8_OK_OR_NEQ || cnt != 3 ||
	    toks[0].view.data.cstr[0] != 'a' ||
	    toks[2].view.data.cstr[0] != 'c') {
		s8x_fail("s8_split fill", "fill mismatch", 0, (u32)cnt);
	}

	sv8_init(&hay_v, "x::y::z", 7);
	s8_set_cstr(&ndl, "::");
	cnt = 4;
	if (s8_split_s8(toks, &cnt, hay_v, ndl) != SV8_OK_OR_NEQ || cnt != 3 ||
	    s8_split_sv8(toks, &cnt, hay_v, ndl.view) != SV8_OK_OR_NEQ ||
	    s8_split_cstr(toks, &cnt, hay_v, "::") != SV8_OK_OR_NEQ ||
	    toks[1].view.data.cstr[0] != 'y') {
		s8x_fail("s8_split_s8/sv8/cstr", "seq split mismatch",
		         0, (u32)cnt);
	}

	sv8_init(&hay_v, "1,2;3,4", 7);
	s8_set_cstr(&ndl, ",;");
	cnt = 4;
	if (s8_split_any(toks, &cnt, hay_v, ndl) != SV8_OK_OR_NEQ || cnt != 4 ||
	    s8_split_any_sv8(toks, &cnt, hay_v, ndl.view) != SV8_OK_OR_NEQ ||
	    s8_split_any_cstr(toks, &cnt, hay_v, ",;") != SV8_OK_OR_NEQ ||
	    toks[3].view.data.cstr[0] != '4') {
		s8x_fail("s8_split_any*", "any split mismatch", 0, (u32)cnt);
	}
}

static void
test_s8x_stress_and_fuzz(void)
{
	static const c8 pool[] = "abcde01234;:, \t\r\n";
	u32 seed;
	usz iter;

	seed = 0x58E7A202U;

	/* Tier 2 + Tier 3: 2,000-iteration canary-guarded differential fuzzer */
	for (iter = 0; iter < 2000; iter++) {
		u8      mem[192];
		c8      *buf;
		c8      ref[128];
		usz     cap;
		usz     ref_len;
		s8      str;
		usz     step;

		cap = 8 + (usz)(s8x_rng(&seed) % 96U);
		memset(mem, 0xAA, sizeof(mem));
		buf = (c8 *)(mem + 16);

		s8_init(&str, buf, cap);
		ref_len = (usz)(s8x_rng(&seed) % (cap / 2 + 1));
		for (step = 0; step < ref_len; step++) {
			ref[step] = pool[s8x_rng(&seed) % 17U];
		}
		if (ref_len > 0) {
			memcpy(buf, ref, ref_len);
			str.view.len = ref_len;
		}

		for (step = 0; step < 6; step++) {
			u32 op;

			op = s8x_rng(&seed) % 4U;

			if (op == 0) {
				/* Physical s8_trim vs reference trim */
				usz s_idx = 0;
				usz e_idx = ref_len;

				while (s_idx < e_idx &&
				       c8_is_whitespace(ref[s_idx])) {
					s_idx++;
				}
				while (e_idx > s_idx &&
				       c8_is_whitespace(ref[e_idx - 1])) {
					e_idx--;
				}
				if (s8_trim(&str) != S8_OK_OR_NEQ ||
				    str.view.data.str != buf) {
					s8x_fail("s8x fuzz trim",
					         "trim failed or moved ptr",
					         (u32)iter, 0);
				}
				if (e_idx > s_idx) {
					memmove(ref, ref + s_idx,
					        e_idx - s_idx);
				}
				ref_len = e_idx - s_idx;
			} else if (op == 1) {
				/* s8_pad_c8 vs reference */
				usz cnt;

				cnt = (usz)(s8x_rng(&seed) % 6U);
				if (cnt <= (cap - ref_len) / 2) {
					if (s8_pad_c8(&str, '*', cnt) !=
					    S8_OK_OR_NEQ) {
						s8x_fail("s8x fuzz pad_c8",
						         "pad_c8 failed",
						         (u32)iter, (u32)cnt);
					}
					if (cnt > 0) {
						memmove(ref + cnt, ref,
						        ref_len);
						memset(ref, '*', cnt);
						memset(ref + cnt + ref_len,
						       '*', cnt);
						ref_len += cnt * 2;
					}
				}
			} else if (op == 2) {
				/* s8_find_and_remove_cstr vs reference */
				c8  ndl[3];
				usz nlen;
				usz k;

				nlen = 1 + (usz)(s8x_rng(&seed) % 2U);
				for (k = 0; k < nlen; k++) {
					ndl[k] = pool[s8x_rng(&seed) % 10U];
				}
				ndl[nlen] = '\0';

				s8_find_and_remove_cstr((usz *)0, &str,
				                        ndl, 0, 1);
				k = 0;
				while (k + nlen <= ref_len) {
					if (memcmp(ref + k, ndl, nlen) == 0) {
						memmove(ref + k,
						        ref + k + nlen,
						        ref_len - (k + nlen));
						ref_len -= nlen;
					} else {
						k++;
					}
				}
			} else {
				/* S8Tok parity check against s8_split */
				S8Tok tok;
				sv8   piece;
				sv8   splits[104];
				usz   scnt = 104;
				usz   tcnt = 0;

				if (ref_len > 0) {
					sv8_split(splits, &scnt,
					          str.view, ';');
					s8tok_init(&tok, str);
					while (s8tok_parse(&piece, &tok, ';') ==
					       S8_OK_OR_NEQ &&
					       piece.data.cstr != (cstr)0) {
						if (tcnt >= scnt ||
						    piece.len !=
						    splits[tcnt].len ||
						    memcmp(piece.data.cstr,
						           splits[tcnt].data.cstr,
						           piece.len) != 0) {
							s8x_fail("s8x fuzz tok",
							         "S8Tok != sv8_split",
							         (u32)iter,
							         (u32)tcnt);
						}
						tcnt++;
					}
					if (tcnt != scnt) {
						s8x_fail("s8x fuzz tok cnt",
						         "token count mismatch",
						         (u32)tcnt, (u32)scnt);
					}
				}
			}

			if (str.view.len != ref_len ||
			    (ref_len > 0 &&
			     memcmp(buf, ref, ref_len) != 0)) {
				s8x_fail("s8x fuzz state",
				         "buffer diverged from reference",
				         (u32)iter, (u32)step);
			}
		}

		if (!s8x_check_bytes(mem, 0, 16, 0xAA) ||
		    !s8x_check_bytes(mem, 16 + cap, sizeof(mem), 0xAA)) {
			s8x_fail("s8x fuzz canary",
			         "out-of-bounds write detected",
			         (u32)iter, (u32)cap);
		}
	}
}

int
main(void)
{
	test_s8x_remove_and_replace();
	test_s8x_manip();
	test_s8x_tok();
	test_s8x_wrappers();
	test_s8x_stress_and_fuzz();

	printf("[PASS] All s8_extra tests (basic + stress + fuzz) passed.\n");
	return 0;
}

