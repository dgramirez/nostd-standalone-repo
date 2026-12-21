#ifndef LIBMEM_STANDALONE_INCLUDE_STR_AVX512F_STR_H
#define LIBMEM_STANDALONE_INCLUDE_STR_AVX512F_STR_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* str (String Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (strcpy, strcat, etc.) This is the
* AVX512F Version, So it is faster than the Scalar, all SSE and AVX/AVX2
* versions but slower than AVX512BW (And future feature sets).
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

/****************************\
* [SSE2] CPU Feature Defines *
\****************************/
#ifndef LIBMEM_AVX512F_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX512F_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX512F_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX512F_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512F_FN __attribute__((target("avx512f")))
	#else
		#define LIBMEM_AVX512F_FN
	#endif
#endif

#ifndef LIBMEM_AVX512F_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512F_HELPER __attribute__((target("avx512f"), unused))
	#else
		#define LIBMEM_AVX512F_HELPER
	#endif
#endif

#if LIBMEM_AVX512F_GCC_VERSION > 0 && LIBMEM_AVX512F_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx512f")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

#ifdef LIBMEM_AVX512F_DISPATCH
	extern usz avx512f_nt_thresh;
#else
	static usz avx512f_nt_thresh = (usz)262144U;
#endif


/********************\
* [SSE2] Static Data *
\********************/
static const u8 avx512f_str_debruijn32[32] = {
	0, 1, 28, 2, 29, 14, 24, 3,
	30, 22, 20, 15, 25, 17, 4, 8,
	31, 27, 13, 23, 21, 19, 16, 7,
	26, 12, 18, 6, 11, 5, 10, 9
};

/**************************************\
* [AVX512F] String Prototypes (Normal) *
\**************************************/
static LIBMEM_AVX512F_FN usz
avx512f_slen(cstr str);

static LIBMEM_AVX512F_FN c8 *
avx512f_scpy(c8 *dst, cstr src);

static LIBMEM_AVX512F_FN c8 *
avx512f_scat(c8 *dst, cstr src);

static LIBMEM_AVX512F_FN int
avx512f_scmp(cstr s1, cstr s2);

static LIBMEM_AVX512F_FN int
avx512f_seq(cstr s1, cstr s2);

static LIBMEM_AVX512F_FN usz
avx512f_scspn(cstr str, cstr reject);

static LIBMEM_AVX512F_FN c8 *
avx512f_spbrk(cstr str, cstr accept);

static LIBMEM_AVX512F_FN c8 *
avx512f_sstr(cstr haystack, cstr needle);

static LIBMEM_AVX512F_FN c8 *
avx512f_schr(cstr str, int ch);

static LIBMEM_AVX512F_FN c8 *
avx512f_srchr(cstr str, int ch);

/***************************************\
* [AVX512F] String Prototypes (Counted) *
\***************************************/
static LIBMEM_AVX512F_FN usz
avx512f_snlen(cstr str, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_sncpy(c8 *dst, cstr src, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_sncat(c8 *dst, cstr src, usz max_len);

static LIBMEM_AVX512F_FN int
avx512f_sncmp(cstr s1, cstr s2, usz max_len);

static LIBMEM_AVX512F_FN int
avx512f_sneq(cstr s1, cstr s2, usz max_len);

static LIBMEM_AVX512F_FN usz
avx512f_sncspn(cstr str, cstr reject, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_snpbrk(cstr str, cstr accept, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_snstr(cstr haystack, cstr needle, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_snchr(cstr str, int ch, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_snrchr(cstr str, int ch, usz max_len);

/**************************************\
* [AVX512F] String Prototypes (Secure) *
\**************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_sscat(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_AVX512F_FN int
avx512f_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_AVX512F_FN int
avx512f_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_AVX512F_FN usz
avx512f_sscspn(cstr str, usz str_len, cstr reject, usz reject_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512F_HELPER u32
avx512f_str_ctz32(u32 x)
{
	return (u32)avx512f_str_debruijn32[(((x & (0U - x)) * 0x077CB531U) >> 27) & 0x1FU];
}

static LIBMEM_AVX512F_HELPER u32
avx512f_str_bsr32(u32 x)
{
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	x ^= x >> 1;
	return (u32)avx512f_str_debruijn32[((x * 0x077CB531U) >> 27) & 0x1FU];
}

static LIBMEM_AVX512F_HELPER void
avx512f_str_copy_bytes(u8 *dst, const u8 *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return;
	}

	d = dst;
	s = src;
	rem = len;

	if (rem >= 64) {
		if (rem >= avx512f_nt_thresh && rem >= 512 &&
		    ((usz)d + len <= (usz)s || (usz)s + len <= (usz)d)) {
			usz mis;

			mis = (usz)d & 63U;
			if (mis != 0) {
				usz lead;

				lead = 64U - mis;
				_mm512_storeu_si512((__m512i *)d,
				                    _mm512_loadu_si512((const __m512i *)s));
				d += lead;
				s += lead;
				rem -= lead;
			}

			while (rem >= 256) {
				__m512i v0;
				__m512i v1;
				__m512i v2;
				__m512i v3;

				v0 = _mm512_loadu_si512((const __m512i *)(s + 0));
				v1 = _mm512_loadu_si512((const __m512i *)(s + 64));
				v2 = _mm512_loadu_si512((const __m512i *)(s + 128));
				v3 = _mm512_loadu_si512((const __m512i *)(s + 192));

				_mm512_stream_si512((__m512i *)(d + 0), v0);
				_mm512_stream_si512((__m512i *)(d + 64), v1);
				_mm512_stream_si512((__m512i *)(d + 128), v2);
				_mm512_stream_si512((__m512i *)(d + 192), v3);

				d += 256;
				s += 256;
				rem -= 256;
			}
			_mm_sfence();
		} else {
			while (rem >= 256) {
				__m512i v0;
				__m512i v1;
				__m512i v2;
				__m512i v3;

				v0 = _mm512_loadu_si512((const __m512i *)(s + 0));
				v1 = _mm512_loadu_si512((const __m512i *)(s + 64));
				v2 = _mm512_loadu_si512((const __m512i *)(s + 128));
				v3 = _mm512_loadu_si512((const __m512i *)(s + 192));

				_mm512_storeu_si512((__m512i *)(d + 0), v0);
				_mm512_storeu_si512((__m512i *)(d + 64), v1);
				_mm512_storeu_si512((__m512i *)(d + 128), v2);
				_mm512_storeu_si512((__m512i *)(d + 192), v3);

				d += 256;
				s += 256;
				rem -= 256;
			}
		}

		while (rem >= 64) {
			_mm512_storeu_si512((__m512i *)d,
			                    _mm512_loadu_si512((const __m512i *)s));
			d += 64;
			s += 64;
			rem -= 64;
		}
	}

	if (rem >= 32) {
		_mm256_storeu_si256((__m256i *)d,
		                    _mm256_loadu_si256((const __m256i *)s));
		d += 32;
		s += 32;
		rem -= 32;
	}

	if (rem >= 16) {
		_mm_storeu_si128((__m128i *)d,
		                 _mm_loadu_si128((const __m128i *)s));
		d += 16;
		s += 16;
		rem -= 16;
	}

	while (rem > 0) {
		*d++ = *s++;
		rem--;
	}
}

static LIBMEM_AVX512F_HELPER int
avx512f_str_eq_bytes(const u8 *p1, const u8 *p2, usz len)
{
	usz rem;

	rem = len;
	while (rem >= 32) {
		__m256i c0;

		c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p1),
		                       _mm256_loadu_si256((const __m256i *)p2));
		if ((u32)_mm256_movemask_epi8(c0) != 0xFFFFFFFFU) {
			return 0;
		}
		p1 += 32;
		p2 += 32;
		rem -= 32;
	}

	if (rem >= 16) {
		__m128i c0;

		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p1),
		                    _mm_loadu_si128((const __m128i *)p2));
		if ((unsigned int)_mm_movemask_epi8(c0) != 0xFFFFU) {
			return 0;
		}
		p1 += 16;
		p2 += 16;
		rem -= 16;
	}

	while (rem > 0) {
		if (*p1 != *p2) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	return 1;
}

static LIBMEM_AVX512F_HELPER void *
avx512f_str_memmem(const u8 *h, usz hlen, const u8 *n, usz nlen)
{
	usz last;
	usz scan_len;
	u8  first_c;
	u8  last_c;

	if (nlen == 0) {
		return (void *)h;
	}
	if (hlen < nlen) {
		return (void *)0;
	}

	if (nlen == 1) {
		u8      target;
		__m256i vt256;
		usz     rem;

		target = n[0];
		rem = hlen;
		if (rem >= 32) {
			vt256 = _mm256_set1_epi8((char)target);
			while (rem >= 32) {
				u32 m;

				m = (u32)_mm256_movemask_epi8(
					_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)h), vt256));
				if (m != 0) {
					return (void *)(h + avx512f_str_ctz32(m));
				}
				h += 32;
				rem -= 32;
			}
		}
		while (rem > 0) {
			if (*h == target) {
				return (void *)h;
			}
			h++;
			rem--;
		}
		return (void *)0;
	}

	last = nlen - 1;
	scan_len = hlen - last;
	first_c = n[0];
	last_c = n[last];

	if (scan_len >= 32) {
		__m256i vf256;
		__m256i vl256;

		vf256 = _mm256_set1_epi8((char)first_c);
		vl256 = _mm256_set1_epi8((char)last_c);

		while (scan_len >= 32) {
			__m256i eq_f;
			__m256i eq_l;
			u32     mask;

			eq_f = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)h), vf256);
			eq_l = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(h + last)), vl256);
			mask = (u32)_mm256_movemask_epi8(_mm256_and_si256(eq_f, eq_l));

			while (mask != 0) {
				u32 bit;

				bit = avx512f_str_ctz32(mask);
				if (nlen == 2 || avx512f_str_eq_bytes(h + bit + 1, n + 1, nlen - 2)) {
					return (void *)(h + bit);
				}
				mask &= mask - 1U;
			}

			h += 32;
			scan_len -= 32;
		}
	}

	if (scan_len >= 16) {
		__m128i      vf128;
		__m128i      vl128;
		__m128i      eq_f;
		__m128i      eq_l;
		unsigned int mask;

		vf128 = _mm_set1_epi8((char)first_c);
		vl128 = _mm_set1_epi8((char)last_c);

		eq_f = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)h), vf128);
		eq_l = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(h + last)), vl128);
		mask = (unsigned int)_mm_movemask_epi8(_mm_and_si128(eq_f, eq_l));

		while (mask != 0) {
			u32 bit;

			bit = avx512f_str_ctz32((u32)mask);
			if (nlen == 2 || avx512f_str_eq_bytes(h + bit + 1, n + 1, nlen - 2)) {
				return (void *)(h + bit);
			}
			mask &= mask - 1U;
		}

		h += 16;
		scan_len -= 16;
	}

	while (scan_len > 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || avx512f_str_eq_bytes(h + 1, n + 1, nlen - 2)) {
				return (void *)h;
			}
		}
		h++;
		scan_len--;
	}

	return (void *)0;
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/******************************************\
* [AVX512F] String Implementation (Normal) *
\******************************************/
static LIBMEM_AVX512F_FN usz
avx512f_slen(cstr str)
{
	const u8 *p;
	__m256i   zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	while (((usz)p & 31U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	zero = _mm256_setzero_si256();
	for (;;) {
		__m256i v0;
		u32     m;

		v0 = _mm256_load_si256((const __m256i *)p);
		m = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, zero));
		if (m != 0) {
			return (usz)(p - (const u8 *)str) + (usz)avx512f_str_ctz32(m);
		}
		p += 32;
	}
}

static LIBMEM_AVX512F_FN c8 *
avx512f_scpy(c8 *dst, cstr src)
{
	usz len;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	len = avx512f_slen(src);
	avx512f_str_copy_bytes((u8 *)dst, (const u8 *)src, len + 1);
	return dst;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_scat(c8 *dst, cstr src)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512f_slen(dst);
	slen = avx512f_slen(src);
	avx512f_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen + 1);
	return dst;
}

static LIBMEM_AVX512F_FN int
avx512f_scmp(cstr s1, cstr s2)
{
	const u8 *p1;
	const u8 *p2;
	__m256i   zero;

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

	while (((usz)p1 & 31U) != 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
	}

	zero = _mm256_setzero_si256();
	for (;;) {
		__m256i v1;
		__m256i v2;
		u32     m_eq;
		u32     m_z;

		v1 = _mm256_load_si256((const __m256i *)p1);
		v2 = _mm256_loadu_si256((const __m256i *)p2);
		m_eq = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v1, v2));
		m_z  = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v1, zero));

		if (m_eq != 0xFFFFFFFFU || m_z != 0) {
			u32 idx;

			idx = avx512f_str_ctz32((~m_eq) | m_z);
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 32;
		p2 += 32;
	}
}

static LIBMEM_AVX512F_FN int
avx512f_seq(cstr s1, cstr s2)
{
	return (avx512f_scmp(s1, s2) == 0) ? 1 : 0;
}

static LIBMEM_AVX512F_FN usz
avx512f_scspn(cstr str, cstr reject)
{
	u32       lut[8];
	const u8 *p;
	usz       i;

	if (str == (cstr)0) {
		return 0;
	}
	if (reject == (cstr)0 || *reject == '\0') {
		return avx512f_slen(str);
	}

	for (i = 0; i < 8; i++) {
		lut[i] = 0;
	}
	lut[0] = 1U;

	p = (const u8 *)reject;
	while (*p != 0) {
		u8 c;

		c = *p;
		lut[c >> 5] |= (1U << (c & 31U));
		p++;
	}

	p = (const u8 *)str;
	while ((lut[*p >> 5] & (1U << (*p & 31U))) == 0) {
		p++;
	}

	return (usz)(p - (const u8 *)str);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_spbrk(cstr str, cstr accept)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0') {
		return (c8 *)0;
	}

	idx = avx512f_scspn(str, accept);
	if (str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_sstr(cstr haystack, cstr needle)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (*needle == '\0') {
		return (c8 *)haystack;
	}

	nlen = avx512f_slen(needle);
	hlen = avx512f_slen(haystack);
	return (c8 *)avx512f_str_memmem((const u8 *)haystack, hlen,
	                                 (const u8 *)needle, nlen);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_schr(cstr str, int ch)
{
	const u8 *p;
	u8        target;
	__m256i   vt;
	__m256i   zero;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	target = (u8)ch;

	while (((usz)p & 31U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	vt = _mm256_set1_epi8((char)target);
	zero = _mm256_setzero_si256();

	for (;;) {
		__m256i v0;
		u32     m_hit;
		u32     m_z;

		v0 = _mm256_load_si256((const __m256i *)p);
		m_hit = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, vt));
		m_z   = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, zero));

		if ((m_hit | m_z) != 0) {
			u32 idx;

			idx = avx512f_str_ctz32(m_hit | m_z);
			if (p[idx] == target) {
				return (c8 *)(p + idx);
			}
			return (c8 *)0;
		}

		p += 32;
	}
}

static LIBMEM_AVX512F_FN c8 *
avx512f_srchr(cstr str, int ch)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m256i   vt256;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	len = avx512f_slen(str);
	target = (u8)ch;
	if (target == 0) {
		return (c8 *)(str + len);
	}

	p = (const u8 *)str + len;
	rem = len;

	if (rem >= 32) {
		vt256 = _mm256_set1_epi8((char)target);
		while (rem >= 32) {
			u32 m;

			p -= 32;
			rem -= 32;
			m = (u32)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p), vt256));
			if (m != 0) {
				return (c8 *)(p + avx512f_str_bsr32(m));
			}
		}
	}

	if (rem >= 16) {
		unsigned int m;

		p -= 16;
		rem -= 16;
		m = (unsigned int)_mm_movemask_epi8(
			_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p),
			               _mm_set1_epi8((char)target)));
		if (m != 0) {
			return (c8 *)(p + avx512f_str_bsr32((u32)m));
		}
	}

	while (rem > 0) {
		p--;
		rem--;
		if (*p == target) {
			return (c8 *)p;
		}
	}

	return (c8 *)0;
}

/*******************************************\
* [AVX512F] String Implementation (Counted) *
\*******************************************/
static LIBMEM_AVX512F_FN usz
avx512f_snlen(cstr str, usz max_len)
{
	const u8 *p;
	const u8 *end;
	__m256i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	end = p + max_len;

	while (p < end && ((usz)p & 31U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	if ((usz)(end - p) >= 32) {
		zero = _mm256_setzero_si256();
		while ((usz)(end - p) >= 32) {
			u32 m;

			m = (u32)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_load_si256((const __m256i *)p), zero));
			if (m != 0) {
				return (usz)(p - (const u8 *)str) + (usz)avx512f_str_ctz32(m);
			}
			p += 32;
		}
	}

	while (p < end) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	return max_len;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz slen;
	usz zrem;
	u8 *d;

	if (dst == (c8 *)0 || src == (cstr)0 || max_len == 0) {
		return dst;
	}

	slen = avx512f_snlen(src, max_len);
	avx512f_str_copy_bytes((u8 *)dst, (const u8 *)src, slen);

	if (slen < max_len) {
		d = (u8 *)dst + slen;
		zrem = max_len - slen;
		if (zrem >= 64) {
			__m512i z512;

			z512 = _mm512_setzero_si512();
			while (zrem >= 64) {
				_mm512_storeu_si512((__m512i *)d, z512);
				d += 64;
				zrem -= 64;
			}
		}
		if (zrem >= 32) {
			_mm256_storeu_si256((__m256i *)d, _mm256_setzero_si256());
			d += 32;
			zrem -= 32;
		}
		if (zrem >= 16) {
			_mm_storeu_si128((__m128i *)d, _mm_setzero_si128());
			d += 16;
			zrem -= 16;
		}
		while (zrem > 0) {
			*d++ = 0;
			zrem--;
		}
	}

	return dst;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_sncat(c8 *dst, cstr src, usz max_len)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512f_slen(dst);
	slen = avx512f_snlen(src, max_len);
	avx512f_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen);
	dst[dlen + slen] = '\0';
	return dst;
}

static LIBMEM_AVX512F_FN int
avx512f_sncmp(cstr s1, cstr s2, usz max_len)
{
	const u8 *p1;
	const u8 *p2;
	usz       rem;
	__m256i   zero;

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
	rem = max_len;

	while (rem > 0 && ((usz)p1 & 31U) != 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	if (rem >= 32) {
		zero = _mm256_setzero_si256();
		while (rem >= 32) {
			__m256i v1;
			__m256i v2;
			u32     m_eq;
			u32     m_z;

			v1 = _mm256_load_si256((const __m256i *)p1);
			v2 = _mm256_loadu_si256((const __m256i *)p2);
			m_eq = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v1, v2));
			m_z  = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v1, zero));

			if (m_eq != 0xFFFFFFFFU || m_z != 0) {
				u32 idx;

				idx = avx512f_str_ctz32((~m_eq) | m_z);
				return (int)p1[idx] - (int)p2[idx];
			}

			p1 += 32;
			p2 += 32;
			rem -= 32;
		}
	}

	while (rem > 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	return 0;
}

static LIBMEM_AVX512F_FN int
avx512f_sneq(cstr s1, cstr s2, usz max_len)
{
	return (avx512f_sncmp(s1, s2, max_len) == 0) ? 1 : 0;
}

static LIBMEM_AVX512F_FN usz
avx512f_sncspn(cstr str, cstr reject, usz max_len)
{
	u32       lut[8];
	const u8 *p;
	const u8 *end;
	usz       i;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || *reject == '\0') {
		return avx512f_snlen(str, max_len);
	}

	for (i = 0; i < 8; i++) {
		lut[i] = 0;
	}
	lut[0] = 1U;

	p = (const u8 *)reject;
	while (*p != 0) {
		u8 c;

		c = *p;
		lut[c >> 5] |= (1U << (c & 31U));
		p++;
	}

	p = (const u8 *)str;
	end = p + max_len;
	while (p < end && (lut[*p >> 5] & (1U << (*p & 31U))) == 0) {
		p++;
	}

	return (usz)(p - (const u8 *)str);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_snpbrk(cstr str, cstr accept, usz max_len)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0' || max_len == 0) {
		return (c8 *)0;
	}

	idx = avx512f_sncspn(str, accept, max_len);
	if (idx >= max_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_snstr(cstr haystack, cstr needle, usz max_len)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (*needle == '\0') {
		return (c8 *)haystack;
	}
	if (max_len == 0) {
		return (c8 *)0;
	}

	nlen = avx512f_slen(needle);
	if (nlen > max_len) {
		return (c8 *)0;
	}
	hlen = avx512f_snlen(haystack, max_len);
	return (c8 *)avx512f_str_memmem((const u8 *)haystack, hlen,
	                                 (const u8 *)needle, nlen);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_snchr(cstr str, int ch, usz max_len)
{
	const u8 *p;
	const u8 *end;
	u8        target;
	__m256i   vt;
	__m256i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	end = p + max_len;
	target = (u8)ch;

	while (p < end && ((usz)p & 31U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	if ((usz)(end - p) >= 32) {
		vt = _mm256_set1_epi8((char)target);
		zero = _mm256_setzero_si256();

		while ((usz)(end - p) >= 32) {
			__m256i v0;
			u32     m_hit;
			u32     m_z;

			v0 = _mm256_load_si256((const __m256i *)p);
			m_hit = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, vt));
			m_z   = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v0, zero));

			if ((m_hit | m_z) != 0) {
				u32 idx;

				idx = avx512f_str_ctz32(m_hit | m_z);
				if (p[idx] == target) {
					return (c8 *)(p + idx);
				}
				return (c8 *)0;
			}
			p += 32;
		}
	}

	while (p < end) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	return (c8 *)0;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_snrchr(cstr str, int ch, usz max_len)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m256i   vt256;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	len = avx512f_snlen(str, max_len);
	target = (u8)ch;
	if (target == 0) {
		if (len < max_len) {
			return (c8 *)(str + len);
		}
		return (c8 *)0;
	}

	p = (const u8 *)str + len;
	rem = len;

	if (rem >= 32) {
		vt256 = _mm256_set1_epi8((char)target);
		while (rem >= 32) {
			u32 m;

			p -= 32;
			rem -= 32;
			m = (u32)_mm256_movemask_epi8(
				_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p), vt256));
			if (m != 0) {
				return (c8 *)(p + avx512f_str_bsr32(m));
			}
		}
	}

	if (rem >= 16) {
		unsigned int m;

		p -= 16;
		rem -= 16;
		m = (unsigned int)_mm_movemask_epi8(
			_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p),
			               _mm_set1_epi8((char)target)));
		if (m != 0) {
			return (c8 *)(p + avx512f_str_bsr32((u32)m));
		}
	}

	while (rem > 0) {
		p--;
		rem--;
		if (*p == target) {
			return (c8 *)p;
		}
	}

	return (c8 *)0;
}

/******************************************\
* [AVX512F] String Implementation (Secure) *
\******************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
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

	slen = avx512f_snlen(src, src_len);
	n = (slen < dst_len - 1) ? slen : (dst_len - 1);
	avx512f_str_copy_bytes((u8 *)dst, (const u8 *)src, n);
	dst[n] = '\0';
	return dst;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz slen;
	usz rem;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512f_snlen(dst, dst_len);
	if (dlen >= dst_len - 1) {
		return dst;
	}

	rem = (dst_len - 1) - dlen;
	slen = avx512f_snlen(src, src_len);
	n = (slen < rem) ? slen : rem;
	avx512f_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, n);
	dst[dlen + n] = '\0';
	return dst;
}

static LIBMEM_AVX512F_FN int
avx512f_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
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

	len1 = avx512f_snlen(s1, s1_len);
	len2 = avx512f_snlen(s2, s2_len);
	min_len = (len1 < len2) ? len1 : len2;
	cmp = avx512f_sncmp(s1, s2, min_len);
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

static LIBMEM_AVX512F_FN int
avx512f_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;

	if (s1 == (cstr)0 || s2 == (cstr)0) {
		return 0;
	}

	len1 = avx512f_snlen(s1, s1_len);
	len2 = avx512f_snlen(s2, s2_len);
	if (len1 != len2) {
		return 0;
	}

	return avx512f_str_eq_bytes((const u8 *)s1, (const u8 *)s2, len1);
}

static LIBMEM_AVX512F_FN usz
avx512f_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	u32       lut[8];
	const u8 *p;
	const u8 *end;
	usz       i;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || reject_len == 0) {
		return avx512f_snlen(str, str_len);
	}

	for (i = 0; i < 8; i++) {
		lut[i] = 0;
	}
	lut[0] = 1U;

	p = (const u8 *)reject;
	end = p + reject_len;
	while (p < end && *p != 0) {
		u8 c;

		c = *p;
		lut[c >> 5] |= (1U << (c & 31U));
		p++;
	}

	p = (const u8 *)str;
	end = p + str_len;
	while (p < end && (lut[*p >> 5] & (1U << (*p & 31U))) == 0) {
		p++;
	}

	return (usz)(p - (const u8 *)str);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz idx;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}

	idx = avx512f_sscspn(str, str_len, accept, accept_len);
	if (idx >= str_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}

	nlen = avx512f_snlen(needle, needle_len);
	if (nlen == 0) {
		return (c8 *)haystack;
	}

	hlen = avx512f_snlen(haystack, haystack_len);
	return (c8 *)avx512f_str_memmem((const u8 *)haystack, hlen,
	                                 (const u8 *)needle, nlen);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_STR_AVX512F_STR_H */

