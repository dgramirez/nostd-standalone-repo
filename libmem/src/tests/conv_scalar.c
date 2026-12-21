#include "conv/conv.h"

/* ========================================================================= *
 * SECTION 1A: Cross-Platform C89 Test Harness (Compiler & OS Agnostic)      *
 * ========================================================================= */

#ifdef _WIN32
#include <windows.h>
static void
test_puts(const char *s)
{
	HANDLE h;
	DWORD  len;
	DWORD  written;

	h = GetStdHandle(STD_OUTPUT_HANDLE);
	len = 0;
	while (s[len] != '\0') {
		len++;
	}
	WriteFile(h, s, len, &written, (LPOVERLAPPED)0);
}
#else
#include <unistd.h>
static void
test_puts(const char *s)
{
	usz len;

	len = 0;
	while (s[len] != '\0') {
		len++;
	}
	(void)write(1, s, len);
}
#endif

static usz g_tests_run    = 0;
static usz g_tests_failed = 0;

static void
test_put_u64(u64 val)
{
	char buf[24];
	int  i;

	if (val == 0) {
		test_puts("0");
		return;
	}

	i = 23;
	buf[i] = '\0';
	while (val > 0 && i > 0) {
		i--;
		buf[i] = (char)('0' + (val % 10U));
		val /= 10U;
	}
	test_puts(buf + i);
}

static void
test_put_i64(i64 val)
{
	u64 mag;

	if (val < 0) {
		test_puts("-");
		mag = (u64)(-(val + 1)) + 1U;
	} else {
		mag = (u64)val;
	}
	test_put_u64(mag);
}

static void
test_put_hex(usz val)
{
	char        buf[20];
	const char *hex;
	int         i;

	hex = "0123456789ABCDEF";
	i = 19;
	buf[i] = '\0';

	if (val == 0) {
		test_puts("0x0");
		return;
	}

	while (val > 0 && i > 2) {
		i--;
		buf[i] = hex[val & 0xFU];
		val >>= 4;
	}
	i--;
	buf[i] = 'x';
	i--;
	buf[i] = '0';
	test_puts(buf + i);
}

static void
test_pass(const char *msg)
{
	test_puts("[PASS] ");
	test_puts(msg);
	test_puts("\n");
}

static void
fail_i64(const char *fn, const char *msg, i64 a, const char *op, i64 b)
{
	g_tests_failed++;
	test_puts("[FAIL] ");
	test_puts(fn);
	test_puts(": ");
	test_puts(msg);
	test_puts(" [a = (");
	test_put_i64(a);
	test_puts(") [");
	test_puts(op);
	test_puts("] b = (");
	test_put_i64(b);
	test_puts(")]\n");
}

static void
fail_u64(const char *fn, const char *msg, u64 a, const char *op, u64 b)
{
	g_tests_failed++;
	test_puts("[FAIL] ");
	test_puts(fn);
	test_puts(": ");
	test_puts(msg);
	test_puts(" [a = (");
	test_put_u64(a);
	test_puts(") [");
	test_puts(op);
	test_puts("] b = (");
	test_put_u64(b);
	test_puts(")]\n");
}

static void
fail_ptr(const char *fn, const char *msg, const void *a, const char *op, const void *b)
{
	g_tests_failed++;
	test_puts("[FAIL] ");
	test_puts(fn);
	test_puts(": ");
	test_puts(msg);
	test_puts(" [a = (");
	test_put_hex((usz)a);
	test_puts(") [");
	test_puts(op);
	test_puts("] b = (");
	test_put_hex((usz)b);
	test_puts(")]\n");
}

static void
fail_str(const char *fn, const char *msg, cstr a, const char *op, cstr b)
{
	g_tests_failed++;
	test_puts("[FAIL] ");
	test_puts(fn);
	test_puts(": ");
	test_puts(msg);
	test_puts(" [a = (\"");
	test_puts(a != (cstr)0 ? a : "NULL");
	test_puts("\") [");
	test_puts(op);
	test_puts("] b = (\"");
	test_puts(b != (cstr)0 ? b : "NULL");
	test_puts("\")]\n");
}

#define CHECK_EQ_I64(fn, msg, a, b)                                         \
	do {                                                                \
		i64 va_;                                                    \
		i64 vb_;                                                    \
		g_tests_run++;                                              \
		va_ = (i64)(a);                                             \
		vb_ = (i64)(b);                                             \
		if (va_ != vb_) {                                           \
			fail_i64((fn), (msg), va_, "!=", vb_);              \
		}                                                           \
	} while (0)

#define CHECK_EQ_U64(fn, msg, a, b)                                         \
	do {                                                                \
		u64 va_;                                                    \
		u64 vb_;                                                    \
		g_tests_run++;                                              \
		va_ = (u64)(a);                                             \
		vb_ = (u64)(b);                                             \
		if (va_ != vb_) {                                           \
			fail_u64((fn), (msg), va_, "!=", vb_);              \
		}                                                           \
	} while (0)

#define CHECK_EQ_PTR(fn, msg, a, b)                                         \
	do {                                                                \
		const void *va_;                                            \
		const void *vb_;                                            \
		g_tests_run++;                                              \
		va_ = (const void *)(a);                                    \
		vb_ = (const void *)(b);                                    \
		if (va_ != vb_) {                                           \
			fail_ptr((fn), (msg), va_, "!=", vb_);              \
		}                                                           \
	} while (0)

/* ========================================================================= *
 * SECTION 1B: Reference Oracles & Float/Canary Helpers                      *
 * ========================================================================= */

static void
ref_fill(c8 *dst, c8 val, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		dst[i] = val;
	}
}

static usz
ref_slen(cstr s)
{
	usz i;

	i = 0;
	while (s[i] != 0) {
		i++;
	}
	return i;
}

static void
check_str_eq(const char *fn, const char *msg, cstr a, cstr b)
{
	usz i;

	g_tests_run++;
	if (a == (cstr)0 || b == (cstr)0) {
		if (a != b) {
			fail_str(fn, msg, a, "!=", b);
		}
		return;
	}
	for (i = 0; ; i++) {
		if (a[i] != b[i]) {
			fail_str(fn, msg, a, "!=", b);
			return;
		}
		if (a[i] == 0) {
			return;
		}
	}
}

static void
check_canary(const char *fn, const char *msg, cstr buf, usz start, usz end, c8 canary)
{
	usz i;

	g_tests_run++;
	for (i = start; i < end; i++) {
		if (buf[i] != canary) {
			fail_u64(fn, msg, (u64)(u8)buf[i], "CANARY_CORRUPT", (u64)(u8)canary);
			return;
		}
	}
}

static void
check_f64_near(const char *fn, const char *msg, f64 a, f64 b, f64 tol)
{
	f64 diff;
	f64 scale;

	g_tests_run++;
	diff = a - b;
	if (diff < 0.0) {
		diff = -diff;
	}
	scale = b < 0.0 ? -b : b;
	if (scale < 1.0) {
		scale = 1.0;
	}
	if (!(diff <= tol * scale)) {
		fail_i64(fn, msg, (i64)(a * 1000000.0), "FLOAT_MISMATCH", (i64)(b * 1000000.0));
	}
}

static u64
prng_next(u64 *state)
{
	u64 x;
	u64 mult;

	x = *state;
	x ^= x >> 12;
	x ^= x << 25;
	x ^= x >> 27;
	*state = x;
	mult = ((u64)0x2545F491U << 32) | (u64)0x4F6CDD1DU;
	return x * mult;
}

static int
ref_is_space(c8 c)
{
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f');
}

static int
ref_digit_val(c8 c)
{
	if (c >= '0' && c <= '9') {
		return (int)(c - '0');
	}
	if (c >= 'a' && c <= 'z') {
		return (int)(c - 'a') + 10;
	}
	if (c >= 'A' && c <= 'Z') {
		return (int)(c - 'A') + 10;
	}
	return -1;
}

static u64
ref_snto_u64(cstr str, int base, usz max_len)
{
	usz i;
	u64 acc;
	u64 umax;
	u64 cutoff;
	u64 cutlim;
	int neg;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	if (base != 0 && (base < 2 || base > 36)) {
		return 0;
	}

	i = 0;
	while (i < max_len && str[i] != 0 && ref_is_space(str[i])) {
		i++;
	}

	neg = 0;
	if (i < max_len && (str[i] == '+' || str[i] == '-')) {
		if (str[i] == '-') {
			neg = 1;
		}
		i++;
	}

	if (base == 0) {
		if (i + 1U < max_len && str[i] == '0' && (str[i + 1U] == 'x' || str[i + 1U] == 'X')) {
			base = 16;
			i += 2U;
		} else if (i < max_len && str[i] == '0') {
			base = 8;
		} else {
			base = 10;
		}
	} else if (base == 16) {
		if (i + 1U < max_len && str[i] == '0' && (str[i + 1U] == 'x' || str[i + 1U] == 'X')) {
			i += 2U;
		}
	}

	umax = ~(u64)0;
	cutoff = umax / (u64)base;
	cutlim = umax % (u64)base;
	acc = 0;

	while (i < max_len && str[i] != 0) {
		int d;

		d = ref_digit_val(str[i]);
		if (d < 0 || d >= base) {
			break;
		}
		if (acc > cutoff || (acc == cutoff && (u64)d > cutlim)) {
			acc = umax;
		} else {
			acc = acc * (u64)base + (u64)d;
		}
		i++;
	}

	if (neg && acc != umax) {
		return (u64)(0 - acc);
	}
	return acc;
}

static c8 *
ref_u64_tosn(c8 *out, u64 value, int base, usz max_len)
{
	char        tmp[72];
	const char *digits;
	usz         n;
	usz         i;

	if (out == (c8 *)0 || max_len == 0) {
		return out;
	}
	if (base < 2 || base > 36) {
		out[0] = 0;
		return out;
	}

	digits = "0123456789abcdefghijklmnopqrstuvwxyz";
	n = 0;
	if (value == 0) {
		tmp[n++] = '0';
	} else {
		while (value > 0) {
			tmp[n++] = digits[value % (u64)base];
			value /= (u64)base;
		}
	}

	for (i = 0; i < n && i + 1U < max_len; i++) {
		out[i] = (c8)tmp[n - 1U - i];
	}
	out[i] = 0;
	return out;
}

static c8 *
ref_i64_tosn(c8 *out, i64 value, int base, usz max_len)
{
	u64 mag;
	usz pos;

	if (out == (c8 *)0 || max_len == 0) {
		return out;
	}
	if (base < 2 || base > 36) {
		out[0] = 0;
		return out;
	}

	pos = 0;
	if (value < 0 && base == 10) {
		if (max_len == 1U) {
			out[0] = 0;
			return out;
		}
		out[pos++] = '-';
		mag = (u64)(-(value + 1)) + 1U;
	} else {
		mag = (u64)value;
	}

	ref_u64_tosn(out + pos, mag, base, max_len - pos);
	return out;
}

/* ========================================================================= *
 * SECTION 2A: ASCII-to-Integer Tests (Tier 1 Basic & Tier 2 Stress)         *
 * ========================================================================= */

static void
test_atoi_basic(void)
{
	/* Core 64-bit unsigned & signed */
	CHECK_EQ_U64("scalar_sto_u64", "decimal", scalar_sto_u64("1234567890", 10), 1234567890U);
	CHECK_EQ_U64("scalar_sto_u64", "hex with 0x prefix", scalar_sto_u64("0xDeadBeef", 16), 0xDEADBEEFU);
	CHECK_EQ_U64("scalar_sto_u64", "auto-base hex", scalar_sto_u64("0xCAFE", 0), 0xCAFEU);
	CHECK_EQ_U64("scalar_sto_u64", "auto-base octal", scalar_sto_u64("0o755", 0), 493U);
	CHECK_EQ_U64("scalar_sto_u64", "binary base 2", scalar_sto_u64("11010110", 2), 214U);
	CHECK_EQ_U64("scalar_sto_u64", "base 36", scalar_sto_u64("z9", 36), 1269U);

	CHECK_EQ_I64("scalar_sto_i64", "positive decimal", scalar_sto_i64("+4242", 10), 4242);
	CHECK_EQ_I64("scalar_sto_i64", "negative decimal", scalar_sto_i64("  -98765", 10), -98765);
	CHECK_EQ_I64("scalar_sto_i64", "negative hex auto-base", scalar_sto_i64("-0x100", 0), -256);

	/* Counted 64-bit */
	CHECK_EQ_U64("scalar_snto_u64", "bounded cut off", scalar_snto_u64("123456", 10, 4), 1234U);
	CHECK_EQ_I64("scalar_snto_i64", "bounded negative", scalar_snto_i64("-98765", 10, 4), -987);

	/* Width wrappers (Normal & Counted) */
	CHECK_EQ_U64("scalar_sto_u32", "basic u32", (u64)scalar_sto_u32("4294967295", 10), 0xFFFFFFFFU);
	CHECK_EQ_I64("scalar_sto_i32", "basic i32", (i64)scalar_sto_i32("-2147483648", 10), -2147483647 - 1);
	CHECK_EQ_U64("scalar_sto_u16", "basic u16", (u64)scalar_sto_u16("65535", 10), 65535U);
	CHECK_EQ_I64("scalar_sto_i16", "basic i16", (i64)scalar_sto_i16("-32768", 10), -32768);
	CHECK_EQ_U64("scalar_sto_u8", "basic u8", (u64)scalar_sto_u8("255", 10), 255U);
	CHECK_EQ_I64("scalar_sto_i8", "basic i8", (i64)scalar_sto_i8("-128", 10), -128);

	CHECK_EQ_U64("scalar_snto_u32", "counted u32", (u64)scalar_snto_u32("123456", 10, 3), 123U);
	CHECK_EQ_I64("scalar_snto_i32", "counted i32", (i64)scalar_snto_i32("-123456", 10, 4), -123);
	CHECK_EQ_U64("scalar_snto_u16", "counted u16", (u64)scalar_snto_u16("12345", 10, 3), 123U);
	CHECK_EQ_I64("scalar_snto_i16", "counted i16", (i64)scalar_snto_i16("-1234", 10, 4), -123);
	CHECK_EQ_U64("scalar_snto_u8", "counted u8", (u64)scalar_snto_u8("1234", 10, 2), 12U);
	CHECK_EQ_I64("scalar_snto_i8", "counted i8", (i64)scalar_snto_i8("-123", 10, 3), -12);

	test_pass("ASCII-to-Integer Tier 1 Basic Tests (sto_* & snto_*)");
}

static void
test_atoi_stress(void)
{
	u64 u64_max;
	i64 i64_max;
	i64 i64_min;

	u64_max = ~(u64)0;
	i64_max = (i64)(u64_max >> 1);
	i64_min = -i64_max - 1;

	/* Exact 64-bit boundary values */
	CHECK_EQ_U64("scalar_sto_u64", "UINT64_MAX", scalar_sto_u64("18446744073709551615", 10), u64_max);
	CHECK_EQ_U64("scalar_sto_u64", "UINT64_MAX hex", scalar_sto_u64("0xFFFFFFFFFFFFFFFF", 16), u64_max);
	CHECK_EQ_I64("scalar_sto_i64", "INT64_MAX", scalar_sto_i64("9223372036854775807", 10), i64_max);
	CHECK_EQ_I64("scalar_sto_i64", "INT64_MIN", scalar_sto_i64("-9223372036854775808", 10), i64_min);

	/* Whitespace, sign-only, invalid base, empty, and zero max_len edge cases */
	CHECK_EQ_U64("scalar_sto_u64", "empty string", scalar_sto_u64("", 10), 0);
	CHECK_EQ_U64("scalar_sto_u64", "whitespace only", scalar_sto_u64(" \t\n\r\v\f", 10), 0);
	CHECK_EQ_I64("scalar_sto_i64", "sign only minus", scalar_sto_i64("   -   ", 10), 0);
	CHECK_EQ_I64("scalar_sto_i64", "sign only plus", scalar_sto_i64("   +   ", 10), 0);
	CHECK_EQ_U64("scalar_sto_u64", "invalid base 1", scalar_sto_u64("123", 1), 0);
	CHECK_EQ_U64("scalar_sto_u64", "invalid base 37", scalar_sto_u64("123", 37), 0);

	CHECK_EQ_U64("scalar_snto_u64", "zero max_len", scalar_snto_u64("999", 10, 0), 0);
	CHECK_EQ_I64("scalar_snto_i64", "sign cut off at max_len 1", scalar_snto_i64("-999", 10, 1), 0);
	CHECK_EQ_U64("scalar_snto_u64", "0x cut off at max_len 2", scalar_snto_u64("0xFF", 16, 2), 0);
	CHECK_EQ_U64("scalar_snto_u64", "unterminated buffer", scalar_snto_u64("777888999", 10, 3), 777U);

	/* Trailing non-digit characters stop cleanly */
	CHECK_EQ_I64("scalar_sto_i64", "trailing alpha", scalar_sto_i64("  -1024xyz", 10), -1024);

	test_pass("ASCII-to-Integer Tier 2 Stress Tests (sto_* & snto_*)");
}

/* ========================================================================= *
 * SECTION 2B: ASCII-to-Integer Tests (Tier 3 PRNG Fuzzer - 10,000 Iters)    *
 * ========================================================================= */

static void
test_atoi_fuzz(void)
{
	u64 rng;
	c8  buf[96];
	usz iter;

	rng = ((u64)0x31415926U << 32) | (u64)0x53589793U;

	for (iter = 0; iter < 10000; iter++) {
		int base;
		usz off;
		usz max_l;
		usz op;

		off   = (usz)(prng_next(&rng) % 16U);
		base  = (int)(prng_next(&rng) % 35U) + 2;
		max_l = (usz)(prng_next(&rng) % 72U);
		op    = (usz)(prng_next(&rng) % 8U);

		if (op == 0) {
			/* Random u64 -> text -> sto_u64 & snto_u64 */
			u64 v;

			v = prng_next(&rng);
			ref_u64_tosn(buf + off, v, base, 72U);
			CHECK_EQ_U64("scalar_sto_u64", "PRNG round-trip u64",
			             scalar_sto_u64(buf + off, base), v);
			CHECK_EQ_U64("scalar_snto_u64", "PRNG bounded u64",
			             scalar_snto_u64(buf + off, base, max_l),
			             ref_snto_u64(buf + off, base, max_l));
		} else if (op == 1) {
			/* Random i64 -> base-10 text -> sto_i64 & snto_i64 */
			i64 v;

			v = (i64)prng_next(&rng);
			ref_i64_tosn(buf + off, v, 10, 72U);
			CHECK_EQ_I64("scalar_sto_i64", "PRNG round-trip i64",
			             scalar_sto_i64(buf + off, 10), v);
			CHECK_EQ_I64("scalar_snto_i64", "PRNG bounded i64",
			             scalar_snto_i64(buf + off, 10, max_l),
			             (i64)ref_snto_u64(buf + off, 10, max_l));
		} else if (op == 2) {
			/* Random u32 wrapper */
			u32 v;

			v = (u32)(prng_next(&rng) & 0xFFFFFFFFU);
			ref_u64_tosn(buf + off, (u64)v, base, 72U);
			CHECK_EQ_U64("scalar_sto_u32", "PRNG round-trip u32",
			             (u64)scalar_sto_u32(buf + off, base), (u64)v);
			CHECK_EQ_U64("scalar_snto_u32", "PRNG bounded u32",
			             (u64)scalar_snto_u32(buf + off, base, max_l),
			             (u64)(u32)ref_snto_u64(buf + off, base, max_l));
		} else if (op == 3) {
			/* Random i32 wrapper */
			i32 v;

			v = (i32)(prng_next(&rng) & 0xFFFFFFFFU);
			ref_i64_tosn(buf + off, (i64)v, 10, 72U);
			CHECK_EQ_I64("scalar_sto_i32", "PRNG round-trip i32",
			             (i64)scalar_sto_i32(buf + off, 10), (i64)v);
			CHECK_EQ_I64("scalar_snto_i32", "PRNG bounded i32",
			             (i64)scalar_snto_i32(buf + off, 10, max_l),
			             (i64)(i32)ref_snto_u64(buf + off, 10, max_l));
		} else if (op == 4) {
			/* Random u16 wrapper */
			u16 v;

			v = (u16)(prng_next(&rng) & 0xFFFFU);
			ref_u64_tosn(buf + off, (u64)v, base, 72U);
			CHECK_EQ_U64("scalar_sto_u16", "PRNG round-trip u16",
			             (u64)scalar_sto_u16(buf + off, base), (u64)v);
			CHECK_EQ_U64("scalar_snto_u16", "PRNG bounded u16",
			             (u64)scalar_snto_u16(buf + off, base, max_l),
			             (u64)(u16)ref_snto_u64(buf + off, base, max_l));
		} else if (op == 5) {
			/* Random i16 wrapper */
			i16 v;

			v = (i16)(prng_next(&rng) & 0xFFFFU);
			ref_i64_tosn(buf + off, (i64)v, 10, 72U);
			CHECK_EQ_I64("scalar_sto_i16", "PRNG round-trip i16",
			             (i64)scalar_sto_i16(buf + off, 10), (i64)v);
			CHECK_EQ_I64("scalar_snto_i16", "PRNG bounded i16",
			             (i64)scalar_snto_i16(buf + off, 10, max_l),
			             (i64)(i16)ref_snto_u64(buf + off, 10, max_l));
		} else if (op == 6) {
			/* Random u8 wrapper */
			u8 v;

			v = (u8)(prng_next(&rng) & 0xFFU);
			ref_u64_tosn(buf + off, (u64)v, base, 72U);
			CHECK_EQ_U64("scalar_sto_u8", "PRNG round-trip u8",
			             (u64)scalar_sto_u8(buf + off, base), (u64)v);
			CHECK_EQ_U64("scalar_snto_u8", "PRNG bounded u8",
			             (u64)scalar_snto_u8(buf + off, base, max_l),
			             (u64)(u8)ref_snto_u64(buf + off, base, max_l));
		} else {
			/* Random i8 wrapper */
			i8 v;

			v = (i8)(prng_next(&rng) & 0xFFU);
			ref_i64_tosn(buf + off, (i64)v, 10, 72U);
			CHECK_EQ_I64("scalar_sto_i8", "PRNG round-trip i8",
			             (i64)scalar_sto_i8(buf + off, 10), (i64)v);
			CHECK_EQ_I64("scalar_snto_i8", "PRNG bounded i8",
			             (i64)scalar_snto_i8(buf + off, 10, max_l),
			             (i64)(i8)ref_snto_u64(buf + off, 10, max_l));
		}
	}

	test_pass("ASCII-to-Integer Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * SECTION 3A: Integer-to-ASCII Tests (Tier 1 Basic & Tier 2 Stress)         *
 * ========================================================================= */

static void
test_itoa_basic(void)
{
	c8  buf[96];
	c8  *ret;

	/* Core 64-bit unsigned & signed */
	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_u64_tos(buf, 1234567890U, 10);
	CHECK_EQ_PTR("scalar_u64_tos", "return out pointer", ret, buf);
	check_str_eq("scalar_u64_tos", "decimal output", buf, "1234567890");
	check_canary("scalar_u64_tos", "trailing canary", buf, 11, 96, (c8)0xCC);

	ret = scalar_u64_tos(buf, 0xDEADBEEFU, 16);
	CHECK_EQ_PTR("scalar_u64_tos", "hex return pointer", ret, buf);
	check_str_eq("scalar_u64_tos", "hex output", buf, "deadbeef");

	ret = scalar_u64_tos(buf, 214U, 2);
	check_str_eq("scalar_u64_tos", "binary output", buf, "11010110");

	ret = scalar_i64_tos(buf, -98765, 10);
	CHECK_EQ_PTR("scalar_i64_tos", "negative return pointer", ret, buf);
	check_str_eq("scalar_i64_tos", "negative decimal", buf, "-98765");

	/* Counted 64-bit: exact fit succeeds, too-small max_len returns NULL */
	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_u64_tosn(buf, 123456U, 10, 7);
	CHECK_EQ_PTR("scalar_u64_tosn", "exact fit return pointer", ret, buf);
	check_str_eq("scalar_u64_tosn", "exact fit output", buf, "123456");
	check_canary("scalar_u64_tosn", "trailing canary", buf, 7, 96, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_u64_tosn(buf, 123456U, 10, 6);
	CHECK_EQ_PTR("scalar_u64_tosn", "too-small max_len returns NULL", ret, (void *)0);
	check_canary("scalar_u64_tosn", "untouched buffer on overflow", buf, 0, 96, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_i64_tosn(buf, -98765, 10, 7);
	CHECK_EQ_PTR("scalar_i64_tosn", "negative exact fit return ptr", ret, buf);
	check_str_eq("scalar_i64_tosn", "negative exact fit output", buf, "-98765");

	ret = scalar_i64_tosn(buf, -98765, 10, 6);
	CHECK_EQ_PTR("scalar_i64_tosn", "negative too-small returns NULL", ret, (void *)0);

	/* Width wrappers (Normal & Counted) */
	scalar_u32_tos(buf, 0xFFFFFFFFU, 10);
	check_str_eq("scalar_u32_tos", "UINT32_MAX", buf, "4294967295");
	scalar_i32_tos(buf, (i32)(-2147483647 - 1), 10);
	check_str_eq("scalar_i32_tos", "INT32_MIN", buf, "-2147483648");

	scalar_u16_tos(buf, 65535U, 10);
	check_str_eq("scalar_u16_tos", "UINT16_MAX", buf, "65535");
	scalar_i16_tos(buf, (i16)-32768, 10);
	check_str_eq("scalar_i16_tos", "INT16_MIN", buf, "-32768");

	scalar_u8_tos(buf, 255U, 10);
	check_str_eq("scalar_u8_tos", "UINT8_MAX", buf, "255");
	scalar_i8_tos(buf, (i8)-128, 10);
	check_str_eq("scalar_i8_tos", "INT8_MIN", buf, "-128");

	CHECK_EQ_PTR("scalar_u32_tosn", "counted u32 fit", scalar_u32_tosn(buf, 123456U, 10, 7), buf);
	check_str_eq("scalar_u32_tosn", "counted u32 output", buf, "123456");
	CHECK_EQ_PTR("scalar_u32_tosn", "counted u32 overflow", scalar_u32_tosn(buf, 123456U, 10, 6), (void *)0);

	CHECK_EQ_PTR("scalar_i32_tosn", "counted i32 fit", scalar_i32_tosn(buf, -123456, 10, 8), buf);
	check_str_eq("scalar_i32_tosn", "counted i32 output", buf, "-123456");
	CHECK_EQ_PTR("scalar_i32_tosn", "counted i32 overflow", scalar_i32_tosn(buf, -123456, 10, 7), (void *)0);

	CHECK_EQ_PTR("scalar_u16_tosn", "counted u16 fit", scalar_u16_tosn(buf, 12345U, 10, 6), buf);
	CHECK_EQ_PTR("scalar_u16_tosn", "counted u16 overflow", scalar_u16_tosn(buf, 12345U, 10, 5), (void *)0);
	CHECK_EQ_PTR("scalar_i16_tosn", "counted i16 fit", scalar_i16_tosn(buf, (i16)-1234, 10, 6), buf);
	CHECK_EQ_PTR("scalar_i16_tosn", "counted i16 overflow", scalar_i16_tosn(buf, (i16)-1234, 10, 5), (void *)0);
	CHECK_EQ_PTR("scalar_u8_tosn", "counted u8 fit", scalar_u8_tosn(buf, 255U, 10, 4), buf);
	CHECK_EQ_PTR("scalar_u8_tosn", "counted u8 overflow", scalar_u8_tosn(buf, 255U, 10, 3), (void *)0);
	CHECK_EQ_PTR("scalar_i8_tosn", "counted i8 fit", scalar_i8_tosn(buf, (i8)-128, 10, 5), buf);
	CHECK_EQ_PTR("scalar_i8_tosn", "counted i8 overflow", scalar_i8_tosn(buf, (i8)-128, 10, 4), (void *)0);

	test_pass("Integer-to-ASCII Tier 1 Basic Tests (*_tos & *_tosn)");
}

static void
test_itoa_stress(void)
{
	c8  buf[96];
	u64 u64_max;
	i64 i64_max;
	i64 i64_min;
	usz off;

	u64_max = ~(u64)0;
	i64_max = (i64)(u64_max >> 1);
	i64_min = -i64_max - 1;

	/* Zero & exact 64-bit extremes */
	scalar_u64_tos(buf, 0, 10);
	check_str_eq("scalar_u64_tos", "zero decimal", buf, "0");
	scalar_i64_tos(buf, 0, 10);
	check_str_eq("scalar_i64_tos", "zero signed", buf, "0");

	scalar_u64_tos(buf, u64_max, 10);
	check_str_eq("scalar_u64_tos", "UINT64_MAX decimal", buf, "18446744073709551615");
	scalar_u64_tos(buf, u64_max, 16);
	check_str_eq("scalar_u64_tos", "UINT64_MAX hex", buf, "ffffffffffffffff");
	scalar_i64_tos(buf, i64_max, 10);
	check_str_eq("scalar_i64_tos", "INT64_MAX decimal", buf, "9223372036854775807");
	scalar_i64_tos(buf, i64_min, 10);
	check_str_eq("scalar_i64_tos", "INT64_MIN decimal", buf, "-9223372036854775808");

	/* NULL, zero max_len, 1-byte max_len, and invalid base edge cases */
	CHECK_EQ_PTR("scalar_u64_tosn", "NULL out", scalar_u64_tosn((c8 *)0, 42U, 10, 10), (void *)0);
	CHECK_EQ_PTR("scalar_i64_tosn", "NULL out", scalar_i64_tosn((c8 *)0, -42, 10, 10), (void *)0);

	ref_fill(buf, (c8)0xAA, 96);
	CHECK_EQ_PTR("scalar_u64_tosn", "zero max_len returns NULL", scalar_u64_tosn(buf, 999U, 10, 0), (void *)0);
	CHECK_EQ_PTR("scalar_u64_tosn", "max_len == 1 returns NULL", scalar_u64_tosn(buf, 999U, 10, 1), (void *)0);
	CHECK_EQ_PTR("scalar_i64_tosn", "max_len == 2 on negative returns NULL", scalar_i64_tosn(buf, -999, 10, 2), (void *)0);
	check_canary("scalar_u64_tosn", "untouched buffer on overflow", buf, 0, 96, (c8)0xAA);

	CHECK_EQ_PTR("scalar_u64_tos", "invalid base 1 returns NULL", scalar_u64_tos(buf, 123U, 1), (void *)0);
	CHECK_EQ_PTR("scalar_u64_tos", "invalid base 37 returns NULL", scalar_u64_tos(buf, 123U, 37), (void *)0);

	/* Alignment sweep (0..15) for base-2 64-bit output */
	for (off = 0; off < 16; off++) {
		ref_fill(buf, (c8)0x5A, 96);
		scalar_u64_tos(buf + off, u64_max, 2);
		check_canary("scalar_u64_tos", "leading canary", buf, 0, off, (c8)0x5A);
		check_canary("scalar_u64_tos", "trailing canary", buf, off + 65U, 96, (c8)0x5A);
	}

	test_pass("Integer-to-ASCII Tier 2 Stress Tests (*_tos & *_tosn)");
}

/* ========================================================================= *
 * SECTION 3B: Integer-to-ASCII Tests (Tier 3 PRNG Fuzzer - 10,000 Iters)    *
 * ========================================================================= */

static void
test_itoa_fuzz(void)
{
	u64 rng;
	c8  out[128];
	c8  ref_out[128];
	usz iter;

	rng = ((u64)0x27182818U << 32) | (u64)0x28459045U;

	for (iter = 0; iter < 10000; iter++) {
		int base;
		usz off;
		usz max_l;
		usz op;
		usz needed;
		c8  *ret;

		off   = (usz)(prng_next(&rng) % 16U);
		base  = (int)(prng_next(&rng) % 35U) + 2;
		max_l = (usz)(prng_next(&rng) % 72U);
		op    = (usz)(prng_next(&rng) % 8U);

		ref_fill(out, (c8)0x5A, 128);
		ref_fill(ref_out, (c8)0x5A, 128);

		if (op == 0) {
			/* u64_tos & u64_tosn */
			u64 v;

			v = prng_next(&rng);
			scalar_u64_tos(out + off, v, base);
			ref_u64_tosn(ref_out + off, v, base, 96U);
			check_str_eq("scalar_u64_tos", "PRNG fuzzer u64_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ref_fill(out, (c8)0x5A, 128);
			ret = scalar_u64_tosn(out + off, v, base, max_l);
			if (max_l < needed) {
				CHECK_EQ_PTR("scalar_u64_tosn", "overflow returns NULL", ret, (void *)0);
			} else {
				CHECK_EQ_PTR("scalar_u64_tosn", "fit returns out", ret, out + off);
				check_str_eq("scalar_u64_tosn", "PRNG fuzzer u64_tosn", out + off, ref_out + off);
				check_canary("scalar_u64_tosn", "trailing canary", out, off + needed, 128, (c8)0x5A);
			}
		} else if (op == 1) {
			/* i64_tos & i64_tosn */
			i64 v;

			v = (i64)prng_next(&rng);
			scalar_i64_tos(out + off, v, 10);
			ref_i64_tosn(ref_out + off, v, 10, 96U);
			check_str_eq("scalar_i64_tos", "PRNG fuzzer i64_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ref_fill(out, (c8)0x5A, 128);
			ret = scalar_i64_tosn(out + off, v, 10, max_l);
			if (max_l < needed) {
				CHECK_EQ_PTR("scalar_i64_tosn", "overflow returns NULL", ret, (void *)0);
			} else {
				CHECK_EQ_PTR("scalar_i64_tosn", "fit returns out", ret, out + off);
				check_str_eq("scalar_i64_tosn", "PRNG fuzzer i64_tosn", out + off, ref_out + off);
				check_canary("scalar_i64_tosn", "trailing canary", out, off + needed, 128, (c8)0x5A);
			}
		} else if (op == 2) {
			/* u32_tos & u32_tosn */
			u32 v;

			v = (u32)(prng_next(&rng) & 0xFFFFFFFFU);
			scalar_u32_tos(out + off, v, base);
			ref_u64_tosn(ref_out + off, (u64)v, base, 96U);
			check_str_eq("scalar_u32_tos", "PRNG fuzzer u32_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_u32_tosn(out + off, v, base, max_l);
			CHECK_EQ_PTR("scalar_u32_tosn", "PRNG fuzzer u32_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		} else if (op == 3) {
			/* i32_tos & i32_tosn */
			i32 v;

			v = (i32)(prng_next(&rng) & 0xFFFFFFFFU);
			scalar_i32_tos(out + off, v, 10);
			ref_i64_tosn(ref_out + off, (i64)v, 10, 96U);
			check_str_eq("scalar_i32_tos", "PRNG fuzzer i32_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_i32_tosn(out + off, v, 10, max_l);
			CHECK_EQ_PTR("scalar_i32_tosn", "PRNG fuzzer i32_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		} else if (op == 4) {
			/* u16_tos & u16_tosn */
			u16 v;

			v = (u16)(prng_next(&rng) & 0xFFFFU);
			scalar_u16_tos(out + off, v, base);
			ref_u64_tosn(ref_out + off, (u64)v, base, 96U);
			check_str_eq("scalar_u16_tos", "PRNG fuzzer u16_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_u16_tosn(out + off, v, base, max_l);
			CHECK_EQ_PTR("scalar_u16_tosn", "PRNG fuzzer u16_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		} else if (op == 5) {
			/* i16_tos & i16_tosn */
			i16 v;

			v = (i16)(prng_next(&rng) & 0xFFFFU);
			scalar_i16_tos(out + off, v, 10);
			ref_i64_tosn(ref_out + off, (i64)v, 10, 96U);
			check_str_eq("scalar_i16_tos", "PRNG fuzzer i16_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_i16_tosn(out + off, v, 10, max_l);
			CHECK_EQ_PTR("scalar_i16_tosn", "PRNG fuzzer i16_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		} else if (op == 6) {
			/* u8_tos & u8_tosn */
			u8 v;

			v = (u8)(prng_next(&rng) & 0xFFU);
			scalar_u8_tos(out + off, v, base);
			ref_u64_tosn(ref_out + off, (u64)v, base, 96U);
			check_str_eq("scalar_u8_tos", "PRNG fuzzer u8_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_u8_tosn(out + off, v, base, max_l);
			CHECK_EQ_PTR("scalar_u8_tosn", "PRNG fuzzer u8_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		} else {
			/* i8_tos & i8_tosn */
			i8 v;

			v = (i8)(prng_next(&rng) & 0xFFU);
			scalar_i8_tos(out + off, v, 10);
			ref_i64_tosn(ref_out + off, (i64)v, 10, 96U);
			check_str_eq("scalar_i8_tos", "PRNG fuzzer i8_tos", out + off, ref_out + off);

			needed = ref_slen(ref_out + off) + 1U;
			ret = scalar_i8_tosn(out + off, v, 10, max_l);
			CHECK_EQ_PTR("scalar_i8_tosn", "PRNG fuzzer i8_tosn ptr",
			             ret, (max_l < needed) ? (void *)0 : (void *)(out + off));
		}
	}

	test_pass("Integer-to-ASCII Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * SECTION 4A: Floating-Point Conversion Tests (Tier 1 Basic & Tier 2 Stress)*
 * ========================================================================= */

static void
test_float_basic(void)
{
	c8  buf[96];
	c8  *ret;

	/* ASCII to f64 & f32 */
	check_f64_near("scalar_sto_f64", "positive decimal", scalar_sto_f64("123.456"), 123.456, 1e-12);
	check_f64_near("scalar_sto_f64", "negative decimal", scalar_sto_f64("  -0.0078125"), -0.0078125, 1e-15);
	check_f64_near("scalar_sto_f64", "scientific notation", scalar_sto_f64("6.022e23"), 6.022e23, 1e-12);
	check_f64_near("scalar_sto_f64", "negative exponent", scalar_sto_f64("1.5E-4"), 0.00015, 1e-15);

	check_f64_near("scalar_sto_f32", "positive f32", (f64)scalar_sto_f32("3.14159"), 3.14159, 1e-5);
	check_f64_near("scalar_sto_f32", "negative f32", (f64)scalar_sto_f32("-42.25"), -42.25, 1e-6);

	/* Counted ASCII to f64 & f32 */
	check_f64_near("scalar_snto_f64", "bounded cut off", scalar_snto_f64("123.456789", 6), 123.45, 1e-12);
	check_f64_near("scalar_snto_f32", "bounded cut off f32", (f64)scalar_snto_f32("-12.3456", 5), -12.3, 1e-5);

	/* f64 & f32 to ASCII */
	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_f64_tos(buf, 3.14159, 4);
	CHECK_EQ_PTR("scalar_f64_tos", "return out pointer", ret, buf);
	check_str_eq("scalar_f64_tos", "f64 4-digit precision", buf, "3.1416");
	check_canary("scalar_f64_tos", "trailing canary", buf, 7, 96, (c8)0xCC);

	ret = scalar_f32_tos(buf, (f32)-12.5, 2);
	CHECK_EQ_PTR("scalar_f32_tos", "f32 return out pointer", ret, buf);
	check_str_eq("scalar_f32_tos", "f32 2-digit precision", buf, "-12.50");

	/* Counted f64 & f32 to ASCII: exact fit succeeds, too-small max_len returns NULL */
	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_f64_tosn(buf, 123.4567, 3, 8);
	CHECK_EQ_PTR("scalar_f64_tosn", "exact fit return pointer", ret, buf);
	check_str_eq("scalar_f64_tosn", "exact fit output", buf, "123.457");
	check_canary("scalar_f64_tosn", "trailing canary", buf, 8, 96, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_f64_tosn(buf, 123.4567, 3, 7);
	CHECK_EQ_PTR("scalar_f64_tosn", "too-small max_len returns NULL", ret, (void *)0);
	check_canary("scalar_f64_tosn", "untouched buffer on overflow", buf, 0, 96, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 96);
	ret = scalar_f32_tosn(buf, (f32)-9.875, 2, 6);
	CHECK_EQ_PTR("scalar_f32_tosn", "exact fit return pointer", ret, buf);
	check_str_eq("scalar_f32_tosn", "exact fit f32 output", buf, "-9.88");
	check_canary("scalar_f32_tosn", "trailing canary", buf, 6, 96, (c8)0xCC);

	ret = scalar_f32_tosn(buf, (f32)-9.875, 2, 5);
	CHECK_EQ_PTR("scalar_f32_tosn", "too-small max_len returns NULL", ret, (void *)0);

	test_pass("Floating-Point Tier 1 Basic Tests (sto_f* & f*_tos)");
}

static void
test_float_stress(void)
{
	c8  buf[96];
	f64 v64;
	f32 v32;

	/* Zero, leading/trailing dot, sign-only, and zero max_len edge cases */
	check_f64_near("scalar_sto_f64", "zero", scalar_sto_f64("0.0"), 0.0, 1e-15);
	check_f64_near("scalar_sto_f64", "negative zero", scalar_sto_f64("-0.0"), 0.0, 1e-15);
	check_f64_near("scalar_sto_f64", "leading decimal dot", scalar_sto_f64(".25"), 0.25, 1e-15);
	check_f64_near("scalar_sto_f64", "trailing decimal dot", scalar_sto_f64("42."), 42.0, 1e-15);
	check_f64_near("scalar_sto_f64", "empty string", scalar_sto_f64(""), 0.0, 1e-15);
	check_f64_near("scalar_sto_f64", "sign only", scalar_sto_f64("-"), 0.0, 1e-15);

	check_f64_near("scalar_snto_f64", "zero max_len", scalar_snto_f64("99.9", 0), 0.0, 1e-15);
	check_f64_near("scalar_snto_f64", "cut before exponent digits", scalar_snto_f64("1.5e10", 4), 1.5, 1e-12);
	check_f64_near("scalar_snto_f32", "zero max_len f32", (f64)scalar_snto_f32("99.9", 0), 0.0, 1e-15);

	/* Inf & NaN checks (IEEE 754 self-inequality for NaN, inf > large finite) */
	v64 = scalar_sto_f64("inf");
	CHECK_EQ_I64("scalar_sto_f64", "positive inf", (v64 > 1e300) ? 1 : 0, 1);
	v64 = scalar_sto_f64("-INFINITY");
	CHECK_EQ_I64("scalar_sto_f64", "negative infinity", (v64 < -1e300) ? 1 : 0, 1);
	v64 = scalar_sto_f64("nan");
	CHECK_EQ_I64("scalar_sto_f64", "NaN self-inequality", (v64 != v64) ? 1 : 0, 1);

	v32 = scalar_sto_f32("inf");
	CHECK_EQ_I64("scalar_sto_f32", "positive inf f32", (v32 > 1e30f) ? 1 : 0, 1);
	v32 = scalar_sto_f32("NaN");
	CHECK_EQ_I64("scalar_sto_f32", "NaN self-inequality f32", (v32 != v32) ? 1 : 0, 1);

	/* Precision 0, NULL out, zero max_len, and 1-byte max_len on f*_tos / f*_tosn */
	scalar_f64_tos(buf, 7.6, 0);
	check_str_eq("scalar_f64_tos", "zero precision rounds", buf, "8");

	CHECK_EQ_PTR("scalar_f64_tosn", "NULL out", scalar_f64_tosn((c8 *)0, 1.5, 2, 10), (void *)0);
	CHECK_EQ_PTR("scalar_f32_tosn", "NULL out", scalar_f32_tosn((c8 *)0, 1.5f, 2, 10), (void *)0);

	ref_fill(buf, (c8)0xAA, 96);
	CHECK_EQ_PTR("scalar_f64_tosn", "zero max_len returns NULL", scalar_f64_tosn(buf, 12.34, 2, 0), (void *)0);
	CHECK_EQ_PTR("scalar_f64_tosn", "max_len == 1 returns NULL", scalar_f64_tosn(buf, 12.34, 2, 1), (void *)0);
	check_canary("scalar_f64_tosn", "untouched buffer on overflow", buf, 0, 96, (c8)0xAA);

	test_pass("Floating-Point Tier 2 Stress Tests (sto_f* & f*_tos)");
}

/* ========================================================================= *
 * SECTION 4B: Floating-Point PRNG Fuzzer (10,000 Iters) & Top-Level Runner  *
 * ========================================================================= */

static void
test_float_fuzz(void)
{
	u64 rng;
	c8  buf[96];
	c8  sub[96];
	usz iter;

	rng = ((u64)0x14142135U << 32) | (u64)0x62373095U;

	for (iter = 0; iter < 10000; iter++) {
		i64 int_part;
		u64 frac_part;
		f64 val;
		f64 parsed64;
		f32 parsed32;
		int prec;
		usz off;
		usz max_l;
		usz slen;
		usz needed;
		usz cut;
		c8  *ret;

		off = (usz)(prng_next(&rng) % 16U);
		prec = (int)(prng_next(&rng) % 7U);
		int_part = (i64)(prng_next(&rng) % 200000U) - 100000;
		frac_part = prng_next(&rng) % 1000000U;
		val = (f64)int_part + ((int_part < 0 ? -1.0 : 1.0) * ((f64)frac_part / 1000000.0));

		/* f64_tos -> sto_f64 round-trip */
		ref_fill(buf, (c8)0x5A, 96);
		scalar_f64_tos(buf + off, val, prec);
		slen = ref_slen(buf + off);
		needed = slen + 1U;
		check_canary("scalar_f64_tos", "trailing canary", buf, off + needed, 96, (c8)0x5A);

		parsed64 = scalar_sto_f64(buf + off);
		check_f64_near("scalar_sto_f64", "PRNG f64 round-trip", parsed64, val, 1.5e-1);

		/* f64_tosn all-or-nothing capacity check */
		max_l = (usz)(prng_next(&rng) % 24U);
		ref_fill(sub, (c8)0xA5, 96);
		ret = scalar_f64_tosn(sub + off, val, prec, max_l);
		if (max_l < needed) {
			CHECK_EQ_PTR("scalar_f64_tosn", "overflow returns NULL", ret, (void *)0);
			check_canary("scalar_f64_tosn", "untouched buffer on overflow", sub, 0, 96, (c8)0xA5);
		} else {
			CHECK_EQ_PTR("scalar_f64_tosn", "fit returns out", ret, sub + off);
			check_str_eq("scalar_f64_tosn", "PRNG f64_tosn output", sub + off, buf + off);
			check_canary("scalar_f64_tosn", "trailing canary", sub, off + needed, 96, (c8)0xA5);
		}

		/* snto_f64 bounded prefix parity with sto_f64 on copied prefix */
		if (slen > 0) {
			usz i;

			cut = (usz)(prng_next(&rng) % (slen + 2U));
			for (i = 0; i < cut && i < slen; i++) {
				sub[i] = buf[off + i];
			}
			sub[i] = 0;
			check_f64_near("scalar_snto_f64", "PRNG bounded f64",
			               scalar_snto_f64(buf + off, cut),
			               scalar_sto_f64(sub),
			               1e-12);
		}

		/* f32_tos -> sto_f32 & f32_tosn round-trip */
		ref_fill(buf, (c8)0x5A, 96);
		scalar_f32_tos(buf + off, (f32)val, prec);
		slen = ref_slen(buf + off);
		needed = slen + 1U;
		parsed32 = scalar_sto_f32(buf + off);
		check_f64_near("scalar_sto_f32", "PRNG f32 round-trip", (f64)parsed32, val, 1.5e-1);

		ref_fill(sub, (c8)0xA5, 96);
		ret = scalar_f32_tosn(sub + off, (f32)val, prec, max_l);
		if (max_l < needed) {
			CHECK_EQ_PTR("scalar_f32_tosn", "overflow returns NULL", ret, (void *)0);
		} else {
			CHECK_EQ_PTR("scalar_f32_tosn", "fit returns out", ret, sub + off);
			check_str_eq("scalar_f32_tosn", "PRNG f32_tosn output", sub + off, buf + off);
		}

		if (slen > 0) {
			usz i;

			cut = (usz)(prng_next(&rng) % (slen + 2U));
			for (i = 0; i < cut && i < slen; i++) {
				sub[i] = buf[off + i];
			}
			sub[i] = 0;
			check_f64_near("scalar_snto_f32", "PRNG bounded f32",
			               (f64)scalar_snto_f32(buf + off, cut),
			               (f64)scalar_sto_f32(sub),
			               1e-5);
		}
	}

	test_pass("Floating-Point Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * Top-Level Runner (Returns 0 on full pass, non-zero failure count)         *
 * ========================================================================= */

static usz
run_scalar_conv_tests(void)
{
	g_tests_run    = 0;
	g_tests_failed = 0;

	/* Module 1: ASCII-to-Integer (sto_* & snto_*) */
	test_atoi_basic();
	test_atoi_stress();
	test_atoi_fuzz();

	/* Module 2: Integer-to-ASCII (*_tos & *_tosn) */
	test_itoa_basic();
	test_itoa_stress();
	test_itoa_fuzz();

	/* Module 3: Floating-Point (sto_f* & f*_tos) */
	test_float_basic();
	test_float_stress();
	test_float_fuzz();

	if (g_tests_failed == 0) {
		test_pass("ALL SCALAR CONVERSION TESTS COMPLETED SUCCESSFULLY");
	}

	return g_tests_failed;
}

int main()
{
	run_scalar_conv_tests();
	return 0;
}

