#ifndef LIBMEM_STANDALONE_INCLUDE_STR_SCALAR_STR_H
#define LIBMEM_STANDALONE_INCLUDE_STR_SCALAR_STR_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* str (String Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (strcpy, strcat, etc.) This is the
* Scalar Version, So it won't be as fast unless your CPU has no feature set
* available to you.
*
* [MAJOR NOTE: stok]
* Due to the nature on how stok works, it is unavailable in this header
* file. If this is something you need, It will be in the library version
* of libmem. This file will remain free of dependencies, and stok requires
* a mutex to ensure it is thread safe. Sorry for the Inconvenience.
*
* This file has these designs in mind:
*    - s* usage should not be complex to use.
*    - s* should be completely standalone with no external dependencies
\************************************************************************/

/************************************************************************\
* License: UNLICENSE
*
* This is free and unencumbered software released into the public domain.
* 
* Anyone is free to copy, modify, publish, use, compile, sell, or
* distribute this software, either in source code form or as a compiled
* binary, for any purpose, commercial or non-commercial, and by any
* means.
* 
* In jurisdictions that recognize copyright laws, the author or authors
* of this software dedicate any and all copyright interest in the
* software to the public domain. We make this dedication for the benefit
* of the public at large and to the detriment of our heirs and
* successors. We intend this dedication to be an overt act of
* relinquishment in perpetuity of all present and future rights to this
* software under copyright law.
* 
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
* IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
* OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
* ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
* OTHER DEALINGS IN THE SOFTWARE.
* 
* For more information, please refer to <https://unlicense.org/>
\************************************************************************/

/**************\
*  Primitives  *
\**************/
#ifndef USE_STDINT
	#ifndef C8
		#define C8 char
	#endif

	#ifndef I8
		#define I8 signed char
	#endif
	#ifndef I16
		#define I16 signed short
	#endif
	#ifndef I32
		#define I32 signed int
	#endif
	#ifndef I64
		#if defined(_MSC_VER)
			#define I64 signed __int64
		#elif defined(__LP64__) || \
		      (defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 8)
			#define I64 signed long
		#else
			#define I64 signed long long
		#endif
	#endif

	#ifndef U8
		#define U8 unsigned char
	#endif
	#ifndef U16
		#define U16 unsigned short
	#endif
	#ifndef U32
		#define U32 unsigned int
	#endif
	#ifndef U64
		#if defined(_MSC_VER)
			#define U64 unsigned __int64
		#elif defined(__LP64__) || \
		      (defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 8)
			#define U64 unsigned long
		#else
			#define U64 unsigned long long
		#endif
	#endif
#else
	#include <stdint.h>

	#ifndef C8
		#define C8 char
	#endif

	#ifndef I8
		#define I8 int8_t
	#endif
	#ifndef I16
		#define I16 int16_t
	#endif
	#ifndef I32
		#define I32 int32_t
	#endif
	#ifndef I64
		#define I64 int64_t
	#endif

	#ifndef U8
		#define U8 uint8_t
	#endif
	#ifndef U16
		#define U16 uint16_t
	#endif
	#ifndef U32
		#define U32 uint32_t
	#endif
	#ifndef U64
		#define U64 uint64_t
	#endif
#endif /* USE_STDIINT */

#ifndef F32
	#define F32 float
#endif

#ifndef F64
	#define F64 double
#endif

#ifndef CSTR
	#define CSTR const char *
#endif

#if defined(__GNUC__) || defined(__clang__)
	#define PRIM_EXT __extension__
#else
	#define PRIM_EXT
#endif

#ifndef DECLARE_PRIMITIVES_TYPEDEF
#define DECLARE_PRIMITIVES_TYPEDEF
	typedef C8 c8;
	
	typedef I8  i8;
	typedef I16 i16;
	typedef I32 i32;
	PRIM_EXT typedef I64 i64;
	#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || \
	    defined(__LP64__)
		typedef I64 isz;
	#else
		typedef I32 isz;
	#endif
	
	typedef U8  u8;
	typedef U16 u16;
	typedef U32 u32;
	PRIM_EXT typedef U64 u64;
	#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || \
	    defined(__LP64__)
		typedef U64 usz;
	#else
		typedef U32 usz;
	#endif
	
	typedef F32  f32;
	typedef F64  f64;
	typedef CSTR cstr;
	
	#undef PRIM_EXT
#endif

/*************************************\
* [Scalar] String Prototypes (Normal) *
\*************************************/
static usz
scalar_slen(cstr str);

static c8 *
scalar_scpy(c8 *dst, cstr src);

static c8 *
scalar_scat(c8 *dst, cstr src);

static int
scalar_scmp(cstr s1, cstr s2);

static int
scalar_seq(cstr s1, cstr s2);

static usz
scalar_scspn(cstr str, cstr reject);

static c8 *
scalar_spbrk(cstr str, cstr accept);

static c8 *
scalar_sstr(cstr haystack, cstr needle);

static c8 *
scalar_schr(cstr str, int ch);

static c8 *
scalar_srchr(cstr str, int ch);

/*************************************\
* [Scalar] String Prototypes (Counted) *
\*************************************/
static usz
scalar_snlen(cstr str, usz max_len);

static c8 *
scalar_sncpy(c8 *dst, cstr src, usz max_len);

static c8 *
scalar_sncat(c8 *dst, cstr src, usz max_len);

static int
scalar_sncmp(cstr s1, cstr s2, usz max_len);

static int
scalar_sneq(cstr s1, cstr s2, usz max_len);

static usz
scalar_sncspn(cstr str, cstr reject, usz max_len);

static c8 *
scalar_snpbrk(cstr str, cstr accept, usz max_len);

static c8 *
scalar_snstr(cstr haystack, cstr needle, usz max_len);

static c8 *
scalar_snchr(cstr str, int ch, usz max_len);

static c8 *
scalar_snrchr(cstr str, int ch, usz max_len);

/*************************************\
* [Scalar] String Prototypes (Secure) *
\*************************************/
static c8 *
scalar_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len);

static c8 *
scalar_sscat(c8 *dst, usz dst_len, cstr src, usz src_len);

static int
scalar_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len);

static int
scalar_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len);

static usz
scalar_sscspn(cstr str, usz str_len, cstr reject, usz reject_len);

static c8 *
scalar_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len);

static c8 *
scalar_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef LIBMEM_STANDALONE_INCLUDE_MEM_SCALAR_MEM_H
static void*
scalar_mcpy(void *dst, const void *src, usz len)
{
	u8        *d;
	const u8  *s;
	usz       *dw;
	const usz *sw;

	d = (u8 *)dst;
	s = (const u8 *)src;

	if (len == 0 || d == s) {
		return dst;
	}

	if (((usz)d & (sizeof(usz) - 1)) == ((usz)s & (sizeof(usz) - 1))) {
		while (((usz)d & (sizeof(usz) - 1)) != 0 && len > 0) {
			*d++ = *s++;
			len--;
		}
		dw = (usz *)d;
		sw = (const usz *)s;
		while (len >= sizeof(usz) * 4) {
			dw[0] = sw[0];
			dw[1] = sw[1];
			dw[2] = sw[2];
			dw[3] = sw[3];
			dw += 4;
			sw += 4;
			len -= sizeof(usz) * 4;
		}
		while (len >= sizeof(usz)) {
			*dw++ = *sw++;
			len -= sizeof(usz);
		}
		d = (u8 *)dw;
		s = (const u8 *)sw;
	}

	while (len > 0) {
		*d++ = *s++;
		len--;
	}

	return dst;
}

static void*
scalar_mmov(void *dst, const void *src, usz len)
{
	u8        *d;
	const u8  *s;
	usz       *dw;
	const usz *sw;

	d = (u8 *)dst;
	s = (const u8 *)src;

	if (len == 0 || d == s) {
		return dst;
	}

	if ((usz)d - (usz)s >= len) {
		return scalar_mcpy(dst, src, len);
	}

	d += len;
	s += len;

	if (((usz)d & (sizeof(usz) - 1)) == ((usz)s & (sizeof(usz) - 1))) {
		while (((usz)d & (sizeof(usz) - 1)) != 0 && len > 0) {
			*--d = *--s;
			len--;
		}
		dw = (usz *)d;
		sw = (const usz *)s;
		while (len >= sizeof(usz) * 4) {
			dw -= 4;
			sw -= 4;
			dw[3] = sw[3];
			dw[2] = sw[2];
			dw[1] = sw[1];
			dw[0] = sw[0];
			len -= sizeof(usz) * 4;
		}
		while (len >= sizeof(usz)) {
			*--dw = *--sw;
			len -= sizeof(usz);
		}
		d = (u8 *)dw;
		s = (const u8 *)sw;
	}

	while (len > 0) {
		*--d = *--s;
		len--;
	}

	return dst;
}

static int
scalar_mcmp(const void *s1, const void *s2, usz len)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	if (len == 0 || p1 == p2) {
		return 0;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0 && len > 0) {
			if (*p1 != *p2) {
				return (int)*p1 - (int)*p2;
			}
			p1++;
			p2++;
			len--;
		}
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;
		while (len >= sizeof(usz)) {
			if (*w1 != *w2) {
				break;
			}
			w1++;
			w2++;
			len -= sizeof(usz);
		}
		p1 = (const u8 *)w1;
		p2 = (const u8 *)w2;
	}

	while (len > 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		p1++;
		p2++;
		len--;
	}

	return 0;
}

static int
scalar_meq(const void *s1, const void *s2, usz len)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	if (len == 0 || p1 == p2) {
		return 1;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0 && len > 0) {
			if (*p1 != *p2) {
				return 0;
			}
			p1++;
			p2++;
			len--;
		}
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;
		while (len >= sizeof(usz) * 4) {
			usz d;

			d = (w1[0] ^ w2[0]) | (w1[1] ^ w2[1]) |
			    (w1[2] ^ w2[2]) | (w1[3] ^ w2[3]);
			if (d != 0) {
				return 0;
			}
			w1 += 4;
			w2 += 4;
			len -= sizeof(usz) * 4;
		}
		while (len >= sizeof(usz)) {
			if (*w1 != *w2) {
				return 0;
			}
			w1++;
			w2++;
			len -= sizeof(usz);
		}
		p1 = (const u8 *)w1;
		p2 = (const u8 *)w2;
	}

	while (len > 0) {
		if (*p1 != *p2) {
			return 0;
		}
		p1++;
		p2++;
		len--;
	}

	return 1;
}


static void*
scalar_mset(void *dst, int val, usz len)
{
	u8  *d;
	u8  b;
	usz w;
	usz *dw;

	d = (u8 *)dst;
	b = (u8)val;

	if (len == 0) {
		return dst;
	}

	while (((usz)d & (sizeof(usz) - 1)) != 0 && len > 0) {
		*d++ = b;
		len--;
	}

	if (len >= sizeof(usz)) {
		w = (usz)b * ((usz)-1 / 255U);
		dw = (usz *)d;
		while (len >= sizeof(usz) * 4) {
			dw[0] = w;
			dw[1] = w;
			dw[2] = w;
			dw[3] = w;
			dw += 4;
			len -= sizeof(usz) * 4;
		}
		while (len >= sizeof(usz)) {
			*dw++ = w;
			len -= sizeof(usz);
		}
		d = (u8 *)dw;
	}

	while (len > 0) {
		*d++ = b;
		len--;
	}

	return dst;
}

static void*
scalar_mzro(void *dst, usz len)
{
	return scalar_mset(dst, 0, len);
}

static void*
scalar_mchr(const void *src, int val, usz len)
{
	const u8  *p;
	u8        b;
	usz       mask;
	usz       ones;
	usz       highs;
	const usz *w;

	p = (const u8 *)src;
	b = (u8)val;

	while (((usz)p & (sizeof(usz) - 1)) != 0 && len > 0) {
		if (*p == b) {
			return (void *)p;
		}
		p++;
		len--;
	}

	if (len >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		mask = (usz)b * ones;
		w = (const usz *)p;

		while (len >= sizeof(usz)) {
			usz x;

			x = *w ^ mask;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			w++;
			len -= sizeof(usz);
		}
		p = (const u8 *)w;
	}

	while (len > 0) {
		if (*p == b) {
			return (void *)p;
		}
		p++;
		len--;
	}

	return (void *)0;
}

static void*
scalar_mrchr(const void *src, int val, usz len)
{
	const u8  *p;
	u8        b;
	usz       mask;
	usz       ones;
	usz       highs;
	const usz *w;

	p = (const u8 *)src + len;
	b = (u8)val;

	while (((usz)p & (sizeof(usz) - 1)) != 0 && len > 0) {
		p--;
		len--;
		if (*p == b) {
			return (void *)p;
		}
	}

	if (len >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		mask = (usz)b * ones;
		w = (const usz *)p;

		while (len >= sizeof(usz)) {
			usz x;

			w--;
			x = *w ^ mask;
			if (((x - ones) & ~x & highs) != 0) {
				w++;
				break;
			}
			len -= sizeof(usz);
		}
		p = (const u8 *)w;
	}

	while (len > 0) {
		p--;
		len--;
		if (*p == b) {
			return (void *)p;
		}
	}

	return (void *)0;
}

static void*
scalar_mmem(const void *haystack, usz hlen, const void *needle, usz nlen)
{
	const u8 *h;
	const u8 *n;
	usz      last;
	usz      rem;
	u8       first_c;
	u8       last_c;

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (nlen == 0) {
		return (void *)haystack;
	}
	if (hlen < nlen) {
		return (void *)0;
	}
	if (nlen == 1) {
		return scalar_mchr(haystack, (int)n[0], hlen);
	}

	last = nlen - 1;
	rem = hlen - last;
	first_c = n[0];
	last_c = n[last];

	while (rem > 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || scalar_meq(h + 1, n + 1, nlen - 2)) {
				return (void *)h;
			}
		}
		h++;
		rem--;
	}

	return (void *)0;
}
#endif /* LIBMEM_STANDALONE_INCLUDE_MEM_SCALAR_MEM_H */

/*************************************\
* [Scalar] String Prototypes (Normal) *
\*************************************/
static usz
scalar_slen(cstr str)
{
	const u8  *s;
	const u8  *p;
	const usz *w;
	usz       ones;
	usz       highs;

	s = (const u8 *)str;
	p = s;

	while (((usz)p & (sizeof(usz) - 1)) != 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
	}

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	w = (const usz *)p;

	for (;;) {
		usz x;

		x = *w;
		if (((x - ones) & ~x & highs) != 0) {
			p = (const u8 *)w;
			while (*p != 0) {
				p++;
			}
			return (usz)(p - s);
		}
		w++;
	}
}

static c8 *
scalar_scpy(c8 *dst, cstr src)
{
	u8        *d;
	const u8  *s;
	usz       *dw;
	const usz *sw;
	usz       ones;
	usz       highs;

	d = (u8 *)dst;
	s = (const u8 *)src;

	if (d == s) {
		return dst;
	}

	if (((usz)d & (sizeof(usz) - 1)) == ((usz)s & (sizeof(usz) - 1))) {
		while (((usz)s & (sizeof(usz) - 1)) != 0) {
			u8 ch;

			ch = *s;
			*d = ch;
			if (ch == 0) {
				return dst;
			}
			d++;
			s++;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		dw = (usz *)d;
		sw = (const usz *)s;

		for (;;) {
			usz x;

			x = *sw;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			*dw++ = x;
			sw++;
		}

		d = (u8 *)dw;
		s = (const u8 *)sw;
	}

	for (;;) {
		u8 ch;

		ch = *s++;
		*d++ = ch;
		if (ch == 0) {
			return dst;
		}
	}
}

static c8 *
scalar_scat(c8 *dst, cstr src)
{
	scalar_scpy(dst + scalar_slen(dst), src);
	return dst;
}

static int
scalar_scmp(cstr s1, cstr s2)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;
	usz       ones;
	usz       highs;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	if (p1 == p2) {
		return 0;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0) {
			u8 c1;
			u8 c2;

			c1 = *p1;
			c2 = *p2;
			if (c1 != c2 || c1 == 0) {
				return (int)c1 - (int)c2;
			}
			p1++;
			p2++;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;

		for (;;) {
			usz x;
			usz y;

			x = *w1;
			y = *w2;
			if (x != y || ((x - ones) & ~x & highs) != 0) {
				break;
			}
			w1++;
			w2++;
		}

		p1 = (const u8 *)w1;
		p2 = (const u8 *)w2;
	}

	for (;;) {
		u8 c1;
		u8 c2;

		c1 = *p1;
		c2 = *p2;
		if (c1 != c2 || c1 == 0) {
			return (int)c1 - (int)c2;
		}
		p1++;
		p2++;
	}
}

static int
scalar_seq(cstr s1, cstr s2)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;
	usz       ones;
	usz       highs;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	if (p1 == p2) {
		return 1;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0) {
			u8 c1;
			u8 c2;

			c1 = *p1;
			c2 = *p2;
			if (c1 != c2) {
				return 0;
			}
			if (c1 == 0) {
				return 1;
			}
			p1++;
			p2++;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;

		for (;;) {
			usz x;
			usz y;

			x = *w1;
			y = *w2;
			if (((x - ones) & ~x & highs) != 0) {
				p1 = (const u8 *)w1;
				p2 = (const u8 *)w2;
				break;
			}
			if (x != y) {
				return 0;
			}
			w1++;
			w2++;
		}
	}

	for (;;) {
		u8 c1;
		u8 c2;

		c1 = *p1;
		c2 = *p2;
		if (c1 != c2) {
			return 0;
		}
		if (c1 == 0) {
			return 1;
		}
		p1++;
		p2++;
	}
}

static usz
scalar_scspn(cstr str, cstr reject)
{
	const u8 *s;
	const u8 *r;
	const u8 *p;
	u32      tbl[8];

	s = (const u8 *)str;
	r = (const u8 *)reject;

	/* Bit 0 is always 1 so '\0' terminates automatically */
	tbl[0] = 1U;
	tbl[1] = 0U;
	tbl[2] = 0U;
	tbl[3] = 0U;
	tbl[4] = 0U;
	tbl[5] = 0U;
	tbl[6] = 0U;
	tbl[7] = 0U;

	while (*r != 0) {
		u8 c;

		c = *r++;
		tbl[c >> 5] |= 1U << (c & 31);
	}

	p = s;
	for (;;) {
		u8 c;

		c = *p;
		if ((tbl[c >> 5] & (1U << (c & 31))) != 0) {
			return (usz)(p - s);
		}
		p++;
	}
}

static c8 *
scalar_spbrk(cstr str, cstr accept)
{
	usz off;

	off = scalar_scspn(str, accept);
	return (str[off] != '\0') ? (c8 *)(str + off) : (c8 *)0;
}

static c8 *
scalar_sstr(cstr haystack, cstr needle)
{
	const u8 *h;
	const u8 *n;
	usz      nlen;
	usz      last;
	u8       first_c;
	u8       last_c;

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (n[0] == 0) {
		return (c8 *)haystack;
	}
	if (n[1] == 0) {
		return scalar_schr(haystack, (int)n[0]);
	}

	nlen = scalar_slen(needle);
	last = nlen - 1;
	first_c = n[0];
	last_c = n[last];

	/* Ensure haystack has at least nlen c8acters before scanning */
	{
		usz i;

		for (i = 0; i < last; i++) {
			if (h[i] == 0) {
				return (c8 *)0;
			}
		}
	}

	while (h[last] != 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || scalar_meq(h + 1, n + 1, nlen - 2)) {
				return (c8 *)h;
			}
		}
		h++;
	}

	return (c8 *)0;
}

static c8 *
scalar_schr(cstr str, int ch)
{
	const u8  *p;
	u8        b;
	usz       mask;
	usz       ones;
	usz       highs;
	const usz *w;

	p = (const u8 *)str;
	b = (u8)ch;

	while (((usz)p & (sizeof(usz) - 1)) != 0) {
		if (*p == b) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	mask = (usz)b * ones;
	w = (const usz *)p;

	for (;;) {
		usz x;
		usz y;

		x = *w;
		y = x ^ mask;
		if ((((x - ones) & ~x & highs) |
		     ((y - ones) & ~y & highs)) != 0) {
			p = (const u8 *)w;
			for (;;) {
				if (*p == b) {
					return (c8 *)p;
				}
				if (*p == 0) {
					return (c8 *)0;
				}
				p++;
			}
		}
		w++;
	}
}

static c8 *
scalar_srchr(cstr str, int ch)
{
	const u8  *p;
	const u8  *last;
	const usz *w;
	usz        ones;
	usz        highs;
	usz        mask;
	u8         b;

	p = (const u8 *)str;
	b = (u8)ch;
	last = (const u8 *)0;

	/* Peel unaligned head bytes to prevent page-crossing reads */
	while (((usz)p & (sizeof(usz) - 1)) != 0) {
		if (*p == b) {
			last = p;
		}
		if (*p == 0) {
			return (c8 *)last;
		}
		p++;
	}

	/* Word-wide constants: 0x0101... and 0x8080... */
	ones = ~(usz)0 / 0xFF;
	highs = ones << 7;
	mask = ones * (usz)b;

	w = (const usz *)p;
	for (;;) {
		usz v;
		usz x;
		usz has_zero;
		usz has_match;

		v = *w;
		x = v ^ mask;
		has_zero = (v - ones) & ~v & highs;
		has_match = (x - ones) & ~x & highs;

		if ((has_zero | has_match) != 0) {
			/* Stop and scan bytes if '\0' is in this word */
			if (has_zero != 0) {
				break;
			}
			/* Otherwise only 'b' matched: update last match in this word */
			p = (const u8 *)w;
			if (p[0] == b) { last = p + 0; }
			if (p[1] == b) { last = p + 1; }
			if (p[2] == b) { last = p + 2; }
			if (p[3] == b) { last = p + 3; }
			if (sizeof(usz) == 8) {
				if (p[4] == b) { last = p + 4; }
				if (p[5] == b) { last = p + 5; }
				if (p[6] == b) { last = p + 6; }
				if (p[7] == b) { last = p + 7; }
			}
		}
		w++;
	}

	/* Final tail containing the null terminator */
	p = (const u8 *)w;
	for (;;) {
		u8 ch;

		ch = *p;
		if (ch == b) {
			last = p;
		}
		if (ch == 0) {
			return (c8 *)last;
		}
		p++;
	}
}

/******************************************\
* [Scalar] String Implementation (Counted) *
\******************************************/
static usz
scalar_snlen(const c8 *str, usz max_len)
{
	const u8  *s;
	const u8  *p;
	const usz *w;
	usz       rem;
	usz       ones;
	usz       highs;

	s = (const u8 *)str;
	p = s;
	rem = max_len;

	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	if (rem >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w = (const usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;

			x = *w;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			w++;
			rem -= sizeof(usz);
		}
		p = (const u8 *)w;
	}

	while (rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	return max_len;
}

static c8 *
scalar_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz slen_n;

	if (max_len == 0) {
		return dst;
	}

	slen_n = scalar_snlen(src, max_len);
	scalar_mcpy(dst, src, slen_n);
	if (slen_n < max_len) {
		scalar_mzro(dst + slen_n, max_len - slen_n);
	}

	return dst;
}

static c8 *
scalar_sncat(c8 *dst, cstr src, usz max_len)
{
	c8 *d;
	usz slen_n;

	if (max_len == 0) {
		return dst;
	}

	d = dst + scalar_slen(dst);
	slen_n = scalar_snlen(src, max_len);
	scalar_mcpy(d, src, slen_n);
	d[slen_n] = '\0';

	return dst;
}

static int
scalar_sncmp(cstr s1, cstr s2, usz max_len)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;
	usz       ones;
	usz       highs;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	if (max_len == 0 || p1 == p2) {
		return 0;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0 && max_len > 0) {
			u8 c1;
			u8 c2;

			c1 = *p1;
			c2 = *p2;
			if (c1 != c2 || c1 == 0) {
				return (int)c1 - (int)c2;
			}
			p1++;
			p2++;
			max_len--;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;

		while (max_len >= sizeof(usz)) {
			usz x;
			usz y;

			x = *w1;
			y = *w2;
			if (x != y || ((x - ones) & ~x & highs) != 0) {
				break;
			}
			w1++;
			w2++;
			max_len -= sizeof(usz);
		}

		p1 = (const u8 *)w1;
		p2 = (const u8 *)w2;
	}

	while (max_len > 0) {
		u8 c1;
		u8 c2;

		c1 = *p1;
		c2 = *p2;
		if (c1 != c2 || c1 == 0) {
			return (int)c1 - (int)c2;
		}
		p1++;
		p2++;
		max_len--;
	}

	return 0;
}

static int
scalar_sneq(cstr s1, cstr s2, usz max_len)
{
	const u8  *p1;
	const u8  *p2;
	const usz *w1;
	const usz *w2;
	usz       rem;
	usz       ones;
	usz       highs;

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;
	rem = max_len;

	if (rem == 0 || p1 == p2) {
		return 1;
	}

	if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
		while (((usz)p1 & (sizeof(usz) - 1)) != 0 && rem > 0) {
			u8 c1;
			u8 c2;

			c1 = *p1;
			c2 = *p2;
			if (c1 != c2) {
				return 0;
			}
			if (c1 == 0) {
				return 1;
			}
			p1++;
			p2++;
			rem--;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w1 = (const usz *)p1;
		w2 = (const usz *)p2;

		while (rem >= sizeof(usz)) {
			usz x;
			usz y;

			x = *w1;
			y = *w2;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			if (x != y) {
				return 0;
			}
			w1++;
			w2++;
			rem -= sizeof(usz);
		}

		p1 = (const u8 *)w1;
		p2 = (const u8 *)w2;
	}

	while (rem > 0) {
		u8 c1;
		u8 c2;

		c1 = *p1;
		c2 = *p2;
		if (c1 != c2) {
			return 0;
		}
		if (c1 == 0) {
			return 1;
		}
		p1++;
		p2++;
		rem--;
	}

	return 1;
}

static usz
scalar_sncspn(cstr str, cstr reject, usz max_len)
{
	const u8 *s;
	const u8 *r;
	u8       bmap[32];
	usz      i;

	s = (const u8 *)str;
	if (max_len == 0 || s[0] == 0) {
		return 0;
	}

	for (i = 0; i < 32; i++) {
		bmap[i] = 0;
	}

	/* Byte 0 ('\0') is always a stop condition */
	bmap[0] = 1;

	r = (const u8 *)reject;
	while (*r != 0) {
		u8 c;

		c = *r;
		bmap[c >> 3] |= (u8)(1U << (c & 7U));
		r++;
	}

	i = 0;
	while (i < max_len) {
		u8 c;

		c = s[i];
		if ((bmap[c >> 3] & (u8)(1U << (c & 7U))) != 0) {
			return i;
		}
		i++;
	}

	return max_len;
}

static c8 *
scalar_snpbrk(cstr str, cstr accept, usz max_len)
{
	usz off;

	off = scalar_sncspn(str, accept, max_len);
	if (off < max_len && str[off] != 0) {
		return (c8 *)(str + off);
	}

	return (c8 *)0;
}

static c8 *
scalar_snstr(cstr haystack, cstr needle, usz max_len)
{
	const u8 *h;
	const u8 *n;
	usz      nlen;
	usz      last;
	usz      rem;
	usz      i;
	u8       first_c;
	u8       last_c;

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (n[0] == 0) {
		return (c8 *)haystack;
	}

	nlen = scalar_snlen(needle, max_len + 1);
	if (nlen > max_len) {
		return (c8 *)0;
	}

	if (nlen == 1) {
		for (i = 0; i < max_len && h[i] != 0; i++) {
			if (h[i] == n[0]) {
				return (c8 *)(h + i);
			}
		}
		return (c8 *)0;
	}

	last = nlen - 1;
	first_c = n[0];
	last_c = n[last];

	/* Ensure haystack has at least nlen characters before scanning */
	for (i = 0; i < last; i++) {
		if (h[i] == 0) {
			return (c8 *)0;
		}
	}

	rem = max_len - last;
	while (rem > 0 && h[last] != 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || scalar_meq(h + 1, n + 1, nlen - 2)) {
				return (c8 *)h;
			}
		}
		h++;
		rem--;
	}

	return (c8 *)0;
}

static c8 *
scalar_snchr(cstr str, int ch, usz max_len)
{
	u8  *p;
	const usz *w;
	usz       rem;
	usz       ones;
	usz       highs;
	usz       mask;
	u8        target;

	p = (u8 *)str;
	rem = max_len;
	target = (u8)ch;

	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
		u8 c;

		c = *p;
		if (c == target) {
			return (c8 *)p;
		}
		if (c == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	mask = ones * (usz)target;
	w = (const usz *)p;

	while (rem >= sizeof(usz)) {
		usz x;
		usz y;

		x = *w;
		y = x ^ mask;
		if ((((x - ones) & ~x & highs) != 0) ||
		    (((y - ones) & ~y & highs) != 0)) {
			break;
		}
		w++;
		rem -= sizeof(usz);
	}

	p = (u8 *)w;
	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == target) {
			return (c8 *)p;
		}
		if (c == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	return 0;
}

static c8 *
scalar_snrchr(cstr str, int ch, usz max_len)
{
	usz eff_len;

	eff_len = scalar_snlen(str, max_len);
	if ((u8)ch == 0) {
		return (eff_len < max_len) ? (c8 *)(str + eff_len) : 0;
	}
	return (c8 *)scalar_mrchr(str, ch, eff_len);
}

/*****************************************\
* [Scalar] String Implementation (Secure) *
\*****************************************/
static c8 *
scalar_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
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
	clen = scalar_snlen(src, max_c);
	scalar_mmov(dst, src, clen);
	dst[clen] = 0;

	return dst;
}

static c8 *
scalar_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz rem;
	usz max_c;
	usz clen;

	if (dst == (c8 *)0 || dst_len == 0) {
		return dst;
	}

	dlen = scalar_snlen(dst, dst_len);
	if (dlen >= dst_len) {
		dst[dst_len - 1U] = 0;
		return dst;
	}

	if (src == (cstr)0 || src_len == 0) {
		return dst;
	}

	rem = dst_len - dlen - 1U;
	max_c = (rem < src_len) ? rem : src_len;
	clen = scalar_snlen(src, max_c);
	scalar_mmov(dst + dlen, src, clen);
	dst[dlen + clen] = 0;

	return dst;
}

static int
scalar_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz l1;
	usz l2;
	usz mlen;
	int res;

	if (s1 == (cstr)0 && s2 == (cstr)0) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}

	l1 = scalar_snlen(s1, s1_len);
	l2 = scalar_snlen(s2, s2_len);
	mlen = (l1 < l2) ? l1 : l2;

	res = scalar_mcmp(s1, s2, mlen);
	if (res != 0) {
		return res;
	}

	return (l1 > l2) - (l1 < l2);
}

static int
scalar_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz l1;
	usz l2;

	if (s1 == (cstr)0 && s2 == (cstr)0) {
		return 1;
	}
	if (s1 == (cstr)0 || s2 == (cstr)0) {
		return 0;
	}

	l1 = scalar_snlen(s1, s1_len);
	l2 = scalar_snlen(s2, s2_len);
	if (l1 != l2) {
		return 0;
	}

	return scalar_meq(s1, s2, l1);
}

static usz
scalar_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	const u8 *s;
	const u8 *r;
	u32      tbl[8];
	usz      i;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}

	/* Bit 0 is always 1 so '\0' terminates automatically */
	tbl[0] = 1U;
	tbl[1] = 0U;
	tbl[2] = 0U;
	tbl[3] = 0U;
	tbl[4] = 0U;
	tbl[5] = 0U;
	tbl[6] = 0U;
	tbl[7] = 0U;

	if (reject != (cstr)0) {
		r = (const u8 *)reject;
		for (i = 0; i < reject_len && r[i] != 0; i++) {
			u8 c;

			c = r[i];
			tbl[c >> 5] |= 1U << (c & 31);
		}
	}

	s = (const u8 *)str;
	for (i = 0; i < str_len; i++) {
		u8 c;

		c = s[i];
		if ((tbl[c >> 5] & (1U << (c & 31))) != 0) {
			return i;
		}
	}

	return str_len;
}

static c8 *
scalar_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz off;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}

	off = scalar_sscspn(str, str_len, accept, accept_len);
	if (off < str_len && str[off] != 0) {
		return (c8 *)(str + off);
	}

	return (c8 *)0;
}

static c8 *
scalar_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len)
{
	usz eff_n;
	usz eff_h;

	if (needle == (cstr)0 || needle_len == 0) {
		return (c8 *)haystack;
	}

	eff_n = scalar_snlen(needle, needle_len);
	if (eff_n == 0) {
		return (c8 *)haystack;
	}

	if (haystack == (cstr)0 || haystack_len == 0) {
		return (c8 *)0;
	}

	eff_h = scalar_snlen(haystack, haystack_len);
	if (eff_h < eff_n) {
		return (c8 *)0;
	}

	return (c8 *)scalar_mmem(haystack, eff_h, needle, eff_n);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_STR_SCALAR_STR_H */

