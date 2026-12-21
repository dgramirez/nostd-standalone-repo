#ifndef INCLUDE_LIBMEM_STANDALONE_MEM_AVX512BW_MEM_H
#define INCLUDE_LIBMEM_STANDALONE_MEM_AVX512BW_MEM_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 180
* 
* mem (Memory Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (memcpy, memset, etc.) This is the
* AVX-512F Version, So it will be faster than the Scalar, SSE and AVX
* versions. AVX-512BW is still faster (And any future 1024-bit+ features
* that may come out).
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
static const u8 avx512bw_debruijn64[64] = {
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
* [AVX512BW] Memory Prototypes (Normal) *
\***************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_mcpy(void *dst, const void *src, usz len);

static LIBMEM_AVX512BW_FN void *
avx512bw_mmov(void *dst, const void *src, usz len);

static LIBMEM_AVX512BW_FN int
avx512bw_mcmp(const void *b1, const void *b2, usz len);

static LIBMEM_AVX512BW_FN int
avx512bw_meq(const void *b1, const void *b2, usz len);

/***************************************\
* [AVX512BW] Memory Prototypes (Secure) *
\***************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_smcpy(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX512BW_FN void *
avx512bw_smmov(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX512BW_FN int
avx512bw_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len);

static LIBMEM_AVX512BW_FN int
avx512bw_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len);

/***************************************\
* [AVX512BW] Memory Prototypes (Others) *
\***************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_mset(void *dst, int val, usz len);

static LIBMEM_AVX512BW_FN void *
avx512bw_mzro(void *dst, usz len);

static LIBMEM_AVX512BW_FN void *
avx512bw_mchr(const void *src, int val, usz len);

static LIBMEM_AVX512BW_FN void *
avx512bw_mrchr(const void *src, int val, usz len);

static LIBMEM_AVX512BW_FN void *
avx512bw_mmem(const void *haystack, usz hlen, const void *needle, usz nlen);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512BW_HELPER u32
avx512bw_ctz64(__mmask64 x)
{
	u64 v;
	u64 mult;

	v = (u64)x;
	mult = ((u64)0x03F79D71UL << 32) | (u64)0xB4CB0A89UL;
	return (u32)avx512bw_debruijn64[(((v & (0UL - v)) * mult) >> 58) & 0x3FU];
}

static LIBMEM_AVX512BW_HELPER u32
avx512bw_bsr64(__mmask64 x)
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
	return (u32)avx512bw_debruijn64[((v * mult) >> 58) & 0x3FU];
}

static LIBMEM_AVX512BW_HELPER __mmask64
avx512bw_tail_mask(usz rem)
{
	u64 all_ones;

	all_ones = ~((u64)0UL);
	if (rem >= 64) {
		return (__mmask64)all_ones;
	}
	return (__mmask64)(all_ones >> (64U - (unsigned int)rem));
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*******************************************\
* [AVX512BW] Memory Implementation (Normal) *
\*******************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_mcpy(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	s = (const u8 *)src;
	rem = len;

	if (rem >= 64) {
		if (rem >= avx512bw_nt_thresh && rem >= 512) {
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

		km = avx512bw_tail_mask(rem);
		vt = _mm512_maskz_loadu_epi8(km, s);
		_mm512_mask_storeu_epi8(d, km, vt);
	}

	return dst;
}

static LIBMEM_AVX512BW_FN void *
avx512bw_mmov(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	s = (const u8 *)src;

	/* Non-overlapping: safe to delegate to avx512bw_mcpy (including NT streaming) */
	if ((usz)d + len <= (usz)s || (usz)s + len <= (usz)d) {
		return avx512bw_mcpy(dst, src, len);
	}

	/* Overlapping forward copy (dst < src): cached stores only */
	if ((usz)d < (usz)s) {
		rem = len;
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

		while (rem >= 64) {
			_mm512_storeu_si512((__m512i *)d,
			                    _mm512_loadu_si512((const __m512i *)s));
			d += 64;
			s += 64;
			rem -= 64;
		}

		if (rem > 0) {
			__mmask64 km;
			__m512i   vt;

			km = avx512bw_tail_mask(rem);
			vt = _mm512_maskz_loadu_epi8(km, s);
			_mm512_mask_storeu_epi8(d, km, vt);
		}

		return dst;
	}

	/* Overlapping backward copy (dst > src) */
	d += len;
	s += len;
	rem = len;

	while (rem >= 256) {
		__m512i v0;
		__m512i v1;
		__m512i v2;
		__m512i v3;

		d -= 256;
		s -= 256;
		rem -= 256;

		v0 = _mm512_loadu_si512((const __m512i *)(s + 192));
		v1 = _mm512_loadu_si512((const __m512i *)(s + 128));
		v2 = _mm512_loadu_si512((const __m512i *)(s + 64));
		v3 = _mm512_loadu_si512((const __m512i *)(s + 0));

		_mm512_storeu_si512((__m512i *)(d + 192), v0);
		_mm512_storeu_si512((__m512i *)(d + 128), v1);
		_mm512_storeu_si512((__m512i *)(d + 64), v2);
		_mm512_storeu_si512((__m512i *)(d + 0), v3);
	}

	while (rem >= 64) {
		d -= 64;
		s -= 64;
		rem -= 64;
		_mm512_storeu_si512((__m512i *)d,
		                    _mm512_loadu_si512((const __m512i *)s));
	}

	if (rem > 0) {
		__mmask64 km;
		__m512i   vt;

		d -= rem;
		s -= rem;
		km = avx512bw_tail_mask(rem);
		vt = _mm512_maskz_loadu_epi8(km, s);
		_mm512_mask_storeu_epi8(d, km, vt);
	}

	return dst;
}

static LIBMEM_AVX512BW_FN int
avx512bw_mcmp(const void *b1, const void *b2, usz len)
{
	const u8 *p1;
	const u8 *p2;
	usz       rem;

	if (b1 == b2 || len == 0) {
		return 0;
	}

	p1 = (const u8 *)b1;
	p2 = (const u8 *)b2;
	rem = len;

	while (rem >= 256) {
		__mmask64 m0;
		__mmask64 m1;
		__mmask64 m2;
		__mmask64 m3;
		__mmask64 any;

		m0 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 0)),
			_mm512_loadu_si512((const __m512i *)(p2 + 0)));
		m1 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 64)),
			_mm512_loadu_si512((const __m512i *)(p2 + 64)));
		m2 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 128)),
			_mm512_loadu_si512((const __m512i *)(p2 + 128)));
		m3 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 192)),
			_mm512_loadu_si512((const __m512i *)(p2 + 192)));

		any = (__mmask64)((u64)m0 | (u64)m1 | (u64)m2 | (u64)m3);
		if (any != 0) {
			u32 idx;

			if (m0 != 0) {
				idx = avx512bw_ctz64(m0);
				return (int)p1[idx] - (int)p2[idx];
			}
			if (m1 != 0) {
				idx = 64U + avx512bw_ctz64(m1);
				return (int)p1[idx] - (int)p2[idx];
			}
			if (m2 != 0) {
				idx = 128U + avx512bw_ctz64(m2);
				return (int)p1[idx] - (int)p2[idx];
			}
			idx = 192U + avx512bw_ctz64(m3);
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 256;
		p2 += 256;
		rem -= 256;
	}

	while (rem >= 64) {
		__mmask64 m0;

		m0 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)p1),
			_mm512_loadu_si512((const __m512i *)p2));
		if (m0 != 0) {
			u32 idx;

			idx = avx512bw_ctz64(m0);
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 64;
		p2 += 64;
		rem -= 64;
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m0;

		km = avx512bw_tail_mask(rem);
		m0 = _mm512_mask_cmpneq_epi8_mask(
			km,
			_mm512_maskz_loadu_epi8(km, p1),
			_mm512_maskz_loadu_epi8(km, p2));
		if (m0 != 0) {
			u32 idx;

			idx = avx512bw_ctz64(m0);
			return (int)p1[idx] - (int)p2[idx];
		}
	}

	return 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_meq(const void *b1, const void *b2, usz len)
{
	const u8 *p1;
	const u8 *p2;
	usz       rem;

	if (b1 == b2 || len == 0) {
		return 1;
	}

	p1 = (const u8 *)b1;
	p2 = (const u8 *)b2;
	rem = len;

	while (rem >= 256) {
		__mmask64 m0;
		__mmask64 m1;
		__mmask64 m2;
		__mmask64 m3;

		m0 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 0)),
			_mm512_loadu_si512((const __m512i *)(p2 + 0)));
		m1 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 64)),
			_mm512_loadu_si512((const __m512i *)(p2 + 64)));
		m2 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 128)),
			_mm512_loadu_si512((const __m512i *)(p2 + 128)));
		m3 = _mm512_cmpneq_epi8_mask(
			_mm512_loadu_si512((const __m512i *)(p1 + 192)),
			_mm512_loadu_si512((const __m512i *)(p2 + 192)));

		if (((u64)m0 | (u64)m1 | (u64)m2 | (u64)m3) != 0) {
			return 0;
		}

		p1 += 256;
		p2 += 256;
		rem -= 256;
	}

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

		km = avx512bw_tail_mask(rem);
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

/*******************************************\
* [AVX512BW] Memory Implementation (Secure) *
\*******************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_smcpy(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx512bw_mcpy(dst, src, n);
}

static LIBMEM_AVX512BW_FN void *
avx512bw_smmov(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx512bw_mmov(dst, src, n);
}

static LIBMEM_AVX512BW_FN int
avx512bw_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len)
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
	cmp = avx512bw_mcmp(b1, b2, min_len);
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

static LIBMEM_AVX512BW_FN int
avx512bw_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	if (b1 == (const void *)0 || b2 == (const void *)0 || b1_len != b2_len) {
		return 0;
	}

	return avx512bw_meq(b1, b2, b1_len);
}

/*******************************************\
* [AVX512BW] Memory Implementation (Others) *
\*******************************************/
static LIBMEM_AVX512BW_FN void *
avx512bw_mset(void *dst, int val, usz len)
{
	u8      *d;
	usz      rem;
	__m512i  v512;

	if (dst == (void *)0 || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	rem = len;
	v512 = _mm512_set1_epi8((char)(u8)val);

	if (rem >= 64) {
		if (rem >= avx512bw_nt_thresh && rem >= 512) {
			usz mis;

			mis = (usz)d & 63U;
			if (mis != 0) {
				usz lead;

				lead = 64U - mis;
				_mm512_storeu_si512((__m512i *)d, v512);
				d += lead;
				rem -= lead;
			}

			while (rem >= 256) {
				_mm512_stream_si512((__m512i *)(d + 0), v512);
				_mm512_stream_si512((__m512i *)(d + 64), v512);
				_mm512_stream_si512((__m512i *)(d + 128), v512);
				_mm512_stream_si512((__m512i *)(d + 192), v512);
				d += 256;
				rem -= 256;
			}
			_mm_sfence();
		} else {
			while (rem >= 256) {
				_mm512_storeu_si512((__m512i *)(d + 0), v512);
				_mm512_storeu_si512((__m512i *)(d + 64), v512);
				_mm512_storeu_si512((__m512i *)(d + 128), v512);
				_mm512_storeu_si512((__m512i *)(d + 192), v512);
				d += 256;
				rem -= 256;
			}
		}

		while (rem >= 64) {
			_mm512_storeu_si512((__m512i *)d, v512);
			d += 64;
			rem -= 64;
		}
	}

	if (rem > 0) {
		__mmask64 km;

		km = avx512bw_tail_mask(rem);
		_mm512_mask_storeu_epi8(d, km, v512);
	}

	return dst;
}

static LIBMEM_AVX512BW_FN void *
avx512bw_mzro(void *dst, usz len)
{
	return avx512bw_mset(dst, 0, len);
}

static LIBMEM_AVX512BW_FN void *
avx512bw_mchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m512i   vt;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src;
	rem = len;
	target = (u8)val;
	vt = _mm512_set1_epi8((char)target);

	while (rem >= 256) {
		__mmask64 m0;
		__mmask64 m1;
		__mmask64 m2;
		__mmask64 m3;

		m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 0)), vt);
		m1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 64)), vt);
		m2 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 128)), vt);
		m3 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 192)), vt);

		if (((u64)m0 | (u64)m1 | (u64)m2 | (u64)m3) != 0) {
			if (m0 != 0) {
				return (void *)(p + avx512bw_ctz64(m0));
			}
			if (m1 != 0) {
				return (void *)(p + 64U + avx512bw_ctz64(m1));
			}
			if (m2 != 0) {
				return (void *)(p + 128U + avx512bw_ctz64(m2));
			}
			return (void *)(p + 192U + avx512bw_ctz64(m3));
		}

		p += 256;
		rem -= 256;
	}

	while (rem >= 64) {
		__mmask64 m0;

		m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)p), vt);
		if (m0 != 0) {
			return (void *)(p + avx512bw_ctz64(m0));
		}

		p += 64;
		rem -= 64;
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m0;

		km = avx512bw_tail_mask(rem);
		m0 = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, p), vt);
		if (m0 != 0) {
			return (void *)(p + avx512bw_ctz64(m0));
		}
	}

	return (void *)0;
}

static LIBMEM_AVX512BW_FN void *
avx512bw_mrchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m512i   vt;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src + len;
	rem = len;
	target = (u8)val;
	vt = _mm512_set1_epi8((char)target);

	while (rem >= 256) {
		__mmask64 m0;
		__mmask64 m1;
		__mmask64 m2;
		__mmask64 m3;

		p -= 256;
		rem -= 256;

		m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 192)), vt);
		m1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 128)), vt);
		m2 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 64)), vt);
		m3 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)(p + 0)), vt);

		if (((u64)m0 | (u64)m1 | (u64)m2 | (u64)m3) != 0) {
			if (m0 != 0) {
				return (void *)(p + 192U + avx512bw_bsr64(m0));
			}
			if (m1 != 0) {
				return (void *)(p + 128U + avx512bw_bsr64(m1));
			}
			if (m2 != 0) {
				return (void *)(p + 64U + avx512bw_bsr64(m2));
			}
			return (void *)(p + avx512bw_bsr64(m3));
		}
	}

	while (rem >= 64) {
		__mmask64 m0;

		p -= 64;
		rem -= 64;

		m0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const __m512i *)p), vt);
		if (m0 != 0) {
			return (void *)(p + avx512bw_bsr64(m0));
		}
	}

	if (rem > 0) {
		__mmask64 km;
		__mmask64 m0;

		p -= rem;
		km = avx512bw_tail_mask(rem);
		m0 = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, p), vt);
		if (m0 != 0) {
			return (void *)(p + avx512bw_bsr64(m0));
		}
	}

	return (void *)0;
}

static LIBMEM_AVX512BW_FN void *
avx512bw_mmem(const void *haystack, usz hlen, const void *needle, usz nlen)
{
	const u8 *h;
	const u8 *n;
	usz       last;
	usz       scan_len;
	u8        first_c;
	u8        last_c;
	__m512i   vf;
	__m512i   vl;

	if (nlen == 0) {
		return (void *)haystack;
	}
	if (haystack == (const void *)0 || needle == (const void *)0 || hlen < nlen) {
		return (void *)0;
	}

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (nlen == 1) {
		return avx512bw_mchr(h, (int)n[0], hlen);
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

			bit = avx512bw_ctz64((__mmask64)mask);
			if (nlen == 2 || avx512bw_meq(h + bit + 1, n + 1, nlen - 2)) {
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

		km = avx512bw_tail_mask(scan_len);
		mf = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, h), vf);
		ml = _mm512_mask_cmpeq_epi8_mask(
			km, _mm512_maskz_loadu_epi8(km, h + last), vl);
		mask = (u64)mf & (u64)ml;

		while (mask != 0) {
			u32 bit;

			bit = avx512bw_ctz64((__mmask64)mask);
			if (nlen == 2 || avx512bw_meq(h + bit + 1, n + 1, nlen - 2)) {
				return (void *)(h + bit);
			}
			mask &= mask - 1UL;
		}
	}

	return (void *)0;
}

#endif /* INCLUDE_LIBMEM_STANDALONE_MEM_AVX512BW_MEM_H */

