#include <stdio.h>
#include <string.h>

/* Include your avx512bw string header/implementation here */
#include "str/avx512bw/str.h"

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
check_usz(cstr tag, usz got, usz exp, cstr detail)
{
	g_total_checks++;
	g_sec_checks++;
	if (got != exp) {
		g_total_fails++;
		g_sec_fails++;
		printf("[FAIL] %s (%s): got %lu, expected %lu\n",
		       tag, detail, (unsigned long)got, (unsigned long)exp);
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

static usz
ref_slen(cstr str)
{
	usz n;

	if (str == (cstr)0) {
		return 0;
	}
	n = 0;
	while (str[n] != '\0') {
		n++;
	}
	return n;
}

static usz
ref_snlen(cstr str, usz max_len)
{
	usz n;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	n = 0;
	while (n < max_len && str[n] != '\0') {
		n++;
	}
	return n;
}

static c8 *
ref_scpy(c8 *dst, cstr src)
{
	usz i;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}
	i = 0;
	while (src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
	return dst;
}

static c8 *
ref_scat(c8 *dst, cstr src)
{
	usz dlen;
	usz i;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}
	dlen = ref_slen(dst);
	i = 0;
	while (src[i] != '\0') {
		dst[dlen + i] = src[i];
		i++;
	}
	dst[dlen + i] = '\0';
	return dst;
}

static int
ref_scmp(cstr s1, cstr s2)
{
	const u8 *p1;
	const u8 *p2;

	if (s1 == s2) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}
	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;
	while (*p1 != 0 && *p1 == *p2) {
		p1++;
		p2++;
	}
	return (int)*p1 - (int)*p2;
}

static int
ref_seq(cstr s1, cstr s2)
{
	return (ref_scmp(s1, s2) == 0) ? 1 : 0;
}

static usz
ref_scspn(cstr str, cstr reject)
{
	usz i;
	usz j;

	if (str == (cstr)0) {
		return 0;
	}
	if (reject == (cstr)0 || reject[0] == '\0') {
		return ref_slen(str);
	}
	for (i = 0; str[i] != '\0'; i++) {
		for (j = 0; reject[j] != '\0'; j++) {
			if (str[i] == reject[j]) {
				return i;
			}
		}
	}
	return i;
}

static c8 *
ref_spbrk(cstr str, cstr accept)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || accept[0] == '\0') {
		return (c8 *)0;
	}
	idx = ref_scspn(str, accept);
	return (str[idx] == '\0') ? (c8 *)0 : (c8 *)(str + idx);
}

static c8 *
ref_sstr(cstr haystack, cstr needle)
{
	usz hlen;
	usz nlen;
	usz i;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (needle[0] == '\0') {
		return (c8 *)haystack;
	}
	hlen = ref_slen(haystack);
	nlen = ref_slen(needle);
	if (hlen < nlen) {
		return (c8 *)0;
	}
	for (i = 0; i <= hlen - nlen; i++) {
		if (memcmp(haystack + i, needle, nlen) == 0) {
			return (c8 *)(haystack + i);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_schr(cstr str, int ch)
{
	u8        t;
	const u8 *p;

	if (str == (cstr)0) {
		return (c8 *)0;
	}
	t = (u8)ch;
	p = (const u8 *)str;
	for (;;) {
		if (*p == t) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}
}

static c8 *
ref_srchr(cstr str, int ch)
{
	usz len;
	u8  t;

	if (str == (cstr)0) {
		return (c8 *)0;
	}
	len = ref_slen(str);
	t = (u8)ch;
	if (t == 0) {
		return (c8 *)(str + len);
	}
	while (len > 0) {
		len--;
		if ((u8)str[len] == t) {
			return (c8 *)(str + len);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz i;

	if (dst == (c8 *)0 || src == (cstr)0 || max_len == 0) {
		return dst;
	}
	i = 0;
	while (i < max_len && src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	while (i < max_len) {
		dst[i] = '\0';
		i++;
	}
	return dst;
}

static c8 *
ref_sncat(c8 *dst, cstr src, usz max_len)
{
	usz dlen;
	usz i;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}
	dlen = ref_slen(dst);
	i = 0;
	while (i < max_len && src[i] != '\0') {
		dst[dlen + i] = src[i];
		i++;
	}
	dst[dlen + i] = '\0';
	return dst;
}

static int
ref_sncmp(cstr s1, cstr s2, usz max_len)
{
	const u8 *p1;
	const u8 *p2;
	usz       i;

	if (max_len == 0 || s1 == s2) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}
	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;
	for (i = 0; i < max_len; i++) {
		if (p1[i] != p2[i]) {
			return (int)p1[i] - (int)p2[i];
		}
		if (p1[i] == 0) {
			return 0;
		}
	}
	return 0;
}

static int
ref_sneq(cstr s1, cstr s2, usz max_len)
{
	return (ref_sncmp(s1, s2, max_len) == 0) ? 1 : 0;
}

static usz
ref_sncspn(cstr str, cstr reject, usz max_len)
{
	usz i;
	usz j;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || reject[0] == '\0') {
		return ref_snlen(str, max_len);
	}
	for (i = 0; i < max_len && str[i] != '\0'; i++) {
		for (j = 0; reject[j] != '\0'; j++) {
			if (str[i] == reject[j]) {
				return i;
			}
		}
	}
	return i;
}

static c8 *
ref_snpbrk(cstr str, cstr accept, usz max_len)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || accept[0] == '\0' || max_len == 0) {
		return (c8 *)0;
	}
	idx = ref_sncspn(str, accept, max_len);
	if (idx >= max_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static c8 *
ref_snstr(cstr haystack, cstr needle, usz max_len)
{
	usz hlen;
	usz nlen;
	usz i;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (needle[0] == '\0') {
		return (c8 *)haystack;
	}
	if (max_len == 0) {
		return (c8 *)0;
	}
	nlen = ref_slen(needle);
	if (nlen > max_len) {
		return (c8 *)0;
	}
	hlen = ref_snlen(haystack, max_len);
	if (hlen < nlen) {
		return (c8 *)0;
	}
	for (i = 0; i <= hlen - nlen; i++) {
		if (memcmp(haystack + i, needle, nlen) == 0) {
			return (c8 *)(haystack + i);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_snchr(cstr str, int ch, usz max_len)
{
	u8        t;
	const u8 *p;
	usz       i;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}
	t = (u8)ch;
	p = (const u8 *)str;
	for (i = 0; i < max_len; i++) {
		if (p[i] == t) {
			return (c8 *)(p + i);
		}
		if (p[i] == 0) {
			return (c8 *)0;
		}
	}
	return (c8 *)0;
}

static c8 *
ref_snrchr(cstr str, int ch, usz max_len)
{
	usz len;
	u8  t;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}
	len = ref_snlen(str, max_len);
	t = (u8)ch;
	if (t == 0) {
		return (len < max_len) ? (c8 *)(str + len) : (c8 *)0;
	}
	while (len > 0) {
		len--;
		if ((u8)str[len] == t) {
			return (c8 *)(str + len);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz slen;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0) {
		return dst;
	}
	if (src == (cstr)0) {
		dst[0] = '\0';
		return dst;
	}
	slen = ref_snlen(src, src_len);
	n = (slen < dst_len - 1) ? slen : (dst_len - 1);
	if (n > 0) {
		memcpy(dst, src, n);
	}
	dst[n] = '\0';
	return dst;
}

static c8 *
ref_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz slen;
	usz rem;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0 || src == (cstr)0) {
		return dst;
	}
	dlen = ref_snlen(dst, dst_len);
	if (dlen >= dst_len - 1) {
		return dst;
	}
	rem = (dst_len - 1) - dlen;
	slen = ref_snlen(src, src_len);
	n = (slen < rem) ? slen : rem;
	if (n > 0) {
		memcpy(dst + dlen, src, n);
	}
	dst[dlen + n] = '\0';
	return dst;
}

static int
ref_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;
	usz min_len;
	int cmp;

	if (s1 == (cstr)0 && s2 == (cstr)0) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}
	len1 = ref_snlen(s1, s1_len);
	len2 = ref_snlen(s2, s2_len);
	min_len = (len1 < len2) ? len1 : len2;
	cmp = ref_sncmp(s1, s2, min_len);
	if (cmp != 0) {
		return cmp;
	}
	if (len1 < len2) {
		return -1;
	}
	if (len1 > len2) {
		return 1;
	}
	return 0;
}

static int
ref_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;

	if (s1 == (cstr)0 || s2 == (cstr)0) {
		return 0;
	}
	len1 = ref_snlen(s1, s1_len);
	len2 = ref_snlen(s2, s2_len);
	if (len1 != len2) {
		return 0;
	}
	return (memcmp(s1, s2, len1) == 0) ? 1 : 0;
}

static usz
ref_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	usz i;
	usz j;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || reject_len == 0) {
		return ref_snlen(str, str_len);
	}
	for (i = 0; i < str_len && str[i] != '\0'; i++) {
		for (j = 0; j < reject_len && reject[j] != '\0'; j++) {
			if (str[i] == reject[j]) {
				return i;
			}
		}
	}
	return i;
}

static c8 *
ref_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz idx;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}
	idx = ref_sscspn(str, str_len, accept, accept_len);
	if (idx >= str_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static c8 *
ref_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len)
{
	usz hlen;
	usz nlen;
	usz i;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	nlen = ref_snlen(needle, needle_len);
	if (nlen == 0) {
		return (c8 *)haystack;
	}
	hlen = ref_snlen(haystack, haystack_len);
	if (hlen < nlen) {
		return (c8 *)0;
	}
	for (i = 0; i <= hlen - nlen; i++) {
		if (memcmp(haystack + i, needle, nlen) == 0) {
			return (c8 *)(haystack + i);
		}
	}
	return (c8 *)0;
}

static int
run_tier1_basic(void)
{
	c8   dst[256];
	c8   exp[256];
	c8  *p;
	cstr sample;
	cstr short_lit;

	test_begin_section("Tier 1: AVX-512BW String Basic / Intentional Usage");

	sample = "Hello, AVX512BW String Module 0123456789_ABCDEFGHIJKLMNOPQRSTUVWXY";
	short_lit = "abcdef";

	/* Normal 10 */
	check_usz("avx512bw_slen",  avx512bw_slen(sample), 66, "len 66");

	memset(dst, 0xAA, 256);
	memset(exp, 0xAA, 256);
	p = avx512bw_scpy(dst, sample);
	ref_scpy(exp, sample);
	check_ptr("avx512bw_scpy ret", p, dst, "returns dst");
	check_mem("avx512bw_scpy buf", dst, exp, 256, "copied + NUL + guard");

	p = avx512bw_scat(dst, "_TAIL");
	ref_scat(exp, "_TAIL");
	check_ptr("avx512bw_scat ret", p, dst, "returns dst");
	check_mem("avx512bw_scat buf", dst, exp, 256, "concatenated");

	check_int("avx512bw_scmp eq",  avx512bw_scmp(sample, sample), 0, "equal");
	check_sign("avx512bw_scmp lt", avx512bw_scmp("abc_123456789012345678901234567890123456789012345678901234567890123", "abd_123456789012345678901234567890123456789012345678901234567890123"), -1, "lt");
	check_int("avx512bw_seq eq",   avx512bw_seq(sample, sample),  1, "equal");
	check_int("avx512bw_seq neq",  avx512bw_seq("abc", "abd"),    0, "neq");

	check_usz("avx512bw_scspn",    avx512bw_scspn(sample, "09"), 30, "stops at 0");
	check_ptr("avx512bw_spbrk",    avx512bw_spbrk(sample, "09"), sample + 30, "points at 0");
	check_ptr("avx512bw_sstr",     avx512bw_sstr(sample, "Module"), sample + 23, "finds Module");
	check_ptr("avx512bw_schr",     avx512bw_schr(sample, 'M'), sample + 23, "finds M");
	check_ptr("avx512bw_srchr",    avx512bw_srchr(sample, '_'), sample + 40, "finds last _");

	/* Counted 10 */
	check_usz("avx512bw_snlen",    avx512bw_snlen(sample, 20), 20, "bounded 20");

	memset(dst, 0xBB, 256);
	memset(exp, 0xBB, 256);
	p = avx512bw_sncpy(dst, "Short", 140);
	ref_sncpy(exp, "Short", 140);
	check_ptr("avx512bw_sncpy ret", p, dst, "returns dst");
	check_mem("avx512bw_sncpy pad", dst, exp, 256, "512-bit masked zero-padded to 140");

	strcpy(dst, "Prefix_");
	strcpy(exp, "Prefix_");
	p = avx512bw_sncat(dst, "SuffixExtra", 6);
	ref_sncat(exp, "SuffixExtra", 6);
	check_ptr("avx512bw_sncat ret", p, dst, "returns dst");
	check_mem("avx512bw_sncat buf", dst, exp, 32, "appended 6 + NUL");

	check_int("avx512bw_sncmp eq",  avx512bw_sncmp("abcdef_X", "abcdef_Y", 6), 0, "first 6 eq");
	check_int("avx512bw_sneq eq",   avx512bw_sneq("abcdef_X", "abcdef_Y", 6),  1, "first 6 eq");
	check_usz("avx512bw_sncspn",    avx512bw_sncspn(sample, "0", 10), 10, "bounded 10");
	check_ptr("avx512bw_snpbrk",    avx512bw_snpbrk(sample, "0", 35), sample + 30, "within 35");
	check_ptr("avx512bw_snstr",     avx512bw_snstr(sample, "Module", 35), sample + 23, "within 35");
	check_ptr("avx512bw_snchr",     avx512bw_snchr(sample, 'M', 25), sample + 23, "within 25");
	check_ptr("avx512bw_snrchr",    avx512bw_snrchr(sample, 'e', 30), sample + 28, "last e in 30");

	/* Secure 7 */
	memset(dst, 0xCC, 256);
	memset(exp, 0xCC, 256);
	p = avx512bw_sscpy(dst, 10, sample, 66);
	ref_sscpy(exp, 10, sample, 66);
	check_ptr("avx512bw_sscpy ret", p, dst, "returns dst");
	check_mem("avx512bw_sscpy buf", dst, exp, 256, "clamped 9 + NUL");

	p = avx512bw_sscat(dst, 15, "123456789", 9);
	ref_sscat(exp, 15, "123456789", 9);
	check_ptr("avx512bw_sscat ret", p, dst, "returns dst");
	check_mem("avx512bw_sscat buf", dst, exp, 256, "clamped to 14 + NUL");

	check_int("avx512bw_sscmp eq",  avx512bw_sscmp("abcXYZ", 3, "abc123", 3), 0, "first 3 eq");
	check_int("avx512bw_sseq eq",   avx512bw_sseq("abcXYZ", 3, "abc123", 3),  1, "first 3 eq");
	check_usz("avx512bw_sscspn",    avx512bw_sscspn(short_lit, 6, "dXYZ", 1), 3, "reject len 1");
	check_ptr("avx512bw_sspbrk",    avx512bw_sspbrk(short_lit, 6, "dXYZ", 1), (void *)(short_lit + 3), "finds d at 3");
	check_ptr("avx512bw_ssstr",     avx512bw_ssstr(short_lit, 6, "cdeXXX", 3), (void *)(short_lit + 2), "finds cde at 2");

	return test_end_section("Tier 1: AVX-512BW String Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	c8   buf_a[512];
	c8   buf_b[512];
	c8   dst_got[512];
	c8   dst_exp[512];
	c8   big_src[1536];
	c8   big_got[1536];
	c8   big_exp[1536];
	cstr lit;
	usz  saved_thresh;
	usz  off;
	usz  len;
	usz  i;

	test_begin_section("Tier 2: AVX-512BW String __mmask64 Lanes, Masked Tails & 512-Bit NT Stress");

	lit = "abcdef";

	/* 1. NULL and NUL-search edge cases */
	check_usz("slen NULL",       avx512bw_slen((cstr)0), 0, "NULL");
	check_ptr("scpy NULL dst",   avx512bw_scpy((c8 *)0, "a"), (void *)0, "NULL");
	check_ptr("scpy NULL src",   avx512bw_scpy(dst_got, (cstr)0), dst_got, "NULL");
	check_int("scmp both NULL",  avx512bw_scmp((cstr)0, (cstr)0), 0, "both NULL");
	check_sign("scmp s1 NULL",   avx512bw_scmp((cstr)0, "a"), -1, "s1 NULL");
	check_sign("scmp s2 NULL",   avx512bw_scmp("a", (cstr)0),  1, "s2 NULL");
	check_int("seq both NULL",   avx512bw_seq((cstr)0, (cstr)0), 1, "both NULL");
	check_int("seq one NULL",    avx512bw_seq("a", (cstr)0), 0, "one NULL");
	check_usz("scspn NULL",      avx512bw_scspn((cstr)0, "a"), 0, "NULL");
	check_ptr("spbrk NULL",      avx512bw_spbrk((cstr)0, "a"), (void *)0, "NULL");
	check_ptr("sstr NULL",       avx512bw_sstr((cstr)0, "a"), (void *)0, "NULL");
	check_ptr("sstr empty n",    avx512bw_sstr(lit, ""), (void *)lit, "empty needle");
	check_ptr("schr NUL",        avx512bw_schr(lit, '\0'),       (void *)(lit + 6), "finds NUL");
	check_ptr("srchr NUL",       avx512bw_srchr(lit, '\0'),      (void *)(lit + 6), "finds NUL");
	check_ptr("snchr NUL hit",   avx512bw_snchr(lit, '\0', 10),  (void *)(lit + 6), "finds NUL");
	check_ptr("snchr NUL miss",  avx512bw_snchr(lit, '\0', 6),   (void *)0,         "no NUL in 6");
	check_ptr("snrchr NUL hit",  avx512bw_snrchr(lit, '\0', 10), (void *)(lit + 6), "finds NUL");
	check_ptr("snrchr NUL miss", avx512bw_snrchr(lit, '\0', 6),  (void *)0,         "no NUL in 6");

	/* 2. Exhaustive 64-byte alignment (0..63) x string length (0..260) sweep */
	for (off = 0; off < 64; off++) {
		for (len = 0; len <= 260; len += 5) {
			c8 *sa;
			c8 *sb;

			sa = buf_a + off;
			sb = buf_b + ((off * 7 + len) & 63U);

			for (i = 0; i < len; i++) {
				sa[i] = (c8)(0x21U + (i % 90U));
				sb[i] = sa[i];
			}
			sa[len] = '\0';
			sb[len] = '\0';

			check_usz("align slen",  avx512bw_slen(sa), len, "0..63 x 0..260");
			check_usz("align snlen", avx512bw_snlen(sa, len + 5), len, "0..63 x 0..260");
			check_int("align scmp",  avx512bw_scmp(sa, sb), 0, "eq");
			check_int("align seq",   avx512bw_seq(sa, sb),  1, "eq");

			memset(dst_got, 0x5A, 512);
			memset(dst_exp, 0x5A, 512);
			avx512bw_scpy(dst_got + off, sa);
			ref_scpy(dst_exp + off, sa);
			check_mem("align scpy", dst_got, dst_exp, 512, "0..63 x 0..260");

			if (len > 0) {
				usz pos;

				pos = len - 1;
				sb[pos] = (c8)((u8)sb[pos] ^ 0x80U);
				check_sign("align scmp diff", avx512bw_scmp(sa, sb), ref_scmp(sa, sb), "unsigned diff");
				check_int("align seq diff",   avx512bw_seq(sa, sb),  0, "diff");
			}
		}
	}

	/* 3. Single-char position sweep across 0..160 (all 64 __mmask64 lanes 0..63) */
	for (off = 0; off <= 160; off++) {
		memset(buf_a, 'A', 161);
		buf_a[161] = '\0';
		buf_a[off] = 'Z';

		check_ptr("schr __mmask64 sweep",   avx512bw_schr(buf_a, 'Z'),       buf_a + off, "lane 0..160");
		check_ptr("srchr __mmask64 sweep",  avx512bw_srchr(buf_a, 'Z'),      buf_a + off, "lane 0..160");
		check_ptr("snchr __mmask64 sweep",  avx512bw_snchr(buf_a, 'Z', 161), buf_a + off, "lane 0..160");
		check_ptr("snrchr __mmask64 sweep", avx512bw_snrchr(buf_a, 'Z', 161),buf_a + off, "lane 0..160");
	}

	/* 4. 512-Bit Non-Temporal Streaming Copy Path in scpy across 0..63 alignments */
	saved_thresh = avx512bw_nt_thresh;
	avx512bw_nt_thresh = 512;

	for (i = 0; i < 1100; i++) {
		big_src[i] = (c8)(0x21U + (i % 90U));
	}
	big_src[1100] = '\0';

	for (off = 0; off < 64; off++) {
		memset(big_got, 0xE1, 1536);
		memset(big_exp, 0xE1, 1536);
		avx512bw_scpy(big_got + off, big_src);
		ref_scpy(big_exp + off, big_src);
		check_mem("512-bit NT scpy", big_got, big_exp, 1536, "1100B + 64B peel + sfence");
	}
	avx512bw_nt_thresh = saved_thresh;

	/* 5. Non-NUL-terminated buffer boundary checks across masked tail 1..63 */
	for (len = 1; len <= 63; len++) {
		memset(buf_a, 'X', 65);
		memset(buf_b, 'X', 65);
		buf_a[len] = 'Z';
		buf_b[len] = 'Y';

		check_usz("non-NUL snlen",   avx512bw_snlen(buf_a, len), len, "no NUL");
		check_int("non-NUL sncmp",   avx512bw_sncmp(buf_a, buf_b, len), 0, "stops at len");
		check_int("non-NUL sneq",    avx512bw_sneq(buf_a, buf_b, len),  1, "stops at len");
		check_ptr("non-NUL snchr",   avx512bw_snchr(buf_a, 'Z', len),   (void *)0, "ignores poison");
		check_ptr("non-NUL snrchr",  avx512bw_snrchr(buf_a, 'Z', len),  (void *)0, "ignores poison");
		check_usz("non-NUL sncspn",  avx512bw_sncspn(buf_a, "Z", len),  len, "ignores poison");
		check_ptr("non-NUL snpbrk",  avx512bw_snpbrk(buf_a, "Z", len),  (void *)0, "ignores poison");
		check_ptr("non-NUL snstr",   avx512bw_snstr(buf_a, "XZ", len),  (void *)0, "ignores poison");
	}

	return test_end_section("Tier 2: AVX-512BW String __mmask64 Lanes, Masked Tails & 512-Bit NT Stress");
}

static u32 g_rng_state = 0x512B5712UL;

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
gen_rand_str(c8 *buf, usz cap, int allow_high)
{
	usz len;
	usz i;

	len = (usz)(rng_next() % (cap - 1));
	for (i = 0; i < len; i++) {
		u8 c;

		if (allow_high != 0) {
			c = (u8)(1U + (rng_next() % 255U));
		} else {
			c = (u8)(0x20U + (rng_next() % 95U));
		}
		buf[i] = (c8)c;
	}
	buf[len] = '\0';
}

static int
run_tier3_fuzzer(void)
{
	c8  raw_a[700];
	c8  raw_b[700];
	c8  raw_set[700];
	c8  dst_got[1536];
	c8  dst_exp[1536];
	usz saved_thresh;
	u32 iter;

	test_begin_section("Tier 3: AVX-512BW String PRNG Fuzzer (20,000 Iterations)");

	saved_thresh = avx512bw_nt_thresh;

	for (iter = 0; iter < 20000UL; iter++) {
		usz off1;
		usz off2;
		usz max_len;
		usz dst_len;
		usz src_len;
		usz str_cap;
		c8 *s1;
		c8 *s2;
		int ch;

		/* Exercise both cached and 512-bit NT streaming paths */
		if ((iter & 7U) == 0) {
			avx512bw_nt_thresh = 512;
			str_cap = 600;
		} else {
			avx512bw_nt_thresh = 262144;
			str_cap = 200;
		}

		off1 = (usz)(rng_next() & 63U);
		off2 = (usz)(rng_next() & 63U);
		s1 = raw_a + off1;
		s2 = raw_b + off2;

		gen_rand_str(s1, str_cap, (int)(iter & 1U));
		if ((rng_next() & 3U) == 0) {
			strcpy(s2, s1);
		} else {
			gen_rand_str(s2, str_cap, (int)(iter & 1U));
		}
		gen_rand_str(raw_set, 32, (int)(iter & 1U));

		max_len = (usz)(rng_next() % (str_cap + 20U));
		dst_len = (usz)(1U + (rng_next() % (str_cap + 20U)));
		src_len = (usz)(rng_next() % (str_cap + 20U));
		ch = (int)(rng_next() & 0xFFU);

		/* 1. Normal 10 */
		check_usz("fuzz slen",  avx512bw_slen(s1), ref_slen(s1), "rand");
		check_sign("fuzz scmp", avx512bw_scmp(s1, s2), ref_scmp(s1, s2), "rand");
		check_int("fuzz seq",   avx512bw_seq(s1, s2),  ref_seq(s1, s2),  "rand");
		check_usz("fuzz scspn", avx512bw_scspn(s1, raw_set), ref_scspn(s1, raw_set), "rand");
		check_ptr("fuzz spbrk", avx512bw_spbrk(s1, raw_set), ref_spbrk(s1, raw_set), "rand");
		check_ptr("fuzz schr",  avx512bw_schr(s1, ch), ref_schr(s1, ch), "rand");
		check_ptr("fuzz srchr", avx512bw_srchr(s1, ch), ref_srchr(s1, ch), "rand");

		memset(dst_got, 0xAA, 1536);
		memset(dst_exp, 0xAA, 1536);
		avx512bw_scpy(dst_got + off1, s1);
		ref_scpy(dst_exp + off1, s1);
		avx512bw_scat(dst_got + off1, raw_set);
		ref_scat(dst_exp + off1, raw_set);
		check_mem("fuzz scpy+scat", dst_got, dst_exp, 1536, "rand");

		/* sstr (plant substring 50% of time) */
		{
			usz l1;

			l1 = ref_slen(s1);
			if (l1 > 0 && (rng_next() & 1U) != 0) {
				usz p0;
				usz subl;

				p0 = (usz)(rng_next() % l1);
				subl = (usz)(rng_next() % (l1 - p0 + 1));
				memcpy(raw_set, s1 + p0, subl);
				raw_set[subl] = '\0';
			}
			check_ptr("fuzz sstr",  avx512bw_sstr(s1, raw_set),  ref_sstr(s1, raw_set),  "rand");
			check_ptr("fuzz snstr", avx512bw_snstr(s1, raw_set, max_len), ref_snstr(s1, raw_set, max_len), "rand");
			check_ptr("fuzz ssstr", avx512bw_ssstr(s1, dst_len, raw_set, src_len), ref_ssstr(s1, dst_len, raw_set, src_len), "rand");
		}

		/* 2. Counted 10 */
		check_usz("fuzz snlen",  avx512bw_snlen(s1, max_len), ref_snlen(s1, max_len), "rand");
		check_sign("fuzz sncmp", avx512bw_sncmp(s1, s2, max_len), ref_sncmp(s1, s2, max_len), "rand");
		check_int("fuzz sneq",   avx512bw_sneq(s1, s2, max_len),  ref_sneq(s1, s2, max_len),  "rand");
		check_usz("fuzz sncspn", avx512bw_sncspn(s1, raw_set, max_len), ref_sncspn(s1, raw_set, max_len), "rand");
		check_ptr("fuzz snpbrk", avx512bw_snpbrk(s1, raw_set, max_len), ref_snpbrk(s1, raw_set, max_len), "rand");
		check_ptr("fuzz snchr",  avx512bw_snchr(s1, ch, max_len), ref_snchr(s1, ch, max_len), "rand");
		check_ptr("fuzz snrchr", avx512bw_snrchr(s1, ch, max_len), ref_snrchr(s1, ch, max_len), "rand");

		memset(dst_got, 0x55, 1536);
		memset(dst_exp, 0x55, 1536);
		avx512bw_sncpy(dst_got + off1, s1, max_len);
		ref_sncpy(dst_exp + off1, s1, max_len);
		check_mem("fuzz sncpy", dst_got, dst_exp, 1536, "rand");

		memset(dst_got, 0x33, 1536);
		memset(dst_exp, 0x33, 1536);
		strcpy(dst_got + off1, raw_set);
		strcpy(dst_exp + off1, raw_set);
		avx512bw_sncat(dst_got + off1, s1, max_len);
		ref_sncat(dst_exp + off1, s1, max_len);
		check_mem("fuzz sncat", dst_got, dst_exp, 1536, "rand");

		/* 3. Secure 7 */
		memset(dst_got, 0x77, 1536);
		memset(dst_exp, 0x77, 1536);
		avx512bw_sscpy(dst_got + off1, dst_len, s1, src_len);
		ref_sscpy(dst_exp + off1, dst_len, s1, src_len);
		avx512bw_sscat(dst_got + off1, dst_len, s2, src_len);
		ref_sscat(dst_exp + off1, dst_len, s2, src_len);
		check_mem("fuzz sscpy+sscat", dst_got, dst_exp, 1536, "rand");

		check_sign("fuzz sscmp", avx512bw_sscmp(s1, dst_len, s2, src_len), ref_sscmp(s1, dst_len, s2, src_len), "rand");
		check_int("fuzz sseq",   avx512bw_sseq(s1, dst_len, s2, src_len),  ref_sseq(s1, dst_len, s2, src_len),  "rand");
		check_usz("fuzz sscspn", avx512bw_sscspn(s1, dst_len, raw_set, src_len), ref_sscspn(s1, dst_len, raw_set, src_len), "rand");
		check_ptr("fuzz sspbrk", avx512bw_sspbrk(s1, dst_len, raw_set, src_len), ref_sspbrk(s1, dst_len, raw_set, src_len), "rand");

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	avx512bw_nt_thresh = saved_thresh;
	return test_end_section("Tier 3: AVX-512BW String PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL AVX-512BW STRING TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] AVX-512BW STRING SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

