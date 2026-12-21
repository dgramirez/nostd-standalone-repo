#include "str/str.h"

/* ========================================================================= *
 * SECTION 1: Cross-Platform C89 Test Harness & String Reference Oracles     *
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
ref_fill(c8 *dst, c8 val, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		dst[i] = val;
	}
}

static void
ref_mcpy(c8 *dst, cstr src, usz len)
{
	usz i;

	for (i = 0; i < len; i++) {
		dst[i] = src[i];
	}
}

static void
check_mem_eq(const char *fn, const char *msg, cstr a, cstr b, usz len)
{
	usz i;

	g_tests_run++;
	for (i = 0; i < len; i++) {
		if ((u8)a[i] != (u8)b[i]) {
			fail_u64(fn, msg, (u64)(u8)a[i], "BYTE_MISMATCH", (u64)(u8)b[i]);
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
prng_fill_str(u64 *state, c8 *buf, usz cap, usz max_chars, int include_high_bytes)
{
	usz slen;
	usz i;

	ref_fill(buf, (c8)0x7F, cap);
	slen = (usz)(prng_next(state) % (max_chars + 1U));
	for (i = 0; i < slen; i++) {
		u8 b;

		if (include_high_bytes) {
			b = (u8)((prng_next(state) % 255U) + 1U);
		} else {
			b = (u8)('a' + (prng_next(state) % 26U));
		}
		buf[i] = (c8)b;
	}
	buf[slen] = 0;
}

/* --- Reference Oracles: Normal (s*) --- */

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

static c8 *
ref_scpy(c8 *dst, cstr src)
{
	usz i;

	i = 0;
	for (;;) {
		dst[i] = src[i];
		if (src[i] == 0) {
			return dst;
		}
		i++;
	}
}

static c8 *
ref_scat(c8 *dst, cstr src)
{
	ref_scpy(dst + ref_slen(dst), src);
	return dst;
}

static int
ref_scmp(cstr s1, cstr s2)
{
	usz i;

	i = 0;
	for (;;) {
		u8 c1;
		u8 c2;

		c1 = (u8)s1[i];
		c2 = (u8)s2[i];
		if (c1 != c2 || c1 == 0) {
			return (int)c1 - (int)c2;
		}
		i++;
	}
}

static usz
ref_scspn(cstr str, cstr reject)
{
	usz i;
	usz j;

	for (i = 0; str[i] != 0; i++) {
		for (j = 0; reject[j] != 0; j++) {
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
	usz off;

	off = ref_scspn(str, accept);
	return (str[off] != 0) ? (c8 *)(str + off) : (c8 *)0;
}

static c8 *
ref_sstr(cstr h, cstr n)
{
	usz i;
	usz j;

	if (n[0] == 0) {
		return (c8 *)h;
	}
	for (i = 0; h[i] != 0; i++) {
		j = 0;
		while (n[j] != 0 && h[i + j] == n[j]) {
			j++;
		}
		if (n[j] == 0) {
			return (c8 *)(h + i);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_schr(cstr str, int ch)
{
	u8  b;
	usz i;

	b = (u8)ch;
	for (i = 0; ; i++) {
		if ((u8)str[i] == b) {
			return (c8 *)(str + i);
		}
		if (str[i] == 0) {
			return (c8 *)0;
		}
	}
}

static c8 *
ref_srchr(cstr str, int ch)
{
	u8        b;
	const c8 *last;
	usz       i;

	b = (u8)ch;
	last = (const c8 *)0;
	for (i = 0; ; i++) {
		if ((u8)str[i] == b) {
			last = str + i;
		}
		if (str[i] == 0) {
			return (c8 *)last;
		}
	}
}

/* --- Reference Oracles: Counted (sn*) --- */

static usz
ref_snlen(cstr s, usz max_len)
{
	usz i;

	for (i = 0; i < max_len; i++) {
		if (s[i] == 0) {
			return i;
		}
	}
	return max_len;
}

static c8 *
ref_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz i;

	for (i = 0; i < max_len && src[i] != 0; i++) {
		dst[i] = src[i];
	}
	for (; i < max_len; i++) {
		dst[i] = 0;
	}
	return dst;
}

static c8 *
ref_sncat(c8 *dst, cstr src, usz max_len)
{
	usz dlen;
	usz i;

	dlen = ref_slen(dst);
	for (i = 0; i < max_len && src[i] != 0; i++) {
		dst[dlen + i] = src[i];
	}
	dst[dlen + i] = 0;
	return dst;
}

static int
ref_sncmp(cstr s1, cstr s2, usz max_len)
{
	usz i;

	for (i = 0; i < max_len; i++) {
		u8 c1;
		u8 c2;

		c1 = (u8)s1[i];
		c2 = (u8)s2[i];
		if (c1 != c2 || c1 == 0) {
			return (int)c1 - (int)c2;
		}
	}
	return 0;
}

static usz
ref_sncspn(cstr str, cstr reject, usz max_len)
{
	usz i;
	usz j;

	for (i = 0; i < max_len && str[i] != 0; i++) {
		for (j = 0; reject[j] != 0; j++) {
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
	usz off;

	off = ref_sncspn(str, accept, max_len);
	return (off < max_len && str[off] != 0) ? (c8 *)(str + off) : (c8 *)0;
}

static c8 *
ref_snstr(cstr h, cstr n, usz max_len)
{
	usz nlen;
	usz i;
	usz j;

	if (n[0] == 0) {
		return (c8 *)h;
	}
	nlen = ref_snlen(n, max_len + 1U);
	if (nlen > max_len) {
		return (c8 *)0;
	}
	for (i = 0; i + nlen <= max_len && h[i] != 0; i++) {
		for (j = 0; j < nlen; j++) {
			if (h[i + j] != n[j] || h[i + j] == 0) {
				break;
			}
		}
		if (j == nlen) {
			return (c8 *)(h + i);
		}
	}
	return (c8 *)0;
}

static c8 *
ref_snchr(cstr str, int ch, usz max_len)
{
	u8  b;
	usz i;

	b = (u8)ch;
	for (i = 0; i < max_len; i++) {
		if ((u8)str[i] == b) {
			return (c8 *)(str + i);
		}
		if (str[i] == 0) {
			return (c8 *)0;
		}
	}
	return (c8 *)0;
}

static c8 *
ref_snrchr(cstr str, int ch, usz max_len)
{
	u8        b;
	const c8 *last;
	usz       i;

	b = (u8)ch;
	last = (const c8 *)0;
	for (i = 0; i < max_len; i++) {
		if ((u8)str[i] == b) {
			last = str + i;
		}
		if (str[i] == 0) {
			break;
		}
	}
	return (c8 *)last;
}

/* --- Reference Oracles: Secure (ss*) --- */
/* --- Reference Oracles: Secure (ss*) --- */

static c8 *
ref_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz max_c;
	usz clen;

	if (dst == (c8 *)0 || dst_len == 0) {
		return dst;
	}
	if (src == (cstr)0 || src_len == 0) {
		dst[0] = 0;
		return dst;
	}
	max_c = (dst_len - 1U < src_len) ? (dst_len - 1U) : src_len;
	clen = ref_snlen(src, max_c);
	ref_mcpy(dst, src, clen);
	dst[clen] = 0;
	return dst;
}

static c8 *
ref_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz rem;
	usz max_c;
	usz clen;

	if (dst == (c8 *)0 || dst_len == 0) {
		return dst;
	}
	dlen = ref_snlen(dst, dst_len);
	if (dlen >= dst_len) {
		dst[dst_len - 1U] = 0;
		return dst;
	}
	if (src == (cstr)0 || src_len == 0) {
		return dst;
	}
	rem = dst_len - dlen - 1U;
	max_c = (rem < src_len) ? rem : src_len;
	clen = ref_snlen(src, max_c);
	ref_mcpy(dst + dlen, src, clen);
	dst[dlen + clen] = 0;
	return dst;
}

static int
ref_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz l1;
	usz l2;
	usz mlen;
	usz i;

	if (s1 == (cstr)0 && s2 == (cstr)0) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}
	l1 = ref_snlen(s1, s1_len);
	l2 = ref_snlen(s2, s2_len);
	mlen = (l1 < l2) ? l1 : l2;
	for (i = 0; i < mlen; i++) {
		if ((u8)s1[i] != (u8)s2[i]) {
			return (int)(u8)s1[i] - (int)(u8)s2[i];
		}
	}
	return (l1 > l2) - (l1 < l2);
}

static usz
ref_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	usz slen;
	usz rlen;
	usz i;
	usz j;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}
	slen = ref_snlen(str, str_len);
	if (reject == (cstr)0 || reject_len == 0) {
		return slen;
	}
	rlen = ref_snlen(reject, reject_len);
	for (i = 0; i < slen; i++) {
		for (j = 0; j < rlen; j++) {
			if (str[i] == reject[j]) {
				return i;
			}
		}
	}
	return slen;
}

static c8 *
ref_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz off;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}
	off = ref_sscspn(str, str_len, accept, accept_len);
	return (off < str_len && str[off] != 0) ? (c8 *)(str + off) : (c8 *)0;
}

static c8 *
ref_ssstr(cstr h, usz hlen, cstr n, usz nlen)
{
	usz eff_h;
	usz eff_n;
	usz i;
	usz j;

	if (n == (cstr)0 || nlen == 0) {
		return (c8 *)h;
	}
	eff_n = ref_snlen(n, nlen);
	if (eff_n == 0) {
		return (c8 *)h;
	}
	if (h == (cstr)0 || hlen == 0) {
		return (c8 *)0;
	}
	eff_h = ref_snlen(h, hlen);
	if (eff_h < eff_n) {
		return (c8 *)0;
	}
	for (i = 0; i <= eff_h - eff_n; i++) {
		for (j = 0; j < eff_n; j++) {
			if (h[i + j] != n[j]) {
				break;
			}
		}
		if (j == eff_n) {
			return (c8 *)(h + i);
		}
	}
	return (c8 *)0;
}

/* ========================================================================= *
 * SECTION 2A: Normal String Functions (Tier 1 Basic & Tier 2 Stress)        *
 * ========================================================================= */

static void
test_str_normal_basic(void)
{
	c8   buf[64];
	cstr hay;
	c8   *ret;

	hay = "abracadabra_abracadabra";

	/* slen */
	CHECK_EQ_U64("scalar_slen", "empty string", scalar_slen(""), 0);
	CHECK_EQ_U64("scalar_slen", "standard string", scalar_slen(hay), 23);

	/* scpy & scat */
	ref_fill(buf, (c8)0xCC, 64);
	ret = scalar_scpy(buf, "hello");
	CHECK_EQ_PTR("scalar_scpy", "return dst pointer", ret, buf);
	check_mem_eq("scalar_scpy", "copied string + NUL", buf, "hello", 6);
	check_canary("scalar_scpy", "trailing canary", buf, 6, 64, (c8)0xCC);

	ret = scalar_scat(buf, "_world");
	CHECK_EQ_PTR("scalar_scat", "return dst pointer", ret, buf);
	check_mem_eq("scalar_scat", "concatenated string + NUL", buf, "hello_world", 12);
	check_canary("scalar_scat", "trailing canary", buf, 12, 64, (c8)0xCC);

	/* scmp & seq */
	CHECK_EQ_I64("scalar_scmp", "equal strings", scalar_scmp("abc", "abc"), 0);
	CHECK_EQ_I64("scalar_scmp", "less-than string", sign_of(scalar_scmp("abc", "abd")), -1);
	CHECK_EQ_I64("scalar_scmp", "greater-than string", sign_of(scalar_scmp("abe", "abd")), 1);
	CHECK_EQ_I64("scalar_seq", "equal strings", scalar_seq("abc", "abc"), 1);
	CHECK_EQ_I64("scalar_seq", "unequal strings", scalar_seq("abc", "abd"), 0);

	/* scspn, spbrk, sstr, schr, srchr */
	CHECK_EQ_U64("scalar_scspn", "span before reject", scalar_scspn("abcdef123", "0123456789"), 6);
	CHECK_EQ_U64("scalar_scspn", "no reject match", scalar_scspn("abcdef", "xyz"), 6);

	CHECK_EQ_PTR("scalar_spbrk", "first accept hit", scalar_spbrk(hay, "cd"), hay + 4);
	CHECK_EQ_PTR("scalar_spbrk", "accept miss", scalar_spbrk(hay, "xyz"), (void *)0);

	CHECK_EQ_PTR("scalar_sstr", "substring hit", scalar_sstr(hay, "cadabra"), hay + 4);
	CHECK_EQ_PTR("scalar_sstr", "substring miss", scalar_sstr(hay, "xyz"), (void *)0);
	CHECK_EQ_PTR("scalar_sstr", "empty needle", scalar_sstr(hay, ""), hay);

	CHECK_EQ_PTR("scalar_schr", "first char hit", scalar_schr(hay, 'd'), hay + 6);
	CHECK_EQ_PTR("scalar_schr", "NUL terminator hit", scalar_schr(hay, '\0'), hay + 23);
	CHECK_EQ_PTR("scalar_schr", "char miss", scalar_schr(hay, 'z'), (void *)0);

	CHECK_EQ_PTR("scalar_srchr", "last char hit", scalar_srchr(hay, 'd'), hay + 18);
	CHECK_EQ_PTR("scalar_srchr", "NUL terminator hit", scalar_srchr(hay, '\0'), hay + 23);
	CHECK_EQ_PTR("scalar_srchr", "char miss", scalar_srchr(hay, 'z'), (void *)0);

	test_pass("Normal String Tier 1 Basic Tests (s*)");
}

static void
test_str_normal_stress(void)
{
	c8  a1[160];
	c8  a2[160];
	c8  ndl[32];
	usz off1;
	usz off2;
	usz len;
	usz i;

	/* High-bit bytes (0x80..0xFF) & trailing garbage past NUL */
	ref_fill(a1, 'X', 64);
	ref_fill(a2, 'Y', 64);
	a1[0] = (c8)0x80;
	a1[1] = (c8)0xFF;
	a1[2] = 0;
	a2[0] = (c8)0x80;
	a2[1] = (c8)0xFE;
	a2[2] = 0;

	CHECK_EQ_I64("scalar_scmp", "unsigned high-byte ordering", sign_of(scalar_scmp(a1, a2)), 1);
	CHECK_EQ_I64("scalar_seq", "trailing garbage past NUL ignored",
	             scalar_seq(a1, a1), 1);

	/* Alignment matrix (0..15 x 0..15) across lengths 0..64 */
	for (off1 = 0; off1 < 16; off1++) {
		for (off2 = 0; off2 < 16; off2++) {
			for (len = 0; len <= 64; len += 7) {
				c8 *s1;
				c8 *s2;

				ref_fill(a1, (c8)0x5A, 160);
				ref_fill(a2, (c8)0xA5, 160);
				s1 = a1 + off1;
				s2 = a2 + off2;

				for (i = 0; i < len; i++) {
					s1[i] = (c8)('a' + (i % 26U));
				}
				s1[len] = 0;

				CHECK_EQ_U64("scalar_slen", "alignment sweep", scalar_slen(s1), len);
				scalar_scpy(s2, s1);
				check_mem_eq("scalar_scpy", "alignment sweep copy", s2, s1, len + 1U);
				check_canary("scalar_scpy", "leading canary", a2, 0, off2, (c8)0xA5);
				check_canary("scalar_scpy", "trailing canary", a2, off2 + len + 1U, 160, (c8)0xA5);

				CHECK_EQ_I64("scalar_seq", "alignment sweep equal", scalar_seq(s1, s2), 1);
				CHECK_EQ_I64("scalar_scmp", "alignment sweep equal", scalar_scmp(s1, s2), 0);

				if (len > 0) {
					s2[len - 1U] = 'Z';
					CHECK_EQ_I64("scalar_seq", "tail mismatch", scalar_seq(s1, s2), 0);
					CHECK_EQ_I64("scalar_scmp", "tail mismatch sign",
					             sign_of(scalar_scmp(s1, s2)),
					             sign_of(ref_scmp(s1, s2)));
				}
			}
		}
	}

	/* Adversarial sstr: repeated prefix & needle longer than haystack */
	ref_fill(a1, 'A', 48);
	a1[47] = 'B';
	a1[48] = 0;
	ref_fill(ndl, 'A', 16);
	ndl[15] = 'B';
	ndl[16] = 0;

	CHECK_EQ_PTR("scalar_sstr", "repeated prefix at end", scalar_sstr(a1, ndl), a1 + 32);
	CHECK_EQ_PTR("scalar_sstr", "needle longer than haystack", scalar_sstr("short", ndl), (void *)0);

	test_pass("Normal String Tier 2 Stress Tests (s*)");
}

/* ========================================================================= *
 * SECTION 2B: Normal String Functions (Tier 3 PRNG Fuzzer - 10,000 Iters)   *
 * ========================================================================= */

static void
test_str_normal_fuzz(void)
{
	u64 rng;
	c8  s1[320];
	c8  s2[320];
	c8  dst[320];
	c8  ref_dst[320];
	usz iter;

	rng = ((u64)0x13579BDFU << 32) | (u64)0x2468ACE0U;

	for (iter = 0; iter < 10000; iter++) {
		usz off1;
		usz off2;
		usz op;
		int high_bytes;

		off1 = (usz)(prng_next(&rng) % 16U);
		off2 = (usz)(prng_next(&rng) % 16U);
		high_bytes = (int)(prng_next(&rng) & (u64)1U);
		op = (usz)(prng_next(&rng) % 7U);

		prng_fill_str(&rng, s1 + off1, 320U - off1, 140U, high_bytes);
		prng_fill_str(&rng, s2 + off2, 320U - off2, 140U, high_bytes);

		if (op == 0) {
			/* slen & scpy */
			usz len1;

			len1 = ref_slen(s1 + off1);
			CHECK_EQ_U64("scalar_slen", "PRNG fuzzer slen",
			             scalar_slen(s1 + off1), len1);

			ref_fill(dst, (c8)0x5A, 320);
			ref_fill(ref_dst, (c8)0x5A, 320);
			scalar_scpy(dst + off2, s1 + off1);
			ref_scpy(ref_dst + off2, s1 + off1);
			check_mem_eq("scalar_scpy", "PRNG fuzzer scpy", dst, ref_dst, 320);
		} else if (op == 1) {
			/* scat */
			prng_fill_str(&rng, dst + off1, 320U - off1, 80U, high_bytes);
			prng_fill_str(&rng, s2 + off2, 320U - off2, 80U, high_bytes);
			ref_mcpy(ref_dst, dst, 320);

			scalar_scat(dst + off1, s2 + off2);
			ref_scat(ref_dst + off1, s2 + off2);
			check_mem_eq("scalar_scat", "PRNG fuzzer scat", dst, ref_dst, 320);
		} else if (op == 2) {
			/* scmp & seq (equal vs mutated vs random) */
			if (prng_next(&rng) & (u64)1U) {
				ref_scpy(s2 + off2, s1 + off1);
				if (s2[off2] != 0 && (prng_next(&rng) & (u64)1U)) {
					usz l;
					usz m;

					l = ref_slen(s2 + off2);
					m = (usz)(prng_next(&rng) % l);
					s2[off2 + m] = (c8)((u8)s2[off2 + m] ^ 0x01U);
					if (s2[off2 + m] == 0) {
						s2[off2 + m] = 1;
					}
				}
			}
			CHECK_EQ_I64("scalar_scmp", "PRNG fuzzer scmp",
			             sign_of(scalar_scmp(s1 + off1, s2 + off2)),
			             sign_of(ref_scmp(s1 + off1, s2 + off2)));
			CHECK_EQ_I64("scalar_seq", "PRNG fuzzer seq",
			             scalar_seq(s1 + off1, s2 + off2),
			             (ref_scmp(s1 + off1, s2 + off2) == 0 ? 1 : 0));
		} else if (op == 3) {
			/* scspn & spbrk */
			prng_fill_str(&rng, s2 + off2, 320U - off2, 24U, high_bytes);
			CHECK_EQ_U64("scalar_scspn", "PRNG fuzzer scspn",
			             scalar_scspn(s1 + off1, s2 + off2),
			             ref_scspn(s1 + off1, s2 + off2));
			CHECK_EQ_PTR("scalar_spbrk", "PRNG fuzzer spbrk",
			             scalar_spbrk(s1 + off1, s2 + off2),
			             ref_spbrk(s1 + off1, s2 + off2));
		} else if (op == 4) {
			/* sstr (both planted and random needles) */
			usz hlen;

			prng_fill_str(&rng, s2 + off2, 320U - off2, 16U, high_bytes);
			hlen = ref_slen(s1 + off1);
			if (hlen > 0 && (prng_next(&rng) & (u64)1U)) {
				usz start;
				usz nlen;

				start = (usz)(prng_next(&rng) % hlen);
				nlen = (usz)(prng_next(&rng) % (hlen - start)) + 1U;
				if (nlen > 20U) {
					nlen = 20U;
				}
				ref_mcpy(s2 + off2, s1 + off1 + start, nlen);
				s2[off2 + nlen] = 0;
			}
			CHECK_EQ_PTR("scalar_sstr", "PRNG fuzzer sstr",
			             scalar_sstr(s1 + off1, s2 + off2),
			             ref_sstr(s1 + off1, s2 + off2));
		} else {
			/* schr & srchr (including ch == 0) */
			int ch;

			ch = (int)(prng_next(&rng) & 0xFFU);
			if ((prng_next(&rng) % 8U) == 0) {
				ch = 0;
			}
			CHECK_EQ_PTR("scalar_schr", "PRNG fuzzer schr",
			             scalar_schr(s1 + off1, ch),
			             ref_schr(s1 + off1, ch));
			CHECK_EQ_PTR("scalar_srchr", "PRNG fuzzer srchr",
			             scalar_srchr(s1 + off1, ch),
			             ref_srchr(s1 + off1, ch));
		}
	}

	test_pass("Normal String Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * SECTION 3A: Counted String Functions (Tier 1 Basic & Tier 2 Stress)       *
 * ========================================================================= */

static void
test_str_counted_basic(void)
{
	c8   buf[64];
	cstr hay;
	c8   *ret;

	hay = "abracadabra_abracadabra";

	/* snlen */
	CHECK_EQ_U64("scalar_snlen", "bounded shorter than string", scalar_snlen(hay, 5), 5);
	CHECK_EQ_U64("scalar_snlen", "bounded longer than string", scalar_snlen(hay, 50), 23);

	/* sncpy & sncat */
	ref_fill(buf, (c8)0xCC, 64);
	ret = scalar_sncpy(buf, "hello", 10);
	CHECK_EQ_PTR("scalar_sncpy", "return dst pointer", ret, buf);
	check_mem_eq("scalar_sncpy", "copied + zero-padded", buf, "hello\0\0\0\0\0", 10);
	check_canary("scalar_sncpy", "trailing canary", buf, 10, 64, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 64);
	scalar_sncpy(buf, "hello_world", 5);
	check_mem_eq("scalar_sncpy", "truncated without NUL", buf, "hello", 5);
	check_canary("scalar_sncpy", "trailing canary", buf, 5, 64, (c8)0xCC);

	buf[5] = 0;
	ret = scalar_sncat(buf, "_world_extra", 6);
	CHECK_EQ_PTR("scalar_sncat", "return dst pointer", ret, buf);
	check_mem_eq("scalar_sncat", "bounded concat + NUL", buf, "hello_world", 12);
	check_canary("scalar_sncat", "trailing canary", buf, 12, 64, (c8)0xCC);

	/* sncmp & sneq */
	CHECK_EQ_I64("scalar_sncmp", "equal prefix", scalar_sncmp("abcdef", "abcxyz", 3), 0);
	CHECK_EQ_I64("scalar_sncmp", "diff within bound", sign_of(scalar_sncmp("abcdef", "abcxyz", 4)), -1);
	CHECK_EQ_I64("scalar_sneq", "equal prefix", scalar_sneq("abcdef", "abcxyz", 3), 1);
	CHECK_EQ_I64("scalar_sneq", "diff within bound", scalar_sneq("abcdef", "abcxyz", 4), 0);

	/* sncspn, snpbrk, snstr, snchr, snrchr */
	CHECK_EQ_U64("scalar_sncspn", "bounded reject hit", scalar_sncspn("abcdef123", "0123456789", 10), 6);
	CHECK_EQ_U64("scalar_sncspn", "bounded cut off before reject", scalar_sncspn("abcdef123", "0123456789", 4), 4);

	CHECK_EQ_PTR("scalar_snpbrk", "bounded accept hit", scalar_snpbrk(hay, "cd", 10), hay + 4);
	CHECK_EQ_PTR("scalar_snpbrk", "bounded cut off before accept", scalar_snpbrk(hay, "cd", 4), (void *)0);

	CHECK_EQ_PTR("scalar_snstr", "bounded substring hit", scalar_snstr(hay, "cadabra", 15), hay + 4);
	CHECK_EQ_PTR("scalar_snstr", "bounded cut off partial match", scalar_snstr(hay, "cadabra", 10), (void *)0);

	CHECK_EQ_PTR("scalar_snchr", "bounded first hit", scalar_snchr(hay, 'd', 10), hay + 6);
	CHECK_EQ_PTR("scalar_snchr", "bounded cut off before hit", scalar_snchr(hay, 'd', 6), (void *)0);

	CHECK_EQ_PTR("scalar_snrchr", "bounded last hit", scalar_snrchr(hay, 'd', 15), hay + 6);
	CHECK_EQ_PTR("scalar_snrchr", "full bound last hit", scalar_snrchr(hay, 'd', 23), hay + 18);

	test_pass("Counted String Tier 1 Basic Tests (sn*)");
}

static void
test_str_counted_stress(void)
{
	c8  unterm[96];
	c8  buf[96];
	usz off;
	usz max_l;

	/* Unterminated buffer stress: fill entire array with non-NUL bytes */
	ref_fill(unterm, 'Q', 96);
	unterm[50] = 'Z';

	CHECK_EQ_U64("scalar_snlen", "unterminated buffer", scalar_snlen(unterm, 64), 64);
	CHECK_EQ_U64("scalar_snlen", "zero max_len", scalar_snlen(unterm, 0), 0);

	CHECK_EQ_I64("scalar_sncmp", "unterminated equal", scalar_sncmp(unterm, unterm, 64), 0);
	CHECK_EQ_I64("scalar_sneq", "unterminated equal", scalar_sneq(unterm, unterm, 64), 1);
	CHECK_EQ_I64("scalar_sncmp", "zero max_len", scalar_sncmp("abc", "xyz", 0), 0);
	CHECK_EQ_I64("scalar_sneq", "zero max_len", scalar_sneq("abc", "xyz", 0), 1);

	CHECK_EQ_PTR("scalar_snchr", "unterminated hit at idx 50", scalar_snchr(unterm, 'Z', 64), unterm + 50);
	CHECK_EQ_PTR("scalar_snchr", "unterminated miss before idx 50", scalar_snchr(unterm, 'Z', 50), (void *)0);
	CHECK_EQ_PTR("scalar_snchr", "NUL search on unterminated", scalar_snchr(unterm, 0, 64), (void *)0);

	CHECK_EQ_PTR("scalar_snrchr", "unterminated hit at idx 50", scalar_snrchr(unterm, 'Z', 64), unterm + 50);
	CHECK_EQ_PTR("scalar_snrchr", "unterminated miss before idx 50", scalar_snrchr(unterm, 'Z', 50), (void *)0);
	CHECK_EQ_PTR("scalar_snrchr", "NUL search on unterminated", scalar_snrchr(unterm, 0, 64), (void *)0);

	CHECK_EQ_U64("scalar_sncspn", "unterminated reject hit", scalar_sncspn(unterm, "Z", 64), 50);
	CHECK_EQ_U64("scalar_sncspn", "unterminated cut off", scalar_sncspn(unterm, "Z", 50), 50);
	CHECK_EQ_PTR("scalar_snpbrk", "unterminated accept hit", scalar_snpbrk(unterm, "Z", 64), unterm + 50);
	CHECK_EQ_PTR("scalar_snpbrk", "unterminated cut off", scalar_snpbrk(unterm, "Z", 50), (void *)0);

	CHECK_EQ_PTR("scalar_snstr", "unterminated needle hit", scalar_snstr(unterm, "QQZQ", 64), unterm + 48);
	CHECK_EQ_PTR("scalar_snstr", "unterminated needle cut off", scalar_snstr(unterm, "QQZQ", 51), (void *)0);

	/* Alignment sweep (0..15) across lengths 0..64 for snlen/sncpy */
	for (off = 0; off < 16; off++) {
		for (max_l = 0; max_l <= 64; max_l += 5) {
			ref_fill(buf, (c8)0x77, 96);
			scalar_sncpy(buf + off, "short", max_l);
			check_canary("scalar_sncpy", "leading canary", buf, 0, off, (c8)0x77);
			check_canary("scalar_sncpy", "trailing canary", buf, off + max_l, 96, (c8)0x77);
		}
	}

	test_pass("Counted String Tier 2 Stress Tests (sn*)");
}

/* ========================================================================= *
 * SECTION 3B: Counted String Functions (Tier 3 PRNG Fuzzer - 10,000 Iters)  *
 * ========================================================================= */

static void
test_str_counted_fuzz(void)
{
	u64 rng;
	c8  s1[320];
	c8  s2[320];
	c8  dst[320];
	c8  ref_dst[320];
	usz iter;

	rng = ((u64)0x2468ACE0U << 32) | (u64)0x13579BDFU;

	for (iter = 0; iter < 10000; iter++) {
		usz off1;
		usz off2;
		usz max_l;
		usz op;
		int high_bytes;

		off1 = (usz)(prng_next(&rng) % 16U);
		off2 = (usz)(prng_next(&rng) % 16U);
		max_l = (usz)(prng_next(&rng) % 160U);
		high_bytes = (int)(prng_next(&rng) & (u64)1U);
		op = (usz)(prng_next(&rng) % 7U);

		prng_fill_str(&rng, s1 + off1, 320U - off1, 140U, high_bytes);
		prng_fill_str(&rng, s2 + off2, 320U - off2, 140U, high_bytes);

		if (op == 0) {
			/* snlen & sncpy */
			CHECK_EQ_U64("scalar_snlen", "PRNG fuzzer snlen",
			             scalar_snlen(s1 + off1, max_l),
			             ref_snlen(s1 + off1, max_l));

			ref_fill(dst, (c8)0x5A, 320);
			ref_fill(ref_dst, (c8)0x5A, 320);
			scalar_sncpy(dst + off2, s1 + off1, max_l);
			ref_sncpy(ref_dst + off2, s1 + off1, max_l);
			check_mem_eq("scalar_sncpy", "PRNG fuzzer sncpy", dst, ref_dst, 320);
		} else if (op == 1) {
			/* sncat */
			prng_fill_str(&rng, dst + off1, 320U - off1, 70U, high_bytes);
			prng_fill_str(&rng, s2 + off2, 320U - off2, 70U, high_bytes);
			ref_mcpy(ref_dst, dst, 320);

			scalar_sncat(dst + off1, s2 + off2, max_l);
			ref_sncat(ref_dst + off1, s2 + off2, max_l);
			check_mem_eq("scalar_sncat", "PRNG fuzzer sncat", dst, ref_dst, 320);
		} else if (op == 2) {
			/* sncmp & sneq */
			if (prng_next(&rng) & (u64)1U) {
				ref_scpy(s2 + off2, s1 + off1);
				if (s2[off2] != 0 && (prng_next(&rng) & (u64)1U)) {
					usz l;
					usz m;

					l = ref_slen(s2 + off2);
					m = (usz)(prng_next(&rng) % l);
					s2[off2 + m] = (c8)((u8)s2[off2 + m] ^ 0x01U);
					if (s2[off2 + m] == 0) {
						s2[off2 + m] = 1;
					}
				}
			}
			CHECK_EQ_I64("scalar_sncmp", "PRNG fuzzer sncmp",
			             sign_of(scalar_sncmp(s1 + off1, s2 + off2, max_l)),
			             sign_of(ref_sncmp(s1 + off1, s2 + off2, max_l)));
			CHECK_EQ_I64("scalar_sneq", "PRNG fuzzer sneq",
			             scalar_sneq(s1 + off1, s2 + off2, max_l),
			             (ref_sncmp(s1 + off1, s2 + off2, max_l) == 0 ? 1 : 0));
		} else if (op == 3) {
			/* sncspn & snpbrk */
			prng_fill_str(&rng, s2 + off2, 320U - off2, 24U, high_bytes);
			CHECK_EQ_U64("scalar_sncspn", "PRNG fuzzer sncspn",
			             scalar_sncspn(s1 + off1, s2 + off2, max_l),
			             ref_sncspn(s1 + off1, s2 + off2, max_l));
			CHECK_EQ_PTR("scalar_snpbrk", "PRNG fuzzer snpbrk",
			             scalar_snpbrk(s1 + off1, s2 + off2, max_l),
			             ref_snpbrk(s1 + off1, s2 + off2, max_l));
		} else if (op == 4) {
			/* snstr */
			usz hlen;

			prng_fill_str(&rng, s2 + off2, 320U - off2, 16U, high_bytes);
			hlen = ref_slen(s1 + off1);
			if (hlen > 0 && (prng_next(&rng) & (u64)1U)) {
				usz start;
				usz nlen;

				start = (usz)(prng_next(&rng) % hlen);
				nlen = (usz)(prng_next(&rng) % (hlen - start)) + 1U;
				if (nlen > 20U) {
					nlen = 20U;
				}
				ref_mcpy(s2 + off2, s1 + off1 + start, nlen);
				s2[off2 + nlen] = 0;
			}
			CHECK_EQ_PTR("scalar_snstr", "PRNG fuzzer snstr",
			             scalar_snstr(s1 + off1, s2 + off2, max_l),
			             ref_snstr(s1 + off1, s2 + off2, max_l));
		} else {
			/* snchr & snrchr */
			int ch;

			ch = (int)(prng_next(&rng) & 0xFFU);
			if ((prng_next(&rng) % 8U) == 0) {
				ch = 0;
			}
			CHECK_EQ_PTR("scalar_snchr", "PRNG fuzzer snchr",
			             scalar_snchr(s1 + off1, ch, max_l),
			             ref_snchr(s1 + off1, ch, max_l));
			CHECK_EQ_PTR("scalar_snrchr", "PRNG fuzzer snrchr",
			             scalar_snrchr(s1 + off1, ch, max_l),
			             ref_snrchr(s1 + off1, ch, max_l));
		}
	}

	test_pass("Counted String Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * SECTION 4A: Secure String Functions (Tier 1 Basic & Tier 2 Stress)        *
 * ========================================================================= */

static void
test_str_secure_basic(void)
{
	c8   buf[64];
	cstr hay;
	c8   *ret;

	hay = "abracadabra_abracadabra";

	/* sscpy (Option A: truncate + always NUL-terminate) */
	ref_fill(buf, (c8)0xCC, 64);
	ret = scalar_sscpy(buf, 6, "hello_world", 11);
	CHECK_EQ_PTR("scalar_sscpy", "truncated return ptr", ret, buf);
	check_mem_eq("scalar_sscpy", "truncated + NUL-terminated", buf, "hello", 6);
	check_canary("scalar_sscpy", "trailing canary", buf, 6, 64, (c8)0xCC);

	ref_fill(buf, (c8)0xCC, 64);
	ret = scalar_sscpy(buf, 20, "hello_world", 5);
	CHECK_EQ_PTR("scalar_sscpy", "src_len bounded return ptr", ret, buf);
	check_mem_eq("scalar_sscpy", "src_len bounded + NUL", buf, "hello", 6);
	check_canary("scalar_sscpy", "trailing canary", buf, 6, 64, (c8)0xCC);

	/* sscat */
	ret = scalar_sscat(buf, 10, "_world_more", 11);
	CHECK_EQ_PTR("scalar_sscat", "bounded concat return ptr", ret, buf);
	check_mem_eq("scalar_sscat", "bounded concat + NUL", buf, "hello_wor", 10);
	check_canary("scalar_sscat", "trailing canary", buf, 10, 64, (c8)0xCC);

	/* sscmp & sseq */
	CHECK_EQ_I64("scalar_sscmp", "equal bounded slices", scalar_sscmp("abcdef", 3, "abcxyz", 3), 0);
	CHECK_EQ_I64("scalar_sscmp", "shorter slice orders first", sign_of(scalar_sscmp("abcdef", 3, "abcxyz", 4)), -1);
	CHECK_EQ_I64("scalar_sseq", "equal bounded slices", scalar_sseq("abcdef", 3, "abcxyz", 3), 1);
	CHECK_EQ_I64("scalar_sseq", "different slice lengths", scalar_sseq("abcdef", 3, "abcxyz", 4), 0);

	/* sscspn, sspbrk, ssstr */
	CHECK_EQ_U64("scalar_sscspn", "bounded reject hit", scalar_sscspn("abcdef123", 9, "0123", 4), 6);
	CHECK_EQ_U64("scalar_sscspn", "cut off before reject", scalar_sscspn("abcdef123", 5, "0123", 4), 5);
	CHECK_EQ_U64("scalar_sscspn", "reject_len excludes target", scalar_sscspn("abcdef123", 9, "9871", 3), 9);

	CHECK_EQ_PTR("scalar_sspbrk", "bounded accept hit", scalar_sspbrk(hay, 10, "cd", 2), hay + 4);
	CHECK_EQ_PTR("scalar_sspbrk", "accept_len excludes target", scalar_sspbrk(hay, 6, "dc", 1), (void *)0);

	CHECK_EQ_PTR("scalar_ssstr", "bounded substring hit", scalar_ssstr(hay, 15, "cadabra_xyz", 7), hay + 4);
	CHECK_EQ_PTR("scalar_ssstr", "cut off substring miss", scalar_ssstr(hay, 10, "cadabra", 7), (void *)0);

	test_pass("Secure String Tier 1 Basic Tests (ss*)");
}

static void
test_str_secure_stress(void)
{
	c8 buf[64];
	c8 unterm[64];

	ref_fill(unterm, 'M', 64);

	/* NULL, zero-capacity, and 1-byte dst_len edge cases */
	CHECK_EQ_PTR("scalar_sscpy", "NULL dst", scalar_sscpy((c8 *)0, 10, "abc", 3), (void *)0);
	ref_fill(buf, (c8)0xAA, 64);
	CHECK_EQ_PTR("scalar_sscpy", "zero dst_len", scalar_sscpy(buf, 0, "abc", 3), buf);
	check_canary("scalar_sscpy", "zero dst_len canary", buf, 0, 64, (c8)0xAA);

	scalar_sscpy(buf, 1, "abc", 3);
	CHECK_EQ_U64("scalar_sscpy", "dst_len == 1 writes only NUL", (u64)(u8)buf[0], 0);
	check_canary("scalar_sscpy", "dst_len == 1 canary", buf, 1, 64, (c8)0xAA);

	scalar_sscpy(buf, 10, (cstr)0, 5);
	CHECK_EQ_U64("scalar_sscpy", "NULL src writes NUL", (u64)(u8)buf[0], 0);

	/* Overlapping sscpy & sscat */
	ref_fill(buf, (c8)0xEE, 64);
	scalar_sscpy(buf, 16, "abcdefghij", 10);
	scalar_sscpy(buf + 2, 12, buf, 8);
	check_mem_eq("scalar_sscpy", "overlapping copy + NUL", buf + 2, "abcdefgh", 9);

	scalar_sscpy(buf, 16, "hello", 5);
	scalar_sscat(buf, 10, buf + 1, 4);
	check_mem_eq("scalar_sscat", "overlapping concat + NUL", buf, "helloello", 10);

	/* Unterminated inputs across sscmp, sseq, sscspn, sspbrk, ssstr */
	CHECK_EQ_I64("scalar_sscmp", "both NULL zero len", scalar_sscmp((cstr)0, 0, (cstr)0, 0), 0);
	CHECK_EQ_I64("scalar_sscmp", "NULL s1 < valid s2", sign_of(scalar_sscmp((cstr)0, 5, "a", 1)), -1);
	CHECK_EQ_I64("scalar_sscmp", "valid s1 > NULL s2", sign_of(scalar_sscmp("a", 1, (cstr)0, 5)), 1);
	CHECK_EQ_I64("scalar_sscmp", "unterminated equal", scalar_sscmp(unterm, 32, unterm, 32), 0);
	CHECK_EQ_I64("scalar_sseq", "unterminated equal", scalar_sseq(unterm, 32, unterm, 32), 1);
	CHECK_EQ_I64("scalar_sseq", "NULL s1 vs valid s2", scalar_sseq((cstr)0, 4, unterm, 4), 0);

	CHECK_EQ_U64("scalar_sscspn", "unterminated no hit", scalar_sscspn(unterm, 40, unterm, 0), 40);
	CHECK_EQ_PTR("scalar_sspbrk", "NULL accept", scalar_sspbrk(unterm, 40, (cstr)0, 5), (void *)0);
	CHECK_EQ_PTR("scalar_ssstr", "unterminated needle hit", scalar_ssstr(unterm, 40, unterm, 12), unterm);
	CHECK_EQ_PTR("scalar_ssstr", "needle longer than haystack", scalar_ssstr(unterm, 10, unterm, 12), (void *)0);

	test_pass("Secure String Tier 2 Stress Tests (ss*)");
}

/* ========================================================================= *
 * SECTION 4B: Secure String Functions (Tier 3 PRNG Fuzzer - 10,000 Iters)   *
 * ========================================================================= */

static void
test_str_secure_fuzz(void)
{
	u64 rng;
	c8  s1[320];
	c8  s2[320];
	c8  dst[320];
	c8  ref_dst[320];
	usz iter;

	rng = ((u64)0x98765432U << 32) | (u64)0x10FEDCBAU;

	for (iter = 0; iter < 10000; iter++) {
		usz off1;
		usz off2;
		usz len1;
		usz len2;
		usz op;
		int high_bytes;
		int null1;
		int null2;

		off1 = (usz)(prng_next(&rng) % 16U);
		off2 = (usz)(prng_next(&rng) % 16U);
		len1 = (usz)(prng_next(&rng) % 160U);
		len2 = (usz)(prng_next(&rng) % 160U);
		high_bytes = (int)(prng_next(&rng) & (u64)1U);
		null1 = (prng_next(&rng) % 16U) == 0;
		null2 = (prng_next(&rng) % 16U) == 0;
		op = (usz)(prng_next(&rng) % 5U);

		prng_fill_str(&rng, s1 + off1, 320U - off1, 140U, high_bytes);
		prng_fill_str(&rng, s2 + off2, 320U - off2, 140U, high_bytes);

		if (op == 0) {
			/* sscpy */
			c8   *p1;
			cstr p2;

			ref_fill(dst, (c8)0x5A, 320);
			ref_fill(ref_dst, (c8)0x5A, 320);
			p1 = null1 ? (c8 *)0 : (dst + off1);
			p2 = null2 ? (cstr)0 : (s2 + off2);

			scalar_sscpy(p1, len1, p2, len2);
			ref_sscpy(p1 == (c8 *)0 ? (c8 *)0 : (ref_dst + off1), len1, p2, len2);
			check_mem_eq("scalar_sscpy", "PRNG fuzzer sscpy", dst, ref_dst, 320);
		} else if (op == 1) {
			/* sscat */
			c8   *p1;
			cstr p2;

			prng_fill_str(&rng, dst + off1, 320U - off1, 70U, high_bytes);
			ref_mcpy(ref_dst, dst, 320);
			p1 = null1 ? (c8 *)0 : (dst + off1);
			p2 = null2 ? (cstr)0 : (s2 + off2);

			scalar_sscat(p1, len1, p2, len2);
			ref_sscat(p1 == (c8 *)0 ? (c8 *)0 : (ref_dst + off1), len1, p2, len2);
			check_mem_eq("scalar_sscat", "PRNG fuzzer sscat", dst, ref_dst, 320);
		} else if (op == 2) {
			/* sscmp & sseq */
			cstr p1;
			cstr p2;
			int  exp;

			if (!null1 && !null2 && (prng_next(&rng) & (u64)1U)) {
				ref_scpy(s2 + off2, s1 + off1);
			}
			p1 = null1 ? (cstr)0 : (s1 + off1);
			p2 = null2 ? (cstr)0 : (s2 + off2);
			exp = ref_sscmp(p1, len1, p2, len2);

			CHECK_EQ_I64("scalar_sscmp", "PRNG fuzzer sscmp",
			             sign_of(scalar_sscmp(p1, len1, p2, len2)),
			             sign_of(exp));
			CHECK_EQ_I64("scalar_sseq", "PRNG fuzzer sseq",
			             scalar_sseq(p1, len1, p2, len2),
			             (exp == 0 ? 1 : 0));
		} else if (op == 3) {
			/* sscspn & sspbrk */
			cstr p1;
			cstr p2;

			prng_fill_str(&rng, s2 + off2, 320U - off2, 24U, high_bytes);
			p1 = null1 ? (cstr)0 : (s1 + off1);
			p2 = null2 ? (cstr)0 : (s2 + off2);

			CHECK_EQ_U64("scalar_sscspn", "PRNG fuzzer sscspn",
			             scalar_sscspn(p1, len1, p2, len2),
			             ref_sscspn(p1, len1, p2, len2));
			CHECK_EQ_PTR("scalar_sspbrk", "PRNG fuzzer sspbrk",
			             scalar_sspbrk(p1, len1, p2, len2),
			             ref_sspbrk(p1, len1, p2, len2));
		} else {
			/* ssstr */
			cstr p1;
			cstr p2;
			usz  hlen;

			prng_fill_str(&rng, s2 + off2, 320U - off2, 16U, high_bytes);
			hlen = ref_slen(s1 + off1);
			if (hlen > 0 && (prng_next(&rng) & (u64)1U)) {
				usz start;
				usz nlen;

				start = (usz)(prng_next(&rng) % hlen);
				nlen = (usz)(prng_next(&rng) % (hlen - start)) + 1U;
				if (nlen > 20U) {
					nlen = 20U;
				}
				ref_mcpy(s2 + off2, s1 + off1 + start, nlen);
				s2[off2 + nlen] = 0;
			}
			p1 = null1 ? (cstr)0 : (s1 + off1);
			p2 = null2 ? (cstr)0 : (s2 + off2);

			CHECK_EQ_PTR("scalar_ssstr", "PRNG fuzzer ssstr",
			             scalar_ssstr(p1, len1, p2, len2),
			             ref_ssstr(p1, len1, p2, len2));
		}
	}

	test_pass("Secure String Tier 3 PRNG Fuzzer (10,000 iterations)");
}

/* ========================================================================= *
 * Top-Level Runner (Returns 0 on full pass, non-zero failure count)         *
 * ========================================================================= */

static usz
run_scalar_str_tests(void)
{
	g_tests_run    = 0;
	g_tests_failed = 0;

	/* Module 1: Normal (s*) */
	test_str_normal_basic();
	test_str_normal_stress();
	test_str_normal_fuzz();

	/* Module 2: Counted (sn*) */
	test_str_counted_basic();
	test_str_counted_stress();
	test_str_counted_fuzz();

	/* Module 3: Secure (ss*) */
	test_str_secure_basic();
	test_str_secure_stress();
	test_str_secure_fuzz();

	if (g_tests_failed == 0) {
		test_pass("ALL SCALAR STRING TESTS COMPLETED SUCCESSFULLY");
	}

	return g_tests_failed;
}

int main(void)
{
	run_scalar_str_tests();
	return 0;
}
