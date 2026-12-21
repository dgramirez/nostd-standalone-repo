#ifndef LIBMEM_STANDALONE_INCLUDE_STR_AVX512BW_STR_H
#define LIBMEM_STANDALONE_INCLUDE_STR_AVX512BW_STR_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* str (String Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (strcpy, strcat, etc.) This is the
* AVX512BW Version, So it is faster than the Scalar, all SSE and AVX's and
* AVX512F version. If newer feature sets do come out (for 1024-bits+), then
* this will be slower than that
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
#ifndef LIBMEM_AVX512BW_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX512BW_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX512BW_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX512BW_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512BW_FN __attribute__((target("avx512bw")))
	#else
		#define LIBMEM_AVX512BW_FN
	#endif
#endif

#ifndef LIBMEM_AVX512BW_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512BW_HELPER __attribute__((target("avx512bw"), unused))
	#else
		#define LIBMEM_AVX512BW_HELPER
	#endif
#endif

#if LIBMEM_AVX512BW_GCC_VERSION > 0 && LIBMEM_AVX512BW_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx512bw")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

#ifdef LIBMEM_AVX512BW_DISPATCH
	extern usz avx512bw_nt_thresh;
#else
	static usz avx512bw_nt_thresh = (usz)262144U;
#endif

/********************\
* [SSE2] Static Data *
\********************/
static const u8 avx512bw_str_debruijn64[64] = {
	0,  1, 48,  2, 57, 49, 28,  3,
	61, 58, 50, 42, 38, 29, 17,  4,
	62, 55, 59, 36, 53, 51, 43, 22,
	45, 39, 33, 30, 24, 18, 12,  5,
	63, 47, 56, 27, 60, 41, 37, 16,
	54, 35, 52, 21, 44, 32, 23, 11,
	46, 26, 40, 15, 34, 20, 31, 10,
	25, 14, 19,  9, 13,  8,  7,  6
};

/***************************************\
* [AVX512BW] String Prototypes (Normal) *
\***************************************/
static LIBMEM_AVX512BW_FN usz
avx512bw_slen(cstr str);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_scpy(c8 *dst, cstr src);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_scat(c8 *dst, cstr src);

static LIBMEM_AVX512BW_FN int
avx512bw_scmp(cstr s1, cstr s2);

static LIBMEM_AVX512BW_FN int
avx512bw_seq(cstr s1, cstr s2);

static LIBMEM_AVX512BW_FN usz
avx512bw_scspn(cstr str, cstr reject);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_spbrk(cstr str, cstr accept);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sstr(cstr haystack, cstr needle);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_schr(cstr str, int ch);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_srchr(cstr str, int ch);

/****************************************\
* [AVX512BW] String Prototypes (Counted) *
\****************************************/
static LIBMEM_AVX512BW_FN usz
avx512bw_snlen(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sncpy(c8 *dst, cstr src, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sncat(c8 *dst, cstr src, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sncmp(cstr s1, cstr s2, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sneq(cstr s1, cstr s2, usz max_len);

static LIBMEM_AVX512BW_FN usz
avx512bw_sncspn(cstr str, cstr reject, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snpbrk(cstr str, cstr accept, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snstr(cstr haystack, cstr needle, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snchr(cstr str, int ch, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snrchr(cstr str, int ch, usz max_len);

/***************************************\
* [AVX512BW] String Prototypes (Secure) *
\***************************************/
static LIBMEM_AVX512BW_FN c8 *
avx512bw_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sscat(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_AVX512BW_FN usz
avx512bw_sscspn(cstr str, usz str_len, cstr reject, usz reject_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512BW_HELPER u32
avx512bw_str_ctz64(__mmask64 x)
{
	u64 v;
	u64 mult;

	v = (u64)x;
	mult = ((u64)0x03F79D71UL << 32) | (u64)0xB4CB0A89UL;
	return (u32)avx512bw_str_debruijn64[(((v & (0UL - v)) * mult) >> 58) & 0x3FU];
}

static LIBMEM_AVX512BW_HELPER u32
avx512bw_str_bsr64(__mmask64 x)
{
	u64 v;
	u64 mult;

	v = (u64)x;
	v |= v >> 1;
	v |= v >> 2;
	v |= v >> 4;
	v |= v >> 8;
	v |= v >> 16;
	v |= v >> 32;
	v ^= v >> 1;
	mult = ((u64)0x03F79D71UL << 32) | (u64)0xB4CB0A89UL;
	return (u32)avx512bw_str_debruijn64[((v * mult) >> 58) & 0x3FU];
}

static LIBMEM_AVX512BW_HELPER __mmask64
avx512bw_str_tail_mask(usz rem)
{
	u64 all_ones;

	all_ones = ~((u64)0UL);
	if (rem >= 64) {
		return (__mmask64)all_ones;
	}
	return (__mmask64)(all_ones >> (64U - (unsigned int)rem));
}

static LIBMEM_AVX512BW_HELPER void
avx512bw_str_copy_bytes(u8 *dst, const u8 *src, usz len)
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
		if (rem >= avx512bw_nt_thresh && rem >= 512 &&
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

	if (rem > 0) {
		__mmask64 km;
		__m512i   vt;

		km = avx512bw_str_tail_mask(rem);
		vt = _mm512_maskz_loadu_epi8(km, s);
		_mm512_mask_storeu_epi8(d, km, vt);
	}
}

static LIBMEM_AVX512BW_HELPER int
avx512bw_str_eq_bytes(const u8 *p1, const u8 *p2, usz len)
{
	usz rem;

	rem = len;
	while (rem >= 64) {
		__mmask64 m0;

		m0 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)p1),
			_mm512_loadu_si512((const __m512i *)p2));
		if (m0 != 0) {
			return 0;
		}
		p1 += 64;
		p2 += 64;
		rem -= 64;
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m0;

		km = avx512bw_str_tail_mask(rem);
		m0 = _mm512_mask_cmpneq_epi8_mask(
			km,
			_mm512_maskz_loadu_epi8(km, p1),
			_mm512_maskz_loadu_epi8(km, p2));
		if (m0 != 0) {
			return 0;
		}
	}

	return 1;
}

static LIBMEM_AVX512BW_HELPER void *
avx512bw_str_memmem(const u8 *h, usz hlen, const u8 *n, usz nlen)
{
	usz     last;
	usz     scan_len;
	u8      first_c;
	u8      last_c;
	__m512i vf;
	__m512i vl;

	if (nlen == 0) {
		return (void *)h;
	}
	if (hlen < nlen) {
		return (void *)0;
	}

	if (nlen == 1) {
		u8      target;
		__m512i vt;
		usz     rem;

		target = n[0];
		rem = hlen;
		vt = _mm512_set1_epi8((char)target);
		while (rem >= 64) {
			__mmask64 m0;

			m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)h), vt);
			if (m0 != 0) {
				return (void *)(h + avx512bw_str_ctz64(m0));
			}
			h += 64;
			rem -= 64;
		}
		if (rem > 0) {
			__mmask64 km;
			__mmask64 m0;

			km = avx512bw_str_tail_mask(rem);
			m0 = _mm512_mask_cmpeq_epi8_mask(
				km, _mm512_maskz_loadu_epi8(km, h), vt);
			if (m0 != 0) {
				return (void *)(h + avx512bw_str_ctz64(m0));
			}
		}
		return (void *)0;
	}

	last = nlen - 1;
	scan_len = hlen - last;
	first_c = n[0];
	last_c = n[last];
	vf = _mm512_set1_epi8((char)first_c);
	vl = _mm512_set1_epi8((char)last_c);

	while (scan_len >= 64) {
		__mmask64 mf;
		__mmask64 ml;
		u64       mask;

		mf = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)h), vf);
		ml = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(h + last)), vl);
		mask = (u64)mf & (u64)ml;

		while (mask != 0) {
			u32 bit;

			bit = avx512bw_str_ctz64((__mmask64)mask);
			if (nlen == 2 || avx512bw_str_eq_bytes(h + bit + 1, n + 1, nlen - 2)) {
				return (void *)(h + bit);
			}
			mask &= mask - 1UL;
		}

		h += 64;
		scan_len -= 64;
	}

	if (scan_len > 0) {
		__mmask64 km;
		__mmask64 mf;
		__mmask64 ml;
		u64       mask;

		km = avx512bw_str_tail_mask(scan_len);
		mf = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, h), vf);
		ml = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, h + last), vl);
		mask = (u64)mf & (u64)ml;

		while (mask != 0) {
			u32 bit;

			bit = avx512bw_str_ctz64((__mmask64)mask);
			if (nlen == 2 || avx512bw_str_eq_bytes(h + bit + 1, n + 1, nlen - 2)) {
				return (void *)(h + bit);
			}
			mask &= mask - 1UL;
		}
	}

	return (void *)0;
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*******************************************\
* [AVX512BW] String Implementation (Normal) *
\*******************************************/
static LIBMEM_AVX512BW_FN usz
avx512bw_slen(cstr str)
{
	const u8 *p;
	__m512i   zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	while (((usz)p & 63U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	zero = _mm512_setzero_si512();
	for (;;) {
		__m512i   v0;
		__mmask64 m;

		v0 = _mm512_load_si512((const __m512i *)p);
		m = _mm512_cmpeq_epi8_mask(v0, zero);
		if (m != 0) {
			return (usz)(p - (const u8 *)str) + (usz)avx512bw_str_ctz64(m);
		}
		p += 64;
	}
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_scpy(c8 *dst, cstr src)
{
	usz len;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	len = avx512bw_slen(src);
	avx512bw_str_copy_bytes((u8 *)dst, (const u8 *)src, len + 1);
	return dst;
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_scat(c8 *dst, cstr src)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512bw_slen(dst);
	slen = avx512bw_slen(src);
	avx512bw_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen + 1);
	return dst;
}

static LIBMEM_AVX512BW_FN int
avx512bw_scmp(cstr s1, cstr s2)
{
	const u8 *p1;
	const u8 *p2;
	__m512i   zero;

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

	while (((usz)p1 & 63U) != 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
	}

	zero = _mm512_setzero_si512();
	for (;;) {
		__m512i   v1;
		__m512i   v2;
		__mmask64 m_neq;
		__mmask64 m_z;

		v1 = _mm512_load_si512((const __m512i *)p1);
		v2 = _mm512_loadu_si512((const __m512i *)p2);
		m_neq = _mm512_cmpneq_epi8_mask(v1, v2);
		m_z   = _mm512_cmpeq_epi8_mask(v1, zero);

		if (((u64)m_neq | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_neq | (u64)m_z));
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 64;
		p2 += 64;
	}
}

static LIBMEM_AVX512BW_FN int
avx512bw_seq(cstr s1, cstr s2)
{
	return (avx512bw_scmp(s1, s2) == 0) ? 1 : 0;
}

static LIBMEM_AVX512BW_FN usz
avx512bw_scspn(cstr str, cstr reject)
{
	u32       lut[8];
	const u8 *p;
	usz       i;

	if (str == (cstr)0) {
		return 0;
	}
	if (reject == (cstr)0 || *reject == '\0') {
		return avx512bw_slen(str);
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

static LIBMEM_AVX512BW_FN c8 *
avx512bw_spbrk(cstr str, cstr accept)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0') {
		return (c8 *)0;
	}

	idx = avx512bw_scspn(str, accept);
	if (str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sstr(cstr haystack, cstr needle)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (*needle == '\0') {
		return (c8 *)haystack;
	}

	nlen = avx512bw_slen(needle);
	hlen = avx512bw_slen(haystack);
	return (c8 *)avx512bw_str_memmem((const u8 *)haystack, hlen,
	                                  (const u8 *)needle, nlen);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_schr(cstr str, int ch)
{
	const u8 *p;
	u8        target;
	__m512i   vt;
	__m512i   zero;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	target = (u8)ch;

	while (((usz)p & 63U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	vt = _mm512_set1_epi8((char)target);
	zero = _mm512_setzero_si512();

	for (;;) {
		__m512i   v0;
		__mmask64 m_hit;
		__mmask64 m_z;

		v0 = _mm512_load_si512((const __m512i *)p);
		m_hit = _mm512_cmpeq_epi8_mask(v0, vt);
		m_z   = _mm512_cmpeq_epi8_mask(v0, zero);

		if (((u64)m_hit | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_hit | (u64)m_z));
			if (p[idx] == target) {
				return (c8 *)(p + idx);
			}
			return (c8 *)0;
		}

		p += 64;
	}
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_srchr(cstr str, int ch)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m512i   vt;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	len = avx512bw_slen(str);
	target = (u8)ch;
	if (target == 0) {
		return (c8 *)(str + len);
	}

	p = (const u8 *)str + len;
	rem = len;
	vt = _mm512_set1_epi8((char)target);

	while (rem >= 64) {
		__mmask64 m;

		p -= 64;
		rem -= 64;
		m = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)p), vt);
		if (m != 0) {
			return (c8 *)(p + avx512bw_str_bsr64(m));
		}
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m;

		p -= rem;
		km = avx512bw_str_tail_mask(rem);
		m = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, p), vt);
		if (m != 0) {
			return (c8 *)(p + avx512bw_str_bsr64(m));
		}
	}

	return (c8 *)0;
}

/********************************************\
* [AVX512BW] String Implementation (Counted) *
\********************************************/
static LIBMEM_AVX512BW_FN usz
avx512bw_snlen(cstr str, usz max_len)
{
	const u8 *p;
	const u8 *end;
	__m512i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	end = p + max_len;

	while (p < end && ((usz)p & 63U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	if ((usz)(end - p) >= 64) {
		zero = _mm512_setzero_si512();
		while ((usz)(end - p) >= 64) {
			__mmask64 m;

			m = _mm512_cmpeq_epi8_mask(_mm512_load_si512((const __m512i *)p), zero);
			if (m != 0) {
				return (usz)(p - (const u8 *)str) + (usz)avx512bw_str_ctz64(m);
			}
			p += 64;
		}
	}

	if (p < end) {
		__mmask64 km;
		__mmask64 m;

		zero = _mm512_setzero_si512();
		km = avx512bw_str_tail_mask((usz)(end - p));
		m = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, p), zero);
		if (m != 0) {
			return (usz)(p - (const u8 *)str) + (usz)avx512bw_str_ctz64(m);
		}
	}

	return max_len;
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz slen;
	usz zrem;
	u8 *d;

	if (dst == (c8 *)0 || src == (cstr)0 || max_len == 0) {
		return dst;
	}

	slen = avx512bw_snlen(src, max_len);
	avx512bw_str_copy_bytes((u8 *)dst, (const u8 *)src, slen);

	if (slen < max_len) {
		__m512i z512;

		d = (u8 *)dst + slen;
		zrem = max_len - slen;
		z512 = _mm512_setzero_si512();
		while (zrem >= 64) {
			_mm512_storeu_si512((__m512i *)d, z512);
			d += 64;
			zrem -= 64;
		}
		if (zrem > 0) {
			__mmask64 km;

			km = avx512bw_str_tail_mask(zrem);
			_mm512_mask_storeu_epi8(d, km, z512);
		}
	}

	return dst;
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sncat(c8 *dst, cstr src, usz max_len)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512bw_slen(dst);
	slen = avx512bw_snlen(src, max_len);
	avx512bw_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen);
	dst[dlen + slen] = '\0';
	return dst;
}

static LIBMEM_AVX512BW_FN int
avx512bw_sncmp(cstr s1, cstr s2, usz max_len)
{
	const u8 *p1;
	const u8 *p2;
	usz       rem;
	__m512i   zero;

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

	while (rem > 0 && ((usz)p1 & 63U) != 0) {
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

	zero = _mm512_setzero_si512();
	while (rem >= 64) {
		__m512i   v1;
		__m512i   v2;
		__mmask64 m_neq;
		__mmask64 m_z;

		v1 = _mm512_load_si512((const __m512i *)p1);
		v2 = _mm512_loadu_si512((const __m512i *)p2);
		m_neq = _mm512_cmpneq_epi8_mask(v1, v2);
		m_z   = _mm512_cmpeq_epi8_mask(v1, zero);

		if (((u64)m_neq | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_neq | (u64)m_z));
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 64;
		p2 += 64;
		rem -= 64;
	}

	if (rem > 0) {
		__mmask64 km;
		__m512i   v1;
		__m512i   v2;
		__mmask64 m_neq;
		__mmask64 m_z;

		km = avx512bw_str_tail_mask(rem);
		v1 = _mm512_maskz_loadu_epi8(km, p1);
		v2 = _mm512_maskz_loadu_epi8(km, p2);
		m_neq = _mm512_mask_cmpneq_epi8_mask(km, v1, v2);
		m_z   = _mm512_mask_cmpeq_epi8_mask(km, v1, zero);

		if (((u64)m_neq | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_neq | (u64)m_z));
			return (int)p1[idx] - (int)p2[idx];
		}
	}

	return 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_sneq(cstr s1, cstr s2, usz max_len)
{
	return (avx512bw_sncmp(s1, s2, max_len) == 0) ? 1 : 0;
}

static LIBMEM_AVX512BW_FN usz
avx512bw_sncspn(cstr str, cstr reject, usz max_len)
{
	u32       lut[8];
	const u8 *p;
	const u8 *end;
	usz       i;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || *reject == '\0') {
		return avx512bw_snlen(str, max_len);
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

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snpbrk(cstr str, cstr accept, usz max_len)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0' || max_len == 0) {
		return (c8 *)0;
	}

	idx = avx512bw_sncspn(str, accept, max_len);
	if (idx >= max_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snstr(cstr haystack, cstr needle, usz max_len)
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

	nlen = avx512bw_slen(needle);
	if (nlen > max_len) {
		return (c8 *)0;
	}
	hlen = avx512bw_snlen(haystack, max_len);
	return (c8 *)avx512bw_str_memmem((const u8 *)haystack, hlen,
	                                  (const u8 *)needle, nlen);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snchr(cstr str, int ch, usz max_len)
{
	const u8 *p;
	const u8 *end;
	u8        target;
	__m512i   vt;
	__m512i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	end = p + max_len;
	target = (u8)ch;

	while (p < end && ((usz)p & 63U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	vt = _mm512_set1_epi8((char)target);
	zero = _mm512_setzero_si512();

	while ((usz)(end - p) >= 64) {
		__m512i   v0;
		__mmask64 m_hit;
		__mmask64 m_z;

		v0 = _mm512_load_si512((const __m512i *)p);
		m_hit = _mm512_cmpeq_epi8_mask(v0, vt);
		m_z   = _mm512_cmpeq_epi8_mask(v0, zero);

		if (((u64)m_hit | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_hit | (u64)m_z));
			if (p[idx] == target) {
				return (c8 *)(p + idx);
			}
			return (c8 *)0;
		}
		p += 64;
	}

	if (p < end) {
		__mmask64 km;
		__m512i   v0;
		__mmask64 m_hit;
		__mmask64 m_z;

		km = avx512bw_str_tail_mask((usz)(end - p));
		v0 = _mm512_maskz_loadu_epi8(km, p);
		m_hit = _mm512_mask_cmpeq_epi8_mask(km, v0, vt);
		m_z   = _mm512_mask_cmpeq_epi8_mask(km, v0, zero);

		if (((u64)m_hit | (u64)m_z) != 0) {
			u32 idx;

			idx = avx512bw_str_ctz64((__mmask64)((u64)m_hit | (u64)m_z));
			if (p[idx] == target) {
				return (c8 *)(p + idx);
			}
			return (c8 *)0;
		}
	}

	return (c8 *)0;
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snrchr(cstr str, int ch, usz max_len)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m512i   vt;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	len = avx512bw_snlen(str, max_len);
	target = (u8)ch;
	if (target == 0) {
		if (len < max_len) {
			return (c8 *)(str + len);
		}
		return (c8 *)0;
	}

	p = (const u8 *)str + len;
	rem = len;
	vt = _mm512_set1_epi8((char)target);

	while (rem >= 64) {
		__mmask64 m;

		p -= 64;
		rem -= 64;
		m = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)p), vt);
		if (m != 0) {
			return (c8 *)(p + avx512bw_str_bsr64(m));
		}
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m;

		p -= rem;
		km = avx512bw_str_tail_mask(rem);
		m = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, p), vt);
		if (m != 0) {
			return (c8 *)(p + avx512bw_str_bsr64(m));
		}
	}

	return (c8 *)0;
}

/*******************************************\
* [AVX512BW] String Implementation (Secure) *
\*******************************************/
static LIBMEM_AVX512BW_FN c8 *
avx512bw_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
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

	slen = avx512bw_snlen(src, src_len);
	n = (slen < dst_len - 1) ? slen : (dst_len - 1);
	avx512bw_str_copy_bytes((u8 *)dst, (const u8 *)src, n);
	dst[n] = '\0';
	return dst;
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz slen;
	usz rem;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0 || src == (cstr)0) {
		return dst;
	}

	dlen = avx512bw_snlen(dst, dst_len);
	if (dlen >= dst_len - 1) {
		return dst;
	}

	rem = (dst_len - 1) - dlen;
	slen = avx512bw_snlen(src, src_len);
	n = (slen < rem) ? slen : rem;
	avx512bw_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, n);
	dst[dlen + n] = '\0';
	return dst;
}

static LIBMEM_AVX512BW_FN int
avx512bw_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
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

	len1 = avx512bw_snlen(s1, s1_len);
	len2 = avx512bw_snlen(s2, s2_len);
	min_len = (len1 < len2) ? len1 : len2;
	cmp = avx512bw_sncmp(s1, s2, min_len);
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

static LIBMEM_AVX512BW_FN int
avx512bw_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;

	if (s1 == (cstr)0 || s2 == (cstr)0) {
		return 0;
	}

	len1 = avx512bw_snlen(s1, s1_len);
	len2 = avx512bw_snlen(s2, s2_len);
	if (len1 != len2) {
		return 0;
	}

	return avx512bw_str_eq_bytes((const u8 *)s1, (const u8 *)s2, len1);
}

static LIBMEM_AVX512BW_FN usz
avx512bw_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	u32       lut[8];
	const u8 *p;
	const u8 *end;
	usz       i;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}
	if (reject == (cstr)0 || reject_len == 0) {
		return avx512bw_snlen(str, str_len);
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

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz idx;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}

	idx = avx512bw_sscspn(str, str_len, accept, accept_len);
	if (idx >= str_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}

	nlen = avx512bw_snlen(needle, needle_len);
	if (nlen == 0) {
		return (c8 *)haystack;
	}

	hlen = avx512bw_snlen(haystack, haystack_len);
	return (c8 *)avx512bw_str_memmem((const u8 *)haystack, hlen,
	                                  (const u8 *)needle, nlen);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_STR_AVX512BW_STR_H */

