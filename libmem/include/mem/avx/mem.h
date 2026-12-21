#ifndef INCLUDE_LIBMEM_STANDALONE_MEM_AVX_MEM_H
#define INCLUDE_LIBMEM_STANDALONE_MEM_AVX_MEM_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 179
* 
* mem (Memory Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (memcpy, memset, etc.) This is the
* AVX Version, So it will be faster than the scalar and all sse versions
* but slower than AVX2 / AVX512(F/BW)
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
#ifndef LIBMEM_AVX_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX_FN __attribute__((target("avx")))
	#else
		#define LIBMEM_AVX_FN
	#endif
#endif

#ifndef LIBMEM_AVX_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX_HELPER __attribute__((target("avx"), unused))
	#else
		#define LIBMEM_AVX_HELPER
	#endif
#endif

#if LIBMEM_AVX_GCC_VERSION > 0 && LIBMEM_AVX_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

#ifdef LIBMEM_AVX_DISPATCH
	extern usz avx_nt_thresh;
#else
	static usz avx_nt_thresh = (usz)262144U;
#endif

/********************\
* [SSE2] Static Data *
\********************/
static const u8 avx_debruijn16[16] = {
	0, 1, 2, 5, 3, 9, 6, 11,
	15, 4, 8, 10, 14, 7, 13, 12
};

/**********************************\
* [AVX] Memory Prototypes (Normal) *
\**********************************/
static LIBMEM_AVX_FN void *
avx_mcpy(void *dst, const void *src, usz len);

static LIBMEM_AVX_FN void *
avx_mmov(void *dst, const void *src, usz len);

static LIBMEM_AVX_FN int
avx_mcmp(const void *b1, const void *b2, usz len);

static LIBMEM_AVX_FN int
avx_meq(const void *b1, const void *b2, usz len);

/**********************************\
* [AVX] Memory Prototypes (Secure) *
\**********************************/
static LIBMEM_AVX_FN void *
avx_smcpy(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX_FN void *
avx_smmov(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX_FN int
avx_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len);

static LIBMEM_AVX_FN int
avx_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len);

/**********************************\
* [AVX] Memory Prototypes (Others) *
\**********************************/
static LIBMEM_AVX_FN void *
avx_mset(void *dst, int val, usz len);

static LIBMEM_AVX_FN void *
avx_mzro(void *dst, usz len);

static LIBMEM_AVX_FN void *
avx_mchr(const void *src, int val, usz len);

static LIBMEM_AVX_FN void *
avx_mrchr(const void *src, int val, usz len);

static LIBMEM_AVX_FN void *
avx_mmem(const void *haystack, usz hlen, const void *needle, usz nlen);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
static LIBMEM_AVX_HELPER u32
avx_ctz16(u32 x)
{
	x &= 0xFFFFU;
	return (u32)avx_debruijn16[(((x & (0U - x)) * 0x09AFU) >> 12) & 0x0FU];
}

static LIBMEM_AVX_HELPER u32
avx_bsr16(u32 x)
{
	x &= 0xFFFFU;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x ^= x >> 1;
	return (u32)avx_debruijn16[((x * 0x09AFU) >> 12) & 0x0FU];
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/**************************************\
* [AVX] Memory Implementation (Normal) *
\**************************************/
static LIBMEM_AVX_FN void *
avx_mcpy(void *dst, const void *src, usz len)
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

	if (rem >= 32) {
		if (rem >= avx_nt_thresh && rem >= 256) {
			usz mis;

			mis = (usz)d & 31U;
			if (mis != 0) {
				usz lead;

				lead = 32U - mis;
				_mm256_storeu_si256((__m256i *)d,
				                    _mm256_loadu_si256((const __m256i *)s));
				d += lead;
				s += lead;
				rem -= lead;
			}

			while (rem >= 128) {
				__m256i v0;
				__m256i v1;
				__m256i v2;
				__m256i v3;

				v0 = _mm256_loadu_si256((const __m256i *)(s + 0));
				v1 = _mm256_loadu_si256((const __m256i *)(s + 32));
				v2 = _mm256_loadu_si256((const __m256i *)(s + 64));
				v3 = _mm256_loadu_si256((const __m256i *)(s + 96));

				_mm256_stream_si256((__m256i *)(d + 0), v0);
				_mm256_stream_si256((__m256i *)(d + 32), v1);
				_mm256_stream_si256((__m256i *)(d + 64), v2);
				_mm256_stream_si256((__m256i *)(d + 96), v3);

				d += 128;
				s += 128;
				rem -= 128;
			}
			_mm_sfence();
		} else {
			while (rem >= 128) {
				__m256i v0;
				__m256i v1;
				__m256i v2;
				__m256i v3;

				v0 = _mm256_loadu_si256((const __m256i *)(s + 0));
				v1 = _mm256_loadu_si256((const __m256i *)(s + 32));
				v2 = _mm256_loadu_si256((const __m256i *)(s + 64));
				v3 = _mm256_loadu_si256((const __m256i *)(s + 96));

				_mm256_storeu_si256((__m256i *)(d + 0), v0);
				_mm256_storeu_si256((__m256i *)(d + 32), v1);
				_mm256_storeu_si256((__m256i *)(d + 64), v2);
				_mm256_storeu_si256((__m256i *)(d + 96), v3);

				d += 128;
				s += 128;
				rem -= 128;
			}
		}

		while (rem >= 32) {
			_mm256_storeu_si256((__m256i *)d,
			                    _mm256_loadu_si256((const __m256i *)s));
			d += 32;
			s += 32;
			rem -= 32;
		}
	}

	while (rem >= 16) {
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

	return dst;
}

static LIBMEM_AVX_FN void *
avx_mmov(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	s = (const u8 *)src;

	/* Non-overlapping: safe to delegate to avx_mcpy (including NT streaming) */
	if ((usz)d + len <= (usz)s || (usz)s + len <= (usz)d) {
		return avx_mcpy(dst, src, len);
	}

	/* Overlapping forward copy (dst < src): cached stores only */
	if ((usz)d < (usz)s) {
		rem = len;
		while (rem >= 128) {
			__m256i v0;
			__m256i v1;
			__m256i v2;
			__m256i v3;

			v0 = _mm256_loadu_si256((const __m256i *)(s + 0));
			v1 = _mm256_loadu_si256((const __m256i *)(s + 32));
			v2 = _mm256_loadu_si256((const __m256i *)(s + 64));
			v3 = _mm256_loadu_si256((const __m256i *)(s + 96));

			_mm256_storeu_si256((__m256i *)(d + 0), v0);
			_mm256_storeu_si256((__m256i *)(d + 32), v1);
			_mm256_storeu_si256((__m256i *)(d + 64), v2);
			_mm256_storeu_si256((__m256i *)(d + 96), v3);

			d += 128;
			s += 128;
			rem -= 128;
		}

		while (rem >= 32) {
			_mm256_storeu_si256((__m256i *)d,
			                    _mm256_loadu_si256((const __m256i *)s));
			d += 32;
			s += 32;
			rem -= 32;
		}

		while (rem >= 16) {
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

		return dst;
	}

	/* Overlapping backward copy (dst > src) */
	d += len;
	s += len;
	rem = len;

	while (rem >= 128) {
		__m256i v0;
		__m256i v1;
		__m256i v2;
		__m256i v3;

		d -= 128;
		s -= 128;
		rem -= 128;

		v0 = _mm256_loadu_si256((const __m256i *)(s + 96));
		v1 = _mm256_loadu_si256((const __m256i *)(s + 64));
		v2 = _mm256_loadu_si256((const __m256i *)(s + 32));
		v3 = _mm256_loadu_si256((const __m256i *)(s + 0));

		_mm256_storeu_si256((__m256i *)(d + 96), v0);
		_mm256_storeu_si256((__m256i *)(d + 64), v1);
		_mm256_storeu_si256((__m256i *)(d + 32), v2);
		_mm256_storeu_si256((__m256i *)(d + 0), v3);
	}

	while (rem >= 32) {
		d -= 32;
		s -= 32;
		rem -= 32;
		_mm256_storeu_si256((__m256i *)d,
		                    _mm256_loadu_si256((const __m256i *)s));
	}

	while (rem >= 16) {
		d -= 16;
		s -= 16;
		rem -= 16;
		_mm_storeu_si128((__m128i *)d,
		                 _mm_loadu_si128((const __m128i *)s));
	}

	while (rem > 0) {
		d--;
		s--;
		rem--;
		*d = *s;
	}

	return dst;
}

static LIBMEM_AVX_FN int
avx_mcmp(const void *b1, const void *b2, usz len)
{
	const u8     *p1;
	const u8     *p2;
	usz           rem;
	const __m128i all_ones = _mm_set1_epi32(-1);

	if (b1 == b2 || len == 0) {
		return 0;
	}

	p1 = (const u8 *)b1;
	p2 = (const u8 *)b2;
	rem = len;

	while (rem >= 64) {
		__m128i      v0;
		__m128i      v1;
		__m128i      v2;
		__m128i      v3;
		__m128i      c0;
		__m128i      c1;
		__m128i      c2;
		__m128i      c3;
		__m128i      all;
		unsigned int mask;

		v0 = _mm_loadu_si128((const __m128i *)(p1 + 0));
		v1 = _mm_loadu_si128((const __m128i *)(p1 + 16));
		v2 = _mm_loadu_si128((const __m128i *)(p1 + 32));
		v3 = _mm_loadu_si128((const __m128i *)(p1 + 48));

		c0 = _mm_cmpeq_epi8(v0, _mm_loadu_si128((const __m128i *)(p2 + 0)));
		c1 = _mm_cmpeq_epi8(v1, _mm_loadu_si128((const __m128i *)(p2 + 16)));
		c2 = _mm_cmpeq_epi8(v2, _mm_loadu_si128((const __m128i *)(p2 + 32)));
		c3 = _mm_cmpeq_epi8(v3, _mm_loadu_si128((const __m128i *)(p2 + 48)));

		all = _mm_and_si128(_mm_and_si128(c0, c1), _mm_and_si128(c2, c3));
		mask = (unsigned int)_mm_movemask_epi8(all);
		if (mask != 0xFFFFU) {
			unsigned int m;

			m = (unsigned int)_mm_movemask_epi8(_mm_xor_si128(c0, all_ones));
			if (m != 0) {
				u32 idx;

				idx = avx_ctz16(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = (unsigned int)_mm_movemask_epi8(_mm_xor_si128(c1, all_ones));
			if (m != 0) {
				u32 idx;

				idx = 16U + avx_ctz16(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = (unsigned int)_mm_movemask_epi8(_mm_xor_si128(c2, all_ones));
			if (m != 0) {
				u32 idx;

				idx = 32U + avx_ctz16(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = (unsigned int)_mm_movemask_epi8(_mm_xor_si128(c3, all_ones));
			{
				u32 idx;

				idx = 48U + avx_ctz16(m);
				return (int)p1[idx] - (int)p2[idx];
			}
		}

		p1 += 64;
		p2 += 64;
		rem -= 64;
	}

	while (rem >= 16) {
		__m128i      v0;
		__m128i      c0;
		unsigned int mask;

		v0 = _mm_loadu_si128((const __m128i *)p1);
		c0 = _mm_cmpeq_epi8(v0, _mm_loadu_si128((const __m128i *)p2));
		mask = (unsigned int)_mm_movemask_epi8(c0);
		if (mask != 0xFFFFU) {
			u32 idx;

			idx = avx_ctz16(mask ^ 0xFFFFU);
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 16;
		p2 += 16;
		rem -= 16;
	}

	while (rem > 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		p1++;
		p2++;
		rem--;
	}

	return 0;
}

static LIBMEM_AVX_FN int
avx_meq(const void *b1, const void *b2, usz len)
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

	while (rem >= 64) {
		__m128i c0;
		__m128i c1;
		__m128i c2;
		__m128i c3;
		__m128i all;

		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p1 + 0)),
		                    _mm_loadu_si128((const __m128i *)(p2 + 0)));
		c1 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p1 + 16)),
		                    _mm_loadu_si128((const __m128i *)(p2 + 16)));
		c2 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p1 + 32)),
		                    _mm_loadu_si128((const __m128i *)(p2 + 32)));
		c3 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p1 + 48)),
		                    _mm_loadu_si128((const __m128i *)(p2 + 48)));

		all = _mm_and_si128(_mm_and_si128(c0, c1), _mm_and_si128(c2, c3));
		if ((unsigned int)_mm_movemask_epi8(all) != 0xFFFFU) {
			return 0;
		}

		p1 += 64;
		p2 += 64;
		rem -= 64;
	}

	while (rem >= 16) {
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

/**************************************\
* [AVX] Memory Implementation (Secure) *
\**************************************/
static LIBMEM_AVX_FN void *
avx_smcpy(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx_mcpy(dst, src, n);
}

static LIBMEM_AVX_FN void *
avx_smmov(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx_mmov(dst, src, n);
}

static LIBMEM_AVX_FN int
avx_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len)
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
	cmp = avx_mcmp(b1, b2, min_len);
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

static LIBMEM_AVX_FN int
avx_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	if (b1 == (const void *)0 || b2 == (const void *)0 || b1_len != b2_len) {
		return 0;
	}

	return avx_meq(b1, b2, b1_len);
}

/**************************************\
* [AVX] Memory Implementation (Others) *
\**************************************/
static LIBMEM_AVX_FN void *
avx_mset(void *dst, int val, usz len)
{
	u8      *d;
	usz      rem;
	__m256i  v256;
	__m128i  v128;

	if (dst == (void *)0 || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	rem = len;

	if (rem >= 32) {
		v256 = _mm256_set1_epi8((char)(u8)val);

		if (rem >= avx_nt_thresh && rem >= 256) {
			usz mis;

			mis = (usz)d & 31U;
			if (mis != 0) {
				usz lead;

				lead = 32U - mis;
				_mm256_storeu_si256((__m256i *)d, v256);
				d += lead;
				rem -= lead;
			}

			while (rem >= 128) {
				_mm256_stream_si256((__m256i *)(d + 0), v256);
				_mm256_stream_si256((__m256i *)(d + 32), v256);
				_mm256_stream_si256((__m256i *)(d + 64), v256);
				_mm256_stream_si256((__m256i *)(d + 96), v256);
				d += 128;
				rem -= 128;
			}
			_mm_sfence();
		} else {
			while (rem >= 128) {
				_mm256_storeu_si256((__m256i *)(d + 0), v256);
				_mm256_storeu_si256((__m256i *)(d + 32), v256);
				_mm256_storeu_si256((__m256i *)(d + 64), v256);
				_mm256_storeu_si256((__m256i *)(d + 96), v256);
				d += 128;
				rem -= 128;
			}
		}

		while (rem >= 32) {
			_mm256_storeu_si256((__m256i *)d, v256);
			d += 32;
			rem -= 32;
		}
	}

	if (rem >= 16) {
		v128 = _mm_set1_epi8((char)(u8)val);
		_mm_storeu_si128((__m128i *)d, v128);
		d += 16;
		rem -= 16;
	}

	while (rem > 0) {
		*d++ = (u8)val;
		rem--;
	}

	return dst;
}

static LIBMEM_AVX_FN void *
avx_mzro(void *dst, usz len)
{
	return avx_mset(dst, 0, len);
}

static LIBMEM_AVX_FN void *
avx_mchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m128i   vt;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src;
	rem = len;
	target = (u8)val;

	if (rem >= 16) {
		vt = _mm_set1_epi8((char)target);

		while (rem >= 64) {
			__m128i      c0;
			__m128i      c1;
			__m128i      c2;
			__m128i      c3;
			__m128i      any;
			unsigned int mask;

			c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 0)), vt);
			c1 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 16)), vt);
			c2 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 32)), vt);
			c3 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 48)), vt);

			any = _mm_or_si128(_mm_or_si128(c0, c1), _mm_or_si128(c2, c3));
			mask = (unsigned int)_mm_movemask_epi8(any);
			if (mask != 0) {
				unsigned int m;

				m = (unsigned int)_mm_movemask_epi8(c0);
				if (m != 0) {
					return (void *)(p + avx_ctz16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c1);
				if (m != 0) {
					return (void *)(p + 16U + avx_ctz16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c2);
				if (m != 0) {
					return (void *)(p + 32U + avx_ctz16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c3);
				return (void *)(p + 48U + avx_ctz16(m));
			}

			p += 64;
			rem -= 64;
		}

		while (rem >= 16) {
			__m128i      c0;
			unsigned int m;

			c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt);
			m = (unsigned int)_mm_movemask_epi8(c0);
			if (m != 0) {
				return (void *)(p + avx_ctz16(m));
			}

			p += 16;
			rem -= 16;
		}
	}

	while (rem > 0) {
		if (*p == target) {
			return (void *)p;
		}
		p++;
		rem--;
	}

	return (void *)0;
}

static LIBMEM_AVX_FN void *
avx_mrchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m128i   vt;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src + len;
	rem = len;
	target = (u8)val;

	if (rem >= 16) {
		vt = _mm_set1_epi8((char)target);

		while (rem >= 64) {
			__m128i      c0;
			__m128i      c1;
			__m128i      c2;
			__m128i      c3;
			__m128i      any;
			unsigned int mask;

			p -= 64;
			rem -= 64;

			c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 48)), vt);
			c1 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 32)), vt);
			c2 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 16)), vt);
			c3 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(p + 0)), vt);

			any = _mm_or_si128(_mm_or_si128(c0, c1), _mm_or_si128(c2, c3));
			mask = (unsigned int)_mm_movemask_epi8(any);
			if (mask != 0) {
				unsigned int m;

				m = (unsigned int)_mm_movemask_epi8(c0);
				if (m != 0) {
					return (void *)(p + 48U + avx_bsr16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c1);
				if (m != 0) {
					return (void *)(p + 32U + avx_bsr16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c2);
				if (m != 0) {
					return (void *)(p + 16U + avx_bsr16(m));
				}
				m = (unsigned int)_mm_movemask_epi8(c3);
				return (void *)(p + avx_bsr16(m));
			}
		}

		while (rem >= 16) {
			__m128i      c0;
			unsigned int m;

			p -= 16;
			rem -= 16;

			c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt);
			m = (unsigned int)_mm_movemask_epi8(c0);
			if (m != 0) {
				return (void *)(p + avx_bsr16(m));
			}
		}
	}

	while (rem > 0) {
		p--;
		rem--;
		if (*p == target) {
			return (void *)p;
		}
	}

	return (void *)0;
}

static LIBMEM_AVX_FN void *
avx_mmem(const void *haystack, usz hlen, const void *needle, usz nlen)
{
	const u8 *h;
	const u8 *n;
	usz       last;
	usz       scan_len;
	u8        first_c;
	u8        last_c;
	__m128i   vf;
	__m128i   vl;

	if (nlen == 0) {
		return (void *)haystack;
	}
	if (haystack == (const void *)0 || needle == (const void *)0 || hlen < nlen) {
		return (void *)0;
	}

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (nlen == 1) {
		return avx_mchr(h, (int)n[0], hlen);
	}

	last = nlen - 1;
	scan_len = hlen - last;
	first_c = n[0];
	last_c = n[last];

	if (scan_len >= 16) {
		vf = _mm_set1_epi8((char)first_c);
		vl = _mm_set1_epi8((char)last_c);

		while (scan_len >= 16) {
			__m128i      eq_f;
			__m128i      eq_l;
			unsigned int mask;

			eq_f = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)h), vf);
			eq_l = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)(h + last)), vl);
			mask = (unsigned int)_mm_movemask_epi8(_mm_and_si128(eq_f, eq_l));

			while (mask != 0) {
				u32 bit;

				bit = avx_ctz16(mask);
				if (nlen == 2 || avx_meq(h + bit + 1, n + 1, nlen - 2)) {
					return (void *)(h + bit);
				}
				mask &= mask - 1U;
			}

			h += 16;
			scan_len -= 16;
		}
	}

	while (scan_len > 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || avx_meq(h + 1, n + 1, nlen - 2)) {
				return (void *)h;
			}
		}
		h++;
		scan_len--;
	}

	return (void *)0;
}

#endif /* INCLUDE_LIBMEM_STANDALONE_MEM_AVX_MEM_H */

