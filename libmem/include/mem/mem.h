#ifndef LIBMEM_STANDALONE_INCLUDE_MEM_SCALAR_MEM_H
#define LIBMEM_STANDALONE_INCLUDE_MEM_SCALAR_MEM_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 179
* 
* mem (Memory Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (memcpy, memset, etc.) This is the
* Scalar Version, So it won't be as fast unless your CPU has no feature set
* available to you.
* 
* This file has these designs in mind:
*    - m* usage should not be complex to use.
*    - m* should be completely standalone with no external dependencies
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
* [Scalar] Memory Prototypes (Normal) *
\*************************************/
static void *
scalar_mcpy(void *dst, const void *src, usz len);

static void *
scalar_mmov(void *dst, const void *src, usz len);

static int
scalar_mcmp(const void *b1, const void *b2, usz len);

static int
scalar_meq(const void *b1, const void *b2, usz len);

/*************************************\
* [Scalar] Memory Prototypes (Secure) *
\*************************************/
static void *
scalar_smcpy(void *dst, usz dst_len, const void *src, usz src_len);

static void *
scalar_smmov(void *dst, usz dst_len, const void *src, usz src_len);

static int
scalar_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len);

static int
scalar_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len);

/*************************************\
* [Scalar] Memory Prototypes (Others) *
\*************************************/
static void *
scalar_mset(void *dst, int val, usz len);

static void *
scalar_mzro(void *dst, usz len);

static void *
scalar_mchr(const void *src, int val, usz len);

static void *
scalar_mrchr(const void *src, int val, usz len);

static void *
scalar_mmem(const void *haystack, usz hlen, const void *needle, usz nlen);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/******************************************\
* [Scalar] Memory Implementations (Normal) *
\******************************************/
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

/******************************************\
* [Scalar] Memory Implementations (Secure) *
\******************************************/
static void *
scalar_smcpy(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz len;

	if (dst == 0 || src == 0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	len = dst_len < src_len ? dst_len : src_len;

	return scalar_mcpy(dst, src, len);
}

static void *
scalar_smmov(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz len;

	if (dst == 0 || src == 0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	len = dst_len < src_len ? dst_len : src_len;

	return scalar_mmov(dst, src, len);
}

static int
scalar_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	usz len;
	int res;

	if (b1 == 0 && b2 == 0) {
		return 0;
	}
	if (b1 == 0) {
		return -1;
	}
	if (b2 == 0) {
		return 1;
	}

	len = b1_len < b2_len ? b1_len : b2_len;
	res = scalar_mcmp(b1, b2, len);
	if (res != 0) {
		return res;
	}

	return (b1_len > b2_len) - (b1_len < b2_len);
}

static int
scalar_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	if (b1_len != b2_len) {
		return 0;
	}
	if (b1_len == 0) {
		return 1;
	}
	if (b1 == 0 || b2 == 0) {
		return 0;
	}

	return scalar_meq(b1, b2, b1_len);
}

/******************************************\
* [Scalar] Memory Implementations (Others) *
\******************************************/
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

