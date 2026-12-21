#include <stdio.h>
#include <string.h>

/* Include your sse2 string header/implementation here */
#include "str/sse2/str.h"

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

/* Independent C89 byte-by-byte reference oracles for all 27 string functions */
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
	c8   dst[128];
	c8   exp[128];
	c8  *p;
	cstr sample;
	cstr lit;

	test_begin_section("Tier 1: SSE2 String Basic / Intentional Usage");

	sample = "Hello, SSE2 String Module! 0123456789_ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	lit = "abcdef";

	/* Normal 10 */
	check_usz("sse2_slen",  sse2_slen(sample), 64, "len 64");

	memset(dst, 0xAA, 128);
	memset(exp, 0xAA, 128);
	p = sse2_scpy(dst, sample);
	ref_scpy(exp, sample);
	check_ptr("sse2_scpy ret", p, dst, "returns dst");
	check_mem("sse2_scpy buf", dst, exp, 128, "copied + NUL + guard");

	p = sse2_scat(dst, "_TAIL");
	ref_scat(exp, "_TAIL");
	check_ptr("sse2_scat ret", p, dst, "returns dst");
	check_mem("sse2_scat buf", dst, exp, 128, "concatenated");

	check_int("sse2_scmp eq",  sse2_scmp(sample, sample), 0, "equal");
	check_sign("sse2_scmp lt", sse2_scmp("abc_123456789012345", "abd_123456789012345"), -1, "lt");
	check_int("sse2_seq eq",   sse2_seq(sample, sample),  1, "equal");
	check_int("sse2_seq neq",  sse2_seq("abc", "abd"),    0, "neq");

	check_usz("sse2_scspn",    sse2_scspn(sample, "!09"), 25, "stops at !");
	check_ptr("sse2_spbrk",    sse2_spbrk(sample, "!09"), sample + 25, "points at !");
	check_ptr("sse2_sstr",     sse2_sstr(sample, "Module!"), sample + 19, "finds Module!");
	check_ptr("sse2_schr",     sse2_schr(sample, 'M'), sample + 19, "finds M");
	check_ptr("sse2_srchr",    sse2_srchr(sample, '_'), sample + 37, "finds last _");

	/* Counted 10 */
	check_usz("sse2_snlen",    sse2_snlen(sample, 20), 20, "bounded 20");

	memset(dst, 0xBB, 128);
	memset(exp, 0xBB, 128);
	p = sse2_sncpy(dst, "Short", 24);
	ref_sncpy(exp, "Short", 24);
	check_ptr("sse2_sncpy ret", p, dst, "returns dst");
	check_mem("sse2_sncpy pad", dst, exp, 128, "zero-padded to 24");

	strcpy(dst, "Prefix_");
	strcpy(exp, "Prefix_");
	p = sse2_sncat(dst, "SuffixExtra", 6);
	ref_sncat(exp, "SuffixExtra", 6);
	check_ptr("sse2_sncat ret", p, dst, "returns dst");
	check_mem("sse2_sncat buf", dst, exp, 32, "appended 6 + NUL");

	check_int("sse2_sncmp eq",  sse2_sncmp("abcdef_X", "abcdef_Y", 6), 0, "first 6 eq");
	check_int("sse2_sneq eq",   sse2_sneq("abcdef_X", "abcdef_Y", 6),  1, "first 6 eq");
	check_usz("sse2_sncspn",    sse2_sncspn(sample, "!", 10), 10, "bounded 10");
	check_ptr("sse2_snpbrk",    sse2_snpbrk(sample, "!", 30), sample + 25, "within 30");
	check_ptr("sse2_snstr",     sse2_snstr(sample, "Module!", 30), sample + 19, "within 30");
	check_ptr("sse2_snchr",     sse2_snchr(sample, 'M', 25), sample + 19, "within 25");
	check_ptr("sse2_snrchr",    sse2_snrchr(sample, 'e', 25), sample + 24, "last e in 25");

	/* Secure 7 */
	memset(dst, 0xCC, 128);
	memset(exp, 0xCC, 128);
	p = sse2_sscpy(dst, 10, sample, 64);
	ref_sscpy(exp, 10, sample, 64);
	check_ptr("sse2_sscpy ret", p, dst, "returns dst");
	check_mem("sse2_sscpy buf", dst, exp, 128, "clamped 9 + NUL");

	p = sse2_sscat(dst, 15, "123456789", 9);
	ref_sscat(exp, 15, "123456789", 9);
	check_ptr("sse2_sscat ret", p, dst, "returns dst");
	check_mem("sse2_sscat buf", dst, exp, 128, "clamped to 14 + NUL");

	check_int("sse2_sscmp eq",  sse2_sscmp("abcXYZ", 3, "abc123", 3), 0, "first 3 eq");
	check_int("sse2_sseq eq",   sse2_sseq("abcXYZ", 3, "abc123", 3),  1, "first 3 eq");
	check_usz("sse2_sscspn",    sse2_sscspn("abcdef", 6, "dXYZ", 1),  3, "reject len 1");
	check_ptr("sse2_sspbrk",    sse2_sspbrk("abcdef", 6, "dXYZ", 1),  (void *)(lit + 3), "finds d at 3");
	check_ptr("sse2_ssstr",     sse2_ssstr("abcdef", 6, "cdeXXX", 3), (void *)(lit + 2), "finds cde at 2");

	return test_end_section("Tier 1: SSE2 String Basic / Intentional Usage");
}

static int
run_tier2_stress(void)
{
	c8   buf_a[160];
	c8   buf_b[160];
	c8   dst_got[160];
	c8   dst_exp[160];
	cstr lit;
	usz  off;
	usz  len;
	usz  i;

	test_begin_section("Tier 2: SSE2 String Alignment, Non-NUL & Secure Edge Stress");

	lit = "abcdef";
	/* 1. NULL and zero-length edge cases */
	check_usz("slen NULL",       sse2_slen((cstr)0), 0, "NULL");
	check_ptr("scpy NULL dst",   sse2_scpy((c8 *)0, "a"), (void *)0, "NULL");
	check_ptr("scpy NULL src",   sse2_scpy(dst_got, (cstr)0), dst_got, "NULL");
	check_int("scmp both NULL",  sse2_scmp((cstr)0, (cstr)0), 0, "both NULL");
	check_sign("scmp s1 NULL",   sse2_scmp((cstr)0, "a"), -1, "s1 NULL");
	check_sign("scmp s2 NULL",   sse2_scmp("a", (cstr)0),  1, "s2 NULL");
	check_int("seq both NULL",   sse2_seq((cstr)0, (cstr)0), 1, "both NULL");
	check_int("seq one NULL",    sse2_seq("a", (cstr)0), 0, "one NULL");
	check_usz("scspn NULL",      sse2_scspn((cstr)0, "a"), 0, "NULL");
	check_ptr("spbrk NULL",      sse2_spbrk((cstr)0, "a"), (void *)0, "NULL");
	check_ptr("sstr NULL",       sse2_sstr((cstr)0, "a"), (void *)0, "NULL");
	check_ptr("sstr empty n",    sse2_sstr("abc", ""), (void *)"abc", "empty needle");
	check_ptr("schr NULL",       sse2_schr((cstr)0, 'a'), (void *)0, "NULL");
	check_ptr("srchr NULL",      sse2_srchr((cstr)0, 'a'), (void *)0, "NULL");

	/* Searching for NUL terminator '\0' */
	check_ptr("schr NUL",        sse2_schr(lit, '\0'),       (void *)(lit + 6), "finds NUL");
	check_ptr("srchr NUL",       sse2_srchr(lit, '\0'),      (void *)(lit + 6), "finds NUL");
	check_ptr("snchr NUL hit",   sse2_snchr(lit, '\0', 10),  (void *)(lit + 6), "finds NUL");
	check_ptr("snchr NUL miss",  sse2_snchr(lit, '\0', 6),   (void *)0,         "no NUL in 6");
	check_ptr("snrchr NUL hit",  sse2_snrchr(lit, '\0', 10), (void *)(lit + 6), "finds NUL");
	check_ptr("snrchr NUL miss", sse2_snrchr(lit, '\0', 6),  (void *)0,         "no NUL in 6");

	/* 2. Exhaustive alignment (0..15) x string length (0..65) sweep */
	for (off = 0; off < 16; off++) {
		for (len = 0; len <= 65; len++) {
			c8 *sa;
			c8 *sb;

			sa = buf_a + off;
			sb = buf_b + ((off * 3 + len) & 15U);

			for (i = 0; i < len; i++) {
				sa[i] = (c8)(0x21U + (i % 90U));
				sb[i] = sa[i];
			}
			sa[len] = '\0';
			sb[len] = '\0';

			check_usz("align slen",  sse2_slen(sa), len, "0..15 x 0..65");
			check_usz("align snlen", sse2_snlen(sa, len + 5), len, "0..15 x 0..65");
			check_int("align scmp",  sse2_scmp(sa, sb), 0, "eq");
			check_int("align seq",   sse2_seq(sa, sb),  1, "eq");
			check_int("align sncmp", sse2_sncmp(sa, sb, len + 5), 0, "eq");
			check_int("align sneq",  sse2_sneq(sa, sb, len + 5),  1, "eq");

			memset(dst_got, 0x5A, 160);
			memset(dst_exp, 0x5A, 160);
			sse2_scpy(dst_got + off, sa);
			ref_scpy(dst_exp + off, sa);
			check_mem("align scpy", dst_got, dst_exp, 160, "0..15 x 0..65");

			if (len > 0) {
				usz pos;

				pos = len - 1;
				check_ptr("align schr",  sse2_schr(sa, (int)(u8)sa[pos]),  ref_schr(sa, (int)(u8)sa[pos]), "last");
				check_ptr("align srchr", sse2_srchr(sa, (int)(u8)sa[pos]), ref_srchr(sa, (int)(u8)sa[pos]), "last");

				sb[pos] = (c8)((u8)sb[pos] ^ 0x80U);
				check_sign("align scmp diff", sse2_scmp(sa, sb), ref_scmp(sa, sb), "unsigned diff");
				check_int("align seq diff",   sse2_seq(sa, sb),  0, "diff");
			}
		}
	}

	/* 3. Non-NUL-terminated buffer boundary checks (poison byte right after max_len) */
	for (len = 1; len <= 48; len++) {
		memset(buf_a, 'X', 64);
		memset(buf_b, 'X', 64);
		buf_a[len] = 'Z'; /* poison byte outside max_len */
		buf_b[len] = 'Y'; /* poison byte outside max_len */

		check_usz("non-NUL snlen",   sse2_snlen(buf_a, len), len, "no NUL");
		check_int("non-NUL sncmp",   sse2_sncmp(buf_a, buf_b, len), 0, "stops at len");
		check_int("non-NUL sneq",    sse2_sneq(buf_a, buf_b, len),  1, "stops at len");
		check_ptr("non-NUL snchr",   sse2_snchr(buf_a, 'Z', len),   (void *)0, "ignores poison");
		check_ptr("non-NUL snrchr",  sse2_snrchr(buf_a, 'Z', len),  (void *)0, "ignores poison");
		check_usz("non-NUL sncspn",  sse2_sncspn(buf_a, "Z", len),  len, "ignores poison");
		check_ptr("non-NUL snpbrk",  sse2_snpbrk(buf_a, "Z", len),  (void *)0, "ignores poison");
		check_ptr("non-NUL snstr",   sse2_snstr(buf_a, "XZ", len),  (void *)0, "ignores poison");
		check_int("non-NUL sscmp",   sse2_sscmp(buf_a, len, buf_b, len), 0, "stops at len");
		check_int("non-NUL sseq",    sse2_sseq(buf_a, len, buf_b, len),  1, "stops at len");
		check_ptr("non-NUL ssstr",   sse2_ssstr(buf_a, len, "XZ", 2),   (void *)0, "ignores poison");
	}

	/* 4. Secure sscpy / sscat edge cases (dst_len == 1, dst already full) */
	memset(dst_got, 0x77, 16);
	memset(dst_exp, 0x77, 16);
	sse2_sscpy(dst_got, 1, "hello", 5);
	ref_sscpy(dst_exp, 1, "hello", 5);
	check_mem("sscpy dst_len==1", dst_got, dst_exp, 16, "only NUL written");

	memcpy(dst_got, "ABCD", 5);
	memcpy(dst_exp, "ABCD", 5);
	sse2_sscat(dst_got, 5, "XYZ", 3);
	ref_sscat(dst_exp, 5, "XYZ", 3);
	check_mem("sscat full dst", dst_got, dst_exp, 5, "unchanged when full");

	return test_end_section("Tier 2: SSE2 String Alignment, Non-NUL & Secure Edge Stress");
}

static u32 g_rng_state = 0x55E25712UL;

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
	c8  raw_a[256];
	c8  raw_b[256];
	c8  raw_set[256];
	c8  dst_got[512];
	c8  dst_exp[512];
	usz saved_thresh;
	u32 iter;

	test_begin_section("Tier 3: SSE2 String PRNG Fuzzer (20,000 Iterations)");

	saved_thresh = sse2_nt_thresh;

	for (iter = 0; iter < 20000UL; iter++) {
		usz off1;
		usz off2;
		usz max_len;
		usz dst_len;
		usz src_len;
		c8 *s1;
		c8 *s2;
		int ch;

		sse2_nt_thresh = ((iter & 7U) == 0) ? (usz)64U : (usz)262144U;

		off1 = (usz)(rng_next() & 15U);
		off2 = (usz)(rng_next() & 15U);
		s1 = raw_a + off1;
		s2 = raw_b + off2;

		gen_rand_str(s1, 180, (int)(iter & 1U));
		if ((rng_next() & 3U) == 0) {
			strcpy(s2, s1);
		} else {
			gen_rand_str(s2, 180, (int)(iter & 1U));
		}
		gen_rand_str(raw_set, 32, (int)(iter & 1U));

		max_len = (usz)(rng_next() % 200U);
		dst_len = (usz)(1U + (rng_next() % 200U));
		src_len = (usz)(rng_next() % 200U);
		ch = (int)(rng_next() & 0xFFU);

		/* 1. Normal 10 */
		check_usz("fuzz slen",  sse2_slen(s1), ref_slen(s1), "rand");
		check_sign("fuzz scmp", sse2_scmp(s1, s2), ref_scmp(s1, s2), "rand");
		check_int("fuzz seq",   sse2_seq(s1, s2),  ref_seq(s1, s2),  "rand");
		check_usz("fuzz scspn", sse2_scspn(s1, raw_set), ref_scspn(s1, raw_set), "rand");
		check_ptr("fuzz spbrk", sse2_spbrk(s1, raw_set), ref_spbrk(s1, raw_set), "rand");
		check_ptr("fuzz schr",  sse2_schr(s1, ch), ref_schr(s1, ch), "rand");
		check_ptr("fuzz srchr", sse2_srchr(s1, ch), ref_srchr(s1, ch), "rand");

		memset(dst_got, 0xAA, 320);
		memset(dst_exp, 0xAA, 320);
		sse2_scpy(dst_got + off1, s1);
		ref_scpy(dst_exp + off1, s1);
		sse2_scat(dst_got + off1, raw_set);
		ref_scat(dst_exp + off1, raw_set);
		check_mem("fuzz scpy+scat", dst_got, dst_exp, 320, "rand");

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
			check_ptr("fuzz sstr",  sse2_sstr(s1, raw_set),  ref_sstr(s1, raw_set),  "rand");
			check_ptr("fuzz snstr", sse2_snstr(s1, raw_set, max_len), ref_snstr(s1, raw_set, max_len), "rand");
			check_ptr("fuzz ssstr", sse2_ssstr(s1, dst_len, raw_set, src_len), ref_ssstr(s1, dst_len, raw_set, src_len), "rand");
		}

		/* 2. Counted 10 */
		check_usz("fuzz snlen",  sse2_snlen(s1, max_len), ref_snlen(s1, max_len), "rand");
		check_sign("fuzz sncmp", sse2_sncmp(s1, s2, max_len), ref_sncmp(s1, s2, max_len), "rand");
		check_int("fuzz sneq",   sse2_sneq(s1, s2, max_len),  ref_sneq(s1, s2, max_len),  "rand");
		check_usz("fuzz sncspn", sse2_sncspn(s1, raw_set, max_len), ref_sncspn(s1, raw_set, max_len), "rand");
		check_ptr("fuzz snpbrk", sse2_snpbrk(s1, raw_set, max_len), ref_snpbrk(s1, raw_set, max_len), "rand");
		check_ptr("fuzz snchr",  sse2_snchr(s1, ch, max_len), ref_snchr(s1, ch, max_len), "rand");
		check_ptr("fuzz snrchr", sse2_snrchr(s1, ch, max_len), ref_snrchr(s1, ch, max_len), "rand");

		memset(dst_got, 0x55, 320);
		memset(dst_exp, 0x55, 320);
		sse2_sncpy(dst_got + off1, s1, max_len);
		ref_sncpy(dst_exp + off1, s1, max_len);
		check_mem("fuzz sncpy", dst_got, dst_exp, 320, "rand");

		memset(dst_got, 0x33, 320);
		memset(dst_exp, 0x33, 320);
		strcpy(dst_got + off1, raw_set);
		strcpy(dst_exp + off1, raw_set);
		sse2_sncat(dst_got + off1, s1, max_len);
		ref_sncat(dst_exp + off1, s1, max_len);
		check_mem("fuzz sncat", dst_got, dst_exp, 320, "rand");

		/* 3. Secure 7 */
		memset(dst_got, 0x77, 320);
		memset(dst_exp, 0x77, 320);
		sse2_sscpy(dst_got + off1, dst_len, s1, src_len);
		ref_sscpy(dst_exp + off1, dst_len, s1, src_len);
		sse2_sscat(dst_got + off1, dst_len, s2, src_len);
		ref_sscat(dst_exp + off1, dst_len, s2, src_len);
		check_mem("fuzz sscpy+sscat", dst_got, dst_exp, 320, "rand");

		check_sign("fuzz sscmp", sse2_sscmp(s1, dst_len, s2, src_len), ref_sscmp(s1, dst_len, s2, src_len), "rand");
		check_int("fuzz sseq",   sse2_sseq(s1, dst_len, s2, src_len),  ref_sseq(s1, dst_len, s2, src_len),  "rand");
		check_usz("fuzz sscspn", sse2_sscspn(s1, dst_len, raw_set, src_len), ref_sscspn(s1, dst_len, raw_set, src_len), "rand");
		check_ptr("fuzz sspbrk", sse2_sspbrk(s1, dst_len, raw_set, src_len), ref_sspbrk(s1, dst_len, raw_set, src_len), "rand");

		if (g_sec_fails >= 20) {
			printf("[FAIL] Aborting Tier 3 early after 20 failures at iter %lu\n",
			       (unsigned long)iter);
			break;
		}
	}

	sse2_nt_thresh = saved_thresh;
	return test_end_section("Tier 3: SSE2 String PRNG Fuzzer (20,000 Iterations)");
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
		printf("[PASS] ALL SSE2 STRING TESTS PASSED (%lu total checks)\n",
		       (unsigned long)g_total_checks);
		return 0;
	}
	printf("[FAIL] SSE2 STRING SUITE FAILED (%lu/%lu checks failed)\n",
	       (unsigned long)g_total_fails, (unsigned long)g_total_checks);
	return 1;
}

