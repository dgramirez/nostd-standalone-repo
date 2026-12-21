#include <stdio.h>
#include <string.h>

/* Include your sse42 memory header/implementation here */
#include "mem/sse42/mem.h"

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
check_sign(cstr tag, int got, int exp, cstr detail)
{
	int sg;
	int se;

	g_total_checks++;
	g_sec_checks++;
	sg = (got > 0) ? 1 : ((got < 0) ? -1 : 0);
	se = (exp > 0) ? 1 : ((exp < 0) ? -1 : 0);
	if (sg != se) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got %d (sign %d), expected %d (sign %d)\n",
		       tag, detail, got, sg, exp, se);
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
	if (len > 0 && memcmp(got, exp, len) != 0) {
		const u8 *a;
		const u8 *b;
		usz       i;

		a = (const u8 *)got;
		b = (const u8 *)exp;
		g_total_fails++;
		g_sec_fails++;
		for (i = 0; i < len; i++) {
			if (a[i] != b[i]) {
				printf("[FAIL] %s (%s): first diff at +%lu (got 0x%02X, exp 0x%02X)\n",
				       tag, detail, (unsigned long)i,
				       (unsigned int)a[i], (unsigned int)b[i]);
				break;
			}
		}
	}
}

/* Independent C89 scalar reference oracles */
static void *
ref_mcpy(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       i;

	if (dst == src || len == 0) {
		return dst;
	}
	d = (u8 *)dst;
	s = (const u8 *)src;
	for (i = 0; i < len; i++) {
		d[i] = s[i];
	}
	return dst;
}

static void *
ref_mmov(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       i;

	if (dst == src || len == 0) {
		return dst;
	}
	d = (u8 *)dst;
	s = (const u8 *)src;
	if ((usz)d < (usz)s || (usz)d >= (usz)s + len) {
		for (i = 0; i < len; i++) {
			d[i] = s[i];
		}
	} else {
		i = len;
		while (i > 0) {
			i--;
			d[i] = s[i];
		}
	}
	return dst;
}

static int
ref_mcmp(const void *b1, const void *b2, usz len)
{
	const u8 *p1;
	const u8 *p2;
	usz       i;

	if (b1 == b2 || len == 0) {
		return 0;
	}
	p1 = (const u8 *)b1;
	p2 = (const u8 *)b2;
	for (i = 0; i < len; i++) {
		if (p1[i] != p2[i]) {
			return (int)p1[i] - (int)p2[i];
		}
	}
	return 0;
}

static int
ref_meq(const void *b1, const void *b2, usz len)
{
	return ref_mcmp(b1, b2, len) == 0 ? 1 : 0;
}

static void *
ref_smcpy(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 ||
	    dst_len == 0 || src_len == 0) {
		return dst;
	}
	n = (dst_len < src_len) ? dst_len : src_len;
	return ref_mcpy(dst, src, n);
}

static void *
ref_smmov(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 ||
	    dst_len == 0 || src_len == 0) {
		return dst;
	}
	n = (dst_len < src_len) ? dst_len : src_len;
	return ref_mmov(dst, src, n);
}

static int
ref_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	usz min_len;
	int cmp;

	if (b1 == (const void *)0 && b2 == (const void *)0) {
		return 0;
	}
	if (b1 == (const void *)0) {
		return -1;
	}
	if (b2 == (const void *)0) {
		return 1;
	}
	min_len = (b1_len < b2_len) ? b1_len : b2_len;
	cmp = ref_mcmp(b1, b2, min_len);
	if (cmp != 0) {
		return cmp;
	}
	if (b1_len < b2_len) {
		return -1;
	}
	if (b1_len > b2_len) {
		return 1;
	}
	return 0;
}

static int
ref_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	if (b1 == (const void *)0 || b2 == (const void *)0 || b1_len != b2_len) {
		return 0;
	}
	return ref_meq(b1, b2, b1_len);
}

static void *
ref_mset(void *dst, int val, usz len)
{
	u8 *d;
	usz i;

	if (dst == (void *)0 || len == 0) {
		return dst;
	}
	d = (u8 *)dst;
	for (i = 0; i < len; i++) {
		d[i] = (u8)val;
	}
	return dst;
}

static void *
ref_mzro(void *dst, usz len)
{
	return ref_mset(dst, 0, len);
}

static void *
ref_mchr(const void *src, int val, usz len)
{
	const u8 *p;
	u8        t;
	usz       i;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}
	p = (const u8 *)src;
	t = (u8)val;
	for (i = 0; i < len; i++) {
		if (p[i] == t) {
			return (void *)(p + i);
		}
	}
	return (void *)0;
}

static void *
ref_mrchr(const void *src, int val, usz len)
{
	const u8 *p;
	u8        t;
	usz       i;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}
	p = (const u8 *)src;
	t = (u8)val;
	i = len;
	while (i > 0) {
		i--;
		if (p[i] == t) {
			return (void *)(p + i);
		}
	}
	return (void *)0;
}

static void *
ref_mmem(const void *haystack, usz hlen, const void *needle, usz nlen)
{
	const u8 *h;
	const u8 *n;
	usz       i;

	if (nlen == 0) {
		return (void *)haystack;
	}
	if (haystack == (const void *)0 || needle == (const void *)0 || hlen < nlen) {
		return (void *)0;
	}
	h = (const u8 *)haystack;
	n = (const u8 *)needle;
	for (i = 0; i <= hlen - nlen; i++) {
		if (ref_meq(h + i, n, nlen)) {
			return (void *)(h + i);
		}
	}
	return (void *)0;
}

static int
run_tier1_basic(void)
{
	u8    src[128];
	u8    dst[128];
	u8    exp[128];
	void *p;
	usz   i;

	test_begin_section("Tier 1: SSE4.2 Memory Basic / Intentional Usage");

	for (i = 0; i < 128; i++) {
		src[i] = (u8)(0x20U + (i & 0x3FU));
	}

	/* mcpy */
	memset(dst, 0xAA, 128);
	memset(exp, 0xAA, 128);
	p = sse42_mcpy(dst, src, 96);
	ref_mcpy(exp, src, 96);
	check_ptr("sse42_mcpy ret", p, dst, "returns dst");
	check_mem("sse42_mcpy buf", dst, exp, 128, "96 bytes + guard");

	/* mmov (overlapping forward & backward) */
	memcpy(dst, src, 128);
	memcpy(exp, src, 128);
	p = sse42_mmov(dst + 16, dst, 80);
	ref_mmov(exp + 16, exp, 80);
	check_ptr("sse42_mmov ret", p, dst + 16, "returns dst + 16");
	check_mem("sse42_mmov fwd overlap", dst, exp, 128, "80 bytes");

	memcpy(dst, src, 128);
	memcpy(exp, src, 128);
	p = sse42_mmov(dst, dst + 16, 80);
	ref_mmov(exp, exp + 16, 80);
	check_mem("sse42_mmov bwd overlap", dst, exp, 128, "80 bytes");

	/* mcmp & meq */
	memcpy(dst, src, 128);
	check_int("sse42_mcmp eq",  sse42_mcmp(src, dst, 96), 0, "equal 96B");
	check_int("sse42_meq eq",   sse42_meq(src, dst, 96),  1, "equal 96B");
	dst[73] = (u8)(src[73] + 1U);
	check_sign("sse42_mcmp lt", sse42_mcmp(src, dst, 96), -1, "diff at 73");
	check_sign("sse42_mcmp gt", sse42_mcmp(dst, src, 96),  1, "diff at 73");
	check_int("sse42_meq neq",  sse42_meq(src, dst, 96),   0, "diff at 73");

	/* smcpy & smmov */
	memset(dst, 0x55, 128);
	memset(exp, 0x55, 128);
	p = sse42_smcpy(dst, 40, src, 90);
	ref_smcpy(exp, 40, src, 90);
	check_ptr("sse42_smcpy ret", p, dst, "returns dst");
	check_mem("sse42_smcpy clamped", dst, exp, 128, "clamped to 40");

	memcpy(dst, src, 128);
	memcpy(exp, src, 128);
	p = sse42_smmov(dst + 8, 70, dst, 90);
	ref_smmov(exp + 8, 70, exp, 90);
	check_ptr("sse42_smmov ret", p, dst + 8, "returns dst + 8");
	check_mem("sse42_smmov clamped", dst, exp, 128, "clamped to 70");

	/* smcmp & smeq */
	memcpy(dst, src, 128);
	check_int("sse42_smcmp eq",    sse42_smcmp(src, 80, dst, 80), 0, "equal 80");
	check_sign("sse42_smcmp len",  sse42_smcmp(src, 70, dst, 80), -1, "70 < 80");
	check_int("sse42_smeq eq",     sse42_smeq(src, 80, dst, 80),  1, "equal 80");
	check_int("sse42_smeq len",    sse42_smeq(src, 70, dst, 80),  0, "70 != 80");

	/* mset & mzro */
	memset(dst, 0xFF, 128);
	memset(exp, 0xFF, 128);
	p = sse42_mset(dst, 0x3C, 85);
	ref_mset(exp, 0x3C, 85);
	check_ptr("sse42_mset ret", p, dst, "returns dst");
	check_mem("sse42_mset buf", dst, exp, 128, "85 bytes");

	p = sse42_mzro(dst, 70);
	ref_mzro(exp, 70);
	check_ptr("sse42_mzro ret", p, dst, "returns dst");
	check_mem("sse42_mzro buf", dst, exp, 128, "70 bytes");

	/* mchr & mrchr */
	memset(src, 'A', 128);
	src[19] = 'Z';
	src[83] = 'Z';
	check_ptr("sse42_mchr hit",   sse42_mchr(src, 'Z', 128),  src + 19, "first at 19");
	check_ptr("sse42_mchr miss",  sse42_mchr(src, 'Q', 128),  (void *)0, "miss");
	check_ptr("sse42_mrchr hit",  sse42_mrchr(src, 'Z', 128), src + 83, "last at 83");
	check_ptr("sse42_mrchr miss", sse42_mrchr(src, 'Q', 128), (void *)0, "miss");

	/* mmem (PCMPESTRI <= 16B, > 16B, 1B, empty, miss) */
	memcpy(src, "0123456789abcdef0123456789abcdefNEEDLE_HERE_0123456789abcdef", 60);
	check_ptr("sse42_mmem <=16B", sse42_mmem(src, 60, "NEEDLE_HERE", 11), src + 32, "11B at 32");
	check_ptr("sse42_mmem >16B",  sse42_mmem(src, 60, "NEEDLE_HERE_0123456789", 22), src + 32, "22B at 32");
	check_ptr("sse42_mmem 1B",    sse42_mmem(src, 60, "N", 1),            src + 32, "1B at 32");
	check_ptr("sse42_mmem empty", sse42_mmem(src, 60, "", 0),             src,      "empty needle");
	check_ptr("sse42_mmem miss",  sse42_mmem(src, 60, "MISSING", 7),      (void *)0, "miss");

	return test_end_section("Tier 1: SSE4.2 Memory Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	static const usz edge_lens[] = {
		0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33,
		47, 48, 49, 63, 64, 65, 95, 96, 97, 127, 128, 129, 255, 256, 257
	};
	u8   buf_a[512];
	u8   buf_b[512];
	u8   exp_a[512];
	u8   needle_buf[40];
	u8   big_src[4352];
	u8   big_dst[4352];
	u8   big_exp[4352];
	usz  saved_thresh;
	usz  li;
	usz  off_d;
	usz  off_s;
	usz  nlen;
	usz  pos;
	usz  i;

	test_begin_section("Tier 2: SSE4.2 Boundary, PCMPESTRI 1..32, Overlap & NT Stress");

	/* 1. NULL and zero-length edge cases */
	check_ptr("smcpy NULL dst",  sse42_smcpy((void *)0, 10, buf_a, 10), (void *)0, "NULL");
	check_ptr("smcpy NULL src",  sse42_smcpy(buf_a, 10, (void *)0, 10), buf_a,     "NULL");
	check_ptr("smmov NULL dst",  sse42_smmov((void *)0, 10, buf_a, 10), (void *)0, "NULL");
	check_int("smcmp both NULL", sse42_smcmp((void *)0, 5, (void *)0, 5), 0,       "both NULL");
	check_sign("smcmp b1 NULL",  sse42_smcmp((void *)0, 5, buf_a, 5),    -1,       "b1 NULL");
	check_sign("smcmp b2 NULL",  sse42_smcmp(buf_a, 5, (void *)0, 5),     1,       "b2 NULL");
	check_int("smeq b1 NULL",    sse42_smeq((void *)0, 0, buf_a, 0),      0,       "b1 NULL");
	check_int("smeq b2 NULL",    sse42_smeq(buf_a, 0, (void *)0, 0),      0,       "b2 NULL");
	check_ptr("mchr NULL",       sse42_mchr((void *)0, 'x', 10),          (void *)0, "NULL");
	check_ptr("mrchr NULL",      sse42_mrchr((void *)0, 'x', 10),         (void *)0, "NULL");
	check_ptr("mmem NULL h",     sse42_mmem((void *)0, 10, "a", 1),       (void *)0, "NULL h");
	check_ptr("mmem NULL n",     sse42_mmem(buf_a, 10, (void *)0, 1),     (void *)0, "NULL n");
	check_ptr("mmem h < n",      sse42_mmem(buf_a, 3, "abcd", 4),         (void *)0, "hlen < nlen");

	/* 2. Exhaustive alignment matrix (0..15 x 0..15) across vector boundary lengths */
	for (li = 0; li < sizeof(edge_lens) / sizeof(edge_lens[0]); li++) {
		usz len;

		len = edge_lens[li];
		for (off_d = 0; off_d < 16; off_d++) {
			off_s = (off_d * 3 + li) & 15U;

			for (i = 0; i < 512; i++) {
				buf_a[i] = (u8)((i * 7 + 13) & 0xFFU);
			}
			memset(buf_b, 0xCC, 512);
			memset(exp_a, 0xCC, 512);

			sse42_mcpy(buf_b + off_d, buf_a + off_s, len);
			ref_mcpy(exp_a + off_d, buf_a + off_s, len);
			check_mem("edge mcpy", buf_b, exp_a, 512, "align+len");

			check_int("edge meq", sse42_meq(buf_b + off_d, buf_a + off_s, len), 1, "eq");
			check_int("edge mcmp", sse42_mcmp(buf_b + off_d, buf_a + off_s, len), 0, "cmp");

			if (len > 0) {
				pos = len - 1;
				buf_b[off_d + pos] ^= 0xFFU;
				check_int("edge meq last diff",
				          sse42_meq(buf_b + off_d, buf_a + off_s, len), 0, "last byte");
				check_sign("edge mcmp last diff",
				           sse42_mcmp(buf_b + off_d, buf_a + off_s, len),
				           ref_mcmp(buf_b + off_d, buf_a + off_s, len), "last byte");
			}

			memset(buf_b, 0x77, 512);
			memset(exp_a, 0x77, 512);
			sse42_mset(buf_b + off_d, 0x9E, len);
			ref_mset(exp_a + off_d, 0x9E, len);
			check_mem("edge mset", buf_b, exp_a, 512, "align+len");
		}
	}

	/* 3. Dedicated PCMPESTRI Needle-Length 1..32 x Haystack Offset 0..64 Boundary Sweep */
	for (i = 0; i < 36; i++) {
		needle_buf[i] = (u8)(0x41U + (i % 26U));
	}
	for (nlen = 1; nlen <= 32; nlen++) {
		for (pos = 0; pos <= 64; pos++) {
			usz hlen;

			/* Exact fit at the end of haystack (pos + nlen == hlen) */
			hlen = pos + nlen;
			memset(buf_a, 0x2E, 160);
			/* Plant partial decoy prefix at pos - 1 if pos > 0 */
			if (pos > 0 && nlen > 1) {
				buf_a[pos - 1] = needle_buf[0];
			}
			memcpy(buf_a + pos, needle_buf, nlen);
			/* Poison byte right past hlen to catch any OOB read/match */
			buf_a[hlen] = needle_buf[0];

			check_ptr("PCMPESTRI exact end",
			          sse42_mmem(buf_a, hlen, needle_buf, nlen),
			          buf_a + pos, "nlen 1..32 at exact end");

			/* Extend haystack by 19 bytes to test post-match tail & scalar transition */
			buf_a[hlen] = 0x2E;
			hlen += 19;
			check_ptr("PCMPESTRI +19B tail",
			          sse42_mmem(buf_a, hlen, needle_buf, nlen),
			          buf_a + pos, "nlen 1..32 + 19B tail");

			/* Corrupt final byte of needle inside haystack -> must return NULL */
			buf_a[pos + nlen - 1] ^= 0x55U;
			check_ptr("PCMPESTRI 1-bit miss",
			          sse42_mmem(buf_a, hlen, needle_buf, nlen),
			          (void *)0, "last byte mismatch");
		}
	}

	/* Embedded NUL bytes inside needle & haystack (verifies explicit-length PCMPESTRI) */
	memset(buf_a, 0x00, 64);
	memcpy(buf_a + 13, "AB\0CD\0EF\0GH\0IJ\0KL\0MN", 20);
	check_ptr("PCMPESTRI embedded NULs",
	          sse42_mmem(buf_a, 64, "AB\0CD\0EF\0GH\0IJ\0KL\0MN", 20),
	          buf_a + 13, "20B with NULs");

	/* 4. Overlapping shifts (forward and backward) for mmov */
	for (off_d = 1; off_d <= 65; off_d++) {
		for (i = 0; i < 300; i++) {
			buf_a[i] = (u8)(i & 0xFFU);
			exp_a[i] = (u8)(i & 0xFFU);
		}
		sse42_mmov(buf_a + off_d, buf_a, 140);
		ref_mmov(exp_a + off_d, exp_a, 140);
		check_mem("overlap mmov fwd", buf_a, exp_a, 300, "shift 1..65");

		for (i = 0; i < 300; i++) {
			buf_a[i] = (u8)(i & 0xFFU);
			exp_a[i] = (u8)(i & 0xFFU);
		}
		sse42_mmov(buf_a, buf_a + off_d, 140);
		ref_mmov(exp_a, exp_a + off_d, 140);
		check_mem("overlap mmov bwd", buf_a, exp_a, 300, "shift 1..65");
	}

	/* 5. Non-Temporal Streaming Store Path (_mm_stream_si128 + _mm_sfence) */
	saved_thresh = sse42_nt_thresh;
	sse42_nt_thresh = 256;

	for (i = 0; i < 4352; i++) {
		big_src[i] = (u8)((i * 19 + 3) & 0xFFU);
	}
	for (off_d = 0; off_d < 16; off_d++) {
		memset(big_dst, 0xE1, 4352);
		memset(big_exp, 0xE1, 4352);
		sse42_mcpy(big_dst + off_d, big_src + 5, 4113);
		ref_mcpy(big_exp + off_d, big_src + 5, 4113);
		check_mem("NT stream mcpy", big_dst, big_exp, 4352, "4113B + peel + sfence");

		memset(big_dst, 0xE1, 4352);
		memset(big_exp, 0xE1, 4352);
		sse42_mset(big_dst + off_d, 0x4B, 4113);
		ref_mset(big_exp + off_d, 0x4B, 4113);
		check_mem("NT stream mset", big_dst, big_exp, 4352, "4113B + peel + sfence");

		sse42_mzro(big_dst + off_d, 4113);
		ref_mzro(big_exp + off_d, 4113);
		check_mem("NT stream mzro", big_dst, big_exp, 4352, "4113B + peel + sfence");
	}

	sse42_nt_thresh = saved_thresh;

	/* 6. mchr / mrchr single-byte sweep across 0..129 */
	for (off_d = 0; off_d < 130; off_d++) {
		memset(buf_a, 0x11, 130);
		buf_a[off_d] = 0xFEU;
		check_ptr("mchr sweep",  sse42_mchr(buf_a, 0xFE, 130),  buf_a + off_d, "pos sweep");
		check_ptr("mrchr sweep", sse42_mrchr(buf_a, 0xFE, 130), buf_a + off_d, "pos sweep");
	}

	return test_end_section("Tier 2: SSE4.2 Boundary, PCMPESTRI 1..32, Overlap & NT Stress");
}

static u32 g_rng_state = 0x55E42B17UL;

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

static int
run_tier3_fuzzer(void)
{
	u8   src_buf[600];
	u8   dst_got[600];
	u8   dst_exp[600];
	u8   cmp_a[600];
	u8   cmp_b[600];
	usz  saved_thresh;
	u32  iter;

	test_begin_section("Tier 3: SSE4.2 Memory PRNG Fuzzer (20,000 Iterations)");

	saved_thresh = sse42_nt_thresh;

	for (iter = 0; iter < 20000UL; iter++) {
		usz off1;
		usz off2;
		usz len1;
		usz len2;
		usz i;
		u8  fill_val;
		u8  search_val;

		/* Exercise both normal cached and non-temporal streaming paths */
		sse42_nt_thresh = ((iter & 7U) == 0) ? (usz)128U : (usz)262144U;

		off1 = (usz)(rng_next() & 15U);
		off2 = (usz)(rng_next() & 15U);
		len1 = (usz)(rng_next() % 513U);
		len2 = (usz)(rng_next() % 513U);
		fill_val   = (u8)(rng_next() & 0xFFU);
		search_val = (u8)(rng_next() & 0xFFU);

		for (i = 0; i < 600; i++) {
			src_buf[i] = (u8)(rng_next() & 0xFFU);
			dst_got[i] = fill_val;
			dst_exp[i] = fill_val;
		}

		/* 1. mcpy & smcpy */
		sse42_mcpy(dst_got + off1, src_buf + off2, len1);
		ref_mcpy(dst_exp + off1, src_buf + off2, len1);
		check_mem("fuzz mcpy", dst_got, dst_exp, 600, "rand");

		sse42_smcpy(dst_got + off1, len1, src_buf + off2, len2);
		ref_smcpy(dst_exp + off1, len1, src_buf + off2, len2);
		check_mem("fuzz smcpy", dst_got, dst_exp, 600, "rand");

		/* 2. Overlapping mmov & smmov */
		memcpy(dst_got, src_buf, 600);
		memcpy(dst_exp, src_buf, 600);
		sse42_mmov(dst_got + off1, dst_got + off2, len1);
		ref_mmov(dst_exp + off1, dst_exp + off2, len1);
		check_mem("fuzz mmov", dst_got, dst_exp, 600, "rand overlap");

		memcpy(dst_got, src_buf, 600);
		memcpy(dst_exp, src_buf, 600);
		sse42_smmov(dst_got + off1, len1, dst_got + off2, len2);
		ref_smmov(dst_exp + off1, len1, dst_exp + off2, len2);
		check_mem("fuzz smmov", dst_got, dst_exp, 600, "rand overlap");

		/* 3. mcmp, meq, smcmp, smeq (equal + single mutated byte) */
		memcpy(cmp_a, src_buf, 600);
		memcpy(cmp_b, src_buf, 600);
		if (len1 > 0 && (rng_next() & 1U) != 0) {
			usz mut_idx;

			mut_idx = (usz)(rng_next() % len1);
			cmp_b[off2 + mut_idx] ^= (u8)(1U + (rng_next() % 255U));
		}

		check_sign("fuzz mcmp",
		           sse42_mcmp(cmp_a + off1, cmp_b + off2, len1),
		           ref_mcmp(cmp_a + off1, cmp_b + off2, len1), "rand");
		check_int("fuzz meq",
		          sse42_meq(cmp_a + off1, cmp_b + off2, len1),
		          ref_meq(cmp_a + off1, cmp_b + off2, len1), "rand");
		check_sign("fuzz smcmp",
		           sse42_smcmp(cmp_a + off1, len1, cmp_b + off2, len2),
		           ref_smcmp(cmp_a + off1, len1, cmp_b + off2, len2), "rand");
		check_int("fuzz smeq",
		          sse42_smeq(cmp_a + off1, len1, cmp_b + off2, len2),
		          ref_smeq(cmp_a + off1, len1, cmp_b + off2, len2), "rand");

		/* 4. mset & mzro */
		memset(dst_got, 0xAA, 600);
		memset(dst_exp, 0xAA, 600);
		sse42_mset(dst_got + off1, (int)fill_val, len1);
		ref_mset(dst_exp + off1, (int)fill_val, len1);
		check_mem("fuzz mset", dst_got, dst_exp, 600, "rand");

		sse42_mzro(dst_got + off2, len2);
		ref_mzro(dst_exp + off2, len2);
		check_mem("fuzz mzro", dst_got, dst_exp, 600, "rand");

		/* 5. mchr & mrchr */
		check_ptr("fuzz mchr",
		          sse42_mchr(src_buf + off1, (int)search_val, len1),
		          ref_mchr(src_buf + off1, (int)search_val, len1), "rand");
		check_ptr("fuzz mrchr",
		          sse42_mrchr(src_buf + off1, (int)search_val, len1),
		          ref_mrchr(src_buf + off1, (int)search_val, len1), "rand");

		/* 6. mmem (needle lengths 0..40, covering <=16B and >16B PCMPESTRI paths) */
		{
			usz nlen;

			nlen = (usz)(rng_next() % 41U);
			if (len1 >= nlen && nlen > 0 && (rng_next() & 1U) != 0) {
				usz plant;

				plant = (usz)(rng_next() % (len1 - nlen + 1));
				memcpy(cmp_a, src_buf + off1 + plant, nlen);
			} else {
				for (i = 0; i < nlen; i++) {
					cmp_a[i] = (u8)(rng_next() & 0xFFU);
				}
			}
			check_ptr("fuzz mmem",
			          sse42_mmem(src_buf + off1, len1, cmp_a, nlen),
			          ref_mmem(src_buf + off1, len1, cmp_a, nlen), "rand");
		}

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	sse42_nt_thresh = saved_thresh;
	return test_end_section("Tier 3: SSE4.2 Memory PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL SSE4.2 MEMORY TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] SSE4.2 MEMORY SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

