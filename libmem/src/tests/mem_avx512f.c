#include <stdio.h>
#include <string.h>

/* Include your avx512f memory header/implementation here */
#include "mem/avx512f/mem.h"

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
	u8    src[512];
	u8    dst[512];
	u8    exp[512];
	void *p;
	usz   i;

	test_begin_section("Tier 1: AVX-512F Memory Basic / Intentional Usage");

	for (i = 0; i < 512; i++) {
		src[i] = (u8)(0x20U + (i & 0x3FU));
	}

	/* mcpy (exercises 256B unrolled zmm + 64B + 32B + 16B + scalar) */
	memset(dst, 0xAA, 512);
	memset(exp, 0xAA, 512);
	p = avx512f_mcpy(dst, src, 371);
	ref_mcpy(exp, src, 371);
	check_ptr("avx512f_mcpy ret", p, dst, "returns dst");
	check_mem("avx512f_mcpy buf", dst, exp, 512, "371 bytes + guard");

	/* mmov (overlapping forward & backward across 256B+ zmm chunks) */
	memcpy(dst, src, 512);
	memcpy(exp, src, 512);
	p = avx512f_mmov(dst + 64, dst, 320);
	ref_mmov(exp + 64, exp, 320);
	check_ptr("avx512f_mmov ret", p, dst + 64, "returns dst + 64");
	check_mem("avx512f_mmov fwd overlap", dst, exp, 512, "320 bytes");

	memcpy(dst, src, 512);
	memcpy(exp, src, 512);
	p = avx512f_mmov(dst, dst + 64, 320);
	ref_mmov(exp, exp + 64, 320);
	check_mem("avx512f_mmov bwd overlap", dst, exp, 512, "320 bytes");

	/* mcmp & meq */
	memcpy(dst, src, 512);
	check_int("avx512f_mcmp eq",  avx512f_mcmp(src, dst, 384), 0, "equal 384B");
	check_int("avx512f_meq eq",   avx512f_meq(src, dst, 384),  1, "equal 384B");
	dst[299] = (u8)(src[299] + 1U);
	check_sign("avx512f_mcmp lt", avx512f_mcmp(src, dst, 384), -1, "diff at 299");
	check_sign("avx512f_mcmp gt", avx512f_mcmp(dst, src, 384),  1, "diff at 299");
	check_int("avx512f_meq neq",  avx512f_meq(src, dst, 384),   0, "diff at 299");

	/* smcpy & smmov */
	memset(dst, 0x55, 512);
	memset(exp, 0x55, 512);
	p = avx512f_smcpy(dst, 145, src, 390);
	ref_smcpy(exp, 145, src, 390);
	check_ptr("avx512f_smcpy ret", p, dst, "returns dst");
	check_mem("avx512f_smcpy clamped", dst, exp, 512, "clamped to 145");

	memcpy(dst, src, 512);
	memcpy(exp, src, 512);
	p = avx512f_smmov(dst + 32, 300, dst, 400);
	ref_smmov(exp + 32, 300, exp, 400);
	check_ptr("avx512f_smmov ret", p, dst + 32, "returns dst + 32");
	check_mem("avx512f_smmov clamped", dst, exp, 512, "clamped to 300");

	/* smcmp & smeq */
	memcpy(dst, src, 512);
	check_int("avx512f_smcmp eq",    avx512f_smcmp(src, 320, dst, 320), 0, "equal 320");
	check_sign("avx512f_smcmp len",  avx512f_smcmp(src, 280, dst, 320), -1, "280 < 320");
	check_int("avx512f_smeq eq",     avx512f_smeq(src, 320, dst, 320),  1, "equal 320");
	check_int("avx512f_smeq len",    avx512f_smeq(src, 280, dst, 320),  0, "280 != 320");

	/* mset & mzro */
	memset(dst, 0xFF, 512);
	memset(exp, 0xFF, 512);
	p = avx512f_mset(dst, 0x3C, 355);
	ref_mset(exp, 0x3C, 355);
	check_ptr("avx512f_mset ret", p, dst, "returns dst");
	check_mem("avx512f_mset buf", dst, exp, 512, "355 bytes");

	p = avx512f_mzro(dst, 290);
	ref_mzro(exp, 290);
	check_ptr("avx512f_mzro ret", p, dst, "returns dst");
	check_mem("avx512f_mzro buf", dst, exp, 512, "290 bytes");

	/* mchr & mrchr */
	memset(src, 'A', 512);
	src[73]  = 'Z';
	src[411] = 'Z';
	check_ptr("avx512f_mchr hit",   avx512f_mchr(src, 'Z', 512),  src + 73,  "first at 73");
	check_ptr("avx512f_mchr miss",  avx512f_mchr(src, 'Q', 512),  (void *)0, "miss");
	check_ptr("avx512f_mrchr hit",  avx512f_mrchr(src, 'Z', 512), src + 411, "last at 411");
	check_ptr("avx512f_mrchr miss", avx512f_mrchr(src, 'Q', 512), (void *)0, "miss");

	/* mmem */
	memcpy(src, "0123456789abcdef0123456789abcdefNEEDLE_HERE_0123456789abcdef", 60);
	check_ptr("avx512f_mmem hit",   avx512f_mmem(src, 60, "NEEDLE_HERE", 11), src + 32,  "at 32");
	check_ptr("avx512f_mmem 1B",    avx512f_mmem(src, 60, "N", 1),            src + 32,  "1B at 32");
	check_ptr("avx512f_mmem empty", avx512f_mmem(src, 60, "", 0),             src,       "empty needle");
	check_ptr("avx512f_mmem miss",  avx512f_mmem(src, 60, "MISSING", 7),      (void *)0, "miss");

	return test_end_section("Tier 1: AVX-512F Memory Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	static const usz edge_lens[] = {
		0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33,
		63, 64, 65, 127, 128, 129, 191, 192, 193,
		255, 256, 257, 383, 384, 385, 511, 512, 513
	};
	u8   buf_a[768];
	u8   buf_b[768];
	u8   exp_a[768];
	u8   big_src[4608];
	u8   big_dst[4608];
	u8   big_exp[4608];
	usz  saved_thresh;
	usz  li;
	usz  off_d;
	usz  off_s;
	usz  i;

	test_begin_section("Tier 2: AVX-512F 64B Alignment, 256B zmm, Overlap & 512-Bit NT Stress");

	/* 1. NULL and zero-length edge cases */
	check_ptr("smcpy NULL dst",  avx512f_smcpy((void *)0, 10, buf_a, 10), (void *)0, "NULL");
	check_ptr("smcpy NULL src",  avx512f_smcpy(buf_a, 10, (void *)0, 10), buf_a,     "NULL");
	check_ptr("smmov NULL dst",  avx512f_smmov((void *)0, 10, buf_a, 10), (void *)0, "NULL");
	check_int("smcmp both NULL", avx512f_smcmp((void *)0, 5, (void *)0, 5), 0,       "both NULL");
	check_sign("smcmp b1 NULL",  avx512f_smcmp((void *)0, 5, buf_a, 5),    -1,       "b1 NULL");
	check_sign("smcmp b2 NULL",  avx512f_smcmp(buf_a, 5, (void *)0, 5),     1,       "b2 NULL");
	check_int("smeq b1 NULL",    avx512f_smeq((void *)0, 0, buf_a, 0),      0,       "b1 NULL");
	check_int("smeq b2 NULL",    avx512f_smeq(buf_a, 0, (void *)0, 0),      0,       "b2 NULL");
	check_ptr("mchr NULL",       avx512f_mchr((void *)0, 'x', 10),          (void *)0, "NULL");
	check_ptr("mrchr NULL",      avx512f_mrchr((void *)0, 'x', 10),         (void *)0, "NULL");
	check_ptr("mmem NULL h",     avx512f_mmem((void *)0, 10, "a", 1),       (void *)0, "NULL h");
	check_ptr("mmem NULL n",     avx512f_mmem(buf_a, 10, (void *)0, 1),     (void *)0, "NULL n");
	check_ptr("mmem h < n",      avx512f_mmem(buf_a, 3, "abcd", 4),         (void *)0, "hlen < nlen");

	/* 2. Exhaustive 64-byte alignment matrix (0..63) across AVX-512F 256B/64B/32B/16B boundaries */
	for (li = 0; li < sizeof(edge_lens) / sizeof(edge_lens[0]); li++) {
		usz len;

		len = edge_lens[li];
		for (off_d = 0; off_d < 64; off_d++) {
			off_s = (off_d * 7 + li) & 63U;

			for (i = 0; i < 768; i++) {
				buf_a[i] = (u8)((i * 7 + 13) & 0xFFU);
			}
			memset(buf_b, 0xCC, 768);
			memset(exp_a, 0xCC, 768);

			avx512f_mcpy(buf_b + off_d, buf_a + off_s, len);
			ref_mcpy(exp_a + off_d, buf_a + off_s, len);
			check_mem("edge mcpy", buf_b, exp_a, 768, "64B align+len");

			check_int("edge meq", avx512f_meq(buf_b + off_d, buf_a + off_s, len), 1, "eq");
			check_int("edge mcmp", avx512f_mcmp(buf_b + off_d, buf_a + off_s, len), 0, "cmp");

			if (len > 0) {
				usz pos;

				pos = len - 1;
				buf_b[off_d + pos] ^= 0xFFU;
				check_int("edge meq last diff",
				          avx512f_meq(buf_b + off_d, buf_a + off_s, len), 0, "last byte");
				check_sign("edge mcmp last diff",
				           avx512f_mcmp(buf_b + off_d, buf_a + off_s, len),
				           ref_mcmp(buf_b + off_d, buf_a + off_s, len), "last byte");
			}

			memset(buf_b, 0x77, 768);
			memset(exp_a, 0x77, 768);
			avx512f_mset(buf_b + off_d, 0x9E, len);
			ref_mset(exp_a + off_d, 0x9E, len);
			check_mem("edge mset", buf_b, exp_a, 768, "64B align+len");
		}
	}

	/* 3. Overlapping shifts (1..257 bytes, forward and backward) across 256B zmm chunks */
	for (off_d = 1; off_d <= 257; off_d++) {
		for (i = 0; i < 768; i++) {
			buf_a[i] = (u8)(i & 0xFFU);
			exp_a[i] = (u8)(i & 0xFFU);
		}
		avx512f_mmov(buf_a + off_d, buf_a, 450);
		ref_mmov(exp_a + off_d, exp_a, 450);
		check_mem("overlap mmov fwd", buf_a, exp_a, 768, "shift 1..257");

		for (i = 0; i < 768; i++) {
			buf_a[i] = (u8)(i & 0xFFU);
			exp_a[i] = (u8)(i & 0xFFU);
		}
		avx512f_mmov(buf_a, buf_a + off_d, 450);
		ref_mmov(exp_a, exp_a + off_d, 450);
		check_mem("overlap mmov bwd", buf_a, exp_a, 768, "shift 1..257");
	}

	/* 4. 512-Bit Non-Temporal Streaming Store Path (_mm512_stream_si512 + _mm_sfence) */
	saved_thresh = avx512f_nt_thresh;
	avx512f_nt_thresh = 512;

	for (i = 0; i < 4608; i++) {
		big_src[i] = (u8)((i * 19 + 3) & 0xFFU);
	}
	for (off_d = 0; off_d < 64; off_d++) {
		memset(big_dst, 0xE1, 4608);
		memset(big_exp, 0xE1, 4608);
		avx512f_mcpy(big_dst + off_d, big_src + 11, 4217);
		ref_mcpy(big_exp + off_d, big_src + 11, 4217);
		check_mem("512-bit NT mcpy", big_dst, big_exp, 4608, "4217B + 64B peel + sfence");

		memset(big_dst, 0xE1, 4608);
		memset(big_exp, 0xE1, 4608);
		avx512f_mset(big_dst + off_d, 0x4B, 4217);
		ref_mset(big_exp + off_d, 0x4B, 4217);
		check_mem("512-bit NT mset", big_dst, big_exp, 4608, "4217B + 64B peel + sfence");

		avx512f_mzro(big_dst + off_d, 4217);
		ref_mzro(big_exp + off_d, 4217);
		check_mem("512-bit NT mzro", big_dst, big_exp, 4608, "4217B + 64B peel + sfence");
	}

	avx512f_nt_thresh = saved_thresh;

	/* 5. Single-byte position sweep across 0..160 */
	for (off_d = 0; off_d <= 160; off_d++) {
		memset(buf_a, 0x11, 161);
		buf_a[off_d] = 0xFEU;
		check_ptr("mchr sweep",  avx512f_mchr(buf_a, 0xFE, 161),  buf_a + off_d, "pos sweep 0..160");
		check_ptr("mrchr sweep", avx512f_mrchr(buf_a, 0xFE, 161), buf_a + off_d, "pos sweep 0..160");
	}

	return test_end_section("Tier 2: AVX-512F 64B Alignment, 256B zmm, Overlap & 512-Bit NT Stress");
}

static u32 g_rng_state = 0x512F9A3CUL;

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
	u8   src_buf[900];
	u8   dst_got[900];
	u8   dst_exp[900];
	u8   cmp_a[900];
	u8   cmp_b[900];
	usz  saved_thresh;
	u32  iter;

	test_begin_section("Tier 3: AVX-512F Memory PRNG Fuzzer (20,000 Iterations)");

	saved_thresh = avx512f_nt_thresh;

	for (iter = 0; iter < 20000UL; iter++) {
		usz off1;
		usz off2;
		usz len1;
		usz len2;
		usz i;
		u8  fill_val;
		u8  search_val;

		/* Exercise both normal cached and 512-bit non-temporal streaming paths */
		avx512f_nt_thresh = ((iter & 7U) == 0) ? (usz)512U : (usz)262144U;

		off1 = (usz)(rng_next() & 63U);
		off2 = (usz)(rng_next() & 63U);
		len1 = (usz)(rng_next() % 769U);
		len2 = (usz)(rng_next() % 769U);
		fill_val   = (u8)(rng_next() & 0xFFU);
		search_val = (u8)(rng_next() & 0xFFU);

		for (i = 0; i < 900; i++) {
			src_buf[i] = (u8)(rng_next() & 0xFFU);
			dst_got[i] = fill_val;
			dst_exp[i] = fill_val;
		}

		/* 1. mcpy & smcpy */
		avx512f_mcpy(dst_got + off1, src_buf + off2, len1);
		ref_mcpy(dst_exp + off1, src_buf + off2, len1);
		check_mem("fuzz mcpy", dst_got, dst_exp, 900, "rand");

		avx512f_smcpy(dst_got + off1, len1, src_buf + off2, len2);
		ref_smcpy(dst_exp + off1, len1, src_buf + off2, len2);
		check_mem("fuzz smcpy", dst_got, dst_exp, 900, "rand");

		/* 2. Overlapping mmov & smmov */
		memcpy(dst_got, src_buf, 900);
		memcpy(dst_exp, src_buf, 900);
		avx512f_mmov(dst_got + off1, dst_got + off2, len1);
		ref_mmov(dst_exp + off1, dst_exp + off2, len1);
		check_mem("fuzz mmov", dst_got, dst_exp, 900, "rand overlap");

		memcpy(dst_got, src_buf, 900);
		memcpy(dst_exp, src_buf, 900);
		avx512f_smmov(dst_got + off1, len1, dst_got + off2, len2);
		ref_smmov(dst_exp + off1, len1, dst_exp + off2, len2);
		check_mem("fuzz smmov", dst_got, dst_exp, 900, "rand overlap");

		/* 3. mcmp, meq, smcmp, smeq (equal + single mutated byte) */
		memcpy(cmp_a, src_buf, 900);
		memcpy(cmp_b, src_buf, 900);
		if (len1 > 0 && (rng_next() & 1U) != 0) {
			usz mut_idx;

			mut_idx = (usz)(rng_next() % len1);
			cmp_b[off2 + mut_idx] ^= (u8)(1U + (rng_next() % 255U));
		}

		check_sign("fuzz mcmp",
		           avx512f_mcmp(cmp_a + off1, cmp_b + off2, len1),
		           ref_mcmp(cmp_a + off1, cmp_b + off2, len1), "rand");
		check_int("fuzz meq",
		          avx512f_meq(cmp_a + off1, cmp_b + off2, len1),
		          ref_meq(cmp_a + off1, cmp_b + off2, len1), "rand");
		check_sign("fuzz smcmp",
		           avx512f_smcmp(cmp_a + off1, len1, cmp_b + off2, len2),
		           ref_smcmp(cmp_a + off1, len1, cmp_b + off2, len2), "rand");
		check_int("fuzz smeq",
		          avx512f_smeq(cmp_a + off1, len1, cmp_b + off2, len2),
		          ref_smeq(cmp_a + off1, len1, cmp_b + off2, len2), "rand");

		/* 4. mset & mzro */
		memset(dst_got, 0xAA, 900);
		memset(dst_exp, 0xAA, 900);
		avx512f_mset(dst_got + off1, (int)fill_val, len1);
		ref_mset(dst_exp + off1, (int)fill_val, len1);
		check_mem("fuzz mset", dst_got, dst_exp, 900, "rand");

		avx512f_mzro(dst_got + off2, len2);
		ref_mzro(dst_exp + off2, len2);
		check_mem("fuzz mzro", dst_got, dst_exp, 900, "rand");

		/* 5. mchr & mrchr */
		check_ptr("fuzz mchr",
		          avx512f_mchr(src_buf + off1, (int)search_val, len1),
		          ref_mchr(src_buf + off1, (int)search_val, len1), "rand");
		check_ptr("fuzz mrchr",
		          avx512f_mrchr(src_buf + off1, (int)search_val, len1),
		          ref_mrchr(src_buf + off1, (int)search_val, len1), "rand");

		/* 6. mmem (both planted match and random needle) */
		{
			usz nlen;

			nlen = (usz)(rng_next() % 40U);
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
			          avx512f_mmem(src_buf + off1, len1, cmp_a, nlen),
			          ref_mmem(src_buf + off1, len1, cmp_a, nlen), "rand");
		}

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	avx512f_nt_thresh = saved_thresh;
	return test_end_section("Tier 3: AVX-512F Memory PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL AVX-512F MEMORY TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] AVX-512F MEMORY SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

