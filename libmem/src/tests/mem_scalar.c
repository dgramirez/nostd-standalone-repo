#include "mem/mem.h"

/* ========================================================================= *
 * SECTION 1: Explicit C89 Test Harness & Reference Oracles                  *
 * ========================================================================= */
static usz g_tests_run    = 0;
static usz g_tests_failed = 0;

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

static int
sign_of(int x)
{
	return (x > 0) - (x < 0);
}

static void
ref_fill(u8 *dst, u8 val, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		dst[i] = val;
	}
}

static void
ref_cpy(u8 *dst, const u8 *src, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		dst[i] = src[i];
	}
}

static void
ref_mov(u8 *dst, const u8 *src, usz len)
{
	usz i;

	if (dst == src || len == 0) {
		return;
	}
	if (dst < src) {
		for (i = 0; i < len; i++) {
			dst[i] = src[i];
		}
	} else {
		for (i = len; i > 0; i--) {
			dst[i - 1] = src[i - 1];
		}
	}
}

static int
ref_cmp(const u8 *b1, const u8 *b2, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		if (b1[i] != b2[i]) {
			return (int)b1[i] - (int)b2[i];
		}
	}
	return 0;
}

static void
check_mem_eq(const char *fn, const char *msg, const u8 *a, const u8 *b, usz len)
{
	usz i;

	g_tests_run++;
	for (i = 0; i < len; i++) {
		if (a[i] != b[i]) {
			fail_u64(fn, msg, (u64)a[i], "BYTE_MISMATCH", (u64)b[i]);
			return;
		}
	}
}

static void
check_canary(const char *fn, const char *msg, const u8 *buf, usz start, usz end, u8 canary)
{
	usz i;

	g_tests_run++;
	for (i = start; i < end; i++) {
		if (buf[i] != canary) {
			fail_u64(fn, msg, (u64)buf[i], "CANARY_CORRUPT", (u64)canary);
			return;
		}
	}
}

static const u8 *
ref_chr(const u8 *src, u8 val, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		if (src[i] == val) {
			return src + i;
		}
	}
	return (const u8 *)0;
}

static const u8 *
ref_rchr(const u8 *src, u8 val, usz len)
{
	usz i;

	for (i = len; i > 0; i--) {
		if (src[i - 1] == val) {
			return src + (i - 1);
		}
	}
	return (const u8 *)0;
}

static const u8 *
ref_mem(const u8 *h, usz hlen, const u8 *n, usz nlen)
{
	usz i;

	if (nlen == 0) {
		return h;
	}
	if (hlen < nlen) {
		return (const u8 *)0;
	}
	for (i = 0; i <= hlen - nlen; i++) {
		if (ref_cmp(h + i, n, nlen) == 0) {
			return h + i;
		}
	}
	return (const u8 *)0;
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

static void
prng_fill(u64 *state, u8 *buf, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		buf[i] = (u8)(prng_next(state) & 0xFFU);
	}
}

/* ========================================================================= *
 * SECTION 2: Normal Memory Functions (mcpy, mmov, mcmp, meq)                *
 * ========================================================================= */
static void
test_mem_normal_regular(void)
{
	u8   src[64];
	u8   dst[64];
	u8   cmp_buf[64];
	void *ret;
	usz  i;

	for (i = 0; i < 64; i++) {
		src[i] = (u8)(i + 1);
		cmp_buf[i] = (u8)(i + 1);
	}

	/* mcpy */
	ref_fill(dst, 0xCC, 64);
	ret = scalar_mcpy(dst, src, 45);
	CHECK_EQ_PTR("scalar_mcpy", "return dst pointer", ret, dst);
	check_mem_eq("scalar_mcpy", "regular 45-byte copy", dst, src, 45);
	check_canary("scalar_mcpy", "trailing canary", dst, 45, 64, 0xCC);

	/* mmov (forward & backward overlaps) */
	ref_cpy(dst, src, 64);
	ret = scalar_mmov(dst + 8, dst, 32);
	CHECK_EQ_PTR("scalar_mmov", "forward overlap return ptr", ret, dst + 8);
	check_mem_eq("scalar_mmov", "forward overlap data", dst + 8, src, 32);

	ref_cpy(dst, src, 64);
	ret = scalar_mmov(dst, dst + 8, 32);
	CHECK_EQ_PTR("scalar_mmov", "backward overlap return ptr", ret, dst);
	check_mem_eq("scalar_mmov", "backward overlap data", dst, src + 8, 32);

	/* mcmp & meq */
	CHECK_EQ_I64("scalar_mcmp", "equal buffers", scalar_mcmp(src, cmp_buf, 64), 0);
	CHECK_EQ_I64("scalar_meq", "equal buffers", scalar_meq(src, cmp_buf, 64), 1);

	cmp_buf[37] = 0xFF;
	CHECK_EQ_I64("scalar_mcmp", "less-than mismatch", sign_of(scalar_mcmp(src, cmp_buf, 64)), -1);
	CHECK_EQ_I64("scalar_mcmp", "greater-than mismatch", sign_of(scalar_mcmp(cmp_buf, src, 64)), 1);
	CHECK_EQ_I64("scalar_meq", "unequal buffers", scalar_meq(src, cmp_buf, 64), 0);
	CHECK_EQ_I64("scalar_meq", "equal prefix before mismatch", scalar_meq(src, cmp_buf, 37), 1);

	test_pass("Normal Memory Regular Tests (mcpy, mmov, mcmp, meq)");
}

static void
test_mem_normal_stress(void)
{
	u8  src_arena[512];
	u8  dst_arena[512];
	u8  ref_arena[512];
	usz a_off;
	usz b_off;
	usz len;
	usz i;

	for (i = 0; i < 512; i++) {
		src_arena[i] = (u8)((i * 73U + 19U) & 0xFFU);
	}

	/* Zero length & self-alias edge cases */
	ref_fill(dst_arena, 0xA5, 64);
	CHECK_EQ_PTR("scalar_mcpy", "zero-len return ptr", scalar_mcpy(dst_arena, src_arena, 0), dst_arena);
	CHECK_EQ_PTR("scalar_mcpy", "self-alias return ptr", scalar_mcpy(dst_arena, dst_arena, 32), dst_arena);
	check_canary("scalar_mcpy", "zero-len/self-alias canary", dst_arena, 0, 64, 0xA5);

	CHECK_EQ_PTR("scalar_mmov", "zero-len return ptr", scalar_mmov(dst_arena, src_arena, 0), dst_arena);
	CHECK_EQ_PTR("scalar_mmov", "self-alias return ptr", scalar_mmov(dst_arena, dst_arena, 32), dst_arena);
	CHECK_EQ_I64("scalar_mcmp", "zero-len compare", scalar_mcmp(dst_arena, src_arena, 0), 0);
	CHECK_EQ_I64("scalar_mcmp", "self-alias compare", scalar_mcmp(dst_arena, dst_arena, 64), 0);
	CHECK_EQ_I64("scalar_meq", "zero-len equality", scalar_meq(dst_arena, src_arena, 0), 1);
	CHECK_EQ_I64("scalar_meq", "self-alias equality", scalar_meq(dst_arena, dst_arena, 64), 1);

	/* Exhaustive alignment matrix (0..15 x 0..15) across word/unroll boundaries */
	for (a_off = 0; a_off < 16; a_off++) {
		for (b_off = 0; b_off < 16; b_off++) {
			for (len = 0; len <= 96; len++) {
				u8 *d;
				u8 *s;

				ref_fill(dst_arena, 0x5A, 256);
				d = dst_arena + 32 + a_off;
				s = src_arena + 32 + b_off;

				scalar_mcpy(d, s, len);
				check_mem_eq("scalar_mcpy", "alignment matrix copy", d, s, len);
				check_canary("scalar_mcpy", "leading canary", dst_arena, 0, 32 + a_off, 0x5A);
				check_canary("scalar_mcpy", "trailing canary", dst_arena, 32 + a_off + len, 256, 0x5A);

				CHECK_EQ_I64("scalar_meq", "alignment matrix equal", scalar_meq(d, s, len), 1);
				CHECK_EQ_I64("scalar_mcmp", "alignment matrix compare", scalar_mcmp(d, s, len), 0);

				if (len > 0) {
					usz pos;

					pos = len / 2;
					d[pos] ^= 0x01U;
					CHECK_EQ_I64("scalar_meq", "single-bit flip inequality", scalar_meq(d, s, len), 0);
					CHECK_EQ_I64("scalar_mcmp", "single-bit flip sign",
					             sign_of(scalar_mcmp(d, s, len)),
					             sign_of(ref_cmp(d, s, len)));
				}
			}
		}
	}

	/* Overlapping mmov across shift deltas (-48..+48) and alignment offsets */
	for (a_off = 0; a_off < 8; a_off++) {
		int delta;

		for (delta = -48; delta <= 48; delta++) {
			for (len = 1; len <= 96; len++) {
				u8 *base_d;
				u8 *base_r;

				ref_cpy(dst_arena, src_arena, 256);
				ref_cpy(ref_arena, src_arena, 256);

				base_d = dst_arena + 64 + a_off;
				base_r = ref_arena + 64 + a_off;

				scalar_mmov(base_d + delta, base_d, len);
				ref_mov(base_r + delta, base_r, len);

				check_mem_eq("scalar_mmov", "overlap delta sweep", dst_arena, ref_arena, 256);
			}
		}
	}

	test_pass("Normal Memory Stress Tests (mcpy, mmov, mcmp, meq)");
}

static void
test_mem_normal_fuzz(void)
{
	u64 rng;
	u8  buf1[600];
	u8  buf2[600];
	u8  ref1[600];
	usz iter;

	rng = ((u64)0x12345678U << 32) | (u64)0x9ABCDEF0U;

	for (iter = 0; iter < 5000; iter++) {
		usz off1;
		usz off2;
		usz len;
		usz op;

		prng_fill(&rng, buf1, 600);
		ref_cpy(ref1, buf1, 600);
		prng_fill(&rng, buf2, 600);

		off1 = (usz)(prng_next(&rng) % 32U);
		off2 = (usz)(prng_next(&rng) % 32U);
		len  = (usz)(prng_next(&rng) % 513U);
		op   = (usz)(prng_next(&rng) % 4U);

		if (op == 0) {
			scalar_mcpy(buf1 + off1, buf2 + off2, len);
			ref_cpy(ref1 + off1, buf2 + off2, len);
			check_mem_eq("scalar_mcpy", "PRNG fuzzer copy", buf1, ref1, 600);
		} else if (op == 1) {
			scalar_mmov(buf1 + off1, buf1 + off2, len);
			ref_mov(ref1 + off1, ref1 + off2, len);
			check_mem_eq("scalar_mmov", "PRNG fuzzer move", buf1, ref1, 600);
		} else if (op == 2) {
			ref_cpy(buf2 + off2, buf1 + off1, len);
			if (len > 0 && (prng_next(&rng) & (u64)1U)) {
				usz mut_idx;

				mut_idx = (usz)(prng_next(&rng) % len);
				buf2[off2 + mut_idx] ^= (u8)((prng_next(&rng) % 255U) + 1U);
			}
			CHECK_EQ_I64("scalar_mcmp", "PRNG fuzzer mutated compare",
			             sign_of(scalar_mcmp(buf1 + off1, buf2 + off2, len)),
			             sign_of(ref_cmp(buf1 + off1, buf2 + off2, len)));
			CHECK_EQ_I64("scalar_meq", "PRNG fuzzer mutated equality",
			             scalar_meq(buf1 + off1, buf2 + off2, len),
			             (ref_cmp(buf1 + off1, buf2 + off2, len) == 0 ? 1 : 0));
		} else {
			CHECK_EQ_I64("scalar_mcmp", "PRNG fuzzer random compare",
			             sign_of(scalar_mcmp(buf1 + off1, buf2 + off2, len)),
			             sign_of(ref_cmp(buf1 + off1, buf2 + off2, len)));
			CHECK_EQ_I64("scalar_meq", "PRNG fuzzer random equality",
			             scalar_meq(buf1 + off1, buf2 + off2, len),
			             (ref_cmp(buf1 + off1, buf2 + off2, len) == 0 ? 1 : 0));
		}
	}

	test_pass("Normal Memory PRNG Fuzzer (mcpy, mmov, mcmp, meq)");
}

/* ========================================================================= *
 * SECTION 3: Secure Memory Functions (smcpy, smmov, smcmp, smeq)            *
 * ========================================================================= */

static void
test_mem_secure_regular(void)
{
	u8   src[32];
	u8   dst[32];
	void *ret;
	usz  i;

	for (i = 0; i < 32; i++) {
		src[i] = (u8)(0x10U + i);
	}

	/* smcpy truncates to min(dst_len, src_len) */
	ref_fill(dst, 0xEE, 32);
	ret = scalar_smcpy(dst, 12, src, 24);
	CHECK_EQ_PTR("scalar_smcpy", "dst_len < src_len return ptr", ret, dst);
	check_mem_eq("scalar_smcpy", "dst_len < src_len data", dst, src, 12);
	check_canary("scalar_smcpy", "dst_len < src_len canary", dst, 12, 32, 0xEE);

	ref_fill(dst, 0xEE, 32);
	ret = scalar_smcpy(dst, 24, src, 10);
	CHECK_EQ_PTR("scalar_smcpy", "src_len < dst_len return ptr", ret, dst);
	check_mem_eq("scalar_smcpy", "src_len < dst_len data", dst, src, 10);
	check_canary("scalar_smcpy", "src_len < dst_len canary", dst, 10, 32, 0xEE);

	/* smmov with overlap and asymmetric lengths */
	ref_cpy(dst, src, 32);
	ret = scalar_smmov(dst + 4, 20, dst, 16);
	CHECK_EQ_PTR("scalar_smmov", "overlap return ptr", ret, dst + 4);
	check_mem_eq("scalar_smmov", "overlap data", dst + 4, src, 16);

	/* smcmp & smeq */
	CHECK_EQ_I64("scalar_smcmp", "equal buffers & lengths", scalar_smcmp(src, 16, src, 16), 0);
	CHECK_EQ_I64("scalar_smcmp", "shorter b1 orders first", sign_of(scalar_smcmp(src, 12, src, 16)), -1);
	CHECK_EQ_I64("scalar_smcmp", "longer b1 orders second", sign_of(scalar_smcmp(src, 16, src, 12)), 1);
	CHECK_EQ_I64("scalar_smeq", "equal buffers & lengths", scalar_smeq(src, 16, src, 16), 1);
	CHECK_EQ_I64("scalar_smeq", "mismatched lengths", scalar_smeq(src, 12, src, 16), 0);

	test_pass("Secure Memory Regular Tests (smcpy, smmov, smcmp, smeq)");
}

static void
test_mem_secure_stress(void)
{
	u8  b1[128];
	u8  b2[128];
	u8  ref[128];
	usz i;

	for (i = 0; i < 128; i++) {
		b1[i] = (u8)(i ^ 0x55U);
		b2[i] = (u8)(i ^ 0xAAU);
	}

	/* NULL and zero-length boundary combinations */
	CHECK_EQ_PTR("scalar_smcpy", "NULL dst", scalar_smcpy((void *)0, 10, b2, 10), (void *)0);
	CHECK_EQ_PTR("scalar_smcpy", "NULL src", scalar_smcpy(b1, 10, (const void *)0, 10), b1);
	CHECK_EQ_PTR("scalar_smcpy", "zero dst_len", scalar_smcpy(b1, 0, b2, 10), b1);
	CHECK_EQ_PTR("scalar_smcpy", "zero src_len", scalar_smcpy(b1, 10, b2, 0), b1);

	CHECK_EQ_PTR("scalar_smmov", "NULL dst", scalar_smmov((void *)0, 10, b2, 10), (void *)0);
	CHECK_EQ_PTR("scalar_smmov", "NULL src", scalar_smmov(b1, 10, (const void *)0, 10), b1);
	CHECK_EQ_PTR("scalar_smmov", "zero dst_len", scalar_smmov(b1, 0, b2, 10), b1);
	CHECK_EQ_PTR("scalar_smmov", "zero src_len", scalar_smmov(b1, 10, b2, 0), b1);

	CHECK_EQ_I64("scalar_smcmp", "both NULL zero len", scalar_smcmp((const void *)0, 0, (const void *)0, 0), 0);
	CHECK_EQ_I64("scalar_smcmp", "both NULL non-zero len", scalar_smcmp((const void *)0, 5, (const void *)0, 10), 0);
	CHECK_EQ_I64("scalar_smcmp", "NULL b1 < valid b2", sign_of(scalar_smcmp((const void *)0, 5, b2, 5)), -1);
	CHECK_EQ_I64("scalar_smcmp", "valid b1 > NULL b2", sign_of(scalar_smcmp(b1, 5, (const void *)0, 5)), 1);
	CHECK_EQ_I64("scalar_smcmp", "both zero len", scalar_smcmp(b1, 0, b2, 0), 0);
	CHECK_EQ_I64("scalar_smcmp", "b1 zero len < b2", sign_of(scalar_smcmp(b1, 0, b2, 1)), -1);
	CHECK_EQ_I64("scalar_smcmp", "b1 > b2 zero len", sign_of(scalar_smcmp(b1, 1, b2, 0)), 1);

	CHECK_EQ_I64("scalar_smeq", "both NULL zero len", scalar_smeq((const void *)0, 0, (const void *)0, 0), 1);
	CHECK_EQ_I64("scalar_smeq", "both NULL non-zero len", scalar_smeq((const void *)0, 4, (const void *)0, 4), 0);
	CHECK_EQ_I64("scalar_smeq", "NULL b1 vs valid b2", scalar_smeq((const void *)0, 4, b2, 4), 0);
	CHECK_EQ_I64("scalar_smeq", "valid b1 vs NULL b2", scalar_smeq(b1, 4, (const void *)0, 4), 0);
	CHECK_EQ_I64("scalar_smeq", "both zero len", scalar_smeq(b1, 0, b2, 0), 1);
	CHECK_EQ_I64("scalar_smeq", "different lengths", scalar_smeq(b1, 4, b2, 5), 0);

	/* Overlapping smmov where dst_len < src_len prevents clobbering beyond dst_len */
	ref_fill(b1, 0xCC, 128);
	for (i = 0; i < 40; i++) {
		b1[16 + i] = (u8)(i + 1);
	}
	ref_cpy(ref, b1, 128);

	scalar_smmov(b1 + 24, 15, b1 + 16, 40);
	ref_mov(ref + 24, ref + 16, 15);
	check_mem_eq("scalar_smmov", "bounded overlap move", b1, ref, 128);

	test_pass("Secure Memory Stress Tests (smcpy, smmov, smcmp, smeq)");
}

static void
test_mem_secure_fuzz(void)
{
	u64 rng;
	u8  buf1[512];
	u8  buf2[512];
	u8  ref1[512];
	usz iter;

	rng = ((u64)0xFEDCBA98U << 32) | (u64)0x76543210U;

	for (iter = 0; iter < 5000; iter++) {
		usz off1;
		usz off2;
		usz len1;
		usz len2;
		usz mlen;
		usz op;
		int null1;
		int null2;

		prng_fill(&rng, buf1, 512);
		ref_cpy(ref1, buf1, 512);
		prng_fill(&rng, buf2, 512);

		off1  = (usz)(prng_next(&rng) % 32U);
		off2  = (usz)(prng_next(&rng) % 32U);
		len1  = (usz)(prng_next(&rng) % 450U);
		len2  = (usz)(prng_next(&rng) % 450U);
		mlen  = len1 < len2 ? len1 : len2;
		op    = (usz)(prng_next(&rng) % 4U);
		null1 = (prng_next(&rng) % 16U) == 0;
		null2 = (prng_next(&rng) % 16U) == 0;

		if (op == 0) {
			void       *p1;
			const void *p2;

			p1 = null1 ? (void *)0 : (void *)(buf1 + off1);
			p2 = null2 ? (const void *)0 : (const void *)(buf2 + off2);
			scalar_smcpy(p1, len1, p2, len2);
			if (!null1 && !null2 && mlen > 0) {
				ref_cpy(ref1 + off1, buf2 + off2, mlen);
			}
			check_mem_eq("scalar_smcpy", "PRNG fuzzer copy", buf1, ref1, 512);
		} else if (op == 1) {
			void       *p1;
			const void *p2;

			p1 = null1 ? (void *)0 : (void *)(buf1 + off1);
			p2 = null2 ? (const void *)0 : (const void *)(buf1 + off2);
			scalar_smmov(p1, len1, p2, len2);
			if (!null1 && !null2 && mlen > 0) {
				ref_mov(ref1 + off1, ref1 + off2, mlen);
			}
			check_mem_eq("scalar_smmov", "PRNG fuzzer move", buf1, ref1, 512);
		} else if (op == 2) {
			const void *p1;
			const void *p2;
			int        exp;

			if (!null1 && !null2 && (prng_next(&rng) & (u64)1U)) {
				ref_cpy(buf2 + off2, buf1 + off1, mlen);
			}
			p1 = null1 ? (const void *)0 : (const void *)(buf1 + off1);
			p2 = null2 ? (const void *)0 : (const void *)(buf2 + off2);

			if (null1 && null2) {
				exp = 0;
			} else if (null1) {
				exp = -1;
			} else if (null2) {
				exp = 1;
			} else {
				exp = ref_cmp(buf1 + off1, buf2 + off2, mlen);
				if (exp == 0) {
					exp = (len1 > len2) - (len1 < len2);
				}
			}
			CHECK_EQ_I64("scalar_smcmp", "PRNG fuzzer compare",
			             sign_of(scalar_smcmp(p1, len1, p2, len2)),
			             sign_of(exp));
		} else {
			const void *p1;
			const void *p2;
			int        exp;

			if (!null1 && !null2 && len1 == len2 && (prng_next(&rng) & (u64)1U)) {
				ref_cpy(buf2 + off2, buf1 + off1, len1);
			}
			p1 = null1 ? (const void *)0 : (const void *)(buf1 + off1);
			p2 = null2 ? (const void *)0 : (const void *)(buf2 + off2);

			if (len1 != len2) {
				exp = 0;
			} else if (len1 == 0) {
				exp = 1;
			} else if (null1 || null2) {
				exp = 0;
			} else {
				exp = (ref_cmp(buf1 + off1, buf2 + off2, len1) == 0) ? 1 : 0;
			}
			CHECK_EQ_I64("scalar_smeq", "PRNG fuzzer equality",
			             scalar_smeq(p1, len1, p2, len2), exp);
		}
	}

	test_pass("Secure Memory PRNG Fuzzer (smcpy, smmov, smcmp, smeq)");
}

/* ========================================================================= *
 * SECTION 4: Other Memory Functions (mset, mzro, mchr, mrchr, mmem)         *
 * ========================================================================= */

static void
test_mem_others_regular(void)
{
	u8       buf[64];
	const u8 hay[]  = "abracadabra_abracadabra";
	const u8 ndl[]  = "cadabra";
	const u8 miss[] = "xyz";
	void     *ret;

	/* mset & mzro */
	ref_fill(buf, 0x11, 64);
	ret = scalar_mset(buf + 3, 0x7E, 37);
	CHECK_EQ_PTR("scalar_mset", "return dst pointer", ret, buf + 3);
	check_canary("scalar_mset", "leading canary", buf, 0, 3, 0x11);
	check_canary("scalar_mset", "filled region", buf, 3, 40, 0x7E);
	check_canary("scalar_mset", "trailing canary", buf, 40, 64, 0x11);

	ret = scalar_mzro(buf + 5, 29);
	CHECK_EQ_PTR("scalar_mzro", "return dst pointer", ret, buf + 5);
	check_canary("scalar_mzro", "leading canary", buf, 3, 5, 0x7E);
	check_canary("scalar_mzro", "zeroed region", buf, 5, 34, 0x00);
	check_canary("scalar_mzro", "trailing canary", buf, 34, 40, 0x7E);

	/* mchr & mrchr */
	CHECK_EQ_PTR("scalar_mchr", "first byte hit", scalar_mchr(hay, 'a', 23), hay + 0);
	CHECK_EQ_PTR("scalar_mchr", "middle byte hit", scalar_mchr(hay, 'd', 23), hay + 6);
	CHECK_EQ_PTR("scalar_mchr", "miss returns NULL", scalar_mchr(hay, 'z', 23), (void *)0);

	CHECK_EQ_PTR("scalar_mrchr", "last byte hit", scalar_mrchr(hay, 'a', 23), hay + 22);
	CHECK_EQ_PTR("scalar_mrchr", "middle reverse hit", scalar_mrchr(hay, 'd', 23), hay + 18);
	CHECK_EQ_PTR("scalar_mrchr", "miss returns NULL", scalar_mrchr(hay, 'z', 23), (void *)0);

	/* mmem */
	CHECK_EQ_PTR("scalar_mmem", "substring hit", scalar_mmem(hay, 23, ndl, 7), hay + 4);
	CHECK_EQ_PTR("scalar_mmem", "substring miss", scalar_mmem(hay, 23, miss, 3), (void *)0);
	CHECK_EQ_PTR("scalar_mmem", "empty needle returns haystack", scalar_mmem(hay, 23, ndl, 0), hay);

	test_pass("Other Memory Regular Tests (mset, mzro, mchr, mrchr, mmem)");
}

static void
test_mem_others_stress(void)
{
	u8  arena[256];
	u8  needle[64];
	usz off;
	usz len;
	usz pos;

	/* Zero-length & int-truncation checks (val > 255 or negative) */
	ref_fill(arena, 0xAA, 64);
	CHECK_EQ_PTR("scalar_mset", "zero-len return ptr", scalar_mset(arena, 0x55, 0), arena);
	CHECK_EQ_PTR("scalar_mzro", "zero-len return ptr", scalar_mzro(arena, 0), arena);
	check_canary("scalar_mset", "zero-len canary", arena, 0, 64, 0xAA);

	scalar_mset(arena, 0x1234, 19);
	check_canary("scalar_mset", "int-to-u8 truncation", arena, 0, 19, 0x34);
	CHECK_EQ_PTR("scalar_mchr", "int-to-u8 truncation", scalar_mchr(arena, 0x5634, 19), arena);
	CHECK_EQ_PTR("scalar_mrchr", "negative int-to-u8 truncation", scalar_mrchr(arena, -204, 19), arena + 18);
	CHECK_EQ_PTR("scalar_mchr", "zero-len returns NULL", scalar_mchr(arena, 0x34, 0), (void *)0);
	CHECK_EQ_PTR("scalar_mrchr", "zero-len returns NULL", scalar_mrchr(arena, 0x34, 0), (void *)0);

	/* Sweep alignment offsets (0..15) and lengths (1..80) for mset/mchr/mrchr */
	for (off = 0; off < 16; off++) {
		for (len = 1; len <= 80; len++) {
			u8 *p;

			ref_fill(arena, 0xCC, 256);
			p = arena + 16 + off;

			scalar_mset(p, 0x3C, len);
			check_canary("scalar_mset", "leading canary", arena, 0, 16 + off, 0xCC);
			check_canary("scalar_mset", "filled sweep region", p, 0, len, 0x3C);
			check_canary("scalar_mset", "trailing canary", arena, 16 + off + len, 256, 0xCC);

			for (pos = 0; pos < len; pos++) {
				p[pos] = 0x99;
				CHECK_EQ_PTR("scalar_mchr", "single-byte position sweep", scalar_mchr(p, 0x99, len), p + pos);
				CHECK_EQ_PTR("scalar_mrchr", "single-byte position sweep", scalar_mrchr(p, 0x99, len), p + pos);
				p[pos] = 0x3C;
			}
		}
	}

	/* mmem adversarial patterns: repeated prefix & needle longer than haystack */
	ref_fill(arena, 'A', 64);
	arena[63] = 'B';
	ref_fill(needle, 'A', 16);
	needle[15] = 'B';

	CHECK_EQ_PTR("scalar_mmem", "repeated prefix match at end", scalar_mmem(arena, 64, needle, 16), arena + 48);
	CHECK_EQ_PTR("scalar_mmem", "near-miss at end", scalar_mmem(arena, 63, needle, 16), (void *)0);
	CHECK_EQ_PTR("scalar_mmem", "needle longer than haystack", scalar_mmem(arena, 10, needle, 16), (void *)0);
	CHECK_EQ_PTR("scalar_mmem", "both zero length", scalar_mmem(arena, 0, needle, 0), arena);
	CHECK_EQ_PTR("scalar_mmem", "zero haystack non-empty needle", scalar_mmem(arena, 0, needle, 1), (void *)0);

	test_pass("Other Memory Stress Tests (mset, mzro, mchr, mrchr, mmem)");
}

static void
test_mem_others_fuzz(void)
{
	u64 rng;
	u8  buf[512];
	u8  ref[512];
	u8  ndl[32];
	usz iter;

	rng = ((u64)0x9E3779B9U << 32) | (u64)0x7F4A7C15U;

	for (iter = 0; iter < 5000; iter++) {
		usz off;
		usz len;
		usz op;
		int val;

		prng_fill(&rng, buf, 512);
		ref_cpy(ref, buf, 512);

		off = (usz)(prng_next(&rng) % 32U);
		len = (usz)(prng_next(&rng) % 450U);
		val = (int)(prng_next(&rng) & 0xFFFFU);
		op  = (usz)(prng_next(&rng) % 5U);

		if (op == 0) {
			scalar_mset(buf + off, val, len);
			ref_fill(ref + off, (u8)val, len);
			check_mem_eq("scalar_mset", "PRNG fuzzer fill", buf, ref, 512);
		} else if (op == 1) {
			scalar_mzro(buf + off, len);
			ref_fill(ref + off, 0, len);
			check_mem_eq("scalar_mzro", "PRNG fuzzer zero", buf, ref, 512);
		} else if (op == 2) {
			CHECK_EQ_PTR("scalar_mchr", "PRNG fuzzer search",
			             scalar_mchr(buf + off, val, len),
			             (void *)ref_chr(buf + off, (u8)val, len));
		} else if (op == 3) {
			CHECK_EQ_PTR("scalar_mrchr", "PRNG fuzzer reverse search",
			             scalar_mrchr(buf + off, val, len),
			             (void *)ref_rchr(buf + off, (u8)val, len));
		} else {
			usz nlen;

			nlen = (usz)(prng_next(&rng) % 24U);
			prng_fill(&rng, ndl, nlen);
			if (len >= nlen && nlen > 0 && (prng_next(&rng) & (u64)1U)) {
				usz plant;

				plant = (usz)(prng_next(&rng) % (len - nlen + 1));
				ref_cpy(buf + off + plant, ndl, nlen);
			}
			CHECK_EQ_PTR("scalar_mmem", "PRNG fuzzer substring",
			             scalar_mmem(buf + off, len, ndl, nlen),
			             (void *)ref_mem(buf + off, len, ndl, nlen));
		}
	}

	test_pass("Other Memory PRNG Fuzzer (mset, mzro, mchr, mrchr, mmem)");
}

/* ========================================================================= *
 * Top-Level Runner (Returns 0 on full pass, non-zero failure count)         *
 * ========================================================================= */

static usz
run_scalar_mem_tests(void)
{
	g_tests_run    = 0;
	g_tests_failed = 0;

	test_mem_normal_regular();
	test_mem_normal_stress();
	test_mem_normal_fuzz();

	test_mem_secure_regular();
	test_mem_secure_stress();
	test_mem_secure_fuzz();

	test_mem_others_regular();
	test_mem_others_stress();
	test_mem_others_fuzz();

	if (g_tests_failed == 0) {
		test_pass("ALL SCALAR MEMORY TESTS COMPLETED SUCCESSFULLY");
	}

	return g_tests_failed;
}

int
main()
{
	run_scalar_mem_tests();
	return 0;
}

