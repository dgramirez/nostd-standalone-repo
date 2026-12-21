#ifndef LIBMEM_STANDALONE_INCLUDE_CONV_CONV_H
#define LIBMEM_STANDALONE_INCLUDE_CONV_CONV_H

/************************************************************************\
* For The Data Structures:     Goto Line 179
* For The Function Prototypes: Goto Line 233
*
* conv (String Conversion Functions) is a set of functions that can replace
* the C Standard Library versions of the type conversions (itoa, atoi, etc.)
* This library does both type to string and string to type, and it does all
* the basic types from 1 byte (u8 / char) to 8-bytes (u64/i64).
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

/********************************\
* [Scalar] Static Data & Defines *
\********************************/
#define TSTD_U64_MAX ((u64)(~(u64)0))
#define TSTD_I64_MAX ((i64)(TSTD_U64_MAX >> 1))
#define TSTD_I64_MIN ((i64)(~(TSTD_U64_MAX >> 1)))

#define TSTD_U32_MAX (u32)((~(u32)0))
#define TSTD_I32_MAX ((i32)(TSTD_U32_MAX >> 1))
#define TSTD_I32_MIN ((i32)(~(TSTD_U32_MAX >> 1)))

#define TSTD_U16_MAX ((u16)(~(u16)0))
#define TSTD_I16_MAX ((i16)(TSTD_U16_MAX >> 1))
#define TSTD_I16_MIN ((i16)(~(TSTD_U16_MAX >> 1)))

#define TSTD_U8_MAX ((u8)(~(u8)0))
#define TSTD_I8_MAX ((i8)(TSTD_U8_MAX >> 1))
#define TSTD_I8_MIN ((i8)(~(TSTD_U8_MAX >> 1)))

/* Maps ASCII byte -> digit value 0..35, or 0xFF if invalid */
static const u8 mem_digit_val[256] = {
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

static const c8 mem_digits_36[37] =
	"0123456789abcdefghijklmnopqrstuvwxyz";

/* 200-byte two-digit decimal pair table ("00".."99") for fast base-10 itoa */
static const c8 mem_dec_pairs[201] =
	"00010203040506070809"
	"10111213141516171819"
	"20212223242526272829"
	"30313233343536373839"
	"40414243444546474849"
	"50515253545556575859"
	"60616263646566676869"
	"70717273747576777879"
	"80818283848586878889"
	"90919293949596979899";

static const f64 mnc_pow10_pos[23] = {
	1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,
	1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
	1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
};

static const f32 mnc_pow10_pos_f32[11] = {
	1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f,
	1e6f, 1e7f, 1e8f, 1e9f, 1e10f
};

/*********************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Normal) *
\*********************************************************/
static u64
scalar_sto_u64(cstr str, int base);

static i64
scalar_sto_i64(cstr str, int base);

static f64
scalar_sto_f64(cstr str);

static f32
scalar_sto_f32(cstr str);

/**********************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Counted) *
\**********************************************************/
static u64
scalar_snto_u64(cstr str, int base, usz max_len);

static i64
scalar_snto_i64(cstr str, int base, usz max_len);

static f64
scalar_snto_f64(cstr str, usz max_len);

static f32
scalar_snto_f32(cstr str, usz max_len);

/*********************************************************\
* [Scalar] Convert from Type to Ascii Prototypes (Normal) *
\*********************************************************/
static c8*
scalar_u64_tos(c8 *out, u64 value, int base);

static c8*
scalar_i64_tos(c8 *out, i64 value, int base);

static c8*
scalar_f64_tos(c8 *out, f64 value, int precision);

static c8*
scalar_f32_tos(c8 *out, f32 value, int precision);

/**********************************************************\
* [Scalar] Convert from Type to Ascii Prototypes (Counted) *
\**********************************************************/
static c8*
scalar_u64_tosn(c8 *out, u64 value, int base, usz max_len);

static c8*
scalar_i64_tosn(c8 *out, i64 value, int base, usz max_len);

static c8*
scalar_f64_tosn(c8 *out, f64 value, int precision, usz max_len);

static c8*
scalar_f32_tosn(c8 *out, f32 value, int precision, usz max_len);

/********************************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Normal - Wrappers) *
\********************************************************************/
static u32
scalar_sto_u32(cstr str, int base);

static i32
scalar_sto_i32(cstr str, int base);

static u16
scalar_sto_u16(cstr str, int base);

static i16
scalar_sto_i16(cstr str, int base);

static u8
scalar_sto_u8(cstr str, int base);

static i8
scalar_sto_i8(cstr str, int base);

/********************************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Counted - Wrappers) *
\********************************************************************/
static u32
scalar_snto_u32(cstr str, int base, usz max_len);

static i32
scalar_snto_i32(cstr str, int base, usz max_len);

static u16
scalar_snto_u16(cstr str, int base, usz max_len);

static i16
scalar_snto_i16(cstr str, int base, usz max_len);

static u8
scalar_snto_u8(cstr str, int base, usz max_len);

static i8
scalar_snto_i8(cstr str, int base, usz max_len);

/********************************************************************\
* [Scalar] Convert from Type To Ascii Prototypes (Normal - Wrappers) *
\********************************************************************/
static c8*
scalar_u32_tos(c8 *out, u32 value, int base);

static c8*
scalar_i32_tos(c8 *out, i32 value, int base);

static c8*
scalar_u16_tos(c8 *out, u16 value, int base);

static c8*
scalar_i16_tos(c8 *out, i16 value, int base);

static c8*
scalar_u8_tos(c8 *out, u8 value, int base);

static c8*
scalar_i8_tos(c8 *out, i8 value, int base);

/*********************************************************************\
* [Scalar] Convert from Type To Ascii Prototypes (Counted - Wrappers) *
\*********************************************************************/
static c8*
scalar_u32_tosn(c8 *out, u32 value, int base, usz max_len);

static c8*
scalar_i32_tosn(c8 *out, i32 value, int base, usz max_len);

static c8*
scalar_u16_tosn(c8 *out, u16 value, int base, usz max_len);

static c8*
scalar_i16_tosn(c8 *out, i16 value, int base, usz max_len);

static c8*
scalar_u8_tosn(c8 *out, u8 value, int base, usz max_len);

static c8*
scalar_i8_tosn(c8 *out, i8 value, int base, usz max_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/***************************\
* [Scalar] Helper Functions *
\***************************/
static int
mnc_is_space(u8 c)
{
	return (c == ' ' || (c >= '\t' && c <= '\r')) ? 1 : 0;
}

static u64
scalar_parse_u64_core(cstr str, usz max_len, int base, int *out_neg,
                      int *out_overflow)
{
	const u8 *s;
	usz      i;
	int      neg;
	int      eff_base;
	u64      acc;
	u64      cutoff;
	u32      cutlim;
	int      overflow;

	s = (const u8 *)str;
	neg = 0;
	overflow = 0;
	i = 0;

	while (i < max_len && s[i] != 0 && mnc_is_space(s[i])) {
		i++;
	}

	if (i < max_len && s[i] != 0) {
		if (s[i] == '-') {
			neg = 1;
			i++;
		} else if (s[i] == '+') {
			i++;
		}
	}

	eff_base = (base == 0) ? 10 : base;

	/* Explicit prefix overrides base when followed by >= 1 valid digit */
	if (i + 2 < max_len && s[i] == '0') {
		u8 p;

		p = s[i + 1];
		if ((p == 'x' || p == 'X') && mem_digit_val[s[i + 2]] < 16) {
			eff_base = 16;
			i += 2;
		} else if ((p == 'o' || p == 'O') &&
		           mem_digit_val[s[i + 2]] < 8) {
			eff_base = 8;
			i += 2;
		} else if ((p == 'b' || p == 'B') &&
		           mem_digit_val[s[i + 2]] < 2) {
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
	cutoff = TSTD_U64_MAX / (u64)eff_base;
	cutlim = (u32)(TSTD_U64_MAX % (u64)eff_base);

	while (i < max_len && s[i] != 0) {
		u32 d;

		d = (u32)mem_digit_val[s[i]];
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

static f64
mnc_make_inf_f64(int neg)
{
	union { u64 u; f64 f; } v;

	v.u = ((u64)0x7FF00000U << 32);
	if (neg) {
		v.u |= ((u64)0x80000000U << 32);
	}
	return v.f;
}

static f64
mnc_make_nan_f64(void)
{
	union { u64 u; f64 f; } v;

	v.u = ((u64)0x7FF80000U << 32);
	return v.f;
}

static f32
mnc_make_inf_f32(int neg)
{
	union { u32 u; f32 f; } v;

	v.u = 0x7F800000U;
	if (neg) {
		v.u |= 0x80000000U;
	}
	return v.f;
}

static f32
mnc_make_nan_f32(void)
{
	union { u32 u; f32 f; } v;

	v.u = 0x7FC00000U;
	return v.f;
}

static int
mnc_match_ci3(const u8 *s, usz rem, c8 a, c8 b, c8 c)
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

/* Shared mantissa + exponent extractor for f64 and f32 */
static int
mnc_parse_fp_parts(cstr str, usz max_len, int *out_neg, int *out_special,
                   u64 *out_mant, i32 *out_exp10)
{
	const u8 *s;
	usz      i;
	int      neg;
	u64      mant;
	i32      exp10;
	int      sig_digits;
	int      any_digits;

	s = (const u8 *)str;
	i = 0;
	neg = 0;

	while (i < max_len && s[i] != 0 && mnc_is_space(s[i])) {
		i++;
	}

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

	/* Check inf / infinity / nan */
	if (mnc_match_ci3(s + i, max_len - i, 'i', 'n', 'f')) {
		*out_special = 1;
		return 1;
	}
	if (mnc_match_ci3(s + i, max_len - i, 'n', 'a', 'n')) {
		*out_special = 2;
		return 1;
	}

	mant = 0;
	exp10 = 0;
	sig_digits = 0;
	any_digits = 0;

	/* Integer digits */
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

	/* Fractional digits (suffix '.' with no fraction digits is valid) */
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

	/* Optional exponent e/E [+|-] digits */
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

	/* Trailing float suffix (f/F/l/L) is naturally ignored */
	*out_mant = mant;
	*out_exp10 = exp10;
	return 1;
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*********************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Normal) *
\*********************************************************/
static u64
scalar_sto_u64(cstr str, int base)
{
	return scalar_snto_u64(str, base, (usz)-1);
}

static i64
scalar_sto_i64(cstr str, int base)
{
	return scalar_snto_i64(str, base, (usz)-1);
}

static f64
scalar_sto_f64(cstr str)
{
	return scalar_snto_f64(str, (usz)-1);
}

static f32
scalar_sto_f32(cstr str)
{
	return scalar_snto_f32(str, (usz)-1);
}

/**********************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Counted) *
\**********************************************************/
static u64
scalar_snto_u64(cstr str, int base, usz max_len)
{
	int neg;
	int overflow;
	u64 mag;

	mag = scalar_parse_u64_core(str, max_len, base, &neg, &overflow);
	if (overflow) {
		return TSTD_U64_MAX;
	}
	return neg ? (u64)(0U - mag) : mag;
}

static i64
scalar_snto_i64(cstr str, int base, usz max_len)
{
	int neg;
	int overflow;
	u64 mag;
	u64 max_pos;
	u64 max_neg;

	mag = scalar_parse_u64_core(str, max_len, base, &neg, &overflow);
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

static f64
scalar_snto_f64(cstr str, usz max_len)
{
	int neg;
	int special;
	u64 mant;
	i32 exp10;
	f64 val;

	if (!mnc_parse_fp_parts(str, max_len, &neg, &special,
	                        &mant, &exp10)) {
		return 0.0;
	}
	if (special == 1) {
		return mnc_make_inf_f64(neg);
	}
	if (special == 2) {
		return mnc_make_nan_f64();
	}
	if (mant == 0) {
		return neg ? -0.0 : 0.0;
	}

	val = (f64)mant;
	if (exp10 > 0) {
		if (exp10 > 308) {
			return mnc_make_inf_f64(neg);
		}
		while (exp10 >= 22) {
			val *= 1e22;
			exp10 -= 22;
		}
		if (exp10 > 0) {
			val *= mnc_pow10_pos[exp10];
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
			val /= mnc_pow10_pos[nexp];
		}
	}

	return neg ? -val : val;
}

static f32
scalar_snto_f32(cstr str, usz max_len)
{
	int neg;
	int special;
	u64 mant;
	i32 exp10;
	f32 val;

	if (!mnc_parse_fp_parts(str, max_len, &neg, &special,
	                        &mant, &exp10)) {
		return 0.0f;
	}
	if (special == 1) {
		return mnc_make_inf_f32(neg);
	}
	if (special == 2) {
		return mnc_make_nan_f32();
	}
	if (mant == 0) {
		return neg ? -0.0f : 0.0f;
	}

	/* Direct 24-bit float scaling (avoids double-rounding via f64) */
	val = (f32)mant;
	if (exp10 > 0) {
		if (exp10 > 38) {
			return mnc_make_inf_f32(neg);
		}
		while (exp10 >= 10) {
			val *= 1e10f;
			exp10 -= 10;
		}
		if (exp10 > 0) {
			val *= mnc_pow10_pos_f32[exp10];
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
			val /= mnc_pow10_pos_f32[nexp];
		}
	}

	return neg ? -val : val;
}

/*********************************************************\
* [Scalar] Convert from Type to Ascii Prototypes (Normal) *
\*********************************************************/
static c8*
scalar_u64_tos(c8 *out, u64 value, int base)
{
	return scalar_u64_tosn(out, value, base, (usz)-1);
}

static c8*
scalar_i64_tos(c8 *out, i64 value, int base)
{
	return scalar_i64_tosn(out, value, base, (usz)-1);
}

static c8*
scalar_f64_tos(c8 *out, f64 value, int precision)
{
	return scalar_f64_tosn(out, value, precision, (usz)-1);
}

static c8*
scalar_f32_tos(c8 *out, f32 value, int precision)
{
	return scalar_f32_tosn(out, value, precision, (usz)-1);
}
/**********************************************************\
* [Scalar] Convert from Type to Ascii Prototypes (Counted) *
\**********************************************************/
static c8*
scalar_u64_tosn(c8 *out, u64 value, int base, usz max_len)
{
	c8  tmp[72];
	usz pos;
	usz len;
	usz i;

	if (out == (c8 *)0 || max_len == 0 || base < 2 || base > 36) {
		return (c8 *)0;
	}

	pos = sizeof(tmp);

	if (value == 0) {
		tmp[--pos] = '0';
	} else if (base == 10) {
		while (value >= 100U) {
			u32 rem;

			rem = (u32)(value % 100U);
			value /= 100U;
			pos -= 2;
			tmp[pos + 0] = mem_dec_pairs[rem * 2U + 0];
			tmp[pos + 1] = mem_dec_pairs[rem * 2U + 1];
		}
		if (value >= 10U) {
			u32 rem;

			rem = (u32)value;
			pos -= 2;
			tmp[pos + 0] = mem_dec_pairs[rem * 2U + 0];
			tmp[pos + 1] = mem_dec_pairs[rem * 2U + 1];
		} else {
			tmp[--pos] = (c8)('0' + (u32)value);
		}
	} else {
		u64 b;

		b = (u64)base;
		while (value != 0) {
			tmp[--pos] = mem_digits_36[value % b];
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

static c8*
scalar_i64_tosn(c8 *out, i64 value, int base, usz max_len)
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
		if (scalar_u64_tosn(out + 1, mag, base, max_len - 1) ==
		    (c8 *)0) {
			return (c8 *)0;
		}
		return out;
	}

	return scalar_u64_tosn(out, (u64)value, base, max_len);
}

static c8*
scalar_f64_tosn(c8 *out, f64 value, int precision, usz max_len)
{
	union { u64 u; f64 f; } bits;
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
		usz      slen_sp;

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
		/* Fallback for huge magnitudes outside u64 integer range */
		return scalar_i64_tosn(out, neg ? TSTD_I64_MIN : TSTD_I64_MAX,
		                       10, max_len);
	}

	scale = mnc_pow10_pos[precision];
	int_part = (u64)mag;
	frac_part = (u64)((mag - (f64)int_part) * scale + 0.5000000000001);
	if ((f64)frac_part >= scale) {
		int_part++;
		frac_part = 0;
	}

	pos = 0;
	if (neg) {
		tmp[pos++] = '-';
	}

	if (scalar_u64_tosn(tmp + pos, int_part, 10, sizeof(tmp) - pos) ==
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

static c8*
scalar_f32_tosn(c8 *out, f32 value, int precision, usz max_len)
{
	union { u32 u; f32 f; } bits;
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
		usz      slen_sp;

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
		return scalar_i64_tosn(out, neg ? TSTD_I64_MIN : TSTD_I64_MAX,
		                       10, max_len);
	}

	scale = mnc_pow10_pos_f32[precision];
	int_part = (u64)mag;
	frac_part = (u64)((mag - (f32)int_part) * scale + 0.500001f);
	if ((f32)frac_part >= scale) {
		int_part++;
		frac_part = 0;
	}

	pos = 0;
	if (neg) {
		tmp[pos++] = '-';
	}

	if (scalar_u64_tosn(tmp + pos, int_part, 10, sizeof(tmp) - pos) ==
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

/********************************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Normal - Wrappers) *
\********************************************************************/
static u32
scalar_sto_u32(cstr str, int base)
{
	return scalar_snto_u32(str, base, (usz)-1);
}

static i32
scalar_sto_i32(cstr str, int base)
{
	return scalar_snto_i32(str, base, (usz)-1);
}

static u16
scalar_sto_u16(cstr str, int base)
{
	return scalar_snto_u16(str, base, (usz)-1);
}

static i16
scalar_sto_i16(cstr str, int base)
{
	return scalar_snto_i16(str, base, (usz)-1);
}

static u8
scalar_sto_u8(cstr str, int base)
{
	return scalar_snto_u8(str, base, (usz)-1);
}

static i8
scalar_sto_i8(cstr str, int base)
{
	return scalar_snto_i8(str, base, (usz)-1);
}

/********************************************************************\
* [Scalar] Convert from Ascii to Type Prototypes (Counted - Wrappers) *
\********************************************************************/
static u32
scalar_snto_u32(cstr str, int base, usz max_len)
{
	u64 v;
	v = scalar_snto_u64(str, base, max_len);

	if (v < 0)
		return 0;
	if (v > TSTD_U32_MAX)
		return TSTD_U32_MAX;

	return (u32)v;
}

static i32
scalar_snto_i32(cstr str, int base, usz max_len)
{
	i64 v;
	v = scalar_snto_i64(str, base, max_len);

	if (v < TSTD_I32_MIN)
		return TSTD_I32_MIN;
	if (v > TSTD_I32_MAX)
		return TSTD_I32_MAX;

	return (i32)v;
}

static u16
scalar_snto_u16(cstr str, int base, usz max_len)
{
	u64 v;
	v = scalar_snto_u64(str, base, max_len);

	if (v < 0)
		return 0;
	if (v > TSTD_U16_MAX)
		return TSTD_U16_MAX;

	return (u16)v;
}

static i16
scalar_snto_i16(cstr str, int base, usz max_len)
{
	i64 v;
	v = scalar_snto_i64(str, base, max_len);

	if (v < TSTD_I16_MIN)
		return TSTD_I16_MIN;
	if (v > TSTD_I16_MAX)
		return TSTD_I16_MAX;

	return (i16)v;
}

static u8
scalar_snto_u8(cstr str, int base, usz max_len)
{
	u64 v;
	v = scalar_snto_u64(str, base, max_len);

	if (v < 0)
		return 0;
	if (v > TSTD_U8_MAX)
		return TSTD_U8_MAX;

	return (u8)v;
}

static i8
scalar_snto_i8(cstr str, int base, usz max_len)
{
	i64 v;
	v = scalar_snto_i64(str, base, max_len);

	if (v < TSTD_I8_MIN)
		return TSTD_I8_MIN;
	if (v > TSTD_I8_MAX)
		return TSTD_I8_MAX;

	return (i8)v;
}

/********************************************************************\
* [Scalar] Convert from Type To Ascii Prototypes (Normal - Wrappers) *
\********************************************************************/
static c8*
scalar_u32_tos(c8 *out, u32 value, int base)
{
	return scalar_u64_tosn(out, (u64)value, base, (usz)-1);
}

static c8*
scalar_i32_tos(c8 *out, i32 value, int base)
{
	return scalar_i64_tosn(out, (i64)value, base, (usz)-1);
}

static c8*
scalar_u16_tos(c8 *out, u16 value, int base)
{
	return scalar_u64_tosn(out, (u64)value, base, (usz)-1);
}

static c8*
scalar_i16_tos(c8 *out, i16 value, int base)
{
	return scalar_i64_tosn(out, (i64)value, base, (usz)-1);
}

static c8*
scalar_u8_tos(c8 *out, u8 value, int base)
{
	return scalar_u64_tosn(out, (u64)value, base, (usz)-1);
}

static c8*
scalar_i8_tos(c8 *out, i8 value, int base)
{
	return scalar_i64_tosn(out, (i64)value, base, (usz)-1);
}

/*********************************************************************\
* [Scalar] Convert from Type To Ascii Prototypes (Counted - Wrappers) *
\*********************************************************************/
static c8*
scalar_u32_tosn(c8 *out, u32 value, int base, usz max_len)
{
	return scalar_u64_tosn(out, (u64)value, base, max_len);
}

static c8*
scalar_i32_tosn(c8 *out, i32 value, int base, usz max_len)
{
	return scalar_i64_tosn(out, (i64)value, base, max_len);
}

static c8*
scalar_u16_tosn(c8 *out, u16 value, int base, usz max_len)
{
	return scalar_u64_tosn(out, (u64)value, base, max_len);
}

static c8*
scalar_i16_tosn(c8 *out, i16 value, int base, usz max_len)
{
	return scalar_i64_tosn(out, (i64)value, base, max_len);
}

static c8*
scalar_u8_tosn(c8 *out, u8 value, int base, usz max_len)
{
	return scalar_u64_tosn(out, (u64)value, base, max_len);
}

static c8*
scalar_i8_tosn(c8 *out, i8 value, int base, usz max_len)
{
	return scalar_i64_tosn(out, (i64)value, base, max_len);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CONV_CONV_H */

