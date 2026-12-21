#include <stdio.h>
#include <string.h>

/* Include your ctok.h implementation here */
#include "ctok/ctok.h"

static u32 g_total_checks = 0;
static u32 g_total_fails  = 0;
static u32 g_sec_checks   = 0;
static u32 g_sec_fails    = 0;

static void
test_begin_section(cstr name)
{
	g_sec_checks = 0;
	g_sec_fails  = 0;
	printf("=== Running %s ===\n", name);
}

static int
test_end_section(cstr name)
{
	if (g_sec_fails == 0) {
		printf("[PASS] %s (%lu checks passed)\n\n",
		       name, (unsigned long)g_sec_checks);
		return 1;
	}
	printf("[FAIL] %s (%lu/%lu checks failed)\n\n",
	       name, (unsigned long)g_sec_fails, (unsigned long)g_sec_checks);
	return 0;
}

static void
check_int(cstr tag, int got, int exp, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if (got != exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got %d, expected %d\n",
		       tag, detail, got, exp);
	}
}

static void
check_c8(cstr tag, c8 got, c8 exp, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if ((u8)got != (u8)exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got 0x%02X, expected 0x%02X\n",
		       tag, detail, (unsigned int)(u8)got, (unsigned int)(u8)exp);
	}
}

static void
check_ptr(cstr tag, const void *got, const void *exp, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if (got != exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got %p, expected %p\n",
		       tag, detail, got, exp);
	}
}

static void
check_mem(cstr tag, const void *got, const void *exp, usz len, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if (memcmp(got, exp, len) != 0) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): buffer mismatch over %lu bytes\n",
		       tag, detail, (unsigned long)len);
	}
}

/* Independent byte-by-byte C89 reference oracles for Tier 3 Fuzzing */
static int
ref_cis(int kind, c8 ch, int inc_ws)
{
	u8 u;

	u = (u8)ch;
	switch (kind) {
	case 0:  return (u == '0' || u == '1');
	case 1:  return (u >= '0' && u <= '7');
	case 2:  return (u >= '0' && u <= '9');
	case 3:  return ((u >= '0' && u <= '9') ||
	                 (u >= 'a' && u <= 'f') ||
	                 (u >= 'A' && u <= 'F'));
	case 4:  return ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z'));
	case 5:  return ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') ||
	                 (u >= '0' && u <= '9'));
	case 6:  if (inc_ws != 0) {
		         return ((u >= 0x20U && u <= 0x7EU) ||
		                 (u >= 0x09U && u <= 0x0DU));
	         }
	         return (u >= 0x21U && u <= 0x7EU);
	case 7:  return (u >= 'a' && u <= 'z');
	case 8:  return (u >= 'A' && u <= 'Z');
	case 9:  return (u == ' ' || u == '\t');
	case 10: return (u <= 0x1FU || u == 0x7FU);
	case 11: return ((u >= 0x21U && u <= 0x2FU) ||
	                 (u >= 0x3AU && u <= 0x40U) ||
	                 (u >= 0x5BU && u <= 0x60U) ||
	                 (u >= 0x7BU && u <= 0x7EU));
	case 12: return (u == ' ' || (u >= 0x09U && u <= 0x0DU));
	default: return 0;
	}
}

static int
ref_snis_charclass(int kind, cstr str, usz max_len, int inc_ws)
{
	usz i;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	if (str[0] == '\0') {
		return (kind == 10) ? 1 : 0;
	}
	for (i = 0; i < max_len && str[i] != '\0'; i++) {
		if (!ref_cis(kind, str[i], inc_ws)) {
			return 0;
		}
	}
	return 1;
}

static int
ref_snis_radix(int kind, cstr str, usz max_len)
{
	usz len;
	usz i;
	usz digits;
	u8  pfx;
	int u_cnt;
	int l_cnt;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	len = 0;
	while (len < max_len && str[len] != '\0') {
		len++;
	}
	if (len == 0) {
		return 0;
	}
	i = 0;
	if (str[i] == '+' || str[i] == '-') {
		i++;
		if (i >= len) {
			return 0;
		}
	}
	pfx = (kind == 0) ? (u8)'b' :
	      (kind == 1) ? (u8)'o' :
	      (kind == 2) ? (u8)'d' : (u8)'x';
	if (len - i >= 2 && str[i] == '0' &&
	    ((u8)str[i + 1] | 0x20U) == pfx) {
		i += 2;
		if (i >= len) {
			return 0;
		}
	}
	digits = 0;
	while (i < len && ref_cis(kind, str[i], 0)) {
		i++;
		digits++;
	}
	if (digits == 0) {
		return 0;
	}
	u_cnt = 0;
	l_cnt = 0;
	while (i < len) {
		u8 c;

		c = (u8)((u8)str[i] | 0x20U);
		if (c == (u8)'u') {
			if (u_cnt > 0) {
				return 0;
			}
			u_cnt = 1;
			i++;
		} else if (c == (u8)'l') {
			if (l_cnt > 0) {
				return 0;
			}
			l_cnt = 1;
			i++;
			if (i < len && ((u8)str[i] | 0x20U) == (u8)'l') {
				l_cnt = 2;
				i++;
			}
		} else {
			return 0;
		}
	}
	return 1;
}

static int
ref_snis_fp(cstr str, usz max_len)
{
	usz len;
	usz i;
	usz int_d;
	usz frac_d;
	int has_dot;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	len = 0;
	while (len < max_len && str[len] != '\0') {
		len++;
	}
	if (len == 0) {
		return 0;
	}
	i = 0;
	if (str[i] == '+' || str[i] == '-') {
		i++;
		if (i >= len) {
			return 0;
		}
	}
	if (len - i == 3) {
		u8 c0;
		u8 c1;
		u8 c2;

		c0 = (u8)((u8)str[i] | 0x20U);
		c1 = (u8)((u8)str[i + 1] | 0x20U);
		c2 = (u8)((u8)str[i + 2] | 0x20U);
		if ((c0 == 'i' && c1 == 'n' && c2 == 'f') ||
		    (c0 == 'n' && c1 == 'a' && c2 == 'n')) {
			return 1;
		}
	} else if (len - i == 8) {
		if (((u8)str[i] | 0x20U) == 'i' &&
		    ((u8)str[i + 1] | 0x20U) == 'n' &&
		    ((u8)str[i + 2] | 0x20U) == 'f' &&
		    ((u8)str[i + 3] | 0x20U) == 'i' &&
		    ((u8)str[i + 4] | 0x20U) == 'n' &&
		    ((u8)str[i + 5] | 0x20U) == 'i' &&
		    ((u8)str[i + 6] | 0x20U) == 't' &&
		    ((u8)str[i + 7] | 0x20U) == 'y') {
			return 1;
		}
	}
	if (len - i >= 2 && str[i] == '0') {
		u8 p;

		p = (u8)((u8)str[i + 1] | 0x20U);
		if (p == 'b' || p == 'o' || p == 'd' || p == 'x') {
			return 0;
		}
	}
	int_d = 0;
	while (i < len && str[i] >= '0' && str[i] <= '9') {
		i++;
		int_d++;
	}
	if (int_d == 0) {
		return 0;
	}
	has_dot = 0;
	frac_d = 0;
	if (i < len && str[i] == '.') {
		has_dot = 1;
		i++;
		while (i < len && str[i] >= '0' && str[i] <= '9') {
			i++;
			frac_d++;
		}
		if (frac_d == 0) {
			return 0;
		}
	}
	if (i < len && ((u8)str[i] | 0x20U) == 'e') {
		usz exp_d;

		i++;
		if (i < len && (str[i] == '+' || str[i] == '-')) {
			i++;
		}
		exp_d = 0;
		while (i < len && str[i] >= '0' && str[i] <= '9') {
			i++;
			exp_d++;
		}
		if (exp_d == 0) {
			return 0;
		}
	}
	if (i == len) {
		return 1;
	}
	if (i + 1 == len && has_dot != 0 && frac_d > 0) {
		u8 s;

		s = (u8)((u8)str[i] | 0x20U);
		if (s == 'f' || s == 'l') {
			return 1;
		}
	}
	return 0;
}

static int
run_tier1_basic(void)
{
	c8 buf[64];
	c8 *ret;

	test_begin_section("Tier 1: Basic / Intentional Usage");

	/* Single-character predicates & case conversion */
	check_int("cis_bin('1')",      scalar_cis_bin('1'),      1, "basic");
	check_int("cis_bin('2')",      scalar_cis_bin('2'),      0, "basic");
	check_int("cis_oct('7')",      scalar_cis_oct('7'),      1, "basic");
	check_int("cis_oct('8')",      scalar_cis_oct('8'),      0, "basic");
	check_int("cis_num('9')",      scalar_cis_num('9'),      1, "basic");
	check_int("cis_num('a')",      scalar_cis_num('a'),      0, "basic");
	check_int("cis_hex('F')",      scalar_cis_hex('F'),      1, "basic");
	check_int("cis_hex('g')",      scalar_cis_hex('g'),      0, "basic");
	check_int("cis_alpha('Z')",    scalar_cis_alpha('Z'),    1, "basic");
	check_int("cis_alpha('0')",    scalar_cis_alpha('0'),    0, "basic");
	check_int("cis_alphanum('7')", scalar_cis_alphanum('7'), 1, "basic");
	check_int("cis_alphanum('_')", scalar_cis_alphanum('_'), 0, "basic");
	check_int("cis_kbchr('~',0)",  scalar_cis_kbchr('~', 0), 1, "basic");
	check_int("cis_kbchr(' ',0)",  scalar_cis_kbchr(' ', 0), 0, "basic");
	check_int("cis_kbchr(' ',1)",  scalar_cis_kbchr(' ', 1), 1, "basic");
	check_int("cis_lower('m')",    scalar_cis_lower('m'),    1, "basic");
	check_int("cis_upper('M')",    scalar_cis_upper('M'),    1, "basic");
	check_int("cis_blank('\\t')",  scalar_cis_blank('\t'),   1, "basic");
	check_int("cis_blank('\\n')",  scalar_cis_blank('\n'),   0, "basic");
	check_int("cis_ctrl('\\n')",   scalar_cis_ctrl('\n'),    1, "basic");
	check_int("cis_ctrl('A')",     scalar_cis_ctrl('A'),     0, "basic");
	check_int("cis_symbol('%')",   scalar_cis_symbol('%'),   1, "basic");
	check_int("cis_symbol('A')",   scalar_cis_symbol('A'),   0, "basic");
	check_int("cis_space('\\r')",  scalar_cis_space('\r'),   1, "basic");
	check_int("cis_space('x')",    scalar_cis_space('x'),    0, "basic");
	check_c8("cto_lower('Q')",     scalar_cto_lower('Q'),   'q', "basic");
	check_c8("cto_lower('q')",     scalar_cto_lower('q'),   'q', "basic");
	check_c8("cto_upper('q')",     scalar_cto_upper('q'),   'Q', "basic");
	check_c8("cto_upper('Q')",     scalar_cto_upper('Q'),   'Q', "basic");

	/* Whole-string predicates */
	check_int("sis_bin",      scalar_sis_bin("0b101101"),             1, "0b101101");
	check_int("sis_oct",      scalar_sis_oct("0o755"),                1, "0o755");
	check_int("sis_num",      scalar_sis_num("1234567890"),           1, "digits");
	check_int("sis_int",      scalar_sis_int("-0d42ULL"),             1, "-0d42ULL");
	check_int("sis_hex",      scalar_sis_hex("+0xDeadBeef"),          1, "+0xDeadBeef");
	check_int("sis_fp",       scalar_sis_fp("3.14159e-10f"),          1, "3.14159e-10f");
	check_int("sis_alpha",    scalar_sis_alpha("HelloWorld"),         1, "HelloWorld");
	check_int("sis_alphanum", scalar_sis_alphanum("Token123"),        1, "Token123");
	check_int("sis_kbchr(0)", scalar_sis_kbchr("A1!~", 0),            1, "A1!~");
	check_int("sis_kbchr(1)", scalar_sis_kbchr("A1!~ \t\n", 1),       1, "with ws");
	check_int("sis_lower",    scalar_sis_lower("lowercase"),          1, "lowercase");
	check_int("sis_upper",    scalar_sis_upper("UPPERCASE"),          1, "UPPERCASE");
	check_int("sis_blank",    scalar_sis_blank(" \t \t"),             1, "blanks");
	check_int("sis_ctrl",     scalar_sis_ctrl("\x01\x07\x1F\x7F"),    1, "ctrls");
	check_int("sis_symbol",   scalar_sis_symbol("!@#$%^&*()_+-="),    1, "symbols");
	check_int("sis_space",    scalar_sis_space(" \t\n\r\v\f"),        1, "spaces");

	/* Counted string predicates */
	check_int("snis_bin",      scalar_snis_bin("101099", 4),          1, "prefix 4");
	check_int("snis_oct",      scalar_snis_oct("7659", 3),            1, "prefix 3");
	check_int("snis_num",      scalar_snis_num("9876abc", 4),         1, "prefix 4");
	check_int("snis_int",      scalar_snis_int("1234uXYZ", 5),        1, "prefix 5");
	check_int("snis_hex",      scalar_snis_hex("CAFE_ZZ", 4),         1, "prefix 4");
	check_int("snis_fp",       scalar_snis_fp("0.5f_extra", 4),       1, "prefix 4");
	check_int("snis_alpha",    scalar_snis_alpha("AbCd123", 4),       1, "prefix 4");
	check_int("snis_alphanum", scalar_snis_alphanum("Ab12!@#", 4),    1, "prefix 4");
	check_int("snis_kbchr",    scalar_snis_kbchr("Ok! \x01", 3, 0),   1, "prefix 3");
	check_int("snis_lower",    scalar_snis_lower("abcDEF", 3),        1, "prefix 3");
	check_int("snis_upper",    scalar_snis_upper("ABCdef", 3),        1, "prefix 3");
	check_int("snis_blank",    scalar_snis_blank(" \tx", 2),          1, "prefix 2");
	check_int("snis_ctrl",     scalar_snis_ctrl("\x01\x02Z", 2),      1, "prefix 2");
	check_int("snis_symbol",   scalar_snis_symbol("+-*/abc", 4),      1, "prefix 4");
	check_int("snis_space",    scalar_snis_space("\n\t x", 3),        1, "prefix 3");

	/* Cursored string & counted-cursored predicates */
	check_int("sis_binc",      scalar_sis_binc("xx0b101yy", 2, 5),         1, "0b101");
	check_int("sis_octc",      scalar_sis_octc("xx0o77yy", 2, 4),          1, "0o77");
	check_int("sis_numc",      scalar_sis_numc("xx1234yy", 2, 4),          1, "1234");
	check_int("sis_intc",      scalar_sis_intc("xx-99LLyy", 2, 5),         1, "-99LL");
	check_int("sis_hexc",      scalar_sis_hexc("xx0xFFuzyy", 2, 5),        1, "0xFFu");
	check_int("sis_fpc",       scalar_sis_fpc("xx0.5Lyy", 2, 4),           1, "0.5L");
	check_int("sis_alphac",    scalar_sis_alphac("123AbCd456", 3, 4),      1, "AbCd");
	check_int("sis_alphanumc", scalar_sis_alphanumc("!!A1b2!!", 2, 4),     1, "A1b2");
	check_int("sis_kbchrc",    scalar_sis_kbchrc("\x01Hi!\x01", 1, 3, 0),  1, "Hi!");
	check_int("sis_lowerc",    scalar_sis_lowerc("AAabcBB", 2, 3),         1, "abc");
	check_int("sis_upperc",    scalar_sis_upperc("aaABCbb", 2, 3),         1, "ABC");
	check_int("sis_blankc",    scalar_sis_blankc("x \tx", 1, 2),           1, " \\t");
	check_int("sis_ctrlc",     scalar_sis_ctrlc("x\x07\x08x", 1, 2),       1, "ctrl");
	check_int("sis_symbolc",   scalar_sis_symbolc("a+-*b", 1, 3),          1, "+-*");
	check_int("sis_spacec",    scalar_sis_spacec("a\r\n b", 1, 3),         1, "space");

	check_int("snis_binc",      scalar_snis_binc("xx0b101yy", 9, 2, 5),        1, "0b101");
	check_int("snis_octc",      scalar_snis_octc("xx0o77yy", 8, 2, 4),         1, "0o77");
	check_int("snis_numc",      scalar_snis_numc("xx1234yy", 8, 2, 4),         1, "1234");
	check_int("snis_intc",      scalar_snis_intc("xx-99LLyy", 9, 2, 5),        1, "-99LL");
	check_int("snis_hexc",      scalar_snis_hexc("xx0xFFuzyy", 10, 2, 5),      1, "0xFFu");
	check_int("snis_fpc",       scalar_snis_fpc("xx0.5Lyy", 8, 2, 4),          1, "0.5L");
	check_int("snis_alphac",    scalar_snis_alphac("123AbCd456", 10, 3, 4),    1, "AbCd");
	check_int("snis_alphanumc", scalar_snis_alphanumc("!!A1b2!!", 8, 2, 4),    1, "A1b2");
	check_int("snis_kbchrc",    scalar_snis_kbchrc("\x01Hi!\x01", 5, 1, 3, 0), 1, "Hi!");
	check_int("snis_lowerc",    scalar_snis_lowerc("AAabcBB", 7, 2, 3),        1, "abc");
	check_int("snis_upperc",    scalar_snis_upperc("aaABCbb", 7, 2, 3),        1, "ABC");
	check_int("snis_blankc",    scalar_snis_blankc("x \tx", 4, 1, 2),          1, " \\t");
	check_int("snis_ctrlc",     scalar_snis_ctrlc("x\x07\x08x", 4, 1, 2),      1, "ctrl");
	check_int("snis_symbolc",   scalar_snis_symbolc("a+-*b", 5, 1, 3),         1, "+-*");
	check_int("snis_spacec",    scalar_snis_spacec("a\r\n b", 5, 1, 3),        1, "space");

	/* Case mutators (normal, counted, cursored, counted+cursored) */
	strcpy(buf, "Hello, World! 123");
	ret = scalar_sto_lower(buf);
	check_ptr("sto_lower ptr", ret, buf, "returns str");
	check_mem("sto_lower str", buf, "hello, world! 123", 18, "lowered");

	ret = scalar_sto_upper(buf);
	check_ptr("sto_upper ptr", ret, buf, "returns str");
	check_mem("sto_upper str", buf, "HELLO, WORLD! 123", 18, "uppered");

	strcpy(buf, "ABCDEFGH");
	ret = scalar_snto_lower(buf, 4);
	check_ptr("snto_lower ptr", ret, buf, "returns str");
	check_mem("snto_lower str", buf, "abcdEFGH", 9, "first 4");

	ret = scalar_snto_upper(buf, 2);
	check_ptr("snto_upper ptr", ret, buf, "returns str");
	check_mem("snto_upper str", buf, "ABcdEFGH", 9, "first 2");

	strcpy(buf, "xxHELLOyy");
	ret = scalar_sto_lowerc(buf, 2, 5);
	check_ptr("sto_lowerc ptr", ret, buf + 2, "returns str + cursor");
	check_mem("sto_lowerc str", buf, "xxhelloyy", 10, "slice");

	ret = scalar_sto_upperc(buf, 2, 5);
	check_ptr("sto_upperc ptr", ret, buf + 2, "returns str + cursor");
	check_mem("sto_upperc str", buf, "xxHELLOyy", 10, "slice");

	strcpy(buf, "xxHELLOyy");
	ret = scalar_snto_lowerc(buf, 9, 2, 3);
	check_ptr("snto_lowerc ptr", ret, buf + 2, "returns str + cursor");
	check_mem("snto_lowerc str", buf, "xxhelLOyy", 10, "clamped slice");

	ret = scalar_snto_upperc(buf, 9, 2, 3);
	check_ptr("snto_upperc ptr", ret, buf + 2, "returns str + cursor");
	check_mem("snto_upperc str", buf, "xxHELLOyy", 10, "clamped slice");

	return test_end_section("Tier 1: Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	c8  unaligned_buf[128];
	c8 *p;
	usz off;
	int ch;

	test_begin_section("Tier 2: Edge Cases & Stress Tests");

	/* 1. Exhaustive 256-byte single-character validation vs reference */
	for (ch = 0; ch < 256; ch++) {
		c8 c;

		c = (c8)(u8)ch;
		check_int("cis_bin 256",      scalar_cis_bin(c),      ref_cis(0, c, 0),  "256");
		check_int("cis_oct 256",      scalar_cis_oct(c),      ref_cis(1, c, 0),  "256");
		check_int("cis_num 256",      scalar_cis_num(c),      ref_cis(2, c, 0),  "256");
		check_int("cis_hex 256",      scalar_cis_hex(c),      ref_cis(3, c, 0),  "256");
		check_int("cis_alpha 256",    scalar_cis_alpha(c),    ref_cis(4, c, 0),  "256");
		check_int("cis_alphanum 256", scalar_cis_alphanum(c), ref_cis(5, c, 0),  "256");
		check_int("cis_kbchr(0) 256", scalar_cis_kbchr(c, 0), ref_cis(6, c, 0),  "256");
		check_int("cis_kbchr(1) 256", scalar_cis_kbchr(c, 1), ref_cis(6, c, 1),  "256");
		check_int("cis_lower 256",    scalar_cis_lower(c),    ref_cis(7, c, 0),  "256");
		check_int("cis_upper 256",    scalar_cis_upper(c),    ref_cis(8, c, 0),  "256");
		check_int("cis_blank 256",    scalar_cis_blank(c),    ref_cis(9, c, 0),  "256");
		check_int("cis_ctrl 256",     scalar_cis_ctrl(c),     ref_cis(10, c, 0), "256");
		check_int("cis_symbol 256",   scalar_cis_symbol(c),   ref_cis(11, c, 0), "256");
		check_int("cis_space 256",    scalar_cis_space(c),    ref_cis(12, c, 0), "256");
	}

	/* 2. NULL pointers, empty strings "", and max_len == 0 rules */
	check_int("NULL sis_num",      scalar_sis_num((cstr)0),         0, "NULL");
	check_int("NULL sis_ctrl",     scalar_sis_ctrl((cstr)0),        0, "NULL");
	check_int("NULL sis_fp",       scalar_sis_fp((cstr)0),          0, "NULL");
	check_int("NULL snis_ctrl",    scalar_snis_ctrl((cstr)0, 5),    0, "NULL");
	check_ptr("NULL sto_lower",    scalar_sto_lower((c8 *)0),       (void *)0, "NULL");
	check_ptr("NULL sto_upper",    scalar_sto_upper((c8 *)0),       (void *)0, "NULL");

	check_int("empty sis_bin",     scalar_sis_bin(""),              0, "\"\"");
	check_int("empty sis_oct",     scalar_sis_oct(""),              0, "\"\"");
	check_int("empty sis_num",     scalar_sis_num(""),              0, "\"\"");
	check_int("empty sis_int",     scalar_sis_int(""),              0, "\"\"");
	check_int("empty sis_hex",     scalar_sis_hex(""),              0, "\"\"");
	check_int("empty sis_fp",      scalar_sis_fp(""),               0, "\"\"");
	check_int("empty sis_alpha",   scalar_sis_alpha(""),            0, "\"\"");
	check_int("empty sis_alnum",   scalar_sis_alphanum(""),         0, "\"\"");
	check_int("empty sis_kbchr",   scalar_sis_kbchr("", 1),         0, "\"\"");
	check_int("empty sis_lower",   scalar_sis_lower(""),            0, "\"\"");
	check_int("empty sis_upper",   scalar_sis_upper(""),            0, "\"\"");
	check_int("empty sis_blank",   scalar_sis_blank(""),            0, "\"\"");
	check_int("empty sis_symbol",  scalar_sis_symbol(""),           0, "\"\"");
	check_int("empty sis_space",   scalar_sis_space(""),            0, "\"\"");
	check_int("empty sis_ctrl",    scalar_sis_ctrl(""),             1, "\"\" -> NUL is ctrl");

	check_int("max0 snis_ctrl",    scalar_snis_ctrl("", 0),         0, "max_len==0 -> 0");
	check_int("max1 snis_ctrl",    scalar_snis_ctrl("", 1),         1, "max_len==1 on \"\" -> 1");
	check_int("max0 snis_num",     scalar_snis_num("123", 0),       0, "max_len==0");
	check_int("max0 snis_fp",      scalar_snis_fp("1.0", 0),        0, "max_len==0");

	/* 3. Floating-Point edge cases (.5 vs 0.5, 3., 3L, exponents, inf/nan, radix prefixes) */
	check_int("fp 3",              scalar_sis_fp("3"),              1, "plain int valid fp");
	check_int("fp +3",             scalar_sis_fp("+3"),             1, "+3");
	check_int("fp -3",             scalar_sis_fp("-3"),             1, "-3");
	check_int("fp 0.5",            scalar_sis_fp("0.5"),            1, "0.5 passes");
	check_int("fp -0.5f",          scalar_sis_fp("-0.5f"),          1, "-0.5f passes");
	check_int("fp +0.5L",          scalar_sis_fp("+0.5L"),          1, "+0.5L passes");
	check_int("fp .5",             scalar_sis_fp(".5"),             0, ".5 fails (no leading digit)");
	check_int("fp .5f",            scalar_sis_fp(".5f"),            0, ".5f fails");
	check_int("fp -.5",            scalar_sis_fp("-.5"),            0, "-.5 fails");
	check_int("fp .",              scalar_sis_fp("."),              0, ". fails");
	check_int("fp 3.",             scalar_sis_fp("3."),             0, "3. fails (no frac digit)");
	check_int("fp 3.f",            scalar_sis_fp("3.f"),            0, "3.f fails");
	check_int("fp 3L",             scalar_sis_fp("3L"),             0, "3L fails (suffix needs dot)");
	check_int("fp 3f",             scalar_sis_fp("3f"),             0, "3f fails (suffix needs dot)");
	check_int("fp 3e10",           scalar_sis_fp("3e10"),           1, "3e10 passes");
	check_int("fp 3e-10",          scalar_sis_fp("3e-10"),          1, "3e-10 passes");
	check_int("fp 3.14159e10",     scalar_sis_fp("3.14159e10"),     1, "3.14159e10 passes");
	check_int("fp 3.14159e-10",    scalar_sis_fp("3.14159e-10"),    1, "3.14159e-10 passes");
	check_int("fp 3.14e+2F",       scalar_sis_fp("3.14e+2F"),       1, "3.14e+2F passes");
	check_int("fp 3e10f",          scalar_sis_fp("3e10f"),          0, "3e10f fails (no dot)");
	check_int("fp 3e",             scalar_sis_fp("3e"),             0, "3e fails");
	check_int("fp 3e-",            scalar_sis_fp("3e-"),            0, "3e- fails");
	check_int("fp inf",            scalar_sis_fp("inf"),            1, "inf");
	check_int("fp -INF",           scalar_sis_fp("-INF"),           1, "-INF");
	check_int("fp +Infinity",      scalar_sis_fp("+Infinity"),      1, "+Infinity");
	check_int("fp NaN",            scalar_sis_fp("NaN"),            1, "NaN");
	check_int("fp -nan",           scalar_sis_fp("-nan"),           1, "-nan");
	check_int("fp infF",           scalar_sis_fp("infF"),           0, "infF fails");
	check_int("fp 0x10",           scalar_sis_fp("0x10"),           0, "0x10 rejected by fp");
	check_int("fp 0b10",           scalar_sis_fp("0b10"),           0, "0b10 rejected by fp");
	check_int("fp 0o10",           scalar_sis_fp("0o10"),           0, "0o10 rejected by fp");
	check_int("fp 0d10",           scalar_sis_fp("0d10"),           0, "0d10 rejected by fp");

	/* 4. Integer prefixes/suffixes & cross-type rejections */
	check_int("bin +0b101ULL",     scalar_sis_bin("+0b101ULL"),     1, "+0b101ULL");
	check_int("bin -0B01lu",       scalar_sis_bin("-0B01lu"),       1, "-0B01lu");
	check_int("bin 0b",            scalar_sis_bin("0b"),            0, "0b alone fails");
	check_int("bin 0x10",          scalar_sis_bin("0x10"),          0, "0x10 fails bin");
	check_int("oct -0o777u",       scalar_sis_oct("-0o777u"),       1, "-0o777u");
	check_int("oct 0O",            scalar_sis_oct("0O"),            0, "0O alone fails");
	check_int("int +0d12345llu",   scalar_sis_int("+0d12345llu"),   1, "+0d12345llu");
	check_int("int 0x123",         scalar_sis_int("0x123"),         0, "0x123 fails int");
	check_int("int 123uuu",        scalar_sis_int("123uuu"),        0, "duplicate u fails");
	check_int("int 123lll",        scalar_sis_int("123lll"),        0, "triple l fails");
	check_int("int 123ulul",       scalar_sis_int("123ulul"),       0, "ulul fails");
	check_int("num +123",          scalar_sis_num("+123"),          0, "num rejects sign");
	check_int("num 0d123",         scalar_sis_num("0d123"),         0, "num rejects 0d");
	check_int("num 123u",          scalar_sis_num("123u"),          0, "num rejects suffix");
	check_int("hex -0XabcdefULL",  scalar_sis_hex("-0XabcdefULL"),  1, "-0XabcdefULL");
	check_int("hex +",             scalar_sis_hex("+"),             0, "+ alone fails");

	/* 5. Cursor clamping against string NUL and max_len */
	check_int("sis_numc past NUL",      scalar_sis_numc("123\0" "999", 0, 7),      1, "stops at NUL");
	check_int("sis_numc len 0",         scalar_sis_numc("12345", 2, 0),            0, "cursor_len==0 -> 0");
	check_int("snis_numc clamp",        scalar_snis_numc("12345XX", 5, 2, 100),    1, "clamps to max_len");
	check_int("snis_numc cursor>=max",  scalar_snis_numc("12345", 5, 5, 1),        0, "cursor==max_len -> 0");
	check_int("snis_numc cursor>max",   scalar_snis_numc("12345", 5, 99, 1),       0, "cursor>max_len -> 0");
	check_int("snis_numc huge clen",    scalar_snis_numc("12345", 5, 1, (usz)-1),  1, "no usz overflow");

	/* 6. Unaligned SWAR word crossings (offsets 0..15) */
	for (off = 0; off < 16; off++) {
		p = unaligned_buf + off;
		strcpy(p, "AbCdEfGhIjKlMnOpQrStUvWxYz0123456789!@#");
		check_int("unaligned kbchr", scalar_sis_kbchr(p, 0), 1, "unaligned SWAR");
		scalar_sto_lower(p);
		check_mem("unaligned sto_lower", p,
		          "abcdefghijklmnopqrstuvwxyz0123456789!@#", 40, "unaligned SWAR");
		scalar_sto_upper(p);
		check_mem("unaligned sto_upper", p,
		          "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#", 40, "unaligned SWAR");
	}

	return test_end_section("Tier 2: Edge Cases & Stress Tests");
}

static u32 g_rng_state = 0xC70C1234UL;

static u32
rng_next(void)
{
	u32 x;

	x = g_rng_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	g_rng_state = x;
	return x;
}

static void
gen_fuzz_string(c8 *dst, usz cap, u32 mode)
{
	usz len;
	usz i;

	len = (usz)(rng_next() % (cap - 1));
	if (mode == 0) {
		/* Arbitrary bytes including NULs, controls, and 0x80..0xFF */
		for (i = 0; i < len; i++) {
			dst[i] = (c8)(u8)(rng_next() & 0xFFU);
		}
	} else if (mode == 1) {
		/* Printable ASCII + whitespace */
		for (i = 0; i < len; i++) {
			u32 r;

			r = rng_next() % 100U;
			if (r < 95U) {
				dst[i] = (c8)(u8)(0x20U + (rng_next() % 95U));
			} else {
				static const c8 ws[5] = { '\t', '\n', '\r', '\v', '\f' };
				dst[i] = ws[rng_next() % 5U];
			}
		}
	} else {
		/* Numeric / token-like strings with prefixes, signs, dots, exps, suffixes */
		static const c8 tok_chars[] =
			"0123456789abcdefABCDEF+-xXbBoOdD.eEfFlLuUinNaAtTyY_z!";
		for (i = 0; i < len; i++) {
			dst[i] = tok_chars[rng_next() % (sizeof(tok_chars) - 1)];
		}
	}
	dst[len] = '\0';
}

static int
run_tier3_fuzzer(void)
{
	c8  raw_buf[160];
	c8  work_a[160];
	c8  work_b[160];
	u32 iter;

	test_begin_section("Tier 3: PRNG Fuzzer (20,000 Iterations)");

	for (iter = 0; iter < 20000UL; iter++) {
		usz off;
		usz max_len;
		usz cursor;
		usz cursor_len;
		usz eff_len;
		c8 *s;
		c8 *wa;
		c8 *wb;
		int inc_ws;
		int kind;

		off = (usz)(rng_next() & 15U);
		s  = raw_buf + off;
		wa = work_a + off;
		wb = work_b + off;

		gen_fuzz_string(s, 128, iter % 3U);

		max_len    = (usz)(rng_next() % 135U);
		cursor     = (usz)(rng_next() % 135U);
		cursor_len = (usz)(rng_next() % 135U);
		inc_ws     = (int)(rng_next() & 1U);
		kind       = (int)(iter % 13U);

		/* Fuzz all 13 character-class predicates across sis, snis, sisc, snisc */
		{
			int got_sis;
			int exp_sis;
			int got_snis;
			int exp_snis;
			int got_sisc;
			int exp_sisc;
			int got_snisc;
			int exp_snisc;
			usz safe_cur;

			safe_cur = (cursor <= 128) ? cursor : 128;
			exp_sis  = ref_snis_charclass(kind, s, (usz)-1, inc_ws);
			exp_snis = ref_snis_charclass(kind, s, max_len, inc_ws);
			exp_sisc = ref_snis_charclass(kind, s + safe_cur, cursor_len, inc_ws);
			if (safe_cur >= max_len) {
				exp_snisc = 0;
			} else {
				eff_len = max_len - safe_cur;
				if (cursor_len < eff_len) {
					eff_len = cursor_len;
				}
				exp_snisc = ref_snis_charclass(kind, s + safe_cur, eff_len, inc_ws);
			}

			switch (kind) {
			case 0:
				got_sis   = scalar_sis_bin(s);
				got_snis  = scalar_snis_bin(s, max_len);
				got_sisc  = scalar_sis_binc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_binc(s, max_len, safe_cur, cursor_len);
				exp_sis   = ref_snis_radix(0, s, (usz)-1);
				exp_snis  = ref_snis_radix(0, s, max_len);
				exp_sisc  = ref_snis_radix(0, s + safe_cur, cursor_len);
				exp_snisc = (safe_cur >= max_len) ? 0 :
					ref_snis_radix(0, s + safe_cur,
					               (cursor_len < max_len - safe_cur) ? cursor_len : (max_len - safe_cur));
				break;
			case 1:
				got_sis   = scalar_sis_oct(s);
				got_snis  = scalar_snis_oct(s, max_len);
				got_sisc  = scalar_sis_octc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_octc(s, max_len, safe_cur, cursor_len);
				exp_sis   = ref_snis_radix(1, s, (usz)-1);
				exp_snis  = ref_snis_radix(1, s, max_len);
				exp_sisc  = ref_snis_radix(1, s + safe_cur, cursor_len);
				exp_snisc = (safe_cur >= max_len) ? 0 :
					ref_snis_radix(1, s + safe_cur,
					               (cursor_len < max_len - safe_cur) ? cursor_len : (max_len - safe_cur));
				break;
			case 2:
				got_sis   = scalar_sis_num(s);
				got_snis  = scalar_snis_num(s, max_len);
				got_sisc  = scalar_sis_numc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_numc(s, max_len, safe_cur, cursor_len);
				break;
			case 3:
				got_sis   = scalar_sis_hex(s);
				got_snis  = scalar_snis_hex(s, max_len);
				got_sisc  = scalar_sis_hexc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_hexc(s, max_len, safe_cur, cursor_len);
				exp_sis   = ref_snis_radix(3, s, (usz)-1);
				exp_snis  = ref_snis_radix(3, s, max_len);
				exp_sisc  = ref_snis_radix(3, s + safe_cur, cursor_len);
				exp_snisc = (safe_cur >= max_len) ? 0 :
					ref_snis_radix(3, s + safe_cur,
					               (cursor_len < max_len - safe_cur) ? cursor_len : (max_len - safe_cur));
				break;
			case 4:
				got_sis   = scalar_sis_alpha(s);
				got_snis  = scalar_snis_alpha(s, max_len);
				got_sisc  = scalar_sis_alphac(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_alphac(s, max_len, safe_cur, cursor_len);
				break;
			case 5:
				got_sis   = scalar_sis_alphanum(s);
				got_snis  = scalar_snis_alphanum(s, max_len);
				got_sisc  = scalar_sis_alphanumc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_alphanumc(s, max_len, safe_cur, cursor_len);
				break;
			case 6:
				got_sis   = scalar_sis_kbchr(s, inc_ws);
				got_snis  = scalar_snis_kbchr(s, max_len, inc_ws);
				got_sisc  = scalar_sis_kbchrc(s, safe_cur, cursor_len, inc_ws);
				got_snisc = scalar_snis_kbchrc(s, max_len, safe_cur, cursor_len, inc_ws);
				break;
			case 7:
				got_sis   = scalar_sis_lower(s);
				got_snis  = scalar_snis_lower(s, max_len);
				got_sisc  = scalar_sis_lowerc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_lowerc(s, max_len, safe_cur, cursor_len);
				break;
			case 8:
				got_sis   = scalar_sis_upper(s);
				got_snis  = scalar_snis_upper(s, max_len);
				got_sisc  = scalar_sis_upperc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_upperc(s, max_len, safe_cur, cursor_len);
				break;
			case 9:
				got_sis   = scalar_sis_blank(s);
				got_snis  = scalar_snis_blank(s, max_len);
				got_sisc  = scalar_sis_blankc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_blankc(s, max_len, safe_cur, cursor_len);
				break;
			case 10:
				got_sis   = scalar_sis_ctrl(s);
				got_snis  = scalar_snis_ctrl(s, max_len);
				got_sisc  = scalar_sis_ctrlc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_ctrlc(s, max_len, safe_cur, cursor_len);
				break;
			case 11:
				got_sis   = scalar_sis_symbol(s);
				got_snis  = scalar_snis_symbol(s, max_len);
				got_sisc  = scalar_sis_symbolc(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_symbolc(s, max_len, safe_cur, cursor_len);
				break;
			default:
				got_sis   = scalar_sis_space(s);
				got_snis  = scalar_snis_space(s, max_len);
				got_sisc  = scalar_sis_spacec(s, safe_cur, cursor_len);
				got_snisc = scalar_snis_spacec(s, max_len, safe_cur, cursor_len);
				break;
			}

			check_int("fuzz sis",   got_sis,   exp_sis,   "pred");
			check_int("fuzz snis",  got_snis,  exp_snis,  "pred");
			check_int("fuzz sisc",  got_sisc,  exp_sisc,  "pred");
			check_int("fuzz snisc", got_snisc, exp_snisc, "pred");

			/* Fuzz int & fp validators */
			check_int("fuzz sis_int",  scalar_sis_int(s),
			          ref_snis_radix(2, s, (usz)-1), "int");
			check_int("fuzz snis_int", scalar_snis_int(s, max_len),
			          ref_snis_radix(2, s, max_len), "int");
			check_int("fuzz sis_intc", scalar_sis_intc(s, safe_cur, cursor_len),
			          ref_snis_radix(2, s + safe_cur, cursor_len), "intc");
			check_int("fuzz snis_intc", scalar_snis_intc(s, max_len, safe_cur, cursor_len),
			          (safe_cur >= max_len) ? 0 :
			          ref_snis_radix(2, s + safe_cur,
			                         (cursor_len < max_len - safe_cur) ? cursor_len : (max_len - safe_cur)),
			          "intc");

			check_int("fuzz sis_fp",   scalar_sis_fp(s),
			          ref_snis_fp(s, (usz)-1), "fp");
			check_int("fuzz snis_fp",  scalar_snis_fp(s, max_len),
			          ref_snis_fp(s, max_len), "fp");
			check_int("fuzz sis_fpc",  scalar_sis_fpc(s, safe_cur, cursor_len),
			          ref_snis_fp(s + safe_cur, cursor_len), "fpc");
			check_int("fuzz snis_fpc", scalar_snis_fpc(s, max_len, safe_cur, cursor_len),
			          (safe_cur >= max_len) ? 0 :
			          ref_snis_fp(s + safe_cur,
			                      (cursor_len < max_len - safe_cur) ? cursor_len : (max_len - safe_cur)),
			          "fpc");

			/* Fuzz sto_lower / sto_upper & counted/cursored mutators */
			{
				usz i;
				usz lim;

				memcpy(wa, s, 128);
				memcpy(wb, s, 128);
				for (i = 0; i < 128 && wb[i] != '\0'; i++) {
					wb[i] = scalar_cto_lower(wb[i]);
				}
				scalar_sto_lower(wa);
				check_mem("fuzz sto_lower", wa, wb, 128, "mut");

				memcpy(wa, s, 128);
				memcpy(wb, s, 128);
				lim = (max_len < 128) ? max_len : 128;
				for (i = 0; i < lim && wb[i] != '\0'; i++) {
					wb[i] = scalar_cto_upper(wb[i]);
				}
				scalar_snto_upper(wa, lim);
				check_mem("fuzz snto_upper", wa, wb, 128, "mut");

				memcpy(wa, s, 128);
				memcpy(wb, s, 128);
				if (safe_cur < lim) {
					usz span;

					span = lim - safe_cur;
					if (cursor_len < span) {
						span = cursor_len;
					}
					for (i = 0; i < span && wb[safe_cur + i] != '\0'; i++) {
						wb[safe_cur + i] = scalar_cto_lower(wb[safe_cur + i]);
					}
				}
				scalar_snto_lowerc(wa, lim, safe_cur, cursor_len);
				check_mem("fuzz snto_lowerc", wa, wb, 128, "mut");
			}
		}

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	return test_end_section("Tier 3: PRNG Fuzzer (20,000 Iterations)");
}

int
main(void)
{
	int ok1;
	int ok2;
	int ok3;

	ok1 = run_tier1_basic();
	ok2 = run_tier2_stress();
	ok3 = run_tier3_fuzzer();

	printf("========================================\n");
	if (ok1 && ok2 && ok3 && g_total_fails == 0) {
		printf("[PASS] ALL ctok.h TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] ctok.h SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

