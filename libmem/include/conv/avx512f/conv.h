#ifndef LIBMEM_STANDALONE_INCLUDE_CONV_AVX512F_CONV_H
#define LIBMEM_STANDALONE_INCLUDE_CONV_AVX512F_CONV_H

/************************************************************************\
* For The Data Structures:     Goto Line 179
* For The Function Prototypes: Goto Line 233
*
* conv (String Conversion Functions) is a set of functions that can replace
* the C Standard Library versions of the type conversions (itoa, atoi, etc.)
* This library does both type to string and string to type, and it does all
* the basic types from 1 byte (u8 / char) to 8-bytes (u64/i64). This is the
* SSE4.2 Version, so its faster than the Scalar and SSE2 but slower than all
* the other CPU feature sets (AVX, AVX512, etc.)
*
* This file has these designs in mind:
*    - usage should not be complex to use.
*    - should be completely standalone with no external dependencies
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

#ifndef TSTD_U8_MAX
	#define TSTD_U8_MAX  ((u8)0xFFU)
#endif
#ifndef TSTD_I8_MAX
	#define TSTD_I8_MAX  ((i8)0x7F)
#endif
#ifndef TSTD_I8_MIN
	#define TSTD_I8_MIN  ((i8)(-0x7F - 1))
#endif
#ifndef TSTD_U16_MAX
	#define TSTD_U16_MAX ((u16)0xFFFFU)
#endif
#ifndef TSTD_I16_MAX
	#define TSTD_I16_MAX ((i16)0x7FFF)
#endif
#ifndef TSTD_I16_MIN
	#define TSTD_I16_MIN ((i16)(-0x7FFF - 1))
#endif
#ifndef TSTD_U32_MAX
	#define TSTD_U32_MAX ((u32)0xFFFFFFFFUL)
#endif
#ifndef TSTD_I32_MAX
	#define TSTD_I32_MAX ((i32)0x7FFFFFFFL)
#endif
#ifndef TSTD_I32_MIN
	#define TSTD_I32_MIN ((i32)(-0x7FFFFFFFL - 1L))
#endif
#ifndef TSTD_U64_MAX
	#define TSTD_U64_MAX (~((u64)0UL))
#endif
#ifndef TSTD_I64_MAX
	#define TSTD_I64_MAX ((i64)(TSTD_U64_MAX >> 1))
#endif
#ifndef TSTD_I64_MIN
	#define TSTD_I64_MIN ((i64)(-TSTD_I64_MAX - 1))
#endif

/********************************\
* [Scalar] Static Data & Defines *
\********************************/
/* Maps ASCII byte -> digit value 0..35, or 0xFF if invalid */
static const u8 avx512f_conv_digit_val[256] = {
	/* 0x00 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0x10 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0x20 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0x30 */   0,  1,  2,  3,  4,  5,  6,  7,   8,  9,255,255,255,255,255,255,
	/* 0x40 */ 255, 10, 11, 12, 13, 14, 15, 16,  17, 18, 19, 20, 21, 22, 23, 24,
	/* 0x50 */  25, 26, 27, 28, 29, 30, 31, 32,  33, 34, 35,255,255,255,255,255,
	/* 0x60 */ 255, 10, 11, 12, 13, 14, 15, 16,  17, 18, 19, 20, 21, 22, 23, 24,
	/* 0x70 */  25, 26, 27, 28, 29, 30, 31, 32,  33, 34, 35,255,255,255,255,255,
	/* 0x80 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0x90 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xA0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xB0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xC0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xD0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xE0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255,
	/* 0xF0 */ 255,255,255,255,255,255,255,255, 255,255,255,255,255,255,255,255
};

static const c8 avx512f_conv_dec_pairs[200] = {
	'0','0','0','1','0','2','0','3','0','4','0','5','0','6','0','7','0','8','0','9',
	'1','0','1','1','1','2','1','3','1','4','1','5','1','6','1','7','1','8','1','9',
	'2','0','2','1','2','2','2','3','2','4','2','5','2','6','2','7','2','8','2','9',
	'3','0','3','1','3','2','3','3','3','4','3','5','3','6','3','7','3','8','3','9',
	'4','0','4','1','4','2','4','3','4','4','4','5','4','6','4','7','4','8','4','9',
	'5','0','5','1','5','2','5','3','5','4','5','5','5','6','5','7','5','8','5','9',
	'6','0','6','1','6','2','6','3','6','4','6','5','6','6','6','7','6','8','6','9',
	'7','0','7','1','7','2','7','3','7','4','7','5','7','6','7','7','7','8','7','9',
	'8','0','8','1','8','2','8','3','8','4','8','5','8','6','8','7','8','8','8','9',
	'9','0','9','1','9','2','9','3','9','4','9','5','9','6','9','7','9','8','9','9'
};

static const c8 avx512f_conv_digits_36[36] = {
	'0','1','2','3','4','5','6','7','8','9',
	'a','b','c','d','e','f','g','h','i','j',
	'k','l','m','n','o','p','q','r','s','t',
	'u','v','w','x','y','z'
};

static const f64 avx512f_conv_pow10_pos[23] = {
	1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,
	1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
	1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
};

static const f32 avx512f_conv_pow10_pos_f32[11] = {
	1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f,
	1e6f, 1e7f, 1e8f, 1e9f, 1e10f
};

static const u8 avx512f_conv_debruijn32[32] = {
	0, 1, 28, 2, 29, 14, 24, 3,
	30, 22, 20, 15, 25, 17, 4, 8,
	31, 27, 13, 23, 21, 19, 16, 7,
	26, 12, 18, 6, 11, 5, 10, 9
};

/**********************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Normal) *
\**********************************************************/
static LIBMEM_AVX512F_FN u64
avx512f_sto_u64(cstr str, int base);

static LIBMEM_AVX512F_FN i64
avx512f_sto_i64(cstr str, int base);

static LIBMEM_AVX512F_FN f64
avx512f_sto_f64(cstr str);

static LIBMEM_AVX512F_FN f32
avx512f_sto_f32(cstr str);

/***********************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Counted) *
\***********************************************************/
static LIBMEM_AVX512F_FN u64
avx512f_snto_u64(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN i64
avx512f_snto_i64(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN f64
avx512f_snto_f64(cstr str, usz max_len);

static LIBMEM_AVX512F_FN f32
avx512f_snto_f32(cstr str, usz max_len);

/**********************************************************\
* [AVX512F] Convert from Type to Ascii Prototypes (Normal) *
\**********************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u64_tos(c8 *out, u64 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_i64_tos(c8 *out, i64 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_f64_tos(c8 *out, f64 value, int precision);

static LIBMEM_AVX512F_FN c8 *
avx512f_f32_tos(c8 *out, f32 value, int precision);

/***********************************************************\
* [AVX512F] Convert from Type to Ascii Prototypes (Counted) *
\***********************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u64_tosn(c8 *out, u64 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_i64_tosn(c8 *out, i64 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_f64_tosn(c8 *out, f64 value, int precision, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_f32_tosn(c8 *out, f32 value, int precision, usz max_len);

/*********************************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Normal - Wrappers) *
\*********************************************************************/
static LIBMEM_AVX512F_FN u32
avx512f_sto_u32(cstr str, int base);

static LIBMEM_AVX512F_FN i32
avx512f_sto_i32(cstr str, int base);

static LIBMEM_AVX512F_FN u16
avx512f_sto_u16(cstr str, int base);

static LIBMEM_AVX512F_FN i16
avx512f_sto_i16(cstr str, int base);

static LIBMEM_AVX512F_FN u8
avx512f_sto_u8(cstr str, int base);

static LIBMEM_AVX512F_FN i8
avx512f_sto_i8(cstr str, int base);

/**********************************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Counted - Wrappers) *
\**********************************************************************/
static LIBMEM_AVX512F_FN u32
avx512f_snto_u32(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN i32
avx512f_snto_i32(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN u16
avx512f_snto_u16(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN i16
avx512f_snto_i16(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN u8
avx512f_snto_u8(cstr str, int base, usz max_len);

static LIBMEM_AVX512F_FN i8
avx512f_snto_i8(cstr str, int base, usz max_len);

/*********************************************************************\
* [AVX512F] Convert from Type To Ascii Prototypes (Normal - Wrappers) *
\*********************************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u32_tos(c8 *out, u32 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_i32_tos(c8 *out, i32 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_u16_tos(c8 *out, u16 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_i16_tos(c8 *out, i16 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_u8_tos(c8 *out, u8 value, int base);

static LIBMEM_AVX512F_FN c8 *
avx512f_i8_tos(c8 *out, i8 value, int base);

/**********************************************************************\
* [AVX512F] Convert from Type To Ascii Prototypes (Counted - Wrappers) *
\**********************************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u32_tosn(c8 *out, u32 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_i32_tosn(c8 *out, i32 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_u16_tosn(c8 *out, u16 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_i16_tosn(c8 *out, i16 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_u8_tosn(c8 *out, u8 value, int base, usz max_len);

static LIBMEM_AVX512F_FN c8 *
avx512f_i8_tosn(c8 *out, i8 value, int base, usz max_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512F_HELPER u32
avx512f_conv_ctz32(u32 x)
{
	return (u32)avx512f_conv_debruijn32[(((x & (0U - x)) * 0x077CB531U) >> 27) & 0x1FU];
}

static LIBMEM_AVX512F_HELPER int
avx512f_conv_is_space(u8 c)
{
	return (c == ' ' || (c >= '\t' && c <= '\r')) ? 1 : 0;
}

static LIBMEM_AVX512F_HELPER f64
avx512f_conv_make_inf_f64(int neg)
{
	union { u64 u; f64 f; } v;

	v.u = ((u64)0x7FF00000U << 32);
	if (neg) {
		v.u |= ((u64)0x80000000U << 32);
	}
	return v.f;
}

static LIBMEM_AVX512F_HELPER f64
avx512f_conv_make_nan_f64(void)
{
	union { u64 u; f64 f; } v;

	v.u = ((u64)0x7FF80000U << 32);
	return v.f;
}

static LIBMEM_AVX512F_HELPER f32
avx512f_conv_make_inf_f32(int neg)
{
	union { u32 u; f32 f; } v;

	v.u = 0x7F800000U;
	if (neg) {
		v.u |= 0x80000000U;
	}
	return v.f;
}

static LIBMEM_AVX512F_HELPER f32
avx512f_conv_make_nan_f32(void)
{
	union { u32 u; f32 f; } v;

	v.u = 0x7FC00000U;
	return v.f;
}

static LIBMEM_AVX512F_HELPER int
avx512f_conv_match_ci3(const u8 *s, usz rem, c8 a, c8 b, c8 c)
{
	if (rem < 3) {
		return 0;
	}
	if ((s[0] | 0x20U) == (u8)a &&
	    (s[1] | 0x20U) == (u8)b &&
	    (s[2] | 0x20U) == (u8)c) {
		return 1;
	}
	return 0;
}

/* 64-byte zmm + 32-byte ymm + 16-byte SIMD ASCII whitespace skip */
static LIBMEM_AVX512F_HELPER usz
avx512f_conv_skip_space(const u8 *s, usz max_len)
{
	usz     i;
	__m256i v_space;
	__m256i v_low;
	__m256i v_high;

	i = 0;
	if (max_len >= 32) {
		v_space = _mm256_set1_epi8(0x20);
		v_low   = _mm256_set1_epi8(0x08);
		v_high  = _mm256_set1_epi8(0x0E);

		while (i + 64 <= max_len) {
			__m512i z;
			__m256i v0;
			__m256i v1;
			u32     non_sp0;
			u32     non_sp1;

			z = _mm512_loadu_si512((const __m512i *)(s + i));
			v0 = _mm512_castsi512_si256(z);
			v1 = _mm512_extracti64x4_epi64(z, 1);

			non_sp0 = (u32)_mm256_movemask_epi8(
				_mm256_or_si256(
					_mm256_cmpeq_epi8(v0, v_space),
					_mm256_and_si256(_mm256_cmpgt_epi8(v0, v_low),
					                 _mm256_cmpgt_epi8(v_high, v0)))) ^ 0xFFFFFFFFU;
			if (non_sp0 != 0) {
				return i + (usz)avx512f_conv_ctz32(non_sp0);
			}

			non_sp1 = (u32)_mm256_movemask_epi8(
				_mm256_or_si256(
					_mm256_cmpeq_epi8(v1, v_space),
					_mm256_and_si256(_mm256_cmpgt_epi8(v1, v_low),
					                 _mm256_cmpgt_epi8(v_high, v1)))) ^ 0xFFFFFFFFU;
			if (non_sp1 != 0) {
				return i + 32U + (usz)avx512f_conv_ctz32(non_sp1);
			}

			i += 64;
		}

		while (i + 32 <= max_len) {
			__m256i v;
			u32     non_sp;

			v = _mm256_loadu_si256((const __m256i *)(s + i));
			non_sp = (u32)_mm256_movemask_epi8(
				_mm256_or_si256(
					_mm256_cmpeq_epi8(v, v_space),
					_mm256_and_si256(_mm256_cmpgt_epi8(v, v_low),
					                 _mm256_cmpgt_epi8(v_high, v)))) ^ 0xFFFFFFFFU;
			if (non_sp != 0) {
				return i + (usz)avx512f_conv_ctz32(non_sp);
			}
			i += 32;
		}
	}

	if (i + 16 <= max_len) {
		__m128i      v;
		unsigned int non_sp;

		v = _mm_loadu_si128((const __m128i *)(s + i));
		non_sp = (unsigned int)_mm_movemask_epi8(
			_mm_or_si128(
				_mm_cmpeq_epi8(v, _mm_set1_epi8(0x20)),
				_mm_and_si128(_mm_cmpgt_epi8(v, _mm_set1_epi8(0x08)),
				              _mm_cmpgt_epi8(_mm_set1_epi8(0x0E), v)))) ^ 0xFFFFU;
		if (non_sp != 0) {
			return i + (usz)avx512f_conv_ctz32((u32)non_sp);
		}
		i += 16;
	}

	while (i < max_len && s[i] != 0 && avx512f_conv_is_space(s[i])) {
		i++;
	}
	return i;
}

/* Parse 16 consecutive decimal ASCII digits using _mm_maddubs_epi16 + _mm_madd_epi16 */
static LIBMEM_AVX512F_HELPER int
avx512f_conv_parse_16digits(const u8 *p, u64 *out_val)
{
	__m128i v;
	__m128i v_zero;
	__m128i v_nine;
	__m128i bad;
	__m128i digits;
	__m128i pairs_u16;
	__m128i quads_u32;
	u64     hi_part;
	u64     lo_part;

	v = _mm_loadu_si128((const __m128i *)p);
	v_zero = _mm_set1_epi8('0');
	v_nine = _mm_set1_epi8('9');

	bad = _mm_or_si128(_mm_cmplt_epi8(v, v_zero),
	                   _mm_cmpgt_epi8(v, v_nine));
	if (_mm_movemask_epi8(bad) != 0) {
		return 0;
	}

	digits = _mm_sub_epi8(v, v_zero);
	pairs_u16 = _mm_maddubs_epi16(
		digits,
		_mm_setr_epi8(10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1, 10, 1));
	quads_u32 = _mm_madd_epi16(
		pairs_u16,
		_mm_setr_epi16(100, 1, 100, 1, 100, 1, 100, 1));

	hi_part = (u64)(u32)_mm_cvtsi128_si32(quads_u32) * 10000U +
	          (u64)(u32)_mm_cvtsi128_si32(_mm_srli_si128(quads_u32, 4));
	lo_part = (u64)(u32)_mm_cvtsi128_si32(_mm_srli_si128(quads_u32, 8)) * 10000U +
	          (u64)(u32)_mm_cvtsi128_si32(_mm_srli_si128(quads_u32, 12));

	*out_val = hi_part * 100000000U + lo_part;
	return 1;
}

/* Format an 8-digit integer (0..99999999) into 8 ASCII chars */
static LIBMEM_AVX512F_HELPER void
avx512f_conv_fmt_8digits(c8 *dst, u32 val8)
{
	u32     hi4;
	u32     lo4;
	__m128i v;
	__m128i q_hi;
	__m128i r_hi;
	__m128i q_10;
	__m128i r_10;
	__m128i packed;

	hi4 = val8 / 10000U;
	lo4 = val8 % 10000U;

	v = _mm_setr_epi16((short)(u16)hi4, (short)(u16)lo4, 0, 0, 0, 0, 0, 0);

	q_hi = _mm_srli_epi16(_mm_mulhi_epu16(v, _mm_set1_epi16(0x147B)), 3);
	r_hi = _mm_sub_epi16(v, _mm_mullo_epi16(q_hi, _mm_set1_epi16(100)));

	v = _mm_unpacklo_epi16(q_hi, r_hi);

	q_10 = _mm_srli_epi16(_mm_mulhi_epu16(v, _mm_set1_epi16((short)0xCCCDU)), 3);
	r_10 = _mm_sub_epi16(v, _mm_mullo_epi16(q_10, _mm_set1_epi16(10)));

	v = _mm_unpacklo_epi16(q_10, r_10);
	packed = _mm_add_epi8(_mm_packus_epi16(v, v), _mm_set1_epi8('0'));

	_mm_storel_epi64((__m128i *)dst, packed);
}

/* Format a 16-digit integer (0..9999999999999999) into 16 ASCII chars in 1 ymm */
static LIBMEM_AVX512F_HELPER void
avx512f_conv_fmt_16digits(c8 *dst, u64 val16)
{
	u64     hi8;
	u64     lo8;
	u32     q0;
	u32     q1;
	u32     q2;
	u32     q3;
	__m256i v;
	__m256i q_hi;
	__m256i r_hi;
	__m256i q_10;
	__m256i r_10;
	__m256i packed;

	hi8 = val16 / 100000000U;
	lo8 = val16 % 100000000U;

	q0 = (u32)(hi8 / 10000U);
	q1 = (u32)(hi8 % 10000U);
	q2 = (u32)(lo8 / 10000U);
	q3 = (u32)(lo8 % 10000U);

	v = _mm256_setr_epi16(
		(short)(u16)q0, (short)(u16)q1, 0, 0, 0, 0, 0, 0,
		(short)(u16)q2, (short)(u16)q3, 0, 0, 0, 0, 0, 0);

	q_hi = _mm256_srli_epi16(_mm256_mulhi_epu16(v, _mm256_set1_epi16(0x147B)), 3);
	r_hi = _mm256_sub_epi16(v, _mm256_mullo_epi16(q_hi, _mm256_set1_epi16(100)));

	v = _mm256_unpacklo_epi16(q_hi, r_hi);

	q_10 = _mm256_srli_epi16(_mm256_mulhi_epu16(v, _mm256_set1_epi16((short)0xCCCDU)), 3);
	r_10 = _mm256_sub_epi16(v, _mm256_mullo_epi16(q_10, _mm256_set1_epi16(10)));

	v = _mm256_unpacklo_epi16(q_10, r_10);
	packed = _mm256_add_epi8(_mm256_packus_epi16(v, v), _mm256_set1_epi8('0'));

	_mm_storel_epi64((__m128i *)(dst + 0), _mm256_castsi256_si128(packed));
	_mm_storel_epi64((__m128i *)(dst + 8), _mm256_extracti128_si256(packed, 1));
}

static LIBMEM_AVX512F_HELPER u64
avx512f_parse_u64_core(cstr str, usz max_len, int base, int *out_neg,
                       int *out_overflow)
{
	const u8 *s;
	usz       i;
	int       neg;
	int       eff_base;
	u64       acc;
	u64       cutoff;
	u32       cutlim;
	int       overflow;

	if (str == (cstr)0 || max_len == 0) {
		*out_neg = 0;
		*out_overflow = 0;
		return 0;
	}

	s = (const u8 *)str;
	neg = 0;
	overflow = 0;
	i = avx512f_conv_skip_space(s, max_len);

	if (i < max_len && s[i] != 0) {
		if (s[i] == '-') {
			neg = 1;
			i++;
		} else if (s[i] == '+') {
			i++;
		}
	}

	eff_base = (base == 0) ? 10 : base;

	if (i + 2 < max_len && s[i] == '0') {
		u8 p;

		p = s[i + 1];
		if ((p == 'x' || p == 'X') && avx512f_conv_digit_val[s[i + 2]] < 16) {
			eff_base = 16;
			i += 2;
		} else if ((p == 'o' || p == 'O') &&
		           avx512f_conv_digit_val[s[i + 2]] < 8) {
			eff_base = 8;
			i += 2;
		} else if ((p == 'b' || p == 'B') &&
		           avx512f_conv_digit_val[s[i + 2]] < 2) {
			eff_base = 2;
			i += 2;
		}
	}

	if (eff_base < 2 || eff_base > 36) {
		*out_neg = neg;
		*out_overflow = 0;
		return 0;
	}

	acc = 0;

	if (eff_base == 10 && i + 16 <= max_len) {
		u64 chunk16;

		if (avx512f_conv_parse_16digits(s + i, &chunk16)) {
			acc = chunk16;
			i += 16;
		}
	}

	cutoff = TSTD_U64_MAX / (u64)eff_base;
	cutlim = (u32)(TSTD_U64_MAX % (u64)eff_base);

	while (i < max_len && s[i] != 0) {
		u32 d;

		d = (u32)avx512f_conv_digit_val[s[i]];
		if (d >= (u32)eff_base) {
			break;
		}
		if (acc > cutoff || (acc == cutoff && d > cutlim)) {
			overflow = 1;
			acc = TSTD_U64_MAX;
		} else if (!overflow) {
			acc = acc * (u64)eff_base + (u64)d;
		}
		i++;
	}

	*out_neg = neg;
	*out_overflow = overflow;
	return acc;
}

static LIBMEM_AVX512F_HELPER int
avx512f_parse_fp_parts(cstr str, usz max_len, int *out_neg, int *out_special,
                       u64 *out_mant, i32 *out_exp10)
{
	const u8 *s;
	usz       i;
	int       neg;
	u64       mant;
	i32       exp10;
	int       sig_digits;
	int       any_digits;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	s = (const u8 *)str;
	i = avx512f_conv_skip_space(s, max_len);
	neg = 0;

	if (i < max_len && s[i] != 0) {
		if (s[i] == '-') {
			neg = 1;
			i++;
		} else if (s[i] == '+') {
			i++;
		}
	}

	*out_neg = neg;
	*out_special = 0;

	if (avx512f_conv_match_ci3(s + i, max_len - i, 'i', 'n', 'f')) {
		*out_special = 1;
		return 1;
	}
	if (avx512f_conv_match_ci3(s + i, max_len - i, 'n', 'a', 'n')) {
		*out_special = 2;
		return 1;
	}

	mant = 0;
	exp10 = 0;
	sig_digits = 0;
	any_digits = 0;

	while (i < max_len && s[i] >= '0' && s[i] <= '9') {
		u32 d;

		d = (u32)(s[i] - '0');
		any_digits = 1;
		if (sig_digits < 19) {
			if (mant != 0 || d != 0) {
				mant = mant * 10U + (u64)d;
				sig_digits++;
			}
		} else {
			exp10++;
		}
		i++;
	}

	if (i < max_len && s[i] == '.') {
		i++;
		while (i < max_len && s[i] >= '0' && s[i] <= '9') {
			u32 d;

			d = (u32)(s[i] - '0');
			any_digits = 1;
			if (sig_digits < 19) {
				if (mant != 0 || d != 0) {
					mant = mant * 10U + (u64)d;
					sig_digits++;
				}
				exp10--;
			}
			i++;
		}
	}

	if (!any_digits) {
		return 0;
	}

	if (i < max_len && (s[i] == 'e' || s[i] == 'E')) {
		usz exp_start;
		int exp_neg;
		i32 exp_val;
		int exp_digits;

		exp_start = i;
		i++;
		exp_neg = 0;
		if (i < max_len && (s[i] == '+' || s[i] == '-')) {
			if (s[i] == '-') {
				exp_neg = 1;
			}
			i++;
		}
		exp_val = 0;
		exp_digits = 0;
		while (i < max_len && s[i] >= '0' && s[i] <= '9') {
			exp_digits = 1;
			if (exp_val < 10000) {
				exp_val = exp_val * 10 + (i32)(s[i] - '0');
			}
			i++;
		}
		if (exp_digits) {
			exp10 += exp_neg ? -exp_val : exp_val;
		} else {
			i = exp_start;
		}
	}

	*out_mant = mant;
	*out_exp10 = exp10;
	return 1;
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/**********************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Normal) *
\**********************************************************/
static LIBMEM_AVX512F_FN u64
avx512f_sto_u64(cstr str, int base)
{
	return avx512f_snto_u64(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN i64
avx512f_sto_i64(cstr str, int base)
{
	return avx512f_snto_i64(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN f64
avx512f_sto_f64(cstr str)
{
	return avx512f_snto_f64(str, (usz)-1);
}

static LIBMEM_AVX512F_FN f32
avx512f_sto_f32(cstr str)
{
	return avx512f_snto_f32(str, (usz)-1);
}

/***********************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Counted) *
\***********************************************************/
static LIBMEM_AVX512F_FN u64
avx512f_snto_u64(cstr str, int base, usz max_len)
{
	int neg;
	int overflow;
	u64 mag;

	mag = avx512f_parse_u64_core(str, max_len, base, &neg, &overflow);
	if (overflow) {
		return TSTD_U64_MAX;
	}
	return neg ? (u64)(0U - mag) : mag;
}

static LIBMEM_AVX512F_FN i64
avx512f_snto_i64(cstr str, int base, usz max_len)
{
	int neg;
	int overflow;
	u64 mag;
	u64 max_pos;
	u64 max_neg;

	mag = avx512f_parse_u64_core(str, max_len, base, &neg, &overflow);
	max_pos = (u64)TSTD_I64_MAX;
	max_neg = max_pos + 1U;

	if (neg) {
		if (overflow || mag >= max_neg) {
			return TSTD_I64_MIN;
		}
		return (i64)(0U - mag);
	}
	if (overflow || mag > max_pos) {
		return TSTD_I64_MAX;
	}
	return (i64)mag;
}

static LIBMEM_AVX512F_FN f64
avx512f_snto_f64(cstr str, usz max_len)
{
	int neg;
	int special;
	u64 mant;
	i32 exp10;
	f64 val;

	if (!avx512f_parse_fp_parts(str, max_len, &neg, &special,
	                            &mant, &exp10)) {
		return 0.0;
	}
	if (special == 1) {
		return avx512f_conv_make_inf_f64(neg);
	}
	if (special == 2) {
		return avx512f_conv_make_nan_f64();
	}
	if (mant == 0) {
		return neg ? -0.0 : 0.0;
	}

	val = (f64)mant;
	if (exp10 > 0) {
		if (exp10 > 308) {
			return avx512f_conv_make_inf_f64(neg);
		}
		while (exp10 >= 22) {
			val *= 1e22;
			exp10 -= 22;
		}
		if (exp10 > 0) {
			val *= avx512f_conv_pow10_pos[exp10];
		}
	} else if (exp10 < 0) {
		i32 nexp;

		nexp = -exp10;
		if (nexp > 340) {
			return neg ? -0.0 : 0.0;
		}
		while (nexp >= 22) {
			val /= 1e22;
			nexp -= 22;
		}
		if (nexp > 0) {
			val /= avx512f_conv_pow10_pos[nexp];
		}
	}

	return neg ? -val : val;
}

static LIBMEM_AVX512F_FN f32
avx512f_snto_f32(cstr str, usz max_len)
{
	int neg;
	int special;
	u64 mant;
	i32 exp10;
	f32 val;

	if (!avx512f_parse_fp_parts(str, max_len, &neg, &special,
	                            &mant, &exp10)) {
		return 0.0f;
	}
	if (special == 1) {
		return avx512f_conv_make_inf_f32(neg);
	}
	if (special == 2) {
		return avx512f_conv_make_nan_f32();
	}
	if (mant == 0) {
		return neg ? -0.0f : 0.0f;
	}

	val = (f32)mant;
	if (exp10 > 0) {
		if (exp10 > 38) {
			return avx512f_conv_make_inf_f32(neg);
		}
		while (exp10 >= 10) {
			val *= 1e10f;
			exp10 -= 10;
		}
		if (exp10 > 0) {
			val *= avx512f_conv_pow10_pos_f32[exp10];
		}
	} else if (exp10 < 0) {
		i32 nexp;

		nexp = -exp10;
		if (nexp > 45) {
			return neg ? -0.0f : 0.0f;
		}
		while (nexp >= 10) {
			val /= 1e10f;
			nexp -= 10;
		}
		if (nexp > 0) {
			val /= avx512f_conv_pow10_pos_f32[nexp];
		}
	}

	return neg ? -val : val;
}

/**********************************************************\
* [AVX512F] Convert from Type to Ascii Prototypes (Normal) *
\**********************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u64_tos(c8 *out, u64 value, int base)
{
	return avx512f_u64_tosn(out, value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i64_tos(c8 *out, i64 value, int base)
{
	return avx512f_i64_tosn(out, value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_f64_tos(c8 *out, f64 value, int precision)
{
	return avx512f_f64_tosn(out, value, precision, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_f32_tos(c8 *out, f32 value, int precision)
{
	return avx512f_f32_tosn(out, value, precision, (usz)-1);
}

/***********************************************************\
* [AVX512F] Convert from Type to Ascii Prototypes (Counted) *
\***********************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u64_tosn(c8 *out, u64 value, int base, usz max_len)
{
	c8  tmp[72];
	usz pos;
	usz len;
	usz i;
	u64 pow16;

	if (out == (c8 *)0 || max_len == 0 || base < 2 || base > 36) {
		return (c8 *)0;
	}

	pos = sizeof(tmp);

	if (value == 0) {
		tmp[--pos] = '0';
	} else if (base == 10) {
		pow16 = (u64)100000000U * (u64)100000000U;
		if (value >= pow16) {
			u64 rem16;

			rem16 = value % pow16;
			value /= pow16;
			pos -= 16;
			avx512f_conv_fmt_16digits(tmp + pos, rem16);
		}
		if (value >= 100000000U) {
			u32 rem8;

			rem8 = (u32)(value % 100000000U);
			value /= 100000000U;
			pos -= 8;
			avx512f_conv_fmt_8digits(tmp + pos, rem8);
		}
		while (value >= 100U) {
			u32 rem;

			rem = (u32)(value % 100U);
			value /= 100U;
			pos -= 2;
			tmp[pos + 0] = avx512f_conv_dec_pairs[rem * 2U + 0];
			tmp[pos + 1] = avx512f_conv_dec_pairs[rem * 2U + 1];
		}
		if (value >= 10U) {
			u32 rem;

			rem = (u32)value;
			pos -= 2;
			tmp[pos + 0] = avx512f_conv_dec_pairs[rem * 2U + 0];
			tmp[pos + 1] = avx512f_conv_dec_pairs[rem * 2U + 1];
		} else if (value > 0) {
			tmp[--pos] = (c8)('0' + (u32)value);
		}
	} else {
		u64 b;

		b = (u64)base;
		while (value != 0) {
			tmp[--pos] = avx512f_conv_digits_36[value % b];
			value /= b;
		}
	}

	len = sizeof(tmp) - pos;
	if (len + 1 > max_len) {
		return (c8 *)0;
	}

	for (i = 0; i < len; i++) {
		out[i] = tmp[pos + i];
	}
	out[len] = '\0';
	return out;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i64_tosn(c8 *out, i64 value, int base, usz max_len)
{
	u64 mag;

	if (out == (c8 *)0 || max_len == 0 || base < 2 || base > 36) {
		return (c8 *)0;
	}

	if (value < 0) {
		if (max_len < 3) {
			return (c8 *)0;
		}
		out[0] = '-';
		mag = (u64)(0U - (u64)value);
		if (avx512f_u64_tosn(out + 1, mag, base, max_len - 1) ==
		    (c8 *)0) {
			return (c8 *)0;
		}
		return out;
	}

	return avx512f_u64_tosn(out, (u64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_f64_tosn(c8 *out, f64 value, int precision, usz max_len)
{
	union { u64 u; f64 f; } bits;
	volatile f64 scaled_frac;
	int neg;
	u64 exp_bits;
	u64 frac_bits;
	f64 mag;
	f64 scale;
	u64 int_part;
	u64 frac_part;
	c8  tmp[64];
	usz pos;
	usz i;

	if (out == (c8 *)0 || max_len == 0) {
		return (c8 *)0;
	}

	bits.f = value;
	neg = ((bits.u >> 63) != 0) ? 1 : 0;
	exp_bits = (bits.u >> 52) & 0x7FFU;
	frac_bits = bits.u & (((u64)0x000FFFFFU << 32) | 0xFFFFFFFFU);

	if (exp_bits == 0x7FFU) {
		const c8 *sp;
		usz       slen_sp;

		if (frac_bits != 0) {
			sp = "nan";
			slen_sp = 3;
		} else if (neg) {
			sp = "-inf";
			slen_sp = 4;
		} else {
			sp = "inf";
			slen_sp = 3;
		}
		if (slen_sp + 1 > max_len) {
			return (c8 *)0;
		}
		for (i = 0; i <= slen_sp; i++) {
			out[i] = sp[i];
		}
		return out;
	}

	if (precision < 0) {
		precision = 6;
	} else if (precision > 17) {
		precision = 17;
	}

	mag = neg ? -value : value;
	if (mag >= 1e18) {
		return avx512f_i64_tosn(out, neg ? TSTD_I64_MIN : TSTD_I64_MAX,
		                        10, max_len);
	}

	scale = avx512f_conv_pow10_pos[precision];
	int_part = (u64)mag;
	scaled_frac = (mag - (f64)int_part) * scale;
	frac_part = (u64)(scaled_frac + 0.5000000000001);
	if ((f64)frac_part >= scale) {
		int_part++;
		frac_part = 0;
	}

	pos = 0;
	if (neg) {
		tmp[pos++] = '-';
	}

	if (avx512f_u64_tosn(tmp + pos, int_part, 10, sizeof(tmp) - pos) ==
	    (c8 *)0) {
		return (c8 *)0;
	}
	while (tmp[pos] != '\0') {
		pos++;
	}

	if (precision > 0) {
		int p;

		tmp[pos++] = '.';
		for (p = precision - 1; p >= 0; p--) {
			tmp[pos + (usz)p] = (c8)('0' + (u32)(frac_part % 10U));
			frac_part /= 10U;
		}
		pos += (usz)precision;
	}

	tmp[pos] = '\0';
	if (pos + 1 > max_len) {
		return (c8 *)0;
	}
	for (i = 0; i <= pos; i++) {
		out[i] = tmp[i];
	}
	return out;
}

static LIBMEM_AVX512F_FN c8 *
avx512f_f32_tosn(c8 *out, f32 value, int precision, usz max_len)
{
	union { u32 u; f32 f; } bits;
	volatile f32 scaled_frac;
	int neg;
	u32 exp_bits;
	u32 frac_bits;
	f32 mag;
	f32 scale;
	u64 int_part;
	u64 frac_part;
	c8  tmp[48];
	usz pos;
	usz i;

	if (out == (c8 *)0 || max_len == 0) {
		return (c8 *)0;
	}

	bits.f = value;
	neg = ((bits.u >> 31) != 0) ? 1 : 0;
	exp_bits = (bits.u >> 23) & 0xFFU;
	frac_bits = bits.u & 0x007FFFFFU;

	if (exp_bits == 0xFFU) {
		const c8 *sp;
		usz       slen_sp;

		if (frac_bits != 0) {
			sp = "nan";
			slen_sp = 3;
		} else if (neg) {
			sp = "-inf";
			slen_sp = 4;
		} else {
			sp = "inf";
			slen_sp = 3;
		}
		if (slen_sp + 1 > max_len) {
			return (c8 *)0;
		}
		for (i = 0; i <= slen_sp; i++) {
			out[i] = sp[i];
		}
		return out;
	}

	if (precision < 0) {
		precision = 6;
	} else if (precision > 9) {
		precision = 9;
	}

	mag = neg ? -value : value;
	if (mag >= 1e18f) {
		return avx512f_i64_tosn(out, neg ? TSTD_I64_MIN : TSTD_I64_MAX,
		                        10, max_len);
	}

	scale = avx512f_conv_pow10_pos_f32[precision];
	int_part = (u64)mag;
	scaled_frac = (mag - (f32)int_part) * scale;
	frac_part = (u64)(scaled_frac + 0.500001f);
	if ((f32)frac_part >= scale) {
		int_part++;
		frac_part = 0;
	}

	pos = 0;
	if (neg) {
		tmp[pos++] = '-';
	}

	if (avx512f_u64_tosn(tmp + pos, int_part, 10, sizeof(tmp) - pos) ==
	    (c8 *)0) {
		return (c8 *)0;
	}
	while (tmp[pos] != '\0') {
		pos++;
	}

	if (precision > 0) {
		int p;

		tmp[pos++] = '.';
		for (p = precision - 1; p >= 0; p--) {
			tmp[pos + (usz)p] = (c8)('0' + (u32)(frac_part % 10U));
			frac_part /= 10U;
		}
		pos += (usz)precision;
	}

	tmp[pos] = '\0';
	if (pos + 1 > max_len) {
		return (c8 *)0;
	}
	for (i = 0; i <= pos; i++) {
		out[i] = tmp[i];
	}
	return out;
}

/*********************************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Normal - Wrappers) *
\*********************************************************************/
static LIBMEM_AVX512F_FN u32
avx512f_sto_u32(cstr str, int base)
{
	return avx512f_snto_u32(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN i32
avx512f_sto_i32(cstr str, int base)
{
	return avx512f_snto_i32(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN u16
avx512f_sto_u16(cstr str, int base)
{
	return avx512f_snto_u16(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN i16
avx512f_sto_i16(cstr str, int base)
{
	return avx512f_snto_i16(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN u8
avx512f_sto_u8(cstr str, int base)
{
	return avx512f_snto_u8(str, base, (usz)-1);
}

static LIBMEM_AVX512F_FN i8
avx512f_sto_i8(cstr str, int base)
{
	return avx512f_snto_i8(str, base, (usz)-1);
}

/**********************************************************************\
* [AVX512F] Convert from Ascii to Type Prototypes (Counted - Wrappers) *
\**********************************************************************/
static LIBMEM_AVX512F_FN u32
avx512f_snto_u32(cstr str, int base, usz max_len)
{
	u64 v;

	v = avx512f_snto_u64(str, base, max_len);
	if (v > TSTD_U32_MAX) {
		return TSTD_U32_MAX;
	}
	return (u32)v;
}

static LIBMEM_AVX512F_FN i32
avx512f_snto_i32(cstr str, int base, usz max_len)
{
	i64 v;

	v = avx512f_snto_i64(str, base, max_len);
	if (v < TSTD_I32_MIN) {
		return TSTD_I32_MIN;
	}
	if (v > TSTD_I32_MAX) {
		return TSTD_I32_MAX;
	}
	return (i32)v;
}

static LIBMEM_AVX512F_FN u16
avx512f_snto_u16(cstr str, int base, usz max_len)
{
	u64 v;

	v = avx512f_snto_u64(str, base, max_len);
	if (v > TSTD_U16_MAX) {
		return TSTD_U16_MAX;
	}
	return (u16)v;
}

static LIBMEM_AVX512F_FN i16
avx512f_snto_i16(cstr str, int base, usz max_len)
{
	i64 v;

	v = avx512f_snto_i64(str, base, max_len);
	if (v < TSTD_I16_MIN) {
		return TSTD_I16_MIN;
	}
	if (v > TSTD_I16_MAX) {
		return TSTD_I16_MAX;
	}
	return (i16)v;
}

static LIBMEM_AVX512F_FN u8
avx512f_snto_u8(cstr str, int base, usz max_len)
{
	u64 v;

	v = avx512f_snto_u64(str, base, max_len);
	if (v > TSTD_U8_MAX) {
		return TSTD_U8_MAX;
	}
	return (u8)v;
}

static LIBMEM_AVX512F_FN i8
avx512f_snto_i8(cstr str, int base, usz max_len)
{
	i64 v;

	v = avx512f_snto_i64(str, base, max_len);
	if (v < TSTD_I8_MIN) {
		return TSTD_I8_MIN;
	}
	if (v > TSTD_I8_MAX) {
		return TSTD_I8_MAX;
	}
	return (i8)v;
}

/*********************************************************************\
* [AVX512F] Convert from Type To Ascii Prototypes (Normal - Wrappers) *
\*********************************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u32_tos(c8 *out, u32 value, int base)
{
	return avx512f_u64_tosn(out, (u64)value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i32_tos(c8 *out, i32 value, int base)
{
	return avx512f_i64_tosn(out, (i64)value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_u16_tos(c8 *out, u16 value, int base)
{
	return avx512f_u64_tosn(out, (u64)value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i16_tos(c8 *out, i16 value, int base)
{
	return avx512f_i64_tosn(out, (i64)value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_u8_tos(c8 *out, u8 value, int base)
{
	return avx512f_u64_tosn(out, (u64)value, base, (usz)-1);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i8_tos(c8 *out, i8 value, int base)
{
	return avx512f_i64_tosn(out, (i64)value, base, (usz)-1);
}

/**********************************************************************\
* [AVX512F] Convert from Type To Ascii Prototypes (Counted - Wrappers) *
\**********************************************************************/
static LIBMEM_AVX512F_FN c8 *
avx512f_u32_tosn(c8 *out, u32 value, int base, usz max_len)
{
	return avx512f_u64_tosn(out, (u64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i32_tosn(c8 *out, i32 value, int base, usz max_len)
{
	return avx512f_i64_tosn(out, (i64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_u16_tosn(c8 *out, u16 value, int base, usz max_len)
{
	return avx512f_u64_tosn(out, (u64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i16_tosn(c8 *out, i16 value, int base, usz max_len)
{
	return avx512f_i64_tosn(out, (i64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_u8_tosn(c8 *out, u8 value, int base, usz max_len)
{
	return avx512f_u64_tosn(out, (u64)value, base, max_len);
}

static LIBMEM_AVX512F_FN c8 *
avx512f_i8_tosn(c8 *out, i8 value, int base, usz max_len)
{
	return avx512f_i64_tosn(out, (i64)value, base, max_len);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CONV_AVX512F_CONV_H */

