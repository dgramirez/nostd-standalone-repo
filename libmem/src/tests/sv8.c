#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s8/sv8.h"

static void
sv8_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, sv8err_tos((ErrorSV8)a),
	        (unsigned int)b);
	exit(1);
}

static u32
sv8_rng(u32 *state)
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
 * 1. Exhaustive c8_* Character Classification Suite (All 256 Byte Values)
 * ========================================================================= */
static void
test_c8_exhaustive(void)
{
	int v;

	for (v = 0; v < 256; v++) {
		c8  c;
		int exp_ws;
		int exp_ctrl;
		int exp_bin;
		int exp_oct;
		int exp_num;
		int exp_hex;
		int exp_upp;
		int exp_low;
		int exp_alp;
		int exp_aln;
		int exp_sym;
		int exp_tab;
		int exp_cr;
		int exp_lf;

		c = (c8)(u8)v;
		exp_ws   = (v == ' ' || v == '\t' || v == '\n' ||
		            v == '\v' || v == '\f' || v == '\r') ? 1 : 0;
		exp_ctrl = ((v >= 0x00 && v <= 0x1F) || v == 0x7F) ? 1 : 0;
		exp_bin  = (v == '0' || v == '1') ? 1 : 0;
		exp_oct  = (v >= '0' && v <= '7') ? 1 : 0;
		exp_num  = (v >= '0' && v <= '9') ? 1 : 0;
		exp_hex  = (exp_num || (v >= 'A' && v <= 'F') ||
		            (v >= 'a' && v <= 'f')) ? 1 : 0;
		exp_upp  = (v >= 'A' && v <= 'Z') ? 1 : 0;
		exp_low  = (v >= 'a' && v <= 'z') ? 1 : 0;
		exp_alp  = (exp_upp || exp_low) ? 1 : 0;
		exp_aln  = (exp_alp || exp_num) ? 1 : 0;
		exp_sym  = (v >= 0x21 && v <= 0x7E && !exp_aln) ? 1 : 0;
		exp_tab  = (v == '\t') ? 1 : 0;
		exp_cr   = (v == '\r') ? 1 : 0;
		exp_lf   = (v == '\n') ? 1 : 0;

		if ((c8_is_whitespace(c) != 0)    != exp_ws ||
		    (c8_is_control(c) != 0)       != exp_ctrl ||
		    (c8_is_binary(c) != 0)        != exp_bin ||
		    (c8_is_octal(c) != 0)         != exp_oct ||
		    (c8_is_numeric(c) != 0)       != exp_num ||
		    (c8_is_hexadecimal(c) != 0)   != exp_hex ||
		    (c8_is_upper(c) != 0)         != exp_upp ||
		    (c8_is_lower(c) != 0)         != exp_low ||
		    (c8_is_alpha(c) != 0)         != exp_alp ||
		    (c8_is_alpha_numeric(c) != 0) != exp_aln ||
		    (c8_is_symbol(c) != 0)        != exp_sym ||
		    (c8_is_tab(c) != 0)           != exp_tab ||
		    (c8_is_cr(c) != 0)            != exp_cr ||
		    (c8_is_lf(c) != 0)            != exp_lf) {
			sv8_fail("c8_is_* exhaustive",
			         "mismatch on byte value", (u32)v, 0);
		}
	}

	/* c8_is_crlf checks */
	if (c8_is_crlf("\r\n") == 0 ||
	    c8_is_crlf("\r\nhello") == 0 ||
	    c8_is_crlf("\r") != 0 ||
	    c8_is_crlf("\n") != 0 ||
	    c8_is_crlf("\n\r") != 0 ||
	    c8_is_crlf("") != 0 ||
	    c8_is_crlf((cstr)0) != 0) {
		sv8_fail("c8_is_crlf", "CRLF check failed", 0, 0);
	}
}

/* =========================================================================
 * 2. Basic sv8 Functional Tests
 * ========================================================================= */
static void
test_sv8_basic(void)
{
	sv8 v1;
	sv8 v2;
	sv8 num_v;
	i64 vi64 = 0;
	u64 vu64 = 0;
	i32 vi32 = 0;
	u32 vu32 = 0;
	i16 vi16 = 0;
	u16 vu16 = 0;
	i8  vi8  = 0;
	u8  vu8  = 0;
	f32 vf32 = 0.0f;
	f64 vf64 = 0.0;

	/* 1. sv8_init validation */
	if (sv8_init((sv8 *)0, "abc", 3) != SV8_ERROR_PARAMETER_OUT_IS_NULL ||
	    sv8_init(&v1, (cstr)0, 3) != SV8_ERROR_PARAMETER_SOURCE_IS_NULL) {
		sv8_fail("sv8_init", "null check failed", 0, 0);
	}
	if (sv8_init(&v1, (cstr)0, 0) != SV8_OK_OR_NEQ || v1.len != 0) {
		sv8_fail("sv8_init", "zero-len empty view failed", 0, 0);
	}
	if (sv8_init(&v1, &"###Hello_World###"[3], 11) != SV8_OK_OR_NEQ ||
	    v1.len != 11) {
		sv8_fail("sv8_init", "slice init failed", (u32)v1.len, 11);
	}

	/* 2. Case-sensitive & case-insensitive comparison / equality */
	sv8_init(&v2, "hello_world", 11);
	if (sv8_eq(v1, v2, 0) != SV8_OK_OR_NEQ ||
	    sv8_ieq(v1, v2, 0) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_eq_cstr(v1, "Hello_Other", 5) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_ieq_cstr(v1, "HELLO_OTHER", 5) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_cmp_cstr(v1, "Hello_Zebra", 0) != SV8_CMP_LT_OR_ISEQ_NEG ||
	    sv8_cmp_cstr(v1, "Hello_Apple", 0) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_icmp_cstr(v1, "hello_zebra", 0) != SV8_CMP_LT_OR_ISEQ_NEG ||
	    sv8_icmp_cstr(v1, "hello_apple", 0) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_icmp_cstr(v1, "HELLO_WORLD", 0) != SV8_OK_OR_NEQ) {
		sv8_fail("sv8_cmp/icmp/eq/ieq", "comparison mismatch", 0, 0);
	}

	/* 3. Predicates: isbinary, isoctal, isinteger, ishex, isfloat */
	sv8_init(&num_v, "0b101101", 8);
	if (sv8_isbinary(num_v) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_isoctal(num_v) != SV8_OK_OR_NEQ) {
		sv8_fail("sv8_isbinary", "0b101101 check failed", 0, 0);
	}

	sv8_init(&num_v, "0o755", 5);
	if (sv8_isoctal(num_v) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_isbinary(num_v) != SV8_OK_OR_NEQ) {
		sv8_fail("sv8_isoctal", "0o755 check failed", 0, 0);
	}

	sv8_init(&num_v, "-4294967295", 11);
	if (sv8_isinteger(num_v) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_isfloat(num_v) != SV8_CMP_GT_OR_ISEQ) {
		sv8_fail("sv8_isinteger", "-4294967295 check failed", 0, 0);
	}

	sv8_init(&num_v, "0xDEADBEEF", 10);
	if (sv8_ishex(num_v) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_isinteger(num_v) != SV8_OK_OR_NEQ) {
		sv8_fail("sv8_ishex", "0xDEADBEEF check failed", 0, 0);
	}

	sv8_init(&num_v, "-3.14159e+2", 11);
	if (sv8_isfloat(num_v) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_isinteger(num_v) != SV8_OK_OR_NEQ) {
		sv8_fail("sv8_isfloat", "-3.14159e+2 check failed", 0, 0);
	}

	/* 4. Type getters: i64/u64, i32/u32, i16/u16, i8/u8, f32/f64 */
	sv8_init(&num_v, "-128", 4);
	if (sv8_get_i8(&vi8, num_v, 10) != SV8_OK_OR_NEQ || vi8 != -128 ||
	    sv8_get_u8(&vu8, num_v, 10) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_i8/u8", "-128 signed/unsigned mismatch",
		         (u32)(u8)vi8, 0);
	}

	sv8_init(&num_v, "255", 3);
	if (sv8_get_u8(&vu8, num_v, 10) != SV8_OK_OR_NEQ || vu8 != 255 ||
	    sv8_get_i8(&vi8, num_v, 10) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_u8/i8", "255 bounds check failed",
		         (u32)vu8, 0);
	}

	sv8_init(&num_v, "-32768", 6);
	if (sv8_get_i16(&vi16, num_v, 10) != SV8_OK_OR_NEQ || vi16 != -32768 ||
	    sv8_get_u16(&vu16, num_v, 10) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_i16/u16", "-32768 bounds check failed", 0, 0);
	}

	sv8_init(&num_v, "65535", 5);
	if (sv8_get_u16(&vu16, num_v, 10) != SV8_OK_OR_NEQ || vu16 != 65535 ||
	    sv8_get_i16(&vi16, num_v, 10) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_u16/i16", "65535 bounds check failed", 0, 0);
	}

	sv8_init(&num_v, "0xDEADBEEF", 10);
	if (sv8_get_u32(&vu32, num_v, 0) != SV8_OK_OR_NEQ ||
	    vu32 != 0xDEADBEEFU ||
	    sv8_get_i32(&vi32, num_v, 0) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_u32/i32", "0xDEADBEEF bounds check failed",
		         vu32, 0);
	}

	sv8_init(&num_v, "-9876543210", 11);
	if (sv8_get_i64(&vi64, num_v, 10) != SV8_OK_OR_NEQ ||
	    vi64 != -9876543210L ||
	    sv8_get_u64(&vu64, num_v, 10) == SV8_OK_OR_NEQ) {
		sv8_fail("sv8_get_i64/u64", "-9876543210 bounds check failed",
		         0, 0);
	}

	sv8_init(&num_v, "-12.25", 6);
	if (sv8_get_f32(&vf32, num_v) != SV8_OK_OR_NEQ || vf32 != -12.25f ||
	    sv8_get_f64(&vf64, num_v, 6) != SV8_OK_OR_NEQ || vf64 != -12.25) {
		sv8_fail("sv8_get_f32/f64", "-12.25 float parse failed", 0, 0);
	}
}

/* =========================================================================
 * 3. Advanced Stress Suite (Boundary Off-By-Ones, Dirty Non-NUL Buffers)
 * ========================================================================= */
static void
test_sv8_stress(void)
{
	/* Off-by-one integer boundary table for i8/u8/i16/u16/i32/u32 */
	static const struct {
		cstr txt;
		int  ok_i8;
		int  ok_u8;
		int  ok_i16;
		int  ok_u16;
		int  ok_i32;
		int  ok_u32;
	} bounds[] = {
		{ "-129",        0, 0, 1, 0, 1, 0 },
		{ "-128",        1, 0, 1, 0, 1, 0 },
		{ "127",         1, 1, 1, 1, 1, 1 },
		{ "128",         0, 1, 1, 1, 1, 1 },
		{ "255",         0, 1, 1, 1, 1, 1 },
		{ "256",         0, 0, 1, 1, 1, 1 },
		{ "-32769",      0, 0, 0, 0, 1, 0 },
		{ "-32768",      0, 0, 1, 0, 1, 0 },
		{ "32767",       0, 0, 1, 1, 1, 1 },
		{ "32768",       0, 0, 0, 1, 1, 1 },
		{ "65535",       0, 0, 0, 1, 1, 1 },
		{ "65536",       0, 0, 0, 0, 1, 1 },
		{ "-2147483649", 0, 0, 0, 0, 0, 0 },
		{ "-2147483648", 0, 0, 0, 0, 1, 0 },
		{ "2147483647",  0, 0, 0, 0, 1, 1 },
		{ "2147483648",  0, 0, 0, 0, 0, 1 },
		{ "4294967295",  0, 0, 0, 0, 0, 1 },
		{ "4294967296",  0, 0, 0, 0, 0, 0 }
	};
	usz bi;
	usz align;
	usz len;
	usz pos;

	for (bi = 0; bi < sizeof(bounds) / sizeof(bounds[0]); bi++) {
		sv8 v;
		i8  vi8;
		u8  vu8;
		i16 vi16;
		u16 vu16;
		i32 vi32;
		u32 vu32;

		sv8_init(&v, bounds[bi].txt, (usz)strlen(bounds[bi].txt));

		if ((sv8_get_i8(&vi8, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_i8) {
			sv8_fail("sv8_get_i8 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
		if ((sv8_get_u8(&vu8, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_u8) {
			sv8_fail("sv8_get_u8 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
		if ((sv8_get_i16(&vi16, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_i16) {
			sv8_fail("sv8_get_i16 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
		if ((sv8_get_u16(&vu16, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_u16) {
			sv8_fail("sv8_get_u16 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
		if ((sv8_get_i32(&vi32, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_i32) {
			sv8_fail("sv8_get_i32 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
		if ((sv8_get_u32(&vu32, v, 10) == SV8_OK_OR_NEQ) !=
		    bounds[bi].ok_u32) {
			sv8_fail("sv8_get_u32 stress", bounds[bi].txt,
			         (u32)bi, 0);
		}
	}

	/* Sliding-window corruption inside 0xFF-poisoned non-NUL buffers */
	for (align = 0; align < 32; align++) {
		for (len = 1; len <= 40; len++) {
			c8  dirty[128];
			c8  *p;
			sv8 v;
			usz i;

			memset(dirty, 0xFF, sizeof(dirty));
			p = dirty + align;

			for (pos = 0; pos < len; pos++) {
				for (i = 0; i < len; i++) {
					p[i] = (c8)('0' + (i % 10));
				}
				p[pos] = 'Z';
				sv8_init(&v, p, len);

				if (sv8_isinteger(v) != SV8_OK_OR_NEQ ||
				    sv8_ishex(v) != SV8_OK_OR_NEQ ||
				    sv8_isfloat(v) != SV8_OK_OR_NEQ) {
					sv8_fail("sv8 sliding stress",
					         "corrupt byte missed",
					         (u32)align, (u32)pos);
				}

				/* Prefix slice [0..pos) before 'Z' must pass */
				if (pos > 0) {
					sv8 pre;

					sv8_init(&pre, p, pos);
					if (sv8_isinteger(pre) !=
					    SV8_CMP_GT_OR_ISEQ) {
						sv8_fail("sv8 prefix stress",
						         "valid prefix rejected",
						         (u32)align, (u32)pos);
					}
				}
			}
		}
	}
}

/* =========================================================================
 * 4. 2,000-Iteration Differential PRNG Fuzzer
 * ========================================================================= */
static int
sv8_ref_icmp(const c8 *a, usz la, const c8 *b, usz lb)
{
	usz n;
	usz i;

	n = (la < lb) ? la : lb;
	for (i = 0; i < n; i++) {
		u8 ca;
		u8 cb;

		ca = (u8)a[i];
		cb = (u8)b[i];
		if (ca >= 'A' && ca <= 'Z') {
			ca = (u8)(ca + 32U);
		}
		if (cb >= 'A' && cb <= 'Z') {
			cb = (u8)(cb + 32U);
		}
		if (ca < cb) {
			return SV8_CMP_LT_OR_ISEQ_NEG;
		}
		if (ca > cb) {
			return SV8_CMP_GT_OR_ISEQ;
		}
	}
	if (la < lb) {
		return SV8_CMP_LT_OR_ISEQ_NEG;
	}
	if (la > lb) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	return SV8_OK_OR_NEQ;
}

static void
test_sv8_fuzz(void)
{
	static const c8 pool[] =
		"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_- ";
	u32 seed;
	usz iter;

	seed = 0x5F8B2026U;

	for (iter = 0; iter < 2000; iter++) {
		c8      buf1[128];
		c8      buf2[128];
		usz     l1;
		usz     l2;
		usz     o1;
		usz     o2;
		usz     k;
		sv8     v1;
		sv8     v2;
		int     exp_cmp;
		int     exp_icmp;
		ErrorSV8 got;

		memset(buf1, 0xFF, sizeof(buf1));
		memset(buf2, 0xEE, sizeof(buf2));

		l1 = (usz)(sv8_rng(&seed) % 48U);
		l2 = (usz)(sv8_rng(&seed) % 48U);
		o1 = (usz)(sv8_rng(&seed) & 31U);
		o2 = (usz)(sv8_rng(&seed) & 31U);

		for (k = 0; k < l1; k++) {
			buf1[o1 + k] = pool[sv8_rng(&seed) % 65U];
		}

		if ((iter & 3U) == 0) {
			/* Exact duplicate */
			l2 = l1;
			if (l1 > 0) {
				memcpy(buf2 + o2, buf1 + o1, l1);
			}
		} else if ((iter & 3U) == 1) {
			/* Case-flipped duplicate */
			l2 = l1;
			for (k = 0; k < l1; k++) {
				c8 ch;

				ch = buf1[o1 + k];
				if (ch >= 'a' && ch <= 'z') {
					ch = (c8)(ch - 32);
				} else if (ch >= 'A' && ch <= 'Z') {
					ch = (c8)(ch + 32);
				}
				buf2[o2 + k] = ch;
			}
		} else {
			for (k = 0; k < l2; k++) {
				buf2[o2 + k] = pool[sv8_rng(&seed) % 65U];
			}
		}

		sv8_init(&v1, buf1 + o1, l1);
		sv8_init(&v2, buf2 + o2, l2);

		/* Reference case-sensitive comparison */
		{
			usz m;
			int rc;

			m = (l1 < l2) ? l1 : l2;
			rc = (m > 0) ? memcmp(v1.data.cstr, v2.data.cstr, m) : 0;
			if (rc < 0) {
				exp_cmp = SV8_CMP_LT_OR_ISEQ_NEG;
			} else if (rc > 0) {
				exp_cmp = SV8_CMP_GT_OR_ISEQ;
			} else if (l1 < l2) {
				exp_cmp = SV8_CMP_LT_OR_ISEQ_NEG;
			} else if (l1 > l2) {
				exp_cmp = SV8_CMP_GT_OR_ISEQ;
			} else {
				exp_cmp = SV8_OK_OR_NEQ;
			}
		}

		got = sv8_cmp(v1, v2, 0);
		if ((int)got != exp_cmp) {
			sv8_fail("sv8 fuzz cmp", "cmp mismatch",
			         (u32)got, (u32)exp_cmp);
		}
		if (sv8_eq(v1, v2, 0) !=
		    ((exp_cmp == SV8_OK_OR_NEQ)
		     ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ)) {
			sv8_fail("sv8 fuzz eq", "eq mismatch", (u32)iter, 0);
		}

		/* Reference case-insensitive comparison */
		exp_icmp = sv8_ref_icmp(v1.data.cstr, l1, v2.data.cstr, l2);
		got = sv8_icmp(v1, v2, 0);
		if ((int)got != exp_icmp) {
			sv8_fail("sv8 fuzz icmp", "icmp mismatch",
			         (u32)got, (u32)exp_icmp);
		}
		if (sv8_ieq(v1, v2, 0) !=
		    ((exp_icmp == SV8_OK_OR_NEQ)
		     ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ)) {
			sv8_fail("sv8 fuzz ieq", "ieq mismatch", (u32)iter, 0);
		}

		/* Fuzz integer getter round-trip on random signed/unsigned values */
		{
			c8  nbuf[32];
			int nlen;
			i64 rval;
			i64 got_i64;
			sv8 nv;

			rval = (i64)(((u64)sv8_rng(&seed) << 32) |
			             (u64)sv8_rng(&seed));
			nlen = sprintf(nbuf, "%lld", (i64)rval);
			/* Poison byte right after nlen to ensure bounded read */
			nbuf[nlen] = '9';
			sv8_init(&nv, nbuf, (usz)nlen);

			got_i64 = 0;
			if (sv8_isinteger(nv) != SV8_CMP_GT_OR_ISEQ ||
			    sv8_get_i64(&got_i64, nv, 10) != SV8_OK_OR_NEQ ||
			    got_i64 != rval) {
				sv8_fail("sv8 fuzz get_i64",
				         "bounded i64 parse mismatch",
				         (u32)iter, (u32)nlen);
			}
		}
	}
}

static void
test_sv8_err_strings(void)
{
	if (sv8err_tos(SV8_OK_OR_NEQ) == (const char *)0 ||
	    sv8err_tos(SV8_ERROR_PARAMETER_OUT_IS_NULL) == (const char *)0 ||
	    sv8err_tos(SV8_ERROR_COUNT) == (const char *)0 ||
	    sv8err_tos((ErrorSV8)9999) == (const char *)0) {
		sv8_fail("sv8err_tos", "null error string returned", 0, 0);
	}
}

int
main(void)
{
	test_c8_exhaustive();
	test_sv8_basic();
	test_sv8_stress();
	test_sv8_fuzz();
	test_sv8_err_strings();

	printf("[PASS] All c8_* and sv8_* tests (basic + stress + fuzz) passed.\n");
	return 0;
}

