#include <stdio.h>
#include <string.h>

/* Include your scalar ctok and standalone avx512bw ctok headers here */
#include "ctok/ctok.h"
#include "ctok/avx512bw/ctok.h"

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
	if ((got != 0) != (exp != 0)) {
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
	if (got != exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got 0x%02X, expected 0x%02X\n",
		       tag, detail, (unsigned int)(u8)got, (unsigned int)(u8)exp);
	}
}

static void
check_mut_str(cstr tag, c8 *ret_got, c8 *base_got, usz exp_off,
              c8 *ret_exp, c8 *base_exp, usz buf_sz, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if ((ret_got == (c8 *)0) != (ret_exp == (c8 *)0)) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): NULL mismatch (got %p, exp %p)\n",
		       tag, detail, (void *)ret_got, (void *)ret_exp);
		return;
	}
	if (ret_got != (c8 *)0 && ret_got != base_got + exp_off) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): bad return ptr %p (expected %p)\n",
		       tag, detail, (void *)ret_got, (void *)(base_got + exp_off));
		return;
	}
	if (memcmp(base_got, base_exp, buf_sz) != 0) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): buffer mismatch (got \"%s\", exp \"%s\")\n",
		       tag, detail, base_got, base_exp);
	}
}

static int
run_tier1_basic(void)
{
	c8 bg[64];
	c8 be[64];

	test_begin_section("Tier 1: AVX-512BW ctok Basic / Intentional Usage (All 83 Functions)");

	/* 1. Single-char functions (15) */
	check_int("cis_bin",      avx512bw_cis_bin('1'),        scalar_cis_bin('1'),        "'1'");
	check_int("cis_oct",      avx512bw_cis_oct('7'),        scalar_cis_oct('7'),        "'7'");
	check_int("cis_num",      avx512bw_cis_num('9'),        scalar_cis_num('9'),        "'9'");
	check_int("cis_hex",      avx512bw_cis_hex('f'),        scalar_cis_hex('f'),        "'f'");
	check_int("cis_alpha",    avx512bw_cis_alpha('Z'),      scalar_cis_alpha('Z'),      "'Z'");
	check_int("cis_alphanum", avx512bw_cis_alphanum('5'),   scalar_cis_alphanum('5'),   "'5'");
	check_int("cis_kbchr0",   avx512bw_cis_kbchr(' ', 0),   scalar_cis_kbchr(' ', 0),   "' ' no ws");
	check_int("cis_kbchr1",   avx512bw_cis_kbchr(' ', 1),   scalar_cis_kbchr(' ', 1),   "' ' ws");
	check_int("cis_lower",    avx512bw_cis_lower('m'),      scalar_cis_lower('m'),      "'m'");
	check_int("cis_upper",    avx512bw_cis_upper('M'),      scalar_cis_upper('M'),      "'M'");
	check_int("cis_blank",    avx512bw_cis_blank('\t'),     scalar_cis_blank('\t'),     "'\\t'");
	check_int("cis_ctrl",     avx512bw_cis_ctrl('\n'),      scalar_cis_ctrl('\n'),      "'\\n'");
	check_int("cis_symbol",   avx512bw_cis_symbol('@'),     scalar_cis_symbol('@'),     "'@'");
	check_int("cis_space",    avx512bw_cis_space('\r'),     scalar_cis_space('\r'),     "'\\r'");
	check_c8("cto_lower",     avx512bw_cto_lower('Q'),      scalar_cto_lower('Q'),      "'Q'");
	check_c8("cto_upper",     avx512bw_cto_upper('q'),      scalar_cto_upper('q'),      "'q'");

	/* 2. Whole-string functions (17) */
	check_int("sis_bin",      avx512bw_sis_bin("-0b101101ULL"),    scalar_sis_bin("-0b101101ULL"),    "bin");
	check_int("sis_oct",      avx512bw_sis_oct("+0o7654321u"),     scalar_sis_oct("+0o7654321u"),     "oct");
	check_int("sis_int",      avx512bw_sis_int("-0d1234567890LL"), scalar_sis_int("-0d1234567890LL"), "int");
	check_int("sis_hex",      avx512bw_sis_hex("0xDEADBEEF1234ul"),scalar_sis_hex("0xDEADBEEF1234ul"),"hex");
	check_int("sis_fp",       avx512bw_sis_fp("-12345.6789e+12f"), scalar_sis_fp("-12345.6789e+12f"), "fp");
	check_int("sis_num",      avx512bw_sis_num("12345678901234567890"), scalar_sis_num("12345678901234567890"), "num");
	check_int("sis_alpha",    avx512bw_sis_alpha("AbCdEfGhIjKlMnOpQrStUvWxYz"), scalar_sis_alpha("AbCdEfGhIjKlMnOpQrStUvWxYz"), "alpha");
	check_int("sis_alphanum", avx512bw_sis_alphanum("Test1234567890XYZ"), scalar_sis_alphanum("Test1234567890XYZ"), "alphanum");
	check_int("sis_kbchr0",   avx512bw_sis_kbchr("Hello_World!123", 0), scalar_sis_kbchr("Hello_World!123", 0), "kbchr0");
	check_int("sis_kbchr1",   avx512bw_sis_kbchr("Hello World!\t\n", 1), scalar_sis_kbchr("Hello World!\t\n", 1), "kbchr1");
	check_int("sis_lower",    avx512bw_sis_lower("abcdefghijklmnopqrstuv"), scalar_sis_lower("abcdefghijklmnopqrstuv"), "lower");
	check_int("sis_upper",    avx512bw_sis_upper("ABCDEFGHIJKLMNOPQRSTUV"), scalar_sis_upper("ABCDEFGHIJKLMNOPQRSTUV"), "upper");
	check_int("sis_blank",    avx512bw_sis_blank(" \t \t \t \t \t \t \t \t "), scalar_sis_blank(" \t \t \t \t \t \t \t \t "), "blank");
	check_int("sis_ctrl",     avx512bw_sis_ctrl("\x01\x02\x07\x0A\x1F\x7F"), scalar_sis_ctrl("\x01\x02\x07\x0A\x1F\x7F"), "ctrl");
	check_int("sis_symbol",   avx512bw_sis_symbol("!@#$%^&*()_+-=[]{};':\",./<>?"), scalar_sis_symbol("!@#$%^&*()_+-=[]{};':\",./<>?"), "symbol");
	check_int("sis_space",    avx512bw_sis_space(" \t\n\r\v\f \t\n\r\v\f"), scalar_sis_space(" \t\n\r\v\f \t\n\r\v\f"), "space");

	memset(bg, 0xAA, 64); memset(be, 0xAA, 64);
	strcpy(bg, "HeLLo_WoRLd_1234567890!"); strcpy(be, bg);
	check_mut_str("sto_lower", avx512bw_sto_lower(bg), bg, 0, scalar_sto_lower(be), be, 64, "sto_lower");

	memset(bg, 0xAA, 64); memset(be, 0xAA, 64);
	strcpy(bg, "HeLLo_WoRLd_1234567890!"); strcpy(be, bg);
	check_mut_str("sto_upper", avx512bw_sto_upper(bg), bg, 0, scalar_sto_upper(be), be, 64, "sto_upper");

	/* 3. Counted string functions (17) */
	check_int("snis_bin",      avx512bw_snis_bin("0b1010999", 6),       scalar_snis_bin("0b1010999", 6),       "snis_bin");
	check_int("snis_oct",      avx512bw_snis_oct("0o777999", 5),        scalar_snis_oct("0o777999", 5),        "snis_oct");
	check_int("snis_int",      avx512bw_snis_int("-12345abc", 6),       scalar_snis_int("-12345abc", 6),       "snis_int");
	check_int("snis_hex",      avx512bw_snis_hex("0xCAFEzz", 6),        scalar_snis_hex("0xCAFEzz", 6),        "snis_hex");
	check_int("snis_fp",       avx512bw_snis_fp("3.14159zz", 7),        scalar_snis_fp("3.14159zz", 7),        "snis_fp");
	check_int("snis_num",      avx512bw_snis_num("123456789012345678XX", 18), scalar_snis_num("123456789012345678XX", 18), "snis_num");
	check_int("snis_alpha",    avx512bw_snis_alpha("abcdefghijklmno123", 15), scalar_snis_alpha("abcdefghijklmno123", 15), "snis_alpha");
	check_int("snis_alphanum", avx512bw_snis_alphanum("abc123XYZ78901234!", 17), scalar_snis_alphanum("abc123XYZ78901234!", 17), "snis_alphanum");
	check_int("snis_kbchr0",   avx512bw_snis_kbchr("abc def", 3, 0),    scalar_snis_kbchr("abc def", 3, 0),    "snis_kbchr0");
	check_int("snis_kbchr1",   avx512bw_snis_kbchr("abc def\x01", 7, 1),scalar_snis_kbchr("abc def\x01", 7, 1),"snis_kbchr1");
	check_int("snis_lower",    avx512bw_snis_lower("abcdefGHI", 6),     scalar_snis_lower("abcdefGHI", 6),     "snis_lower");
	check_int("snis_upper",    avx512bw_snis_upper("ABCDEFghi", 6),     scalar_snis_upper("ABCDEFghi", 6),     "snis_upper");
	check_int("snis_blank",    avx512bw_snis_blank(" \t\n", 2),         scalar_snis_blank(" \t\n", 2),         "snis_blank");
	check_int("snis_ctrl",     avx512bw_snis_ctrl("\x01\x02" "A", 2),   scalar_snis_ctrl("\x01\x02" "A", 2),   "snis_ctrl");
	check_int("snis_symbol",   avx512bw_snis_symbol("!@#abc", 3),       scalar_snis_symbol("!@#abc", 3),       "snis_symbol");
	check_int("snis_space",    avx512bw_snis_space(" \t\n\rA", 4),      scalar_snis_space(" \t\n\rA", 4),      "snis_space");

	memset(bg, 0xBB, 64); memset(be, 0xBB, 64);
	strcpy(bg, "ABCDEFGHIJKLMNOPQRST"); strcpy(be, bg);
	check_mut_str("snto_lower", avx512bw_snto_lower(bg, 17), bg, 0, scalar_snto_lower(be, 17), be, 64, "snto_lower");

	memset(bg, 0xBB, 64); memset(be, 0xBB, 64);
	strcpy(bg, "abcdefghijklmnopqrst"); strcpy(be, bg);
	check_mut_str("snto_upper", avx512bw_snto_upper(bg, 17), bg, 0, scalar_snto_upper(be, 17), be, 64, "snto_upper");

	/* 4. Cursored string functions (17) */
	check_int("sis_binc",      avx512bw_sis_binc("xx0b1010yy", 2, 6),       scalar_sis_binc("xx0b1010yy", 2, 6),       "sis_binc");
	check_int("sis_octc",      avx512bw_sis_octc("xx0o7654yy", 2, 6),       scalar_sis_octc("xx0o7654yy", 2, 6),       "sis_octc");
	check_int("sis_intc",      avx512bw_sis_intc("xx-12345yy", 2, 6),       scalar_sis_intc("xx-12345yy", 2, 6),       "sis_intc");
	check_int("sis_hexc",      avx512bw_sis_hexc("xx0xBEEFyy", 2, 6),       scalar_sis_hexc("xx0xBEEFyy", 2, 6),       "sis_hexc");
	check_int("sis_fpc",       avx512bw_sis_fpc("xx12.34fyy", 2, 6),        scalar_sis_fpc("xx12.34fyy", 2, 6),        "sis_fpc");
	check_int("sis_numc",      avx512bw_sis_numc("xx123456yy", 2, 6),       scalar_sis_numc("xx123456yy", 2, 6),       "sis_numc");
	check_int("sis_alphac",    avx512bw_sis_alphac("11abcdef22", 2, 6),     scalar_sis_alphac("11abcdef22", 2, 6),     "sis_alphac");
	check_int("sis_alphanumc", avx512bw_sis_alphanumc("!!abc123!!", 2, 6),  scalar_sis_alphanumc("!!abc123!!", 2, 6),  "sis_alphanumc");
	check_int("sis_kbchrc",    avx512bw_sis_kbchrc("\x01" "a b\x01", 1, 3, 1), scalar_sis_kbchrc("\x01" "a b\x01", 1, 3, 1), "sis_kbchrc");
	check_int("sis_lowerc",    avx512bw_sis_lowerc("AAabcdefBB", 2, 6),     scalar_sis_lowerc("AAabcdefBB", 2, 6),     "sis_lowerc");
	check_int("sis_upperc",    avx512bw_sis_upperc("aaABCDEFbb", 2, 6),     scalar_sis_upperc("aaABCDEFbb", 2, 6),     "sis_upperc");
	check_int("sis_blankc",    avx512bw_sis_blankc("aa \t \tbb", 2, 4),     scalar_sis_blankc("aa \t \tbb", 2, 4),     "sis_blankc");
	check_int("sis_ctrlc",     avx512bw_sis_ctrlc("aa\x01\x02" "bb", 2, 2), scalar_sis_ctrlc("aa\x01\x02" "bb", 2, 2), "sis_ctrlc");
	check_int("sis_symbolc",   avx512bw_sis_symbolc("aa!@#$bb", 2, 4),     scalar_sis_symbolc("aa!@#$bb", 2, 4),     "sis_symbolc");
	check_int("sis_spacec",    avx512bw_sis_spacec("aa \t\n\rbb", 2, 4),   scalar_sis_spacec("aa \t\n\rbb", 2, 4),   "sis_spacec");

	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	strcpy(bg, "XXABCDEFGHIJKLMNOPQRSTYY"); strcpy(be, bg);
	check_mut_str("sto_lowerc", avx512bw_sto_lowerc(bg, 2, 20), bg, 2, scalar_sto_lowerc(be, 2, 20), be, 64, "sto_lowerc");

	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	strcpy(bg, "xxabcdefghijklmnopqrstyy"); strcpy(be, bg);
	check_mut_str("sto_upperc", avx512bw_sto_upperc(bg, 2, 20), bg, 2, scalar_sto_upperc(be, 2, 20), be, 64, "sto_upperc");

	/* 5. Counted + cursored string functions (17) */
	check_int("snis_binc",      avx512bw_snis_binc("xx0b1010yy", 8, 2, 10),      scalar_snis_binc("xx0b1010yy", 8, 2, 10),      "snis_binc");
	check_int("snis_octc",      avx512bw_snis_octc("xx0o7654yy", 8, 2, 10),      scalar_snis_octc("xx0o7654yy", 8, 2, 10),      "snis_octc");
	check_int("snis_intc",      avx512bw_snis_intc("xx-12345yy", 8, 2, 10),      scalar_snis_intc("xx-12345yy", 8, 2, 10),      "snis_intc");
	check_int("snis_hexc",      avx512bw_snis_hexc("xx0xBEEFyy", 8, 2, 10),      scalar_snis_hexc("xx0xBEEFyy", 8, 2, 10),      "snis_hexc");
	check_int("snis_fpc",       avx512bw_snis_fpc("xx12.34fyy", 8, 2, 10),       scalar_snis_fpc("xx12.34fyy", 8, 2, 10),       "snis_fpc");
	check_int("snis_numc",      avx512bw_snis_numc("xx123456yy", 8, 2, 10),      scalar_snis_numc("xx123456yy", 8, 2, 10),      "snis_numc");
	check_int("snis_alphac", avx512bw_snis_alphac("11abcdef22", 8, 2, 10), scalar_snis_alphac("11abcdef22", 8, 2, 10), "snis_alphac");
	check_int("snis_alphanumc", avx512bw_snis_alphanumc("!!abc123!!", 8, 2, 10), scalar_snis_alphanumc("!!abc123!!", 8, 2, 10), "snis_alphanumc");
	check_int("snis_kbchrc", avx512bw_snis_kbchrc("\x01" "a b\x01", 4, 1, 10, 1), scalar_snis_kbchrc("\x01" "a b\x01", 4, 1, 10, 1), "snis_kbchrc");
	check_int("snis_lowerc", avx512bw_snis_lowerc("AAabcdefBB", 8, 2, 10), scalar_snis_lowerc("AAabcdefBB", 8, 2, 10), "snis_lowerc");
	check_int("snis_upperc", avx512bw_snis_upperc("aaABCDEFbb", 8, 2, 10), scalar_snis_upperc("aaABCDEFbb", 8, 2, 10), "snis_upperc");
	check_int("snis_blankc", avx512bw_snis_blankc("aa \t \tbb", 6, 2, 10), scalar_snis_blankc("aa \t \tbb", 6, 2, 10), "snis_blankc");
	check_int("snis_ctrlc", avx512bw_snis_ctrlc("aa\x01\x02" "bb", 4, 2, 10),scalar_snis_ctrlc("aa\x01\x02" "bb", 4, 2, 10),"snis_ctrlc");
	check_int("snis_symbolc", avx512bw_snis_symbolc("aa!@#$bb", 6, 2, 10), scalar_snis_symbolc("aa!@#$bb", 6, 2, 10), "snis_symbolc");
	check_int("snis_spacec", avx512bw_snis_spacec("aa \t\n\rbb", 6, 2, 10), scalar_snis_spacec("aa \t\n\rbb", 6, 2, 10), "snis_spacec");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	strcpy(bg, "XXABCDEFGHIJKLMNOPQRSTYY"); strcpy(be, bg);
	check_mut_str("snto_lowerc", avx512bw_snto_lowerc(bg, 22, 2, 30), bg, 2, scalar_snto_lowerc(be, 22, 2, 30), be, 64, "snto_lowerc");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	strcpy(bg, "xxabcdefghijklmnopqrstyy"); strcpy(be, bg);
	check_mut_str("snto_upperc", avx512bw_snto_upperc(bg, 22, 2, 30), bg, 2, scalar_snto_upperc(be, 22, 2, 30), be, 64, "snto_upperc");
	return test_end_section("Tier 1: AVX-512BW ctok Basic / Intentional Usage (All 83 Functions)");
}

static int
run_tier2_stress(void)
{
	u32 code;
	usz off;
	usz len;
	usz i;
	c8  buf[256];
	c8  bg[256];
	c8  be[256];

	test_begin_section("Tier 2: AVX-512BW ctok 0..255 Exhaustive, Native __mmask64 & Grammar Stress");

	/* 1. Exhaustive 0..255 single-character check across all 15 cis and cto functions */
	for (code = 0; code <= 255U; code++) {
		c8 ch;

		ch = (c8)code;
		check_int("256 cis_bin",      avx512bw_cis_bin(ch),      scalar_cis_bin(ch),      "0..255");
		check_int("256 cis_oct",      avx512bw_cis_oct(ch),      scalar_cis_oct(ch),      "0..255");
		check_int("256 cis_num",      avx512bw_cis_num(ch),      scalar_cis_num(ch),      "0..255");
		check_int("256 cis_hex",      avx512bw_cis_hex(ch),      scalar_cis_hex(ch),      "0..255");
		check_int("256 cis_alpha",    avx512bw_cis_alpha(ch),    scalar_cis_alpha(ch),    "0..255");
		check_int("256 cis_alphanum", avx512bw_cis_alphanum(ch), scalar_cis_alphanum(ch), "0..255");
		check_int("256 cis_kbchr0",   avx512bw_cis_kbchr(ch, 0), scalar_cis_kbchr(ch, 0), "0..255");
		check_int("256 cis_kbchr1",   avx512bw_cis_kbchr(ch, 1), scalar_cis_kbchr(ch, 1), "0..255");
		check_int("256 cis_lower",    avx512bw_cis_lower(ch),    scalar_cis_lower(ch),    "0..255");
		check_int("256 cis_upper",    avx512bw_cis_upper(ch),    scalar_cis_upper(ch),    "0..255");
		check_int("256 cis_blank",    avx512bw_cis_blank(ch),    scalar_cis_blank(ch),    "0..255");
		check_int("256 cis_ctrl",     avx512bw_cis_ctrl(ch),     scalar_cis_ctrl(ch),     "0..255");
		check_int("256 cis_symbol",   avx512bw_cis_symbol(ch),   scalar_cis_symbol(ch),   "0..255");
		check_int("256 cis_space",    avx512bw_cis_space(ch),    scalar_cis_space(ch),    "0..255");
		check_c8("256 cto_lower",     avx512bw_cto_lower(ch),    scalar_cto_lower(ch),    "0..255");
		check_c8("256 cto_upper",     avx512bw_cto_upper(ch),    scalar_cto_upper(ch),    "0..255");
	}

	/* 2. Empty string & zero-length empty_res behavior */
	check_int("empty sis_ctrl",    avx512bw_sis_ctrl(""),        scalar_sis_ctrl(""),        "empty -> 1");
	check_int("empty snis_ctrl",   avx512bw_snis_ctrl("", 5),    scalar_snis_ctrl("", 5),    "empty -> 1");
	check_int("zerolen snis_ctrl", avx512bw_snis_ctrl("abc", 0), scalar_snis_ctrl("abc", 0), "max_len 0 -> 0");
	check_int("empty sis_alpha",   avx512bw_sis_alpha(""),       scalar_sis_alpha(""),       "empty -> 0");
	check_int("empty sis_space",   avx512bw_sis_space(""),       scalar_sis_space(""),       "empty -> 0");

	/* 3. Alignment (0..63) x Length (0..136) sweep across native __mmask64 ZMM loops */
	for (off = 0; off < 64; off += 2) {
		for (len = 0; len <= 136; len += 4) {
			c8 *s;

			s = buf + off;

			/* Digits */
			for (i = 0; i < len; i++) {
				s[i] = (c8)('0' + (i % 10U));
			}
			s[len] = '\0';
			check_int("aln sis_num",  avx512bw_sis_num(s),       scalar_sis_num(s),       "0..136");
			check_int("aln snis_num", avx512bw_snis_num(s, len), scalar_snis_num(s, len), "0..136");

			/* Mixed alpha + _mm512_mask_mov_epi8 case folding */
			for (i = 0; i < len; i++) {
				s[i] = (c8)(((i & 1U) ? 'A' : 'a') + (i % 26U));
			}
			s[len] = '\0';
			check_int("aln sis_alpha", avx512bw_sis_alpha(s), scalar_sis_alpha(s), "0..136");

			memset(bg, 0xEE, 256); memset(be, 0xEE, 256);
			memcpy(bg + off, s, len + 1);
			memcpy(be + off, s, len + 1);
			check_mut_str("aln sto_lower", avx512bw_sto_lower(bg + off), bg, off,
			              scalar_sto_lower(be + off), be, 256, "0..136");

			memset(bg, 0xEE, 256); memset(be, 0xEE, 256);
			memcpy(bg + off, s, len + 1);
			memcpy(be + off, s, len + 1);
			check_mut_str("aln sto_upper", avx512bw_sto_upper(bg + off), bg, off,
			              scalar_sto_upper(be + off), be, 256, "0..136");

			/* Hex */
			for (i = 0; i < len; i++) {
				static const c8 hex_tbl[22] = "0123456789abcdefABCDEF";
				s[i] = hex_tbl[i % 22U];
			}
			s[len] = '\0';
			check_int("aln sis_hex", avx512bw_sis_hex(s), scalar_sis_hex(s), "0..136");

			/* Symbols */
			for (i = 0; i < len; i++) {
				static const c8 sym_tbl[16] = "!@#$%^&*()-_=+[]";
				s[i] = sym_tbl[i & 15U];
			}
			s[len] = '\0';
			check_int("aln sis_symbol", avx512bw_sis_symbol(s), scalar_sis_symbol(s), "0..136");

			/* Space */
			for (i = 0; i < len; i++) {
				static const c8 sp_tbl[6] = { ' ', '\t', '\n', '\r', '\v', '\f' };
				s[i] = sp_tbl[i % 6U];
			}
			s[len] = '\0';
			check_int("aln sis_space", avx512bw_sis_space(s), scalar_sis_space(s), "0..136");
		}
	}

	/* 4. Single-byte boundary corruptions across ZMM lanes 0..65 */
	for (i = 0; i <= 65; i++) {
		memset(buf, 'A', 68); buf[68] = '\0'; buf[i] = '@';
		check_int("bound upper '@'", avx512bw_sis_upper(buf), scalar_sis_upper(buf), "'A'-1");

		memset(buf, 'A', 68); buf[68] = '\0'; buf[i] = '[';
		check_int("bound upper '['", avx512bw_sis_upper(buf), scalar_sis_upper(buf), "'Z'+1");

		memset(buf, 'a', 68); buf[68] = '\0'; buf[i] = '`';
		check_int("bound lower '`'", avx512bw_sis_lower(buf), scalar_sis_lower(buf), "'a'-1");

		memset(buf, 'a', 68); buf[68] = '\0'; buf[i] = '{';
		check_int("bound lower '{'", avx512bw_sis_lower(buf), scalar_sis_lower(buf), "'z'+1");

		memset(buf, '0', 68); buf[68] = '\0'; buf[i] = '/';
		check_int("bound num '/'", avx512bw_sis_num(buf), scalar_sis_num(buf), "'0'-1");

		memset(buf, '0', 68); buf[68] = '\0'; buf[i] = ':';
		check_int("bound num ':'", avx512bw_sis_num(buf), scalar_sis_num(buf), "'9'+1");
	}

	/* 5. Radix integer & FP grammar edge cases */
	{
		static const cstr grammar_cases[24] = {
			"", "+", "-", "0b", "0x", "0o", "0d",
			"0b101u", "0b101ll", "0b101ull", "0b101llu", "0b101uu", "0b101lll",
			"inf", "-INF", "+Infinity", "nan", "-NaN",
			".5", "5.", "0.5", "0.5f", "5f", "1.25e-10L"
		};

		for (i = 0; i < 24; i++) {
			check_int("gram sis_bin", avx512bw_sis_bin(grammar_cases[i]), scalar_sis_bin(grammar_cases[i]), grammar_cases[i]);
			check_int("gram sis_oct", avx512bw_sis_oct(grammar_cases[i]), scalar_sis_oct(grammar_cases[i]), grammar_cases[i]);
			check_int("gram sis_int", avx512bw_sis_int(grammar_cases[i]), scalar_sis_int(grammar_cases[i]), grammar_cases[i]);
			check_int("gram sis_hex", avx512bw_sis_hex(grammar_cases[i]), scalar_sis_hex(grammar_cases[i]), grammar_cases[i]);
			check_int("gram sis_fp",  avx512bw_sis_fp(grammar_cases[i]),  scalar_sis_fp(grammar_cases[i]),  grammar_cases[i]);
		}
	}

	return test_end_section("Tier 2: AVX-512BW ctok 0..255 Exhaustive, Native __mmask64 & Grammar Stress");
}

static u32 g_rng_state = 0xC70C0513UL;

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
gen_ctok_str(c8 *buf, usz cap)
{
	u32 mode;
	usz len;
	usz i;

	mode = rng_next() % 12U;
	len = (usz)(rng_next() % (u32)(cap - 8U));

	if (mode == 0) {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)('0' + (rng_next() % 10U));
		}
	} else if (mode == 1) {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)(((rng_next() & 1U) ? 'A' : 'a') + (rng_next() % 26U));
		}
	} else if (mode == 2) {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)('a' + (rng_next() % 26U));
		}
	} else if (mode == 3) {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)('A' + (rng_next() % 26U));
		}
	} else if (mode == 4) {
		static const c8 hex_tbl[22] = "0123456789abcdefABCDEF";
		for (i = 0; i < len; i++) {
			buf[i] = hex_tbl[rng_next() % 22U];
		}
	} else if (mode == 5) {
		static const c8 sp_tbl[6] = { ' ', '\t', '\n', '\r', '\v', '\f' };
		for (i = 0; i < len; i++) {
			buf[i] = sp_tbl[rng_next() % 6U];
		}
	} else if (mode == 6) {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)(0x21U + (rng_next() % 94U));
		}
	} else if (mode == 7) {
		for (i = 0; i < len; i++) {
			u32 r;
			r = rng_next() % 33U;
			buf[i] = (r == 32U) ? (c8)0x7F : (c8)(1U + r % 31U);
		}
	} else if (mode == 8) {
		usz pos;
		u32 pfx;
		static const c8 pfx_c[4] = { 'b', 'o', 'd', 'x' };
		static const c8 sfx_t[6][4] = { "", "u", "l", "ll", "ul", "ull" };
		pos = 0;
		if ((rng_next() & 1U) != 0) {
			buf[pos++] = (rng_next() & 1U) ? '-' : '+';
		}
		pfx = rng_next() % 5U;
		if (pfx < 4U) {
			buf[pos++] = '0';
			buf[pos++] = pfx_c[pfx];
		}
		for (i = 0; i < len && pos + 5 < cap; i++) {
			static const c8 hex_tbl[22] = "0123456789abcdefABCDEF";
			buf[pos++] = hex_tbl[rng_next() % 22U];
		}
		strcpy(buf + pos, sfx_t[rng_next() % 6U]);
		return;
	} else if (mode == 9) {
		usz pos;
		pos = 0;
		if ((rng_next() & 1U) != 0) {
			buf[pos++] = (rng_next() & 1U) ? '-' : '+';
		}
		for (i = 0; i < (len % 20U) + 1U && pos + 10 < cap; i++) {
			buf[pos++] = (c8)('0' + (rng_next() % 10U));
		}
		if ((rng_next() & 1U) != 0) {
			buf[pos++] = '.';
			for (i = 0; i < (len % 18U) + 1U && pos + 8 < cap; i++) {
				buf[pos++] = (c8)('0' + (rng_next() % 10U));
			}
		}
		if ((rng_next() & 1U) != 0) {
			buf[pos++] = (rng_next() & 1U) ? 'e' : 'E';
			if ((rng_next() & 1U) != 0) {
				buf[pos++] = (rng_next() & 1U) ? '-' : '+';
			}
			buf[pos++] = (c8)('0' + (rng_next() % 10U));
		}
		if ((rng_next() % 3U) == 0) {
			buf[pos++] = (rng_next() & 1U) ? 'f' : 'L';
		}
		buf[pos] = '\0';
		return;
	} else {
		for (i = 0; i < len; i++) {
			buf[i] = (c8)(1U + (rng_next() % 255U));
		}
	}

	if (len > 0 && (rng_next() & 3U) == 0) {
		buf[rng_next() % len] = (c8)(1U + (rng_next() % 255U));
	}
	buf[len] = '\0';
}

static int
run_tier3_fuzzer(void)
{
	c8  raw[256];
	c8  bg[256];
	c8  be[256];
	u32 iter;

	test_begin_section("Tier 3: AVX-512BW ctok PRNG Fuzzer (20,000 Iterations)");

	for (iter = 0; iter < 20000UL; iter++) {
		usz off;
		usz slen;
		usz max_len;
		usz cursor;
		usz cursor_len;
		c8 *s;

		off = (usz)(rng_next() & 63U);
		s = raw + off;
		gen_ctok_str(s, 170);
		slen = strlen(s);

		max_len = (usz)(rng_next() % (u32)(slen + 10U));
		cursor = (slen > 0) ? (usz)(rng_next() % (u32)(slen + 4U)) : 0;
		cursor_len = (usz)(rng_next() % (u32)(slen + 8U));

		/* Group 2: Whole string (17) */
		check_int("fuzz sis_bin",      avx512bw_sis_bin(s),         scalar_sis_bin(s),         "rand");
		check_int("fuzz sis_oct",      avx512bw_sis_oct(s),         scalar_sis_oct(s),         "rand");
		check_int("fuzz sis_int",      avx512bw_sis_int(s),         scalar_sis_int(s),         "rand");
		check_int("fuzz sis_hex",      avx512bw_sis_hex(s),         scalar_sis_hex(s),         "rand");
		check_int("fuzz sis_fp",       avx512bw_sis_fp(s),          scalar_sis_fp(s),          "rand");
		check_int("fuzz sis_num",      avx512bw_sis_num(s),         scalar_sis_num(s),         "rand");
		check_int("fuzz sis_alpha",    avx512bw_sis_alpha(s),       scalar_sis_alpha(s),       "rand");
		check_int("fuzz sis_alphanum", avx512bw_sis_alphanum(s),    scalar_sis_alphanum(s),    "rand");
		check_int("fuzz sis_kbchr0",   avx512bw_sis_kbchr(s, 0),    scalar_sis_kbchr(s, 0),    "rand");
		check_int("fuzz sis_kbchr1",   avx512bw_sis_kbchr(s, 1),    scalar_sis_kbchr(s, 1),    "rand");
		check_int("fuzz sis_lower",    avx512bw_sis_lower(s),       scalar_sis_lower(s),       "rand");
		check_int("fuzz sis_upper",    avx512bw_sis_upper(s),       scalar_sis_upper(s),       "rand");
		check_int("fuzz sis_blank",    avx512bw_sis_blank(s),       scalar_sis_blank(s),       "rand");
		check_int("fuzz sis_ctrl",     avx512bw_sis_ctrl(s),        scalar_sis_ctrl(s),        "rand");
		check_int("fuzz sis_symbol",   avx512bw_sis_symbol(s),      scalar_sis_symbol(s),      "rand");
		check_int("fuzz sis_space",    avx512bw_sis_space(s),       scalar_sis_space(s),       "rand");

		memset(bg, 0xA5, 256); memset(be, 0xA5, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz sto_lower", avx512bw_sto_lower(bg + off), bg, off, scalar_sto_lower(be + off), be, 256, "rand");

		memset(bg, 0xA5, 256); memset(be, 0xA5, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz sto_upper", avx512bw_sto_upper(bg + off), bg, off, scalar_sto_upper(be + off), be, 256, "rand");

		/* Group 3: Counted string (17) */
		check_int("fuzz snis_bin",      avx512bw_snis_bin(s, max_len),      scalar_snis_bin(s, max_len),      "rand");
		check_int("fuzz snis_oct",      avx512bw_snis_oct(s, max_len),      scalar_snis_oct(s, max_len),      "rand");
		check_int("fuzz snis_int",      avx512bw_snis_int(s, max_len),      scalar_snis_int(s, max_len),      "rand");
		check_int("fuzz snis_hex",      avx512bw_snis_hex(s, max_len),      scalar_snis_hex(s, max_len),      "rand");
		check_int("fuzz snis_fp",       avx512bw_snis_fp(s, max_len),       scalar_snis_fp(s, max_len),       "rand");
		check_int("fuzz snis_num",      avx512bw_snis_num(s, max_len),      scalar_snis_num(s, max_len),      "rand");
		check_int("fuzz snis_alpha",    avx512bw_snis_alpha(s, max_len),    scalar_snis_alpha(s, max_len),    "rand");
		check_int("fuzz snis_alphanum", avx512bw_snis_alphanum(s, max_len), scalar_snis_alphanum(s, max_len), "rand");
		check_int("fuzz snis_kbchr0",   avx512bw_snis_kbchr(s, max_len, 0), scalar_snis_kbchr(s, max_len, 0), "rand");
		check_int("fuzz snis_kbchr1",   avx512bw_snis_kbchr(s, max_len, 1), scalar_snis_kbchr(s, max_len, 1), "rand");
		check_int("fuzz snis_lower",    avx512bw_snis_lower(s, max_len),    scalar_snis_lower(s, max_len),    "rand");
		check_int("fuzz snis_upper",    avx512bw_snis_upper(s, max_len),    scalar_snis_upper(s, max_len),    "rand");
		check_int("fuzz snis_blank",    avx512bw_snis_blank(s, max_len),    scalar_snis_blank(s, max_len),    "rand");
		check_int("fuzz snis_ctrl",     avx512bw_snis_ctrl(s, max_len),     scalar_snis_ctrl(s, max_len),     "rand");
		check_int("fuzz snis_symbol",   avx512bw_snis_symbol(s, max_len),   scalar_snis_symbol(s, max_len),   "rand");
		check_int("fuzz snis_space",    avx512bw_snis_space(s, max_len),    scalar_snis_space(s, max_len),    "rand");

		memset(bg, 0x5A, 256); memset(be, 0x5A, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz snto_lower", avx512bw_snto_lower(bg + off, max_len), bg, off, scalar_snto_lower(be + off, max_len), be, 256, "rand");

		memset(bg, 0x5A, 256); memset(be, 0x5A, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz snto_upper", avx512bw_snto_upper(bg + off, max_len), bg, off, scalar_snto_upper(be + off, max_len), be, 256, "rand");
		/* Group 4 & 5: Cursored & Counted-Cursored */
		if (cursor <= slen) {
			check_int("fuzz sis_binc",      avx512bw_sis_binc(s, cursor, cursor_len),      scalar_sis_binc(s, cursor, cursor_len),      "rand");
			check_int("fuzz sis_octc",      avx512bw_sis_octc(s, cursor, cursor_len),      scalar_sis_octc(s, cursor, cursor_len),      "rand");
			check_int("fuzz sis_intc",      avx512bw_sis_intc(s, cursor, cursor_len),      scalar_sis_intc(s, cursor, cursor_len),      "rand");
			check_int("fuzz sis_hexc",      avx512bw_sis_hexc(s, cursor, cursor_len),      scalar_sis_hexc(s, cursor, cursor_len),      "rand");
			check_int("fuzz sis_fpc",       avx512bw_sis_fpc(s, cursor, cursor_len),       scalar_sis_fpc(s, cursor, cursor_len),       "rand");
			check_int("fuzz sis_numc",      avx512bw_sis_numc(s, cursor, cursor_len),      scalar_sis_numc(s, cursor, cursor_len),      "rand");
			check_int("fuzz sis_alphac",    avx512bw_sis_alphac(s, cursor, cursor_len),    scalar_sis_alphac(s, cursor, cursor_len),    "rand");
			check_int("fuzz sis_alphanumc", avx512bw_sis_alphanumc(s, cursor, cursor_len), scalar_sis_alphanumc(s, cursor, cursor_len), "rand");
			check_int("fuzz sis_kbchrc0",   avx512bw_sis_kbchrc(s, cursor, cursor_len, 0), scalar_sis_kbchrc(s, cursor, cursor_len, 0), "rand");
			check_int("fuzz sis_kbchrc1",   avx512bw_sis_kbchrc(s, cursor, cursor_len, 1), scalar_sis_kbchrc(s, cursor, cursor_len, 1), "rand");
			check_int("fuzz sis_lowerc",    avx512bw_sis_lowerc(s, cursor, cursor_len),    scalar_sis_lowerc(s, cursor, cursor_len),    "rand");
			check_int("fuzz sis_upperc",    avx512bw_sis_upperc(s, cursor, cursor_len),    scalar_sis_upperc(s, cursor, cursor_len),    "rand");
			check_int("fuzz sis_blankc",    avx512bw_sis_blankc(s, cursor, cursor_len),    scalar_sis_blankc(s, cursor, cursor_len),    "rand");
			check_int("fuzz sis_ctrlc",     avx512bw_sis_ctrlc(s, cursor, cursor_len),     scalar_sis_ctrlc(s, cursor, cursor_len),     "rand");
			check_int("fuzz sis_symbolc",   avx512bw_sis_symbolc(s, cursor, cursor_len),   scalar_sis_symbolc(s, cursor, cursor_len),   "rand");
			check_int("fuzz sis_spacec",    avx512bw_sis_spacec(s, cursor, cursor_len),    scalar_sis_spacec(s, cursor, cursor_len),    "rand");

			memset(bg, 0x3C, 256); memset(be, 0x3C, 256);
			memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
			check_mut_str("fuzz sto_lowerc", avx512bw_sto_lowerc(bg + off, cursor, cursor_len), bg, off + cursor,
			              scalar_sto_lowerc(be + off, cursor, cursor_len), be, 256, "rand");

			memset(bg, 0x3C, 256); memset(be, 0x3C, 256);
			memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
			check_mut_str("fuzz sto_upperc", avx512bw_sto_upperc(bg + off, cursor, cursor_len), bg, off + cursor,
			              scalar_sto_upperc(be + off, cursor, cursor_len), be, 256, "rand");
		}

		check_int("fuzz snis_binc",      avx512bw_snis_binc(s, max_len, cursor, cursor_len),      scalar_snis_binc(s, max_len, cursor, cursor_len),      "rand");
		check_int("fuzz snis_octc",      avx512bw_snis_octc(s, max_len, cursor, cursor_len),      scalar_snis_octc(s, max_len, cursor, cursor_len),      "rand");
		check_int("fuzz snis_intc",      avx512bw_snis_intc(s, max_len, cursor, cursor_len),      scalar_snis_intc(s, max_len, cursor, cursor_len),      "rand");
		check_int("fuzz snis_hexc",      avx512bw_snis_hexc(s, max_len, cursor, cursor_len),      scalar_snis_hexc(s, max_len, cursor, cursor_len),      "rand");
		check_int("fuzz snis_fpc",       avx512bw_snis_fpc(s, max_len, cursor, cursor_len),       scalar_snis_fpc(s, max_len, cursor, cursor_len),       "rand");
		check_int("fuzz snis_numc",      avx512bw_snis_numc(s, max_len, cursor, cursor_len),      scalar_snis_numc(s, max_len, cursor, cursor_len),      "rand");
		check_int("fuzz snis_alphac",    avx512bw_snis_alphac(s, max_len, cursor, cursor_len),    scalar_snis_alphac(s, max_len, cursor, cursor_len),    "rand");
		check_int("fuzz snis_alphanumc", avx512bw_snis_alphanumc(s, max_len, cursor, cursor_len), scalar_snis_alphanumc(s, max_len, cursor, cursor_len), "rand");
		check_int("fuzz snis_kbchrc0",   avx512bw_snis_kbchrc(s, max_len, cursor, cursor_len, 0), scalar_snis_kbchrc(s, max_len, cursor, cursor_len, 0), "rand");
		check_int("fuzz snis_kbchrc1",   avx512bw_snis_kbchrc(s, max_len, cursor, cursor_len, 1), scalar_snis_kbchrc(s, max_len, cursor, cursor_len, 1), "rand");
		check_int("fuzz snis_lowerc",    avx512bw_snis_lowerc(s, max_len, cursor, cursor_len),    scalar_snis_lowerc(s, max_len, cursor, cursor_len),    "rand");
		check_int("fuzz snis_upperc",    avx512bw_snis_upperc(s, max_len, cursor, cursor_len),    scalar_snis_upperc(s, max_len, cursor, cursor_len),    "rand");
		check_int("fuzz snis_blankc",    avx512bw_snis_blankc(s, max_len, cursor, cursor_len),    scalar_snis_blankc(s, max_len, cursor, cursor_len),    "rand");
		check_int("fuzz snis_ctrlc",     avx512bw_snis_ctrlc(s, max_len, cursor, cursor_len),     scalar_snis_ctrlc(s, max_len, cursor, cursor_len),     "rand");
		check_int("fuzz snis_symbolc",   avx512bw_snis_symbolc(s, max_len, cursor, cursor_len),   scalar_snis_symbolc(s, max_len, cursor, cursor_len),   "rand");
		check_int("fuzz snis_spacec",    avx512bw_snis_spacec(s, max_len, cursor, cursor_len),    scalar_snis_spacec(s, max_len, cursor, cursor_len),    "rand");

		memset(bg, 0xC3, 256); memset(be, 0xC3, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz snto_lowerc", avx512bw_snto_lowerc(bg + off, max_len, cursor, cursor_len), bg, off + cursor,
		              scalar_snto_lowerc(be + off, max_len, cursor, cursor_len), be, 256, "rand");

		memset(bg, 0xC3, 256); memset(be, 0xC3, 256);
		memcpy(bg + off, s, slen + 1); memcpy(be + off, s, slen + 1);
		check_mut_str("fuzz snto_upperc", avx512bw_snto_upperc(bg + off, max_len, cursor, cursor_len), bg, off + cursor,
		              scalar_snto_upperc(be + off, max_len, cursor, cursor_len), be, 256, "rand");

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	return test_end_section("Tier 3: AVX-512BW ctok PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL AVX-512BW CTOK TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] AVX-512BW CTOK SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

