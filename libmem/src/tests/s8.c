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

#include "s8/s8.h"

static void
s8_fail(const char *test_name, const char *reason, u32 a, u32 b)
{
	fprintf(stderr, "[FAIL] %s: %s (a=%u [%s], b=%u)\n",
	        test_name, reason,
	        (unsigned int)a, s8err_tos((ErrorS8)a),
	        (unsigned int)b);
	exit(1);
}

static int
s8_check_bytes(const u8 *buf, usz start, usz end, u8 expected)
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
s8_rng(u32 *state)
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
test_s8_init_and_set(void)
{
	u8  mem[96];
	c8  *buf;
	s8  s1;
	s8  s2;
	c8  b2[32];
	sv8 v;

	memset(mem, 0xCC, sizeof(mem));
	buf = (c8 *)(mem + 16);

	/* 1. s8_init */
	if (s8_init((s8 *)0, buf, 32) !=
	    S8_ERROR_PARAMETER_DESTINATION_IS_NULL ||
	    s8_init(&s1, (c8 *)0, 32) != S8_ERROR_PARAMETER_BUFFER_IS_NULL ||
	    s8_init(&s1, buf, 0) != S8_ERROR_PARAMETER_BUFFER_LENGTH_WAS_ZERO ||
	    s8_init(&s1, buf, 32) != S8_OK_OR_NEQ ||
	    s1.view.len != 0 || s1.maxlen != 32) {
		s8_fail("s8_init", "init validation failed", 0, 0);
	}

	/* 2. s8_set_cstr & semi-reset s8_zero_tail */
	memset(buf, 0xFF, 32);
	if (s8_set_cstr(&s1, "Hello") != S8_OK_OR_NEQ ||
	    s1.view.len != 5 || memcmp(buf, "Hello", 5) != 0 ||
	    !s8_check_bytes((const u8 *)buf, 5, 32, 0x00)) {
		s8_fail("s8_set_cstr", "set or zero_tail failed",
		        (u32)s1.view.len, 0);
	}

	/* 3. s8_set, s8_set_sv8, s8_set_byte, s8_zero_tail, s8_zero */
	s8_init(&s2, b2, sizeof(b2));
	if (s8_set(&s2, s1) != S8_OK_OR_NEQ || s2.view.len != 5 ||
	    memcmp(b2, "Hello", 5) != 0 ||
	    !s8_check_bytes((const u8 *)b2, 5, 32, 0x00)) {
		s8_fail("s8_set", "s8 copy failed", (u32)s2.view.len, 0);
	}

	sv8_init(&v, "World!", 6);
	if (s8_set_sv8(&s1, v) != S8_OK_OR_NEQ || s1.view.len != 6 ||
	    memcmp(buf, "World!", 6) != 0 ||
	    !s8_check_bytes((const u8 *)buf, 6, 32, 0x00)) {
		s8_fail("s8_set_sv8", "sv8 set failed", (u32)s1.view.len, 0);
	}

	if (s8_set_byte(&s1, 'X') != S8_OK_OR_NEQ || s1.view.len != 1 ||
	    buf[0] != 'X' || !s8_check_bytes((const u8 *)buf, 1, 32, 0x00)) {
		s8_fail("s8_set_byte", "byte set failed", (u32)s1.view.len, 0);
	}

	buf[10] = 'Z';
	if (s8_zero_tail(&s1) != S8_OK_OR_NEQ || buf[10] != 0x00) {
		s8_fail("s8_zero_tail", "manual zero_tail failed", 0, 0);
	}

	if (s8_zero(&s1) != S8_OK_OR_NEQ || s1.view.len != 0 ||
	    !s8_check_bytes((const u8 *)buf, 0, 32, 0x00)) {
		s8_fail("s8_zero", "full zero failed", (u32)s1.view.len, 0);
	}

	/* 4. Numeric s8_set_* (i64/u64/i32/u32/i16/u16/i8/u8/f32/f64) */
	if (s8_set_i64(&s1, -1234567890123L, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "-1234567890123", 14) != 0 ||
	    s8_set_u64(&s1, 9876543210987UL, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "9876543210987", 13) != 0 ||
	    s8_set_i32(&s1, -42, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "-42", 3) != 0 ||
	    s8_set_u32(&s1, 0xDEADBEEFU,
	               S8_PREFIX_ISHEX | S8_PREFIX_LOWER | S8_VALUE_UPPER) !=
	    S8_OK_OR_NEQ || memcmp(buf, "0xDEADBEEF", 10) != 0 ||
	    s8_set_i16(&s1, -32000, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "-32000", 6) != 0 ||
	    s8_set_u16(&s1, 65535, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "65535", 5) != 0 ||
	    s8_set_i8(&s1, -128, 10) != S8_OK_OR_NEQ ||
	    memcmp(buf, "-128", 4) != 0 ||
	    s8_set_u8(&s1, 075, S8_PREFIX_ISOCT | S8_PREFIX_UPPER) !=
	    S8_OK_OR_NEQ || memcmp(buf, "0O75", 4) != 0 ||
	    s8_set_f32(&s1, 3.25f) != S8_OK_OR_NEQ ||
	    memcmp(buf, "3.250000", 8) != 0 ||
	    s8_set_f64(&s1, -12.5) != S8_OK_OR_NEQ ||
	    memcmp(buf, "-12.500000", 10) != 0) {
		s8_fail("s8_set_<num>", "numeric set mismatch", 0, 0);
	}

	if (!s8_check_bytes(mem, 0, 16, 0xCC) ||
	    !s8_check_bytes(mem, 48, sizeof(mem), 0xCC)) {
		s8_fail("s8_set canary", "canary corrupted", 0, 0);
	}
}

static void
test_s8_append_prepend_insert(void)
{
	u8  mem[160];
	c8  *buf;
	c8  sub_b[16];
	s8  dst;
	s8  sub;
	sv8 v;

	memset(mem, 0xDD, sizeof(mem));
	buf = (c8 *)(mem + 16);
	s8_init(&dst, buf, 128);
	s8_init(&sub, sub_b, sizeof(sub_b));
	s8_set_cstr(&sub, "S8");
	sv8_init(&v, "SV8", 3);

	/* 1. Append suite */
	if (s8_append_cstr(&dst, "A:") != S8_OK_OR_NEQ ||
	    s8_append(&dst, sub) != S8_OK_OR_NEQ ||
	    s8_append_byte(&dst, ',') != S8_OK_OR_NEQ ||
	    s8_append_sv8(&dst, v) != S8_OK_OR_NEQ ||
	    s8_append_byte(&dst, ',') != S8_OK_OR_NEQ ||
	    s8_append_i64(&dst, -100, 10) != S8_OK_OR_NEQ ||
	    s8_append_u64(&dst, 200, 10) != S8_OK_OR_NEQ ||
	    s8_append_i32(&dst, -30, 10) != S8_OK_OR_NEQ ||
	    s8_append_u32(&dst, 40, 10) != S8_OK_OR_NEQ ||
	    s8_append_i16(&dst, -5, 10) != S8_OK_OR_NEQ ||
	    s8_append_u16(&dst, 6, 10) != S8_OK_OR_NEQ ||
	    s8_append_i8(&dst, -7, 10) != S8_OK_OR_NEQ ||
	    s8_append_u8(&dst, 8, 10) != S8_OK_OR_NEQ ||
	    s8_append_f32(&dst, 1.5f) != S8_OK_OR_NEQ ||
	    s8_append_f64(&dst, 2.5) != S8_OK_OR_NEQ ||
	    s8_append_lf(&dst) != S8_OK_OR_NEQ ||
	    s8_append_crlf(&dst) != S8_OK_OR_NEQ) {
		s8_fail("s8_append_*", "append chain failed",
		        (u32)dst.view.len, 0);
	}
	if (memcmp(buf, "A:S8,SV8,-100200-3040-56-781.5000002.500000\n\r\n",
	           dst.view.len) != 0) {
		s8_fail("s8_append_*", "append output mismatch",
		        (u32)dst.view.len, 0);
	}

	/* 2. Prepend suite */
	s8_zero(&dst);
	s8_set_cstr(&dst, "END");
	if (s8_prepend_crlf(&dst) != S8_OK_OR_NEQ ||
	    s8_prepend_lf(&dst) != S8_OK_OR_NEQ ||
	    s8_prepend_f64(&dst, 2.5) != S8_OK_OR_NEQ ||
	    s8_prepend_f32(&dst, 1.5f) != S8_OK_OR_NEQ ||
	    s8_prepend_u8(&dst, 8, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_i8(&dst, -7, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_u16(&dst, 6, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_i16(&dst, -5, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_u32(&dst, 40, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_i32(&dst, -30, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_u64(&dst, 200, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_i64(&dst, -100, 10) != S8_OK_OR_NEQ ||
	    s8_prepend_sv8(&dst, v) != S8_OK_OR_NEQ ||
	    s8_prepend_byte(&dst, ':') != S8_OK_OR_NEQ ||
	    s8_prepend(&dst, sub) != S8_OK_OR_NEQ ||
	    s8_prepend_cstr(&dst, "P:") != S8_OK_OR_NEQ) {
		s8_fail("s8_prepend_*", "prepend chain failed",
		        (u32)dst.view.len, 0);
	}
	if (memcmp(buf, "P:S8:SV8-100200-3040-56-781.5000002.500000\n\r\nEND",
	           dst.view.len) != 0) {
		s8_fail("s8_prepend_*", "prepend output mismatch",
		        (u32)dst.view.len, 0);
	}

	/* 3. Insert suite (cursor == 0, middle, and cursor >= view.len) */
	s8_zero(&dst);
	s8_set_cstr(&dst, "[]");
	if (s8_insert_cstr(&dst, "MID", 1) != S8_OK_OR_NEQ ||
	    s8_insert(&dst, sub, 0) != S8_OK_OR_NEQ ||
	    s8_insert_sv8(&dst, v, 99) != S8_OK_OR_NEQ ||
	    s8_insert_byte(&dst, '!', 2) != S8_OK_OR_NEQ ||
	    s8_insert_i64(&dst, -1, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_u64(&dst, 2, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_i32(&dst, -3, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_u32(&dst, 4, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_i16(&dst, -5, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_u16(&dst, 6, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_i8(&dst, -7, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_u8(&dst, 8, 10, 4) != S8_OK_OR_NEQ ||
	    s8_insert_f32(&dst, 1.0f, 4) != S8_OK_OR_NEQ ||
	    s8_insert_f64(&dst, 2.0, 4) != S8_OK_OR_NEQ ||
	    s8_insert_lf(&dst, 4) != S8_OK_OR_NEQ ||
	    s8_insert_crlf(&dst, 4) != S8_OK_OR_NEQ) {
		s8_fail("s8_insert_*", "insert chain failed",
		        (u32)dst.view.len, 0);
	}
	if (memcmp(buf, "S8![", 4) != 0 ||
	    memcmp(buf + dst.view.len - 7, "MID]SV8", 7) != 0) {
		s8_fail("s8_insert_*", "insert boundary content mismatch",
		        (u32)dst.view.len, 0);
	}

	if (!s8_check_bytes(mem, 0, 16, 0xDD) ||
	    !s8_check_bytes(mem, 144, sizeof(mem), 0xDD)) {
		s8_fail("s8_app/pre/ins canary", "canary corrupted", 0, 0);
	}
}

static void
test_s8_printf_cmp_and_getters(void)
{
	c8  b1[64];
	c8  b2[64];
	s8  s1;
	s8  s2;
	sv8 slice;
	sv8 v;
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

	s8_init(&s1, b1, sizeof(b1));
	s8_init(&s2, b2, sizeof(b2));

	/* 1. s8_sprintf (overwrite + zero_tail), s8_asprintf, s8_psprintf, s8_isprintf */
	memset(b1, 0xEE, sizeof(b1));
	if (s8_sprintf(&slice, &s1, "Val=%d", 42) != S8_OK_OR_NEQ ||
	    s1.view.len != 6 || slice.len != 6 ||
	    memcmp(b1, "Val=42", 6) != 0 ||
	    !s8_check_bytes((const u8 *)b1, 6, sizeof(b1), 0x00)) {
		s8_fail("s8_sprintf", "overwrite or zero_tail failed",
		        (u32)s1.view.len, 0);
	}

	if (s8_asprintf(&slice, &s1, ":%s", "END") != S8_OK_OR_NEQ ||
	    s1.view.len != 10 || slice.len != 4 ||
	    memcmp(slice.data.cstr, ":END", 4) != 0 ||
	    memcmp(b1, "Val=42:END", 10) != 0) {
		s8_fail("s8_asprintf", "append printf mismatch",
		        (u32)s1.view.len, 0);
	}

	if (s8_psprintf(&slice, &s1, "[%X]", 0xABU) != S8_OK_OR_NEQ ||
	    s1.view.len != 14 || slice.len != 4 ||
	    memcmp(slice.data.cstr, "[AB]", 4) != 0 ||
	    memcmp(b1, "[AB]Val=42:END", 14) != 0) {
		s8_fail("s8_psprintf", "prepend printf mismatch",
		        (u32)s1.view.len, 0);
	}

	if (s8_isprintf(&slice, &s1, "(%s)", 4, "MID") != S8_OK_OR_NEQ ||
	    s1.view.len != 19 || slice.len != 5 ||
	    memcmp(slice.data.cstr, "(MID)", 5) != 0 ||
	    memcmp(b1, "[AB](MID)Val=42:END", 19) != 0) {
		s8_fail("s8_isprintf", "insert printf mismatch",
		        (u32)s1.view.len, 0);
	}

	/* 2. Comparison & predicate wrappers (s8_* and sv8_*_s8) */
	s8_set_cstr(&s1, "Alpha");
	s8_set_cstr(&s2, "Alpha");
	sv8_init(&v, "ALPHA", 5);

	if (s8_eq(s1, s2, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_eq_sv8(s1, v, 0) != S8_OK_OR_NEQ ||
	    s8_eq_cstr(s1, "Alpha", 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_cmp(s1, s2, 0) != S8_OK_OR_NEQ ||
	    s8_cmp_sv8(s1, v, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_cmp_cstr(s1, "Beta", 0) != S8_CMP_LT_OR_ISEQ_NEG ||
	    sv8_eq_s8(v, s1, 0) != SV8_OK_OR_NEQ ||
	    sv8_ieq_s8(v, s1, 0) != SV8_CMP_GT_OR_ISEQ ||
	    sv8_cmp_s8(v, s1, 0) != SV8_CMP_LT_OR_ISEQ_NEG ||
	    sv8_icmp_s8(v, s1, 0) != SV8_OK_OR_NEQ) {
		s8_fail("s8/sv8 cmp wrappers", "wrapper comparison mismatch",
		        0, 0);
	}

	/* Case-insensitive s8_* wrappers */
	if (s8_ieq(s1, s2, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_ieq_sv8(s1, v, 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_ieq_cstr(s1, "aLpHa", 0) != S8_CMP_GT_OR_ISEQ ||
	    s8_icmp(s1, s2, 0) != S8_OK_OR_NEQ ||
	    s8_icmp_sv8(s1, v, 0) != S8_OK_OR_NEQ ||
	    s8_icmp_cstr(s1, "beta", 0) != S8_CMP_LT_OR_ISEQ_NEG) {
		s8_fail("s8_icmp/ieq wrappers",
		        "case-insensitive wrapper mismatch", 0, 0);
	}

	s8_set_cstr(&s1, "0b1010");
	if (s8_isbinary(s1) != SV8_CMP_GT_OR_ISEQ) {
		s8_fail("s8_isbinary", "0b1010 failed", 0, 0);
	}
	s8_set_cstr(&s1, "0o755");
	if (s8_isoctal(s1) != SV8_CMP_GT_OR_ISEQ) {
		s8_fail("s8_isoctal", "0o755 failed", 0, 0);
	}
	s8_set_cstr(&s1, "-12345");
	if (s8_isinteger(s1) != SV8_CMP_GT_OR_ISEQ) {
		s8_fail("s8_isinteger", "-12345 failed", 0, 0);
	}
	s8_set_cstr(&s1, "0xCAFE");
	if (s8_ishex(s1) != SV8_CMP_GT_OR_ISEQ) {
		s8_fail("s8_ishex", "0xCAFE failed", 0, 0);
	}
	s8_set_cstr(&s1, "3.14");
	if (s8_isfloat(s1) != SV8_CMP_GT_OR_ISEQ) {
		s8_fail("s8_isfloat", "3.14 failed", 0, 0);
	}

	/* 3. Type getter wrappers (s8_get_*) */
	s8_set_cstr(&s1, "-128");
	if (s8_get_i8(&vi8, s1, 10) != S8_OK_OR_NEQ || vi8 != -128) {
		s8_fail("s8_get_i8", "-128 failed", 0, 0);
	}
	s8_set_cstr(&s1, "255");
	if (s8_get_u8(&vu8, s1, 10) != S8_OK_OR_NEQ || vu8 != 255) {
		s8_fail("s8_get_u8", "255 failed", 0, 0);
	}
	s8_set_cstr(&s1, "-32768");
	if (s8_get_i16(&vi16, s1, 10) != S8_OK_OR_NEQ || vi16 != -32768) {
		s8_fail("s8_get_i16", "-32768 failed", 0, 0);
	}
	s8_set_cstr(&s1, "65535");
	if (s8_get_u16(&vu16, s1, 10) != S8_OK_OR_NEQ || vu16 != 65535) {
		s8_fail("s8_get_u16", "65535 failed", 0, 0);
	}
	s8_set_cstr(&s1, "-2147483648");
	if (s8_get_i32(&vi32, s1, 10) != S8_OK_OR_NEQ ||
	    vi32 != (-2147483647 - 1)) {
		s8_fail("s8_get_i32", "-2147483648 failed", 0, 0);
	}
	s8_set_cstr(&s1, "4294967295");
	if (s8_get_u32(&vu32, s1, 10) != S8_OK_OR_NEQ ||
	    vu32 != 4294967295U) {
		s8_fail("s8_get_u32", "4294967295 failed", 0, 0);
	}
	s8_set_cstr(&s1, "-9876543210");
	if (s8_get_i64(&vi64, s1, 10) != S8_OK_OR_NEQ ||
	    vi64 != -9876543210L) {
		s8_fail("s8_get_i64", "-9876543210 failed", 0, 0);
	}
	s8_set_cstr(&s1, "9876543210");
	if (s8_get_u64(&vu64, s1, 10) != S8_OK_OR_NEQ ||
	    vu64 != 9876543210UL) {
		s8_fail("s8_get_u64", "9876543210 failed", 0, 0);
	}
	s8_set_cstr(&s1, "6.25");
	if (s8_get_f32(&vf32, s1) != S8_OK_OR_NEQ || vf32 != 6.25f ||
	    s8_get_f64(&vf64, s1) != S8_OK_OR_NEQ || vf64 != 6.25) {
		s8_fail("s8_get_f32/f64", "6.25 failed", 0, 0);
	}
}

static void
test_s8_stress_and_fuzz(void)
{
	static const c8 pool[] =
		"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_- ";
	u32 seed;
	usz iter;

	seed = 0x58B01234U;

	/* Tier 2 + Tier 3: 2,000-iteration canary-guarded differential fuzzer */
	for (iter = 0; iter < 2000; iter++) {
		u8      mem[192];
		c8      *buf;
		c8      ref[128];
		usz     cap;
		usz     ref_len;
		s8      str;
		usz     step;

		cap = 4 + (usz)(s8_rng(&seed) % 96U);
		memset(mem, 0xAA, sizeof(mem));
		buf = (c8 *)(mem + 16);

		if (s8_init(&str, buf, cap) != S8_OK_OR_NEQ) {
			s8_fail("s8 fuzz init", "init failed",
			        (u32)iter, (u32)cap);
		}
		ref_len = 0;

		for (step = 0; step < 8; step++) {
			u32 op;

			op = s8_rng(&seed) % 5U;

			if (op == 0) {
				/* s8_set_sv8 + verify zero_tail */
				c8      tmp[32];
				usz     tlen;
				sv8     tv;
				usz     k;
				ErrorS8 err;

				tlen = (usz)(s8_rng(&seed) % (cap + 8));
				if (tlen > sizeof(tmp)) {
					tlen = sizeof(tmp);
				}
				for (k = 0; k < tlen; k++) {
					tmp[k] = pool[s8_rng(&seed) % 65U];
				}
				sv8_init(&tv, tmp, tlen);
				err = s8_set_sv8(&str, tv);
				if (tlen <= cap) {
					if (err != S8_OK_OR_NEQ ||
					    !s8_check_bytes((const u8 *)buf,
					                    tlen, cap, 0x00)) {
						s8_fail("s8 fuzz set",
						        "set or zero_tail failed",
						        (u32)iter, (u32)tlen);
					}
					if (tlen > 0) {
						memcpy(ref, tmp, tlen);
					}
					ref_len = tlen;
				} else if (err !=
				           S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) {
					s8_fail("s8 fuzz set",
					        "expected bounds error",
					        (u32)iter, (u32)err);
				}
			} else if (op == 1) {
				/* s8_append_sv8 */
				c8      tmp[16];
				usz     tlen;
				sv8     tv;
				usz     k;
				ErrorS8 err;

				tlen = (usz)(s8_rng(&seed) % 16U);
				for (k = 0; k < tlen; k++) {
					tmp[k] = pool[s8_rng(&seed) % 65U];
				}
				sv8_init(&tv, tmp, tlen);
				err = s8_append_sv8(&str, tv);
				if (ref_len + tlen <= cap) {
					if (err != S8_OK_OR_NEQ) {
						s8_fail("s8 fuzz append",
						        "append failed",
						        (u32)iter, (u32)err);
					}
					if (tlen > 0) {
						memcpy(ref + ref_len,
						       tmp, tlen);
						ref_len += tlen;
					}
				} else if (err !=
				           S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) {
					s8_fail("s8 fuzz append",
					        "expected bounds error",
					        (u32)iter, (u32)err);
				}
			} else if (op == 2) {
				/* s8_prepend_sv8 */
				c8      tmp[16];
				usz     tlen;
				sv8     tv;
				usz     k;
				ErrorS8 err;

				tlen = (usz)(s8_rng(&seed) % 16U);
				for (k = 0; k < tlen; k++) {
					tmp[k] = pool[s8_rng(&seed) % 65U];
				}
				sv8_init(&tv, tmp, tlen);
				err = s8_prepend_sv8(&str, tv);
				if (ref_len + tlen <= cap) {
					if (err != S8_OK_OR_NEQ) {
						s8_fail("s8 fuzz prepend",
						        "prepend failed",
						        (u32)iter, (u32)err);
					}
					if (tlen > 0) {
						memmove(ref + tlen,
						        ref, ref_len);
						memcpy(ref, tmp, tlen);
						ref_len += tlen;
					}
				} else if (err !=
				           S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) {
					s8_fail("s8 fuzz prepend",
					        "expected bounds error",
					        (u32)iter, (u32)err);
				}
			} else if (op == 3) {
				/* s8_insert_sv8 (including cursor >= ref_len) */
				c8      tmp[12];
				usz     tlen;
				usz     cur;
				usz     ins_pos;
				sv8     tv;
				usz     k;
				ErrorS8 err;

				tlen = (usz)(s8_rng(&seed) % 12U);
				for (k = 0; k < tlen; k++) {
					tmp[k] = pool[s8_rng(&seed) % 65U];
				}
				cur = (usz)(s8_rng(&seed) % (cap + 4));
				sv8_init(&tv, tmp, tlen);
				err = s8_insert_sv8(&str, tv, cur);

				if (cur > cap || ref_len + tlen > cap) {
					if (err !=
					    S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) {
						s8_fail("s8 fuzz insert",
						        "expected bounds error",
						        (u32)iter, (u32)err);
					}
				} else {
					if (err != S8_OK_OR_NEQ) {
						s8_fail("s8 fuzz insert",
						        "insert failed",
						        (u32)iter, (u32)err);
					}
					ins_pos = (cur >= ref_len)
						  ? ref_len : cur;
					if (tlen > 0) {
						memmove(ref + ins_pos + tlen,
						        ref + ins_pos,
						        ref_len - ins_pos);
						memcpy(ref + ins_pos,
						       tmp, tlen);
						ref_len += tlen;
					}
				}
			} else {
				/* s8_isprintf vs s8_psprintf vs s8_asprintf */
				int     v_int;
				c8      fbuf[24];
				usz     flen;
				usz     cur;
				usz     ins_pos;
				sv8     out_v;
				ErrorS8 err;

				v_int = (int)(s8_rng(&seed) % 20000U) - 10000;
				flen = (usz)sprintf(fbuf, "<%d>", v_int);
				cur = (usz)(s8_rng(&seed) % (ref_len + 3));

				err = s8_isprintf(&out_v, &str, "<%d>",
				                  cur, v_int);
				if (cur > cap || ref_len + flen > cap) {
					if (err !=
					    S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT &&
					    err !=
					    S8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT) {
						s8_fail("s8 fuzz isprintf",
						        "expected bounds error",
						        (u32)iter, (u32)err);
					}
				} else {
					if (err != S8_OK_OR_NEQ ||
					    out_v.len != flen) {
						s8_fail("s8 fuzz isprintf",
						        "isprintf failed",
						        (u32)iter, (u32)err);
					}
					ins_pos = (cur >= ref_len)
						  ? ref_len : cur;
					memmove(ref + ins_pos + flen,
					        ref + ins_pos,
					        ref_len - ins_pos);
					memcpy(ref + ins_pos, fbuf, flen);
					ref_len += flen;
				}
			}

			if (str.view.len != ref_len ||
			    (ref_len > 0 &&
			     memcmp(buf, ref, ref_len) != 0)) {
				s8_fail("s8 fuzz state",
				        "buffer diverged from reference",
				        (u32)iter, (u32)step);
			}
		}

		if (!s8_check_bytes(mem, 0, 16, 0xAA) ||
		    !s8_check_bytes(mem, 16 + cap, sizeof(mem), 0xAA)) {
			s8_fail("s8 fuzz canary",
			        "out-of-bounds write detected",
			        (u32)iter, (u32)cap);
		}
	}
}

int
main(void)
{
	test_s8_init_and_set();
	test_s8_append_prepend_insert();
	test_s8_printf_cmp_and_getters();
	test_s8_stress_and_fuzz();

	printf("[PASS] All s8 tests (basic + stress + fuzz) passed.\n");
	return 0;
}

