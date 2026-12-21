#include <stdio.h>
#include <string.h>

/* Include your scalar conv and standalone avx512bw conv headers here */
#include "conv/conv.h"
#include "conv/avx512bw/conv.h"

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
check_u64(cstr tag, u64 got, u64 exp, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if (got != exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got 0x%08lX%08lX, expected 0x%08lX%08lX\n",
		       tag, detail,
		       (unsigned long)(got >> 32), (unsigned long)(got & 0xFFFFFFFFUL),
		       (unsigned long)(exp >> 32), (unsigned long)(exp & 0xFFFFFFFFUL));
	}
}

static void
check_i64(cstr tag, i64 got, i64 exp, cstr detail)
{
	check_u64(tag, (u64)got, (u64)exp, detail);
}

static void
check_f64_bits(cstr tag, f64 got, f64 exp, cstr detail)
{
	union { u64 u; f64 f; } ug;
	union { u64 u; f64 f; } ue;

	ug.f = got;
	ue.f = exp;
	g_total_checks++;
	g_sec_checks++;
	if (ug.u != ue.u) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got bits 0x%08lX%08lX, expected 0x%08lX%08lX\n",
		       tag, detail,
		       (unsigned long)(ug.u >> 32), (unsigned long)(ug.u & 0xFFFFFFFFUL),
		       (unsigned long)(ue.u >> 32), (unsigned long)(ue.u & 0xFFFFFFFFUL));
	}
}

static void
check_f32_bits(cstr tag, f32 got, f32 exp, cstr detail)
{
	union { u32 u; f32 f; } ug;
	union { u32 u; f32 f; } ue;

	ug.f = got;
	ue.f = exp;
	g_total_checks++;
	g_sec_checks++;
	if (ug.u != ue.u) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got bits 0x%08lX, expected 0x%08lX\n",
		       tag, detail,
		       (unsigned long)ug.u, (unsigned long)ue.u);
	}
}

static void
check_tos(cstr tag, c8 *ret_got, c8 *buf_got, c8 *ret_exp, c8 *buf_exp,
          usz buf_sz, cstr detail)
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
	if (ret_got != (c8 *)0 && ret_got != buf_got) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): bad return ptr %p (expected %p)\n",
		       tag, detail, (void *)ret_got, (void *)buf_got);
		return;
	}
	if (memcmp(buf_got, buf_exp, buf_sz) != 0) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): buffer mismatch (got \"%s\", exp \"%s\")\n",
		       tag, detail, buf_got, buf_exp);
	}
}

static int
run_tier1_basic(void)
{
	c8  bg[128];
	c8  be[128];
	c8 *rg;
	c8 *re;

	test_begin_section("Tier 1: AVX-512BW Conversions Basic / Intentional Usage");

	/* 1. Core sto_* (Normal 4) */
	check_u64("sto_u64 dec",  avx512bw_sto_u64("12345678901234567890", 10),
	          scalar_sto_u64("12345678901234567890", 10), "20-digit u64");
	check_u64("sto_u64 hex",  avx512bw_sto_u64("  0xDEADBEEFCAFEBABE", 0),
	          scalar_sto_u64("  0xDEADBEEFCAFEBABE", 0), "auto-base hex");
	check_i64("sto_i64 neg",  avx512bw_sto_i64("   -9223372036854775808", 10),
	          scalar_sto_i64("   -9223372036854775808", 10), "I64_MIN");
	check_f64_bits("sto_f64", avx512bw_sto_f64("  -3.141592653589793e+10"),
	               scalar_sto_f64("  -3.141592653589793e+10"), "sci f64");
	check_f32_bits("sto_f32", avx512bw_sto_f32("  +123.456e-2"),
	               scalar_sto_f32("  +123.456e-2"), "sci f32");

	/* 2. Core snto_* (Counted 4) */
	check_u64("snto_u64",     avx512bw_snto_u64("987654321999", 10, 9),
	          scalar_snto_u64("987654321999", 10, 9), "bounded 9");
	check_i64("snto_i64",     avx512bw_snto_i64("-42999", 10, 3),
	          scalar_snto_i64("-42999", 10, 3), "bounded 3 -> -42");
	check_f64_bits("snto_f64", avx512bw_snto_f64("12.3456789", 5),
	               scalar_snto_f64("12.3456789", 5), "bounded 5 -> 12.34");
	check_f32_bits("snto_f32", avx512bw_snto_f32("12.3456789", 5),
	               scalar_snto_f32("12.3456789", 5), "bounded 5 -> 12.34f");

	/* 3. Core *_tos and *_tosn (8) */
	memset(bg, 0xAA, 128); memset(be, 0xAA, 128);
	rg = avx512bw_u64_tos(bg, TSTD_U64_MAX, 10);
	re = scalar_u64_tos(be, TSTD_U64_MAX, 10);
	check_tos("u64_tos max10", rg, bg, re, be, 128, "U64_MAX base 10");

	memset(bg, 0xAA, 128); memset(be, 0xAA, 128);
	rg = avx512bw_u64_tos(bg, TSTD_U64_MAX, 16);
	re = scalar_u64_tos(be, TSTD_U64_MAX, 16);
	check_tos("u64_tos max16", rg, bg, re, be, 128, "U64_MAX base 16");

	memset(bg, 0xAA, 128); memset(be, 0xAA, 128);
	rg = avx512bw_i64_tos(bg, TSTD_I64_MIN, 10);
	re = scalar_i64_tos(be, TSTD_I64_MIN, 10);
	check_tos("i64_tos min10", rg, bg, re, be, 128, "I64_MIN base 10");

	memset(bg, 0xAA, 128); memset(be, 0xAA, 128);
	rg = avx512bw_f64_tos(bg, -12345.6789, 4);
	re = scalar_f64_tos(be, -12345.6789, 4);
	check_tos("f64_tos", rg, bg, re, be, 128, "-12345.6789 prec 4");

	memset(bg, 0xAA, 128); memset(be, 0xAA, 128);
	rg = avx512bw_f32_tos(bg, 98.765f, 3);
	re = scalar_f32_tos(be, 98.765f, 3);
	check_tos("f32_tos", rg, bg, re, be, 128, "98.765f prec 3");

	memset(bg, 0xBB, 128); memset(be, 0xBB, 128);
	rg = avx512bw_u64_tosn(bg, 123456789UL, 10, 10);
	re = scalar_u64_tosn(be, 123456789UL, 10, 10);
	check_tos("u64_tosn exact", rg, bg, re, be, 128, "9 digits + NUL in 10");

	memset(bg, 0xBB, 128); memset(be, 0xBB, 128);
	rg = avx512bw_i64_tosn(bg, -987654321L, 10, 11);
	re = scalar_i64_tosn(be, -987654321L, 10, 11);
	check_tos("i64_tosn exact", rg, bg, re, be, 128, "10 chars + NUL in 11");

	memset(bg, 0xBB, 128); memset(be, 0xBB, 128);
	rg = avx512bw_f64_tosn(bg, 3.14159, 3, 6);
	re = scalar_f64_tosn(be, 3.14159, 3, 6);
	check_tos("f64_tosn exact", rg, bg, re, be, 128, "3.142 + NUL in 6");

	memset(bg, 0xBB, 128); memset(be, 0xBB, 128);
	rg = avx512bw_f32_tosn(bg, 2.5f, 2, 5);
	re = scalar_f32_tosn(be, 2.5f, 2, 5);
	check_tos("f32_tosn exact", rg, bg, re, be, 128, "2.50 + NUL in 5");

	/* 4. Narrow Wrappers (24 functions: u32/i32/u16/i16/u8/i8) */
	check_u64("sto_u32",  avx512bw_sto_u32("4294967295", 10), scalar_sto_u32("4294967295", 10), "u32");
	check_i64("sto_i32",  avx512bw_sto_i32("-2147483648", 10), scalar_sto_i32("-2147483648", 10), "i32");
	check_u64("sto_u16",  avx512bw_sto_u16("65535", 10), scalar_sto_u16("65535", 10), "u16");
	check_i64("sto_i16",  avx512bw_sto_i16("-32768", 10), scalar_sto_i16("-32768", 10), "i16");
	check_u64("sto_u8",   avx512bw_sto_u8("255", 10), scalar_sto_u8("255", 10), "u8");
	check_i64("sto_i8",   avx512bw_sto_i8("-128", 10), scalar_sto_i8("-128", 10), "i8");

	check_u64("snto_u32", avx512bw_snto_u32("99999999999", 10, 11), scalar_snto_u32("99999999999", 10, 11), "sat u32");
	check_i64("snto_i32", avx512bw_snto_i32("-99999999999", 10, 12), scalar_snto_i32("-99999999999", 10, 12), "sat i32");
	check_u64("snto_u16", avx512bw_snto_u16("99999", 10, 5), scalar_snto_u16("99999", 10, 5), "sat u16");
	check_i64("snto_i16", avx512bw_snto_i16("-99999", 10, 6), scalar_snto_i16("-99999", 10, 6), "sat i16");
	check_u64("snto_u8",  avx512bw_snto_u8("999", 10, 3), scalar_snto_u8("999", 10, 3), "sat u8");
	check_i64("snto_i8",  avx512bw_snto_i8("-999", 10, 4), scalar_snto_i8("-999", 10, 4), "sat i8");

	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("u32_tos", avx512bw_u32_tos(bg, 4000000000U, 10), bg, scalar_u32_tos(be, 4000000000U, 10), be, 64, "u32_tos");
	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("i32_tos", avx512bw_i32_tos(bg, -2000000000, 10), bg, scalar_i32_tos(be, -2000000000, 10), be, 64, "i32_tos");
	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("u16_tos", avx512bw_u16_tos(bg, 65535U, 10), bg, scalar_u16_tos(be, 65535U, 10), be, 64, "u16_tos");
	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("i16_tos", avx512bw_i16_tos(bg, -32768, 10), bg, scalar_i16_tos(be, -32768, 10), be, 64, "i16_tos");
	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("u8_tos",  avx512bw_u8_tos(bg, 255U, 10), bg, scalar_u8_tos(be, 255U, 10), be, 64, "u8_tos");
	memset(bg, 0xCC, 64); memset(be, 0xCC, 64);
	check_tos("i8_tos",  avx512bw_i8_tos(bg, -128, 10), bg, scalar_i8_tos(be, -128, 10), be, 64, "i8_tos");

	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("u32_tosn", avx512bw_u32_tosn(bg, 12345U, 10, 6), bg, scalar_u32_tosn(be, 12345U, 10, 6), be, 64, "u32_tosn");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("i32_tosn", avx512bw_i32_tosn(bg, -12345, 10, 7), bg, scalar_i32_tosn(be, -12345, 10, 7), be, 64, "i32_tosn");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("u16_tosn", avx512bw_u16_tosn(bg, 1234U, 10, 5), bg, scalar_u16_tosn(be, 1234U, 10, 5), be, 64, "u16_tosn");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("i16_tosn", avx512bw_i16_tosn(bg, -1234, 10, 6), bg, scalar_i16_tosn(be, -1234, 10, 6), be, 64, "i16_tosn");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("u8_tosn",  avx512bw_u8_tosn(bg, 200U, 10, 4), bg, scalar_u8_tosn(be, 200U, 10, 4), be, 64, "u8_tosn");
	memset(bg, 0xDD, 64); memset(be, 0xDD, 64);
	check_tos("i8_tosn",  avx512bw_i8_tosn(bg, -100, 10, 5), bg, scalar_i8_tosn(be, -100, 10, 5), be, 64, "i8_tosn");

	return test_end_section("Tier 1: AVX-512BW Conversions Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	c8   buf[256];
	c8   bg[128];
	c8   be[128];
	usz  off;
	usz  sp_len;
	usz  d_len;
	usz  i;
	u64  val;
	int  base;

	test_begin_section("Tier 2: AVX-512BW Conversions __mmask64 Lanes, Masked Tails & Float Specials");

	/* 1. __mmask64 whitespace skip sweep: alignments (0..63) x space counts (0..130) */
	for (off = 0; off < 64; off++) {
		for (sp_len = 0; sp_len <= 130; sp_len += 2) {
			c8 *s;

			s = buf + off;
			for (i = 0; i < sp_len; i++) {
				static const c8 ws_chars[6] = { ' ', '\t', '\n', '\r', '\v', '\f' };
				s[i] = ws_chars[i % 6U];
			}
			strcpy(s + sp_len, "-123456789012345678");

			check_i64("mmask64 ws i64", avx512bw_sto_i64(s, 10), scalar_sto_i64(s, 10), "ws 0..130");
			check_f64_bits("mmask64 ws f64", avx512bw_sto_f64(s), scalar_sto_f64(s), "ws 0..130");
		}
	}

	/* 2. __mmask64 masked tail sweep (max_len = 1..65 on all-whitespace + trailing digit) */
	memset(buf, ' ', 64);
	buf[64] = '7';
	buf[65] = '\0';
	for (sp_len = 1; sp_len <= 65; sp_len++) {
		check_u64("mmask64 tail u64", avx512bw_snto_u64(buf, 10, sp_len), scalar_snto_u64(buf, 10, sp_len), "max_len 1..65");
		check_f64_bits("mmask64 tail f64", avx512bw_snto_f64(buf, sp_len), scalar_snto_f64(buf, sp_len), "max_len 1..65");
	}

	/* 3. 16-digit decimal parse sweep: alignments (0..63) x digit lengths (1..22) */
	for (off = 0; off < 64; off++) {
		for (d_len = 1; d_len <= 22; d_len++) {
			c8 *s;

			s = buf + off;
			for (i = 0; i < d_len; i++) {
				s[i] = (c8)('1' + (i % 9U));
			}
			s[d_len] = '\0';

			check_u64("avx512bw 16dig u64", avx512bw_sto_u64(s, 10), scalar_sto_u64(s, 10), "len 1..22");
			check_i64("avx512bw 16dig i64", avx512bw_sto_i64(s, 10), scalar_sto_i64(s, 10), "len 1..22");
		}
	}

	/* 4. ['0','9'] boundary killers ('/' and ':') at every lane 0..16 */
	for (off = 0; off <= 16; off++) {
		memset(buf, '5', 20);
		buf[20] = '\0';
		buf[off] = '/';
		check_u64("avx512bw bound '/'", avx512bw_sto_u64(buf, 10), scalar_sto_u64(buf, 10), "char '/' at 0..16");

		memset(buf, '5', 20);
		buf[20] = '\0';
		buf[off] = ':';
		check_u64("avx512bw bound ':'", avx512bw_sto_u64(buf, 10), scalar_sto_u64(buf, 10), "char ':' at 0..16");
	}

	/* 5. 16-digit & 8-digit decimal formatter sweep (0..20 digits + max_len boundaries) */
	val = 0;
	for (d_len = 0; d_len <= 20; d_len++) {
		usz mlen;

		for (mlen = 0; mlen <= 22; mlen++) {
			memset(bg, 0xEE, 64);
			memset(be, 0xEE, 64);
			check_tos("16-dig fmt u64",
			          avx512bw_u64_tosn(bg, val, 10, mlen), bg,
			          scalar_u64_tosn(be, val, 10, mlen), be,
			          64, "0..20 digits x max_len");
		}
		if (d_len < 19) {
			val = val * 10U + (u64)((d_len % 9U) + 1U);
		} else {
			val = TSTD_U64_MAX;
		}
	}

	/* Exact 10^16 - 1 and 10^16 boundary checks */
	{
		u64 pow16;

		pow16 = (u64)100000000U * (u64)100000000U;
		memset(bg, 0xEE, 64); memset(be, 0xEE, 64);
		check_tos("10^16 - 1", avx512bw_u64_tos(bg, pow16 - 1U, 10), bg, scalar_u64_tos(be, pow16 - 1U, 10), be, 64, "16 nines");
		memset(bg, 0xEE, 64); memset(be, 0xEE, 64);
		check_tos("10^16",     avx512bw_u64_tos(bg, pow16, 10),      bg, scalar_u64_tos(be, pow16, 10),      be, 64, "10^16");
	}

	/* 6. All bases (2..36) + invalid bases + prefixes */
	for (base = -1; base <= 38; base++) {
		memset(bg, 0x77, 80);
		memset(be, 0x77, 80);
		check_tos("all bases u64",
		          avx512bw_u64_tos(bg, TSTD_U64_MAX, base), bg,
		          scalar_u64_tos(be, TSTD_U64_MAX, base), be,
		          80, "base -1..38");
		check_u64("all bases parse",
		          avx512bw_sto_u64("101101", base),
		          scalar_sto_u64("101101", base), "base -1..38");
	}

	check_u64("prefix 0x valid",   avx512bw_sto_u64("0x1A", 0),   scalar_sto_u64("0x1A", 0), "0x1A");
	check_u64("prefix 0x invalid", avx512bw_sto_u64("0xZZ", 10),  scalar_sto_u64("0xZZ", 10), "0xZZ -> 0");
	check_u64("prefix 0o valid",   avx512bw_sto_u64("0o77", 0),   scalar_sto_u64("0o77", 0), "0o77");
	check_u64("prefix 0b valid",   avx512bw_sto_u64("0b1011", 0), scalar_sto_u64("0b1011", 0), "0b1011");

	/* 7. Float specials (inf, -inf, nan, -0.0, huge, subnormal, precision clamping) */
	{
		static const cstr fp_cases[12] = {
			"inf", "-INF", "+Infinity", "nan", "-NaN", "-0.0",
			"1e309", "-1e309", "1e-350", "1e39", "1e-46", "123.e+2"
		};

		for (i = 0; i < 12; i++) {
			check_f64_bits("fp special f64", avx512bw_sto_f64(fp_cases[i]), scalar_sto_f64(fp_cases[i]), fp_cases[i]);
			check_f32_bits("fp special f32", avx512bw_sto_f32(fp_cases[i]), scalar_sto_f32(fp_cases[i]), fp_cases[i]);
		}
	}

	{
		f64 f64_vals[6];
		f32 f32_vals[6];
		int prec;

		f64_vals[0] = 0.0;
		f64_vals[1] = -0.0;
		f64_vals[2] = 999.999999;
		f64_vals[3] = avx512bw_conv_make_inf_f64(0);
		f64_vals[4] = avx512bw_conv_make_inf_f64(1);
		f64_vals[5] = avx512bw_conv_make_nan_f64();

		f32_vals[0] = 0.0f;
		f32_vals[1] = -0.0f;
		f32_vals[2] = 999.9999f;
		f32_vals[3] = avx512bw_conv_make_inf_f32(0);
		f32_vals[4] = avx512bw_conv_make_inf_f32(1);
		f32_vals[5] = avx512bw_conv_make_nan_f32();

		for (i = 0; i < 6; i++) {
			for (prec = -2; prec <= 20; prec++) {
				memset(bg, 0x55, 80); memset(be, 0x55, 80);
				check_tos("f64_tos prec",
				          avx512bw_f64_tos(bg, f64_vals[i], prec), bg,
				          scalar_f64_tos(be, f64_vals[i], prec), be,
				          80, "prec -2..20");
				memset(bg, 0x55, 80); memset(be, 0x55, 80);
				check_tos("f32_tos prec",
				          avx512bw_f32_tos(bg, f32_vals[i], prec), bg,
				          scalar_f32_tos(be, f32_vals[i], prec), be,
				          80, "prec -2..20");
			}
		}
	}

	return test_end_section("Tier 2: AVX-512BW Conversions __mmask64 Lanes, Masked Tails & Float Specials");
}

static u32 g_rng_state = 0x512BC0A7UL;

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

static u64
rng_next_u64(void)
{
	return ((u64)rng_next() << 32) | (u64)rng_next();
}

static void
gen_conv_str(c8 *buf, usz cap, int mode)
{
	usz pos;
	usz ws;
	usz digs;
	usz i;
	u32 r;

	pos = 0;
	ws = (usz)(rng_next() % 80U);
	for (i = 0; i < ws && pos + 1 < cap; i++) {
		static const c8 ws_tbl[6] = { ' ', '\t', '\n', '\r', '\v', '\f' };
		buf[pos++] = ws_tbl[rng_next() % 6U];
	}

	r = rng_next();
	if ((r & 3U) == 1U && pos + 1 < cap) {
		buf[pos++] = '-';
	} else if ((r & 3U) == 2U && pos + 1 < cap) {
		buf[pos++] = '+';
	}

	if (mode == 0) {
		static const c8 alpha[38] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ$";
		u32 pfx;

		pfx = rng_next() % 8U;
		if (pfx == 0 && pos + 2 < cap) {
			buf[pos++] = '0';
			buf[pos++] = (rng_next() & 1U) ? 'x' : 'X';
		} else if (pfx == 1 && pos + 2 < cap) {
			buf[pos++] = '0';
			buf[pos++] = (rng_next() & 1U) ? 'b' : 'B';
		} else if (pfx == 2 && pos + 2 < cap) {
			buf[pos++] = '0';
			buf[pos++] = (rng_next() & 1U) ? 'o' : 'O';
		}

		digs = (usz)(rng_next() % 26U);
		for (i = 0; i < digs && pos + 1 < cap; i++) {
			if ((rng_next() & 1U) != 0) {
				buf[pos++] = (c8)('0' + (rng_next() % 10U));
			} else {
				buf[pos++] = alpha[rng_next() % 37U];
			}
		}
	} else {
		digs = (usz)(rng_next() % 22U);
		for (i = 0; i < digs && pos + 1 < cap; i++) {
			buf[pos++] = (c8)('0' + (rng_next() % 10U));
		}
		if ((rng_next() & 1U) != 0 && pos + 1 < cap) {
			buf[pos++] = '.';
			digs = (usz)(rng_next() % 16U);
			for (i = 0; i < digs && pos + 1 < cap; i++) {
				buf[pos++] = (c8)('0' + (rng_next() % 10U));
			}
		}
		if ((rng_next() & 1U) != 0 && pos + 5 < cap) {
			buf[pos++] = (rng_next() & 1U) ? 'e' : 'E';
			if ((rng_next() & 1U) != 0) {
				buf[pos++] = (rng_next() & 1U) ? '-' : '+';
			}
			digs = (usz)(1U + (rng_next() % 3U));
			for (i = 0; i < digs && pos + 1 < cap; i++) {
				buf[pos++] = (c8)('0' + (rng_next() % 10U));
			}
		}
	}

	buf[pos] = '\0';
}

static int
run_tier3_fuzzer(void)
{
	c8  raw_int[256];
	c8  raw_fp[256];
	c8  bg[96];
	c8  be[96];
	u32 iter;

	test_begin_section("Tier 3: AVX-512BW Conversions PRNG Fuzzer (20,000 Iterations)");

	for (iter = 0; iter < 20000UL; iter++) {
		usz off;
		usz max_len;
		int base;
		int prec;
		u64 uval;
		i64 ival;
		f64 dval;
		f32 fval;
		c8 *si;
		c8 *sf;

		off = (usz)(rng_next() & 63U);
		si = raw_int + off;
		sf = raw_fp + off;

		gen_conv_str(si, 180, 0);
		gen_conv_str(sf, 180, 1);

		base = (int)(rng_next() % 40U) - 1;
		prec = (int)(rng_next() % 22U) - 2;
		max_len = (usz)(rng_next() % 130U);
		uval = rng_next_u64();
		if ((rng_next() & 3U) == 0) {
			uval %= 1000000000UL;
		} else if ((rng_next() & 3U) == 1U) {
			uval %= 10000UL;
		}
		ival = (i64)uval;

		/* 1. String -> Numeric (all 20 functions) */
		check_u64("fuzz sto_u64",  avx512bw_sto_u64(si, base), scalar_sto_u64(si, base), "rand");
		check_i64("fuzz sto_i64",  avx512bw_sto_i64(si, base), scalar_sto_i64(si, base), "rand");
		check_u64("fuzz snto_u64", avx512bw_snto_u64(si, base, max_len), scalar_snto_u64(si, base, max_len), "rand");
		check_i64("fuzz snto_i64", avx512bw_snto_i64(si, base, max_len), scalar_snto_i64(si, base, max_len), "rand");

		check_f64_bits("fuzz sto_f64",  avx512bw_sto_f64(sf), scalar_sto_f64(sf), "rand");
		check_f32_bits("fuzz sto_f32",  avx512bw_sto_f32(sf), scalar_sto_f32(sf), "rand");
		check_f64_bits("fuzz snto_f64", avx512bw_snto_f64(sf, max_len), scalar_snto_f64(sf, max_len), "rand");
		check_f32_bits("fuzz snto_f32", avx512bw_snto_f32(sf, max_len), scalar_snto_f32(sf, max_len), "rand");

		check_u64("fuzz sto_u32",  avx512bw_sto_u32(si, base), scalar_sto_u32(si, base), "rand");
		check_i64("fuzz sto_i32",  avx512bw_sto_i32(si, base), scalar_sto_i32(si, base), "rand");
		check_u64("fuzz sto_u16",  avx512bw_sto_u16(si, base), scalar_sto_u16(si, base), "rand");
		check_i64("fuzz sto_i16",  avx512bw_sto_i16(si, base), scalar_sto_i16(si, base), "rand");
		check_u64("fuzz sto_u8",   avx512bw_sto_u8(si, base),  scalar_sto_u8(si, base),  "rand");
		check_i64("fuzz sto_i8",   avx512bw_sto_i8(si, base),  scalar_sto_i8(si, base),  "rand");

		check_u64("fuzz snto_u32", avx512bw_snto_u32(si, base, max_len), scalar_snto_u32(si, base, max_len), "rand");
		check_i64("fuzz snto_i32", avx512bw_snto_i32(si, base, max_len), scalar_snto_i32(si, base, max_len), "rand");
		check_u64("fuzz snto_u16", avx512bw_snto_u16(si, base, max_len), scalar_snto_u16(si, base, max_len), "rand");
		check_i64("fuzz snto_i16", avx512bw_snto_i16(si, base, max_len), scalar_snto_i16(si, base, max_len), "rand");
		check_u64("fuzz snto_u8",  avx512bw_snto_u8(si, base, max_len),  scalar_snto_u8(si, base, max_len),  "rand");
		check_i64("fuzz snto_i8",  avx512bw_snto_i8(si, base, max_len),  scalar_snto_i8(si, base, max_len),  "rand");

		/* 2. Numeric -> String (all 20 functions) */
		memset(bg, 0xA5, 96); memset(be, 0xA5, 96);
		check_tos("fuzz u64_tos", avx512bw_u64_tos(bg, uval, base), bg, scalar_u64_tos(be, uval, base), be, 96, "rand");
		memset(bg, 0xA5, 96); memset(be, 0xA5, 96);
		check_tos("fuzz i64_tos", avx512bw_i64_tos(bg, ival, base), bg, scalar_i64_tos(be, ival, base), be, 96, "rand");
		memset(bg, 0xA5, 96); memset(be, 0xA5, 96);
		check_tos("fuzz u64_tosn", avx512bw_u64_tosn(bg, uval, base, max_len), bg, scalar_u64_tosn(be, uval, base, max_len), be, 96, "rand");
		memset(bg, 0xA5, 96); memset(be, 0xA5, 96);
		check_tos("fuzz i64_tosn", avx512bw_i64_tosn(bg, ival, base, max_len), bg, scalar_i64_tosn(be, ival, base, max_len), be, 96, "rand");

		dval = scalar_sto_f64(sf);
		fval = scalar_sto_f32(sf);
		memset(bg, 0x5A, 96); memset(be, 0x5A, 96);
		check_tos("fuzz f64_tos", avx512bw_f64_tos(bg, dval, prec), bg, scalar_f64_tos(be, dval, prec), be, 96, "rand");
		memset(bg, 0x5A, 96); memset(be, 0x5A, 96);
		check_tos("fuzz f32_tos", avx512bw_f32_tos(bg, fval, prec), bg, scalar_f32_tos(be, fval, prec), be, 96, "rand");
		memset(bg, 0x5A, 96); memset(be, 0x5A, 96);
		check_tos("fuzz f64_tosn", avx512bw_f64_tosn(bg, dval, prec, max_len), bg, scalar_f64_tosn(be, dval, prec, max_len), be, 96, "rand");
		memset(bg, 0x5A, 96); memset(be, 0x5A, 96);
		check_tos("fuzz f32_tosn", avx512bw_f32_tosn(bg, fval, prec, max_len), bg, scalar_f32_tosn(be, fval, prec, max_len), be, 96, "rand");

		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz u32_tos", avx512bw_u32_tos(bg, (u32)uval, base), bg, scalar_u32_tos(be, (u32)uval, base), be, 96, "rand");
		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz i32_tos", avx512bw_i32_tos(bg, (i32)ival, base), bg, scalar_i32_tos(be, (i32)ival, base), be, 96, "rand");
		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz u16_tos", avx512bw_u16_tos(bg, (u16)uval, base), bg, scalar_u16_tos(be, (u16)uval, base), be, 96, "rand");
		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz i16_tos", avx512bw_i16_tos(bg, (i16)ival, base), bg, scalar_i16_tos(be, (i16)ival, base), be, 96, "rand");
		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz u8_tos",  avx512bw_u8_tos(bg, (u8)uval, base),   bg, scalar_u8_tos(be, (u8)uval, base),   be, 96, "rand");
		memset(bg, 0x3C, 96); memset(be, 0x3C, 96);
		check_tos("fuzz i8_tos",  avx512bw_i8_tos(bg, (i8)ival, base),   bg, scalar_i8_tos(be, (i8)ival, base),   be, 96, "rand");

		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz u32_tosn", avx512bw_u32_tosn(bg, (u32)uval, base, max_len), bg, scalar_u32_tosn(be, (u32)uval, base, max_len), be, 96, "rand");
		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz i32_tosn", avx512bw_i32_tosn(bg, (i32)ival, base, max_len), bg, scalar_i32_tosn(be, (i32)ival, base, max_len), be, 96, "rand");
		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz u16_tosn", avx512bw_u16_tosn(bg, (u16)uval, base, max_len), bg, scalar_u16_tosn(be, (u16)uval, base, max_len), be, 96, "rand");
		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz i16_tosn", avx512bw_i16_tosn(bg, (i16)ival, base, max_len), bg, scalar_i16_tosn(be, (i16)ival, base, max_len), be, 96, "rand");
		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz u8_tosn",  avx512bw_u8_tosn(bg, (u8)uval, base, max_len),   bg, scalar_u8_tosn(be, (u8)uval, base, max_len),   be, 96, "rand");
		memset(bg, 0xC3, 96); memset(be, 0xC3, 96);
		check_tos("fuzz i8_tosn",  avx512bw_i8_tosn(bg, (i8)ival, base, max_len),   bg, scalar_i8_tosn(be, (i8)ival, base, max_len),   be, 96, "rand");

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	return test_end_section("Tier 3: AVX-512BW Conversions PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL AVX-512BW CONVERSIONS TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] AVX-512BW CONVERSIONS SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

