#ifndef INCLUDE_LIBMEM_STANDALONE_MEM_AVX512F_MEM_H
#define INCLUDE_LIBMEM_STANDALONE_MEM_AVX512F_MEM_H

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
static const u8 avx512f_debruijn32[32] = {
	0, 1, 28, 2, 29, 14, 24, 3,
	30, 22, 20, 15, 25, 17, 4, 8,
	31, 27, 13, 23, 21, 19, 16, 7,
	26, 12, 18, 6, 11, 5, 10, 9
};

/**************************************\
* [AVX512F] Memory Prototypes (Normal) *
\**************************************/
static LIBMEM_AVX512F_FN void *
avx512f_mcpy(void *dst, const void *src, usz len);

static LIBMEM_AVX512F_FN void *
avx512f_mmov(void *dst, const void *src, usz len);

static LIBMEM_AVX512F_FN int
avx512f_mcmp(const void *b1, const void *b2, usz len);

static LIBMEM_AVX512F_FN int
avx512f_meq(const void *b1, const void *b2, usz len);

/**************************************\
* [AVX512F] Memory Prototypes (Secure) *
\**************************************/
static LIBMEM_AVX512F_FN void *
avx512f_smcpy(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX512F_FN void *
avx512f_smmov(void *dst, usz dst_len, const void *src, usz src_len);

static LIBMEM_AVX512F_FN int
avx512f_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len);

static LIBMEM_AVX512F_FN int
avx512f_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len);

/**************************************\
* [AVX512F] Memory Prototypes (Others) *
\**************************************/


static LIBMEM_AVX512F_FN void *
avx512f_mset(void *dst, int val, usz len);

static LIBMEM_AVX512F_FN void *
avx512f_mzro(void *dst, usz len);

static LIBMEM_AVX512F_FN void *
avx512f_mchr(const void *src, int val, usz len);

static LIBMEM_AVX512F_FN void *
avx512f_mrchr(const void *src, int val, usz len);

static LIBMEM_AVX512F_FN void *
avx512f_mmem(const void *haystack, usz hlen, const void *needle, usz nlen);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512F_HELPER u32
avx512f_ctz32(u32 x)
{
	return (u32)avx512f_debruijn32[(((x & (0U - x)) * 0x077CB531U) >> 27) & 0x1FU];
}

static LIBMEM_AVX512F_HELPER u32
avx512f_bsr32(u32 x)
{
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	x ^= x >> 1;
	return (u32)avx512f_debruijn32[((x * 0x077CB531U) >> 27) & 0x1FU];
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/******************************************\
* [AVX512F] Memory Implementation (Normal) *
\******************************************/
static LIBMEM_AVX512F_FN void *
avx512f_mcpy(void *dst, const void *src, usz len)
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
		if (rem >= avx512f_nt_thresh && rem >= 512) {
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

	return dst;
}

static LIBMEM_AVX512F_FN void *
avx512f_mmov(void *dst, const void *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	s = (const u8 *)src;

	/* Non-overlapping: safe to delegate to avx512f_mcpy (including NT streaming) */
	if ((usz)d + len <= (usz)s || (usz)s + len <= (usz)d) {
		return avx512f_mcpy(dst, src, len);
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

	if (rem >= 32) {
		d -= 32;
		s -= 32;
		rem -= 32;
		_mm256_storeu_si256((__m256i *)d,
		                    _mm256_loadu_si256((const __m256i *)s));
	}

	if (rem >= 16) {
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

static LIBMEM_AVX512F_FN int
avx512f_mcmp(const void *b1, const void *b2, usz len)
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

	while (rem >= 128) {
		__m256i c0;
		__m256i c1;
		__m256i c2;
		__m256i c3;
		__m256i all;
		u32     mask;

		c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 0)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 0)));
		c1 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 32)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 32)));
		c2 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 64)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 64)));
		c3 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 96)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 96)));

		all = _mm256_and_si256(_mm256_and_si256(c0, c1),
		                       _mm256_and_si256(c2, c3));
		mask = (u32)_mm256_movemask_epi8(all);
		if (mask != 0xFFFFFFFFU) {
			u32 m;

			m = ~(u32)_mm256_movemask_epi8(c0);
			if (m != 0) {
				u32 idx;

				idx = avx512f_ctz32(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = ~(u32)_mm256_movemask_epi8(c1);
			if (m != 0) {
				u32 idx;

				idx = 32U + avx512f_ctz32(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = ~(u32)_mm256_movemask_epi8(c2);
			if (m != 0) {
				u32 idx;

				idx = 64U + avx512f_ctz32(m);
				return (int)p1[idx] - (int)p2[idx];
			}
			m = ~(u32)_mm256_movemask_epi8(c3);
			{
				u32 idx;

				idx = 96U + avx512f_ctz32(m);
				return (int)p1[idx] - (int)p2[idx];
			}
		}

		p1 += 128;
		p2 += 128;
		rem -= 128;
	}

	while (rem >= 32) {
		__m256i c0;
		u32     mask;

		c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p1),
		                       _mm256_loadu_si256((const __m256i *)p2));
		mask = (u32)_mm256_movemask_epi8(c0);
		if (mask != 0xFFFFFFFFU) {
			u32 idx;

			idx = avx512f_ctz32(~mask);
			return (int)p1[idx] - (int)p2[idx];
		}

		p1 += 32;
		p2 += 32;
		rem -= 32;
	}

	if (rem >= 16) {
		__m128i      c0;
		unsigned int mask;

		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p1),
		                    _mm_loadu_si128((const __m128i *)p2));
		mask = (unsigned int)_mm_movemask_epi8(c0);
		if (mask != 0xFFFFU) {
			u32 idx;

			idx = avx512f_ctz32((u32)(mask ^ 0xFFFFU));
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

static LIBMEM_AVX512F_FN int
avx512f_meq(const void *b1, const void *b2, usz len)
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

	while (rem >= 128) {
		__m256i c0;
		__m256i c1;
		__m256i c2;
		__m256i c3;
		__m256i all;

		c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 0)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 0)));
		c1 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 32)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 32)));
		c2 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 64)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 64)));
		c3 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p1 + 96)),
		                       _mm256_loadu_si256((const __m256i *)(p2 + 96)));

		all = _mm256_and_si256(_mm256_and_si256(c0, c1),
		                       _mm256_and_si256(c2, c3));
		if ((u32)_mm256_movemask_epi8(all) != 0xFFFFFFFFU) {
			return 0;
		}

		p1 += 128;
		p2 += 128;
		rem -= 128;
	}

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

/******************************************\
* [AVX512F] Memory Implementation (Secure) *
\******************************************/
static LIBMEM_AVX512F_FN void *
avx512f_smcpy(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx512f_mcpy(dst, src, n);
}

static LIBMEM_AVX512F_FN void *
avx512f_smmov(void *dst, usz dst_len, const void *src, usz src_len)
{
	usz n;

	if (dst == (void *)0 || src == (const void *)0 || dst_len == 0 || src_len == 0) {
		return dst;
	}

	n = (dst_len < src_len) ? dst_len : src_len;
	return avx512f_mmov(dst, src, n);
}

static LIBMEM_AVX512F_FN int
avx512f_smcmp(const void *b1, usz b1_len, const void *b2, usz b2_len)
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
	cmp = avx512f_mcmp(b1, b2, min_len);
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

static LIBMEM_AVX512F_FN int
avx512f_smeq(const void *b1, usz b1_len, const void *b2, usz b2_len)
{
	if (b1 == (const void *)0 || b2 == (const void *)0 || b1_len != b2_len) {
		return 0;
	}

	return avx512f_meq(b1, b2, b1_len);
}

/******************************************\
* [AVX512F] Memory Implementation (Others) *
\******************************************/
static LIBMEM_AVX512F_FN void *
avx512f_mset(void *dst, int val, usz len)
{
	u8      *d;
	usz      rem;
	u32      rep32;
	__m512i  v512;

	if (dst == (void *)0 || len == 0) {
		return dst;
	}

	d = (u8 *)dst;
	rem = len;

	if (rem >= 64) {
		rep32 = (u32)(u8)val * 0x01010101U;
		v512 = _mm512_set1_epi32((int)rep32);

		if (rem >= avx512f_nt_thresh && rem >= 512) {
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

	if (rem >= 32) {
		_mm256_storeu_si256((__m256i *)d,
		                    _mm256_set1_epi8((char)(u8)val));
		d += 32;
		rem -= 32;
	}

	if (rem >= 16) {
		_mm_storeu_si128((__m128i *)d,
		                 _mm_set1_epi8((char)(u8)val));
		d += 16;
		rem -= 16;
	}

	while (rem > 0) {
		*d++ = (u8)val;
		rem--;
	}

	return dst;
}

static LIBMEM_AVX512F_FN void *
avx512f_mzro(void *dst, usz len)
{
	return avx512f_mset(dst, 0, len);
}

static LIBMEM_AVX512F_FN void *
avx512f_mchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m256i   vt256;
	__m128i   vt128;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src;
	rem = len;
	target = (u8)val;

	if (rem >= 32) {
		vt256 = _mm256_set1_epi8((char)target);

		while (rem >= 128) {
			__m256i c0;
			__m256i c1;
			__m256i c2;
			__m256i c3;
			__m256i any;
			u32     mask;

			c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 0)), vt256);
			c1 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 32)), vt256);
			c2 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 64)), vt256);
			c3 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 96)), vt256);

			any = _mm256_or_si256(_mm256_or_si256(c0, c1),
			                      _mm256_or_si256(c2, c3));
			mask = (u32)_mm256_movemask_epi8(any);
			if (mask != 0) {
				u32 m;

				m = (u32)_mm256_movemask_epi8(c0);
				if (m != 0) {
					return (void *)(p + avx512f_ctz32(m));
				}
				m = (u32)_mm256_movemask_epi8(c1);
				if (m != 0) {
					return (void *)(p + 32U + avx512f_ctz32(m));
				}
				m = (u32)_mm256_movemask_epi8(c2);
				if (m != 0) {
					return (void *)(p + 64U + avx512f_ctz32(m));
				}
				m = (u32)_mm256_movemask_epi8(c3);
				return (void *)(p + 96U + avx512f_ctz32(m));
			}

			p += 128;
			rem -= 128;
		}

		while (rem >= 32) {
			__m256i c0;
			u32     m;

			c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p), vt256);
			m = (u32)_mm256_movemask_epi8(c0);
			if (m != 0) {
				return (void *)(p + avx512f_ctz32(m));
			}

			p += 32;
			rem -= 32;
		}
	}

	if (rem >= 16) {
		__m128i      c0;
		unsigned int m;

		vt128 = _mm_set1_epi8((char)target);
		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt128);
		m = (unsigned int)_mm_movemask_epi8(c0);
		if (m != 0) {
			return (void *)(p + avx512f_ctz32((u32)m));
		}

		p += 16;
		rem -= 16;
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

static LIBMEM_AVX512F_FN void *
avx512f_mrchr(const void *src, int val, usz len)
{
	const u8 *p;
	usz       rem;
	u8        target;
	__m256i   vt256;
	__m128i   vt128;

	if (src == (const void *)0 || len == 0) {
		return (void *)0;
	}

	p = (const u8 *)src + len;
	rem = len;
	target = (u8)val;

	if (rem >= 32) {
		vt256 = _mm256_set1_epi8((char)target);

		while (rem >= 128) {
			__m256i c0;
			__m256i c1;
			__m256i c2;
			__m256i c3;
			__m256i any;
			u32     mask;

			p -= 128;
			rem -= 128;

			c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 96)), vt256);
			c1 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 64)), vt256);
			c2 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 32)), vt256);
			c3 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)(p + 0)), vt256);

			any = _mm256_or_si256(_mm256_or_si256(c0, c1),
			                      _mm256_or_si256(c2, c3));
			mask = (u32)_mm256_movemask_epi8(any);
			if (mask != 0) {
				u32 m;

				m = (u32)_mm256_movemask_epi8(c0);
				if (m != 0) {
					return (void *)(p + 96U + avx512f_bsr32(m));
				}
				m = (u32)_mm256_movemask_epi8(c1);
				if (m != 0) {
					return (void *)(p + 64U + avx512f_bsr32(m));
				}
				m = (u32)_mm256_movemask_epi8(c2);
				if (m != 0) {
					return (void *)(p + 32U + avx512f_bsr32(m));
				}
				m = (u32)_mm256_movemask_epi8(c3);
				return (void *)(p + avx512f_bsr32(m));
			}
		}

		while (rem >= 32) {
			__m256i c0;
			u32     m;

			p -= 32;
			rem -= 32;

			c0 = _mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i *)p), vt256);
			m = (u32)_mm256_movemask_epi8(c0);
			if (m != 0) {
				return (void *)(p + avx512f_bsr32(m));
			}
		}
	}

	if (rem >= 16) {
		__m128i      c0;
		unsigned int m;

		p -= 16;
		rem -= 16;

		vt128 = _mm_set1_epi8((char)target);
		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt128);
		m = (unsigned int)_mm_movemask_epi8(c0);
		if (m != 0) {
			return (void *)(p + avx512f_bsr32((u32)m));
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

static LIBMEM_AVX512F_FN void *
avx512f_mmem(const void *haystack, usz hlen, const void *needle, usz nlen)
{
	const u8 *h;
	const u8 *n;
	usz       last;
	usz       scan_len;
	u8        first_c;
	u8        last_c;

	if (nlen == 0) {
		return (void *)haystack;
	}
	if (haystack == (const void *)0 || needle == (const void *)0 || hlen < nlen) {
		return (void *)0;
	}

	h = (const u8 *)haystack;
	n = (const u8 *)needle;

	if (nlen == 1) {
		return avx512f_mchr(h, (int)n[0], hlen);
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

				bit = avx512f_ctz32(mask);
				if (nlen == 2 || avx512f_meq(h + bit + 1, n + 1, nlen - 2)) {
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

			bit = avx512f_ctz32((u32)mask);
			if (nlen == 2 || avx512f_meq(h + bit + 1, n + 1, nlen - 2)) {
				return (void *)(h + bit);
			}
			mask &= mask - 1U;
		}

		h += 16;
		scan_len -= 16;
	}

	while (scan_len > 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || avx512f_meq(h + 1, n + 1, nlen - 2)) {
				return (void *)h;
			}
		}
		h++;
		scan_len--;
	}

	return (void *)0;
}

#endif /* INCLUDE_LIBMEM_STANDALONE_MEM_AVX512F_MEM_H */

