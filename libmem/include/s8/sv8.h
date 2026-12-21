#ifndef INCLUDE_S8_SV8_H
#define INCLUDE_S8_SV8_H

/************************************************************************\
* For The Data Structures:     Goto Line 207
* For The Function Prototypes: Goto Line 317
* 
* sv8 (String View - Ascii) is a data structure designed to be the basis
* of immutable strings. While it is possible to manually modify the string
* inside this structure, it is not advise to do so. It would be best to
* use the s8 (String - Ascii) to do anything mutable.
*
* This file has these designs in mind:
*    - sv8 usage should not be complex to use.
*    - sv8 should be completely standalone with no external dependencies
*    - sv8 setup should allow CPU features through defines.
*        - The default is scalar if no defines is present
*
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- #define TSTD_MEMCMP(s1, s2, len)
*	- #define TSTD_MEMEQ(s1, s2, len)
*	- #define TSTD_MEMICMP(s1, s2, len)
*	- #define TSTD_MEMIEQ(s1, s2, len)
*
* STRING DEFINES:
*	- #define TSTD_STRLEN(str)
*	- #define TSTD_STRNLEN(str, maxlen)
*
* TYPE VALIDATION DEFINES:
*   - #define TSTD_SAFE_IS_BINARY(dst, maxlen)
*   - #define TSTD_SAFE_IS_OCTAL(dst, maxlen)
*   - #define TSTD_SAFE_IS_INTEGER(dst, maxlen)
*   - #define TSTD_SAFE_IS_HEXADECIMAL(dst, maxlen)
*   - #define TSTD_SAFE_IS_FLOATING_POINT(dst, maxlen)
*
* STRING TO TYPE DEFINES:
*   - #define TSTD_C8_TO_I64(str, maxlen, base)
*   - #define TSTD_C8_TO_U64(str, maxlen, base)
*   - #define TSTD_C8_TO_F64(str, maxlen)
*   - #define TSTD_C8_TO_F32(str, maxlen)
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

/*****************\
* Data Structures *
\*****************/
/* For Integer Flags */
#define SV8_BASE_MASK      0x003F

#define SV8_BASE_DEC       0x000A
#define SV8_BASE_HEX       0x0010
#define SV8_BASE_OCT       0x0008
#define SV8_BASE_BIN       0x0002

#define SV8_PREFIX_ENABLE  0x0100  /* Emit 0x / 0o / 0b when base is 16, 8, or 2 */
#define SV8_PREFIX_ISHEX   (S8_BASE_HEX | S8_PREFIX_ENABLE)
#define SV8_PREFIX_ISOCT   (S8_BASE_OCT | S8_PREFIX_ENABLE)
#define SV8_PREFIX_ISBIN   (S8_BASE_BIN | S8_PREFIX_ENABLE)

#define SV8_PREFIX_UPPER   0x0200  /* 0X, 0O, 0B (default is lowercase 0x, 0o, 0b) */
#define SV8_PREFIX_LOWER   0x0000

#define SV8_VALUE_UPPER    0x0400  /* DEADBEEF (default is lowercase deadbeef) */
#define SV8_VALUE_LOWER    0x0000

typedef union {
	void *ptr;
	char *str;
	u8   *p8;
	u16  *p16;
	u32  *p32;
	f32  *p32f;
	f64  *p64f;

	const void *cptr;
	const char *cstr;
	const u8   *cp8;
	const u16  *cp16;
	const u32  *cp32;
	const f32  *cp32f;
	const f64  *cp64f;
} s8data;

typedef struct {
	s8data data;
	usz    len;
} sv8;

/* Note: Modify Here! */
#define SV8_ERRCODE(X)       \
    X(SV8_ERROR_PARAMETER_OUT_IS_NULL)                            \
    X(SV8_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
    X(SV8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL)                  \
    X(SV8_ERROR_PARAMETER_STRING_IS_NULL)                         \
    X(SV8_ERROR_PARAMETER_STRING_1_IS_NULL)                       \
    X(SV8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL)                \
    X(SV8_ERROR_PARAMETER_STRING_2_IS_NULL)                       \
    X(SV8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL)                \
    X(SV8_ERROR_PARAMETER_SOURCE_IS_NULL)                         \
    X(SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL)                  \
    X(SV8_ERROR_PARAMETER_DESTINATION_IS_NULL)                    \
    X(SV8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL)             \
    X(SV8_ERROR_PARAMETER_FORMAT_IS_NULL)                         \
    X(SV8_ERROR_PARAMETER_BUFFER_LENGTH_IS_INSUFFICIENT)          \
    X(SV8_ERROR_PARAMETER_STRING_LENGTH_IS_INSUFFICIENT)          \
    X(SV8_ERROR_PARAMETER_STRING_1_LENGTH_IS_INSUFFICIENT)        \
    X(SV8_ERROR_PARAMETER_STRING_2_LENGTH_IS_INSUFFICIENT)        \
    X(SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT)          \
    X(SV8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT)     \
    X(SV8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(SV8_ERROR_PARAMETER_STRING_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(SV8_ERROR_PARAMETER_STRING_1_MAX_LENGTH_IS_INSUFFICIENT)    \
    X(SV8_ERROR_PARAMETER_STRING_2_MAX_LENGTH_IS_INSUFFICIENT)    \
    X(SV8_ERROR_PARAMETER_SOURCE_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(SV8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) \
    X(SV8_ERROR_PARAMETER_LENGTH_IS_INSUFFICIENT)                 \
    X(SV8_ERROR_PARAMETER_BUFFER_LENGTH_WAS_ZERO)                 \
    X(SV8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO)                 \
    X(SV8_ERROR_PARAMETER_STRING_VIEWER_IS_NULL)                  \
    X(SV8_ERROR_RESULT_VALUE_IS_POSITIVE_INF)                     \
    X(SV8_ERROR_RESULT_VALUE_IS_POSITIVE_NAN)                     \
    X(SV8_ERROR_RESULT_VALUE_IS_POSITIVE_NANQ)                    \
    X(SV8_ERROR_RESULT_VALUE_IS_NEGATIVE_INF)                     \
    X(SV8_ERROR_RESULT_VALUE_IS_NEGATIVE_NAN)                     \
    X(SV8_ERROR_RESULT_VALUE_IS_NEGATIVE_NANQ)                    \
    X(SV8_ERROR_SOURCE_IS_NOT_AN_INTEGER)                         \
    X(SV8_ERROR_SOURCE_IS_NOT_A_FLOATING_POINT)                   \
    X(SV8_ERROR_INCOMPLETE_DATA)                                  \
    X(SV8_ERROR_LAST)

/* Note: DO NOT MODIFY HERE */
#define SV8_ENUM_ITEM(name) name,
#define SV8_STRING_CASE(name) case name: return #name;

#define SV8_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
    typedef enum EnumName {                                      \
		SV8_CMP_LT_OR_ISEQ_NEG = -1,                              \
		SV8_OK_OR_NEQ = 0,                                        \
		SV8_CMP_GT_OR_ISEQ = 1,                                   \
		Items(SV8_ENUM_ITEM)                                      \
		SV8_ERROR_COUNT                                           \
	} EnumName;                                                  \
    static const char *FunctionName(EnumName code)               \
    {                                                            \
        switch (code) {                                          \
			case SV8_OK_OR_NEQ: return "No Error";                \
            Items(SV8_STRING_CASE)                                \
			case SV8_ERROR_COUNT: return "Internal: Error Count"; \
            default: return "UNKNOWN_ERROR";                     \
        }                                                        \
    }
SV8_CREATE_ERROR_CODES(ErrorSV8, sv8err_tos, SV8_ERRCODE)

/*****************\
* Char Prototypes *
\*****************/
static int
c8_is_whitespace(c8 v);

static int
c8_is_control(c8 v);

static int
c8_is_binary(c8 v);

static int
c8_is_octal(c8 v);

static int
c8_is_numeric(c8 v);

static int
c8_is_hexadecimal(c8 v);

static int
c8_is_upper(c8 v);

static int
c8_is_lower(c8 v);

static int
c8_is_alpha(c8 v);

static int
c8_is_alpha_numeric(c8 v);

static int
c8_is_symbol(c8 v);

static int
c8_is_tab(c8 v);

static int
c8_is_cr(c8 v);

static int
c8_is_lf(c8 v);

static int
c8_is_crlf(cstr str);

/*******************************\
* SV8 Prototypes: Initialization *
\*******************************/
static ErrorSV8
sv8_init(sv8 *out, cstr ptr, usz len);

/****************************************\
* SV8 Prototypes: Comparison - C Strings *
\****************************************/
static ErrorSV8
sv8_cmp_cstr(sv8 s1, cstr s2, usz len);

static ErrorSV8
sv8_icmp_cstr(sv8 s1, cstr s2, usz len);

static ErrorSV8
sv8_eq_cstr(sv8 s1, cstr s2, usz len);

static ErrorSV8
sv8_ieq_cstr(sv8 s1, cstr s2, usz len);

/******************************************\
* SV8 Prototypes: Comparison - String View *
\******************************************/
static ErrorSV8
sv8_cmp(sv8 s1, sv8 s2, usz len);

static ErrorSV8
sv8_icmp(sv8 s1, sv8 s2, usz len);

static ErrorSV8
sv8_eq(sv8 s1, sv8 s2, usz len);

static ErrorSV8
sv8_ieq(sv8 s1, sv8 s2, usz len);

static ErrorSV8
sv8_isbinary(sv8 src);

static ErrorSV8
sv8_isoctal(sv8 src);

static ErrorSV8
sv8_isinteger(sv8 src);

static ErrorSV8
sv8_ishex(sv8 src);

static ErrorSV8
sv8_isfloat(sv8 src);

/*****************************\
* S8 Prototypes: Type Getters *
\*****************************/
static ErrorSV8
sv8_get_i64(i64 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_u64(u64 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_i32(i32 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_u32(u32 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_i16(i16 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_u16(u16 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_i8(i8 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_u8(u8 *out, sv8 src, int flags);

static ErrorSV8
sv8_get_f32(f32 *out, sv8 src);

static ErrorSV8
sv8_get_f64(f64 *out, sv8 src, int precision);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/* Look-Up Table for c8_* getters.*/
#define C8_WS      0x01U /* ' ', '\t', '\n', '\v', '\f', '\r' */
#define C8_CTRL    0x02U /* 0x00..0x1F, 0x7F */
#define C8_BIN     0x04U /* '0'..'1' */
#define C8_OCT     0x08U /* '0'..'7' */
#define C8_NUM     0x10U /* '0'..'9' */
#define C8_HEX_AF  0x20U /* 'A'..'F', 'a'..'f' */
#define C8_UPP     0x40U /* 'A'..'Z' */
#define C8_LOW     0x80U /* 'a'..'z' */
#define C8_HEX     (C8_NUM | C8_HEX_AF)
#define C8_ALPHA   (C8_UPP | C8_LOW)
#define C8_ALNUM   (C8_UPP | C8_LOW | C8_NUM)
static const u8 c8_ctype_lut[256] = {
	/* 0x00..0x0F (0x09..0x0D = WS | CTRL = 0x03, others CTRL = 0x02) */
	0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
	0x02, 0x03, 0x03, 0x03, 0x03, 0x03, 0x02, 0x02,
	/* 0x10..0x1F (all CTRL = 0x02) */
	0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
	0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
	/* 0x20..0x2F (' ' = WS = 0x01, '!'..'/' = symbol = 0x00) */
	0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* 0x30..0x3F ('0'..'1'=0x1C, '2'..'7'=0x18, '8'..'9'=0x10, ':'..'?'=0x00) */
	0x1C, 0x1C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18,
	0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* 0x40..0x4F ('@'=0x00, 'A'..'F'=UPP|HEX_AF=0x60, 'G'..'O'=UPP=0x40) */
	0x00, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x40,
	0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
	/* 0x50..0x5F ('P'..'Z'=UPP=0x40, '['..'_'=symbol=0x00) */
	0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
	0x40, 0x40, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
	/* 0x60..0x6F ('`'=0x00, 'a'..'f'=LOW|HEX_AF=0xA0, 'g'..'o'=LOW=0x80) */
	0x00, 0xA0, 0xA0, 0xA0, 0xA0, 0xA0, 0xA0, 0x80,
	0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
	/* 0x70..0x7F ('p'..'z'=LOW=0x80, '{'..'~'=0x00, 0x7F=CTRL=0x02) */
	0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
	0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x02,
	/* 0x80..0xFF (non-ASCII bytes = 0x00) */
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

#ifndef TSTD_MEMCMP
	#define TSTD_MEMCMP(s1, s2, len) __s8_scalar_mcmp(s1, s2, len)

	static int
	__s8_scalar_mcmp(const void *s1, const void *s2, usz len)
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
#endif /* TSTD_MEMCMP */

#ifndef TSTD_MEMEQ
	#define TSTD_MEMEQ(s1, s2, len) __s8_scalar_meq(s1, s2, len)

	static int
	__s8_scalar_meq(const void *s1, const void *s2, usz len)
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
#endif /* TSTD_MEMEQ */

#ifndef TSTD_STRLEN
	#define TSTD_STRLEN(str) __s8_scalar_slen(str)
	static usz
	__s8_scalar_slen(cstr str)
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
#endif /* TSTD_STRLEN */

#ifndef TSTD_STRNLEN
	#define TSTD_STRNLEN(str, maxlen) __s8_scalar_snlen(str, maxlen)
	static usz
	__s8_scalar_snlen(const c8 *str, usz max_len)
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
#endif /* TSTD_STRNLEN */

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/***********************\
* Step #1: Preparations *
\***********************/
#ifndef TSTD_MEMICMP
	#define __S8_SCALAR_FN_USING_FOLD_LOWER
#endif /* TSTD_MEMICMP */

#ifndef TSTD_MEMIEQ
	#define __S8_SCALAR_FN_USING_FOLD_LOWER
#endif /* TSTD_MEMIEQ */

#ifndef TSTD_SAFE_IS_BINARY
	#define __S8_SCALAR_FN_USING_LUT 1
	#define __S8_SCALAR_FN_USING_VALID_INT_SUFFIX 1
#endif /* TSTD_SAFE_IS_BINARY */

#ifndef TSTD_SAFE_IS_OCTAL
	#define __S8_SCALAR_FN_USING_LUT 1
	#define __S8_SCALAR_FN_USING_VALID_INT_SUFFIX 1
#endif /* TSTD_SAFE_IS_OCTAL */

#ifndef TSTD_SAFE_IS_INTEGER
	#define __S8_SCALAR_FN_USING_LUT 1
	#define __S8_SCALAR_FN_USING_VALID_INT_SUFFIX 1
#endif /* TSTD_SAFE_IS_INTEGER */

#ifndef TSTD_SAFE_IS_HEXADECIMAL
	#define __S8_SCALAR_FN_USING_LUT 1
	#define __S8_SCALAR_FN_USING_VALID_INT_SUFFIX 1
#endif /* TSTD_SAFE_IS_HEXADECIMAL */

#ifndef TSTD_SAFE_IS_FLOATING_POINT
	#define __S8_SCALAR_FN_USING_LUT 1
	#define __S8_SCALAR_FN_USING_VALID_INT_SUFFIX 1
#endif /* TSTD_SAFE_IS_FLOATING_POINT */

#ifndef TSTD_C8_TO_I64
	#define __S8_SCALAR_FN_USING_PARSE_U64_CORE
	#define __S8_SCALAR_FN_USING_IS_SPACE
#endif /* TSTD_C8_TO_I64 */

#ifndef TSTD_C8_TO_U64
	#define __S8_SCALAR_FN_USING_PARSE_U64_CORE
	#define __S8_SCALAR_FN_USING_IS_SPACE
#endif /* TSTD_C8_TO_U64 */

#ifndef TSTD_C8_TO_F64
	#define __S8_SCALAR_FN_USING_SCALAR_FP_PARTS
	#define __S8_SCALAR_FN_USING_F64_POW10_POS
#endif /* TSTD_C8_TO_F64 */

#ifndef TSTD_C8_TO_F32
	#define __S8_SCALAR_FN_USING_SCALAR_FP_PARTS
	#define __S8_SCALAR_FN_USING_F32_POW10_POS
#endif /* TSTD_C8_TO_F32 */

/******************************************\
* Step #2: Prereq Data & Definitions Setup *
\******************************************/
#ifdef __S8_SCALAR_FN_USING_LUT
	#define __S8_MCT_NUM   0x01U /* '0'..'9' */
	#define __S8_MCT_HEX   0x08U /* '0'..'9', 'a'..'f', 'A'..'F' */
	#define __S8_MCT_OCT   0x10U /* '0'..'7' */
	#define __S8_MCT_BIN   0x80U /* '0'..'1' */

	static const u8 __s8_is_lut[256] = {
		/* 0x00..0x0F */
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x40, 0x40, 0x00, 0x00, 0x40, 0x00, 0x00,
		/* 0x10..0x1F */
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		/* 0x20..0x2F (' ' .. '/') */
		0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		/* 0x30..0x3F ('0'..'1' = 0xF9, '2'..'7' = 0x79, '8'..'9' = 0x69, ':'..'?' = 0x60) */
		0xF9, 0xF9, 0x79, 0x79, 0x79, 0x79, 0x79, 0x79,
		0x69, 0x69, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		/* 0x40..0x4F ('@' = 0x60, 'A'..'F' = 0x6C, 'G'..'O' = 0x64) */
		0x60, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x64,
		0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64,
		/* 0x50..0x5F ('P'..'Z' = 0x64, '['..'_' = 0x60) */
		0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64,
		0x64, 0x64, 0x64, 0x60, 0x60, 0x60, 0x60, 0x60,
		/* 0x60..0x6F ('`' = 0x60, 'a'..'f' = 0x6A, 'g'..'o' = 0x62) */
		0x60, 0x6A, 0x6A, 0x6A, 0x6A, 0x6A, 0x6A, 0x62,
		0x62, 0x62, 0x62, 0x62, 0x62, 0x62, 0x62, 0x62,
		/* 0x70..0x7F ('p'..'z' = 0x62, '{'..'~' = 0x60, 0x7F DEL = 0x00) */
		0x62, 0x62, 0x62, 0x62, 0x62, 0x62, 0x62, 0x62,
		0x62, 0x62, 0x62, 0x60, 0x60, 0x60, 0x60, 0x00,
		/* 0x80..0xFF (non-ASCII: all 0) */
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
		0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
	};
#endif /* __S8_SCALAR_FN_USING_LUT */

#ifdef __S8_SCALAR_FN_USING_F64_POW10_POS
static const f64 __s8_pow10_pos[23] = {
	1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,
	1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
	1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
};
#endif /* __S8_SCALAR_FN_USING_F64_POW10_POS */

#ifdef __S8_SCALAR_FN_USING_F32_POW10_POS
static const f32 __s8_pow10_pos_f32[11] = {
	1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f,
	1e6f, 1e7f, 1e8f, 1e9f, 1e10f
};
#endif /* __S8_SCALAR_FN_USING_F32_POW10_POS */

#ifdef __S8_SCALAR_FN_USING_VALID_INT_SUFFIX
	static int
	__s8_valid_int_suffix(const u8 *p, usz rem)
	{
		int has_u;
		int l_count;

		has_u = 0;
		l_count = 0;

		while (rem > 0 && *p != 0) {
			u8 c;

			c = *p;
			if (c == 'u' || c == 'U') {
				if (has_u) {
					return 0;
				}
				has_u = 1;
				p++;
				rem--;
			} else if (c == 'l' || c == 'L') {
				if (l_count != 0) {
					return 0;
				}
				l_count = 1;
				p++;
				rem--;
				if (rem > 0 && (*p == c)) {
					l_count = 2;
					p++;
					rem--;
				}
			} else {
				return 0;
			}
		}

		return 1;
	}
#endif /* __S8_SCALAR_FN_USING_VALID_INT_SUFFIX */

#ifdef __S8_SCALAR_FN_USING_FOLD_LOWER
	static u8
	__s8_fold_lower(u8 c)
	{
		return (u8)((c >= 'A' && c <= 'Z') ? (c + 32U) : c);
	}
#endif /* __S8_SCALAR_FN_USING_FOLD_LOWER */

#ifdef __S8_SCALAR_FN_USING_IS_SPACE
	static int
	__s8_is_space(u8 c)
	{
		return (c == ' ' || (c >= '\t' && c <= '\r')) ? 1 : 0;
	}
#endif /* __S8_SCALAR_FN_USING_IS_SPACE */

#ifdef __S8_SCALAR_FN_USING_PARSE_U64_CORE
	#define __S8_MNC_U64_MAX (~(u64)0)
	#define __S8_MNC_I64_MAX ((i64)(__S8_MNC_U64_MAX >> 1))
	#define __S8_MNC_I64_MIN ((i64)(~(__S8_MNC_U64_MAX >> 1)))

	static const u8 __s8_digit_val[256] = {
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

	static u64
	__s8_scalar_parse_u64_core(cstr str, usz max_len, int base, int *out_neg,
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

		while (i < max_len && s[i] != 0 && __s8_is_space(s[i])) {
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
			if ((p == 'x' || p == 'X') && __s8_digit_val[s[i + 2]] < 16) {
				eff_base = 16;
				i += 2;
			} else if ((p == 'o' || p == 'O') &&
			           __s8_digit_val[s[i + 2]] < 8) {
				eff_base = 8;
				i += 2;
			} else if ((p == 'b' || p == 'B') &&
			           __s8_digit_val[s[i + 2]] < 2) {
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
		cutoff = __S8_MNC_U64_MAX / (u64)eff_base;
		cutlim = (u32)(__S8_MNC_U64_MAX % (u64)eff_base);

		while (i < max_len && s[i] != 0) {
			u32 d;

			d = (u32)__s8_digit_val[s[i]];
			if (d >= (u32)eff_base) {
				break;
			}
			if (acc > cutoff || (acc == cutoff && d > cutlim)) {
				overflow = 1;
				acc = __S8_MNC_U64_MAX;
			} else if (!overflow) {
				acc = acc * (u64)eff_base + (u64)d;
			}
			i++;
		}

		*out_neg = neg;
		*out_overflow = overflow;
		return acc;
	}
#endif /* __S8_SCALAR_FN_USING_PARSE_U64_CORE */

#ifdef __S8_SCALAR_FN_USING_SCALAR_FP_PARTS
	static int
	__s8_match_ci3(const u8 *s, usz rem, c8 a, c8 b, c8 c)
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
	__s8_parse_fp_parts(cstr str, usz max_len, int *out_neg, int *out_special,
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

		while (i < max_len && s[i] != 0 && __s8_is_space(s[i])) {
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
		if (__s8_match_ci3(s + i, max_len - i, 'i', 'n', 'f')) {
			*out_special = 1;
			return 1;
		}
		if (__s8_match_ci3(s + i, max_len - i, 'n', 'a', 'n')) {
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
#endif

/*****************************\
* Step #3: Define Definitions *
\*****************************/
#ifndef TSTD_MEMICMP
	#define TSTD_MEMICMP(s1, s2, len) __s8_scalar_micmp(s1, s2, len)

	static int
	__s8_scalar_micmp(const void *s1, const void *s2, usz len)
	{
		const u8  *p1;
		const u8  *p2;
		const usz *w1;
		const usz *w2;

		if (s1 == s2 || len == 0) {
			return 0;
		}

		p1 = (const u8 *)s1;
		p2 = (const u8 *)s2;

		if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
			while (((usz)p1 & (sizeof(usz) - 1)) != 0 && len > 0) {
				u8 c1;
				u8 c2;

				c1 = __s8_fold_lower(*p1);
				c2 = __s8_fold_lower(*p2);
				if (c1 != c2) {
					return (int)c1 - (int)c2;
				}
				p1++;
				p2++;
				len--;
			}

			w1 = (const usz *)p1;
			w2 = (const usz *)p2;
			while (len >= sizeof(usz) && *w1 == *w2) {
				w1++;
				w2++;
				len -= sizeof(usz);
			}
			p1 = (const u8 *)w1;
			p2 = (const u8 *)w2;
		}

		while (len > 0) {
			u8 c1;
			u8 c2;

			c1 = __s8_fold_lower(*p1);
			c2 = __s8_fold_lower(*p2);
			if (c1 != c2) {
				return (int)c1 - (int)c2;
			}
			p1++;
			p2++;
			len--;
		}

		return 0;
	}
#endif /* TSTD_MEMICMP */

#ifndef TSTD_MEMIEQ
	#define TSTD_MEMIEQ(s1, s2, len) __s8_scalar_mieq(s1, s2, len)

	static int
	__s8_scalar_mieq(const void *s1, const void *s2, usz len)
	{
		const u8  *p1;
		const u8  *p2;
		const usz *w1;
		const usz *w2;
		usz       ones;
		usz       case_mask;

		if (s1 == s2 || len == 0) {
			return 1;
		}

		p1 = (const u8 *)s1;
		p2 = (const u8 *)s2;

		if (((usz)p1 & (sizeof(usz) - 1)) == ((usz)p2 & (sizeof(usz) - 1))) {
			while (((usz)p1 & (sizeof(usz) - 1)) != 0 && len > 0) {
				if (__s8_fold_lower(*p1) != __s8_fold_lower(*p2)) {
					return 0;
				}
				p1++;
				p2++;
				len--;
			}

			ones = (usz)-1 / 255U;
			case_mask = ones * 0x20U;
			w1 = (const usz *)p1;
			w2 = (const usz *)p2;

			while (len >= sizeof(usz)) {
				usz x;
				usz y;
				usz diff;

				x = *w1;
				y = *w2;
				diff = x ^ y;
				if (diff != 0) {
					/* Reject immediately if any non-case bit differs */
					if ((diff & ~case_mask) != 0) {
						return 0;
					}
					/* Only bit 0x20 differed: verify those bytes are 'a'..'z' */
					p1 = (const u8 *)w1;
					p2 = (const u8 *)w2;
					{
						usz k;
						for (k = 0; k < sizeof(usz); k++) {
							if (__s8_fold_lower(p1[k]) !=
							    __s8_fold_lower(p2[k])) {
								return 0;
							}
						}
					}
				}
				w1++;
				w2++;
				len -= sizeof(usz);
			}
			p1 = (const u8 *)w1;
			p2 = (const u8 *)w2;
		}

		while (len > 0) {
			if (__s8_fold_lower(*p1) != __s8_fold_lower(*p2)) {
				return 0;
			}
			p1++;
			p2++;
			len--;
		}

		return 1;
}
#endif /* TSTD_MEMIEQ */

#ifndef TSTD_SAFE_IS_BINARY
	#define TSTD_SAFE_IS_BINARY(str, maxlen) __s8_scalar_snis_bin(str, maxlen)

	static int
	__s8_scalar_snis_bin(cstr str, usz max_len)
	{
		const u8 *s;
		usz      i;
		usz      digits;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		i = 0;
		if (s[i] == '+' || s[i] == '-') {
			i++;
		}

		/* Optional 0b / 0B prefix */
		if (i + 1 < max_len && s[i] == '0' &&
		    (s[i + 1] == 'b' || s[i + 1] == 'B')) {
			i += 2;
		}

		digits = 0;
		while (i < max_len && s[i] != 0 &&
		       (__s8_is_lut[s[i]] & __S8_MCT_BIN) != 0) {
			digits++;
			i++;
		}

		if (digits == 0) {
			return 0;
		}
		if (i == max_len || s[i] == 0) {
			return 1;
		}

		return __s8_valid_int_suffix(s + i, max_len - i);
	}
#endif /* TSTD_SAFE_IS_BINARY */

#ifndef TSTD_SAFE_IS_OCTAL
	#define TSTD_SAFE_IS_OCTAL(str, maxlen) __s8_scalar_snis_oct(str, maxlen)

	static int
	__s8_scalar_snis_oct(cstr str, usz max_len)
	{
		const u8 *s;
		usz      i;
		usz      digits;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		i = 0;
		if (s[i] == '+' || s[i] == '-') {
			i++;
		}

		digits = 0;
		/* Optional 0o / 0O or leading 0 prefix */
		if (i < max_len && s[i] == '0') {
			if (i + 1 < max_len && (s[i + 1] == 'o' || s[i + 1] == 'O')) {
				i += 2;
			} else {
				/* Leading '0' counts as a valid octal digit itself */
				digits = 1;
				i++;
			}
		}

		while (i < max_len && s[i] != 0 &&
		       (__s8_is_lut[s[i]] & __S8_MCT_OCT) != 0) {
			digits++;
			i++;
		}

		if (digits == 0) {
			return 0;
		}
		if (i == max_len || s[i] == 0) {
			return 1;
		}

		return __s8_valid_int_suffix(s + i, max_len - i);
	}
#endif /* TSTD_SAFE_IS_OCTAL */

#ifndef TSTD_SAFE_IS_INTEGER
	#define TSTD_SAFE_IS_INTEGER(str, maxlen) __s8_scalar_snis_int(str, maxlen)

	static int
	__s8_scalar_snis_int(cstr str, usz max_len)
	{
		const u8 *s;
		usz      i;
		usz      digits;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		i = 0;
		if (s[i] == '+' || s[i] == '-') {
			i++;
		}

		digits = 0;
		while (i < max_len && s[i] != 0 &&
		       (__s8_is_lut[s[i]] & __S8_MCT_NUM) != 0) {
			digits++;
			i++;
		}

		if (digits == 0) {
			return 0;
		}
		if (i == max_len || s[i] == 0) {
			return 1;
		}

		return __s8_valid_int_suffix(s + i, max_len - i);
	}
#endif /* TSTD_SAFE_IS_INTEGER */

#ifndef TSTD_SAFE_IS_HEXADECIMAL
	#define TSTD_SAFE_IS_HEXADECIMAL(str, maxlen) __s8_scalar_snis_hex(str, maxlen)

	static int
	__s8_scalar_snis_hex(cstr str, usz max_len)
	{
		const u8 *s;
		usz      i;
		usz      digits;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		i = 0;
		if (s[i] == '+' || s[i] == '-') {
			i++;
		}

		/* Optional 0x / 0X prefix */
		if (i + 1 < max_len && s[i] == '0' &&
		    (s[i + 1] == 'x' || s[i + 1] == 'X')) {
			i += 2;
		}

		digits = 0;
		while (i < max_len && s[i] != 0 &&
		       (__s8_is_lut[s[i]] & __S8_MCT_HEX) != 0) {
			digits++;
			i++;
		}

		if (digits == 0) {
			return 0;
		}
		if (i == max_len || s[i] == 0) {
			return 1;
		}

		return __s8_valid_int_suffix(s + i, max_len - i);
	}
#endif /* TSTD_SAFE_IS_HEXADECIMAL */

#ifndef TSTD_SAFE_IS_FLOATING_POINT
	#define TSTD_SAFE_IS_FLOATING_POINT(str, maxlen) __s8_scalar_snis_fp(str, maxlen)

	static int
	__s8_scalar_snis_fp(cstr str, usz max_len)
	{
		const u8 *s;
		usz      i;
		usz      digits;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		i = 0;
		if (s[i] == '+' || s[i] == '-') {
			i++;
		}

		digits = 0;
		while (i < max_len && s[i] != 0 &&
		       (__s8_is_lut[s[i]] & __S8_MCT_NUM) != 0) {
			digits++;
			i++;
		}

		/* Optional fractional part */
		if (i < max_len && s[i] == '.') {
			i++;
			while (i < max_len && s[i] != 0 &&
			       (__s8_is_lut[s[i]] & __S8_MCT_NUM) != 0) {
				digits++;
				i++;
			}
		}

		if (digits == 0) {
			return 0;
		}

		/* Optional exponent part (e/E [+|-] digits) */
		if (i < max_len && (s[i] == 'e' || s[i] == 'E')) {
			usz exp_digits;

			i++;
			if (i < max_len && (s[i] == '+' || s[i] == '-')) {
				i++;
			}
			exp_digits = 0;
			while (i < max_len && s[i] != 0 &&
			       (__s8_is_lut[s[i]] & __S8_MCT_NUM) != 0) {
				exp_digits++;
				i++;
			}
			if (exp_digits == 0) {
				return 0;
			}
		}

		if (i == max_len || s[i] == 0) {
			return 1;
		}

		/* Optional single float suffix (f/F/l/L); rejects u/U, ll/LL, etc. */
		if (s[i] == 'f' || s[i] == 'F' || s[i] == 'l' || s[i] == 'L') {
			i++;
			return (i == max_len || s[i] == 0) ? 1 : 0;
		}

		return 0;
	}
#endif /* TSTD_SAFE_IS_FLOATING_POINT */

#ifndef TSTD_C8_TO_I64
	#define TSTD_C8_TO_I64(str, maxlen, base) __s8_scalar_snto_i64(str, maxlen, base)

	static i64
	__s8_scalar_snto_i64(cstr str, usz max_len, int base)
	{
		int neg;
		int overflow;
		u64 mag;
		u64 max_pos;
		u64 max_neg;

		mag = __s8_scalar_parse_u64_core(str, max_len, base, &neg, &overflow);
		max_pos = (u64)__S8_MNC_I64_MAX;
		max_neg = max_pos + 1U;

		if (neg) {
			if (overflow || mag >= max_neg) {
				return __S8_MNC_I64_MIN;
			}
			return (i64)(0U - mag);
		}
		if (overflow || mag > max_pos) {
			return __S8_MNC_I64_MAX;
		}
		return (i64)mag;
	}
#endif /* TSTD_C8_TO_I64 */

#ifndef TSTD_C8_TO_U64
	#define TSTD_C8_TO_U64(str, maxlen, base) __s8_scalar_snto_u64(str, maxlen, base)

	static u64
	__s8_scalar_snto_u64(cstr str, usz max_len, int base)
	{
		int neg;
		int overflow;
		u64 mag;

		mag = __s8_scalar_parse_u64_core(str, max_len, base, &neg, &overflow);
		if (overflow) {
			return __S8_MNC_U64_MAX;
		}
		return neg ? (u64)(0U - mag) : mag;
	}
#endif /* TSTD_C8_TO_U64 */

#ifndef TSTD_C8_TO_F64
	#define TSTD_C8_TO_F64(str, maxlen) __s8_scalar_snto_f64(str, maxlen)

	static f64
	__s8_make_inf_f64(int neg)
	{
		union { u64 u; f64 f; } v;

		v.u = ((u64)0x7FF00000U << 32);
		if (neg) {
			v.u |= ((u64)0x80000000U << 32);
		}
		return v.f;
	}
	
	static f64
	__s8_make_nan_f64(void)
	{
		union { u64 u; f64 f; } v;

		v.u = ((u64)0x7FF80000U << 32);
		return v.f;
	}

	static f64
	__s8_scalar_snto_f64(cstr str, usz max_len)
	{
		int neg;
		int special;
		u64 mant;
		i32 exp10;
		f64 val;

		if (!__s8_parse_fp_parts(str, max_len, &neg, &special,
		                        &mant, &exp10)) {
			return 0.0;
		}
		if (special == 1) {
			return __s8_make_inf_f64(neg);
		}
		if (special == 2) {
			return __s8_make_nan_f64();
		}
		if (mant == 0) {
			return neg ? -0.0 : 0.0;
		}

		val = (f64)mant;
		if (exp10 > 0) {
			if (exp10 > 308) {
				return __s8_make_inf_f64(neg);
			}
			while (exp10 >= 22) {
				val *= 1e22;
				exp10 -= 22;
			}
			if (exp10 > 0) {
				val *= __s8_pow10_pos[exp10];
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
				val /= __s8_pow10_pos[nexp];
			}
		}

		return neg ? -val : val;
	}
#endif

#ifndef TSTD_C8_TO_F32
	#define TSTD_C8_TO_F32(str, maxlen) __s8_scalar_snto_f32(str, maxlen)

	static f32
	__s8_make_inf_f32(int neg)
	{
		union { u32 u; f32 f; } v;

		v.u = 0x7F800000U;
		if (neg) {
			v.u |= 0x80000000U;
		}
		return v.f;
	}

	static f32
	__s8_make_nan_f32(void)
	{
		union { u32 u; f32 f; } v;

		v.u = 0x7FC00000U;
		return v.f;
	}

	static f32
	__s8_scalar_snto_f32(cstr str, usz max_len)
	{
		int neg;
		int special;
		u64 mant;
		i32 exp10;
		f32 val;

		if (!__s8_parse_fp_parts(str, max_len, &neg, &special,
		                        &mant, &exp10)) {
			return 0.0f;
		}
		if (special == 1) {
			return __s8_make_inf_f32(neg);
		}
		if (special == 2) {
			return __s8_make_nan_f32();
		}
		if (mant == 0) {
			return neg ? -0.0f : 0.0f;
		}

		/* Direct 24-bit float scaling (avoids double-rounding via f64) */
		val = (f32)mant;
		if (exp10 > 0) {
			if (exp10 > 38) {
				return __s8_make_inf_f32(neg);
			}
			while (exp10 >= 10) {
				val *= 1e10f;
				exp10 -= 10;
			}
			if (exp10 > 0) {
				val *= __s8_pow10_pos_f32[exp10];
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
				val /= __s8_pow10_pos_f32[nexp];
			}
		}

		return neg ? -val : val;
	}
#endif /* TSTD_C8_TO_F32 */

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*****************\
* Char Prototypes *
\*****************/
static int
c8_is_whitespace(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_WS) != 0;
}

static int
c8_is_control(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_CTRL) != 0;
}

static int
c8_is_binary(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_BIN) != 0;
}

static int
c8_is_octal(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_OCT) != 0;
}

static int
c8_is_numeric(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_NUM) != 0;
}

static int
c8_is_hexadecimal(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_HEX) != 0;
}

static int
c8_is_upper(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_UPP) != 0;
}

static int
c8_is_lower(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_LOW) != 0;
}

static int
c8_is_alpha(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_ALPHA) != 0;
}

static int
c8_is_alpha_numeric(c8 v)
{
	return (c8_ctype_lut[(u8)v] & C8_ALNUM) != 0;
}

static int
c8_is_symbol(c8 v)
{
	u8 u;

	u = (u8)v;
	return (u < 0x80U && c8_ctype_lut[u] == 0) ? 1 : 0;
}

static int
c8_is_tab(c8 v)
{
	return v == '\t';
}

static int
c8_is_cr(c8 v)
{
	return v == '\r';
}

static int
c8_is_lf(c8 v)
{
	return v == '\n';
}

static int
c8_is_crlf(cstr str)
{
	return str && (*str == '\r') && (*(str+1) == '\n');
}

/*******************************\
* S8 Prototypes: Initialization *
\*******************************/
static ErrorSV8
sv8_init(sv8 *out, cstr src, usz len)
{
	if (out == (sv8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src == (cstr)0 && len > 0) {
		return SV8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	out->data.cstr = src;
	out->len = len;
	return SV8_OK_OR_NEQ;
}

/***************************\
* S8 Prototypes: Comparison *
\***************************/
static ErrorSV8
sv8_cmp(sv8 s1, sv8 s2, usz len)
{
	usz n1;
	usz n2;
	usz n;
	int rc;

	if (len > 0) {
		if (s1.len < len) {
			return SV8_ERROR_PARAMETER_STRING_1_LENGTH_IS_INSUFFICIENT;
		}
		if (s2.len < len) {
			return SV8_ERROR_PARAMETER_STRING_2_LENGTH_IS_INSUFFICIENT;
		}
		n1 = len;
		n2 = len;
	} else {
		n1 = s1.len;
		n2 = s2.len;
	}

	if (n1 == 0 && n2 == 0) {
		return SV8_OK_OR_NEQ;
	}
	if (s1.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL;
	}
	if (s2.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL;
	}

	n = (n1 < n2) ? n1 : n2;
	rc = (n > 0) ? TSTD_MEMCMP(s1.data.cptr, s2.data.cptr, n) : 0;
	if (rc < 0) {
		return SV8_CMP_LT_OR_ISEQ_NEG;
	}
	if (rc > 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (n1 < n2) {
		return SV8_CMP_LT_OR_ISEQ_NEG;
	}
	if (n1 > n2) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_cmp_cstr(sv8 s1, cstr s2, usz len)
{
	usz sl;
	sv8 v;

	if (s2 == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_2_IS_NULL;
	}
	sl = (len > 0) ? TSTD_STRNLEN(s2, len) : TSTD_STRLEN(s2);
	sv8_init(&v, s2, sl);
	return sv8_cmp(s1, v, len);
}

static ErrorSV8
sv8_icmp(sv8 s1, sv8 s2, usz len)
{
	usz n1;
	usz n2;
	usz n;
	int rc;

	if (len > 0) {
		if (s1.len < len) {
			return SV8_ERROR_PARAMETER_STRING_1_LENGTH_IS_INSUFFICIENT;
		}
		if (s2.len < len) {
			return SV8_ERROR_PARAMETER_STRING_2_LENGTH_IS_INSUFFICIENT;
		}
		n1 = len;
		n2 = len;
	} else {
		n1 = s1.len;
		n2 = s2.len;
	}

	if (n1 == 0 && n2 == 0) {
		return SV8_OK_OR_NEQ;
	}
	if (s1.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL;
	}
	if (s2.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL;
	}

	n = (n1 < n2) ? n1 : n2;
	rc = (n > 0) ? TSTD_MEMICMP(s1.data.cptr, s2.data.cptr, n) : 0;
	if (rc < 0) {
		return SV8_CMP_LT_OR_ISEQ_NEG;
	}
	if (rc > 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (n1 < n2) {
		return SV8_CMP_LT_OR_ISEQ_NEG;
	}
	if (n1 > n2) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_icmp_cstr(sv8 s1, cstr s2, usz len)
{
	usz sl;
	sv8 v;

	if (s2 == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_2_IS_NULL;
	}
	sl = (len > 0) ? TSTD_STRNLEN(s2, len) : TSTD_STRLEN(s2);
	sv8_init(&v, s2, sl);
	return sv8_icmp(s1, v, len);
}

static ErrorSV8
sv8_eq(sv8 s1, sv8 s2, usz len)
{
	usz n;

	if (len > 0) {
		if (s1.len < len || s2.len < len) {
			return SV8_OK_OR_NEQ;
		}
		n = len;
	} else {
		if (s1.len != s2.len) {
			return SV8_OK_OR_NEQ;
		}
		n = s1.len;
	}

	if (n == 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (s1.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL;
	}
	if (s2.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL;
	}
	return TSTD_MEMEQ(s1.data.cptr, s2.data.cptr, n)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_eq_cstr(sv8 s1, cstr s2, usz len)
{
	usz sl;
	sv8 v;

	if (s2 == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_2_IS_NULL;
	}
	sl = (len > 0) ? TSTD_STRNLEN(s2, len) : TSTD_STRLEN(s2);
	sv8_init(&v, s2, sl);
	return sv8_eq(s1, v, len);
}

static ErrorSV8
sv8_ieq(sv8 s1, sv8 s2, usz len)
{
	usz n;

	if (len > 0) {
		if (s1.len < len || s2.len < len) {
			return SV8_OK_OR_NEQ;
		}
		n = len;
	} else {
		if (s1.len != s2.len) {
			return SV8_OK_OR_NEQ;
		}
		n = s1.len;
	}

	if (n == 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (s1.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL;
	}
	if (s2.data.cptr == (const void *)0) {
		return SV8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL;
	}

	return TSTD_MEMIEQ(s1.data.cptr, s2.data.cptr, n)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_ieq_cstr(sv8 s1, cstr s2, usz len)
{
	usz sl;
	sv8 v;

	if (s2 == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_2_IS_NULL;
	}
	sl = (len > 0) ? TSTD_STRNLEN(s2, len) : TSTD_STRLEN(s2);
	sv8_init(&v, s2, sl);
	return sv8_ieq(s1, v, len);
}

static ErrorSV8
sv8_isbinary(sv8 src)
{
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	return TSTD_SAFE_IS_BINARY(src.data.cstr, src.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_isoctal(sv8 src)
{
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	return TSTD_SAFE_IS_OCTAL(src.data.cstr, src.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_isinteger(sv8 src)
{
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	return TSTD_SAFE_IS_INTEGER(src.data.cstr, src.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_ishex(sv8 src)
{
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	return TSTD_SAFE_IS_HEXADECIMAL(src.data.cstr, src.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_isfloat(sv8 src)
{
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	return TSTD_SAFE_IS_FLOATING_POINT(src.data.cstr, src.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

/*****************************\
* S8 Prototypes: Type Getters *
\*****************************/
static ErrorSV8
sv8_get_i64(i64 *out, sv8 src, int flags)
{
	int base;

	if (out == (i64 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}

	base = flags & SV8_BASE_MASK;
	if (base != 0 && (base < 2 || base > 36)) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	if ((base == 10 || base == 0) &&
	    !TSTD_SAFE_IS_BINARY(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_OCTAL(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_INTEGER(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_HEXADECIMAL(src.data.cstr, src.len)) {
		return SV8_ERROR_SOURCE_IS_NOT_AN_INTEGER;
	}

	*out = TSTD_C8_TO_I64(src.data.cstr, src.len, flags);
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_u64(u64 *out, sv8 src, int flags)
{
	int base;
	usz i;

	if (out == (u64 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}

	base = flags & SV8_BASE_MASK;
	if (base != 0 && (base < 2 || base > 36)) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}

	/* Reject negative values (after optional leading whitespace) */
	i = 0;
	while (i < src.len && c8_is_whitespace(src.data.cstr[i])) {
		i++;
	}
	if (i < src.len && src.data.cstr[i] == '-') {
		return SV8_ERROR_SOURCE_IS_NOT_AN_INTEGER;
	}

	if ((base == 10 || base == 0) &&
	    !TSTD_SAFE_IS_BINARY(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_OCTAL(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_INTEGER(src.data.cstr, src.len) &&
	    !TSTD_SAFE_IS_HEXADECIMAL(src.data.cstr, src.len)) {
		return SV8_ERROR_SOURCE_IS_NOT_AN_INTEGER;
	}

	*out = TSTD_C8_TO_U64(src.data.cstr, src.len, base);

	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_i32(i32 *out, sv8 src, int flags)
{
	i64     val;
	ErrorSV8 err;

	if (out == (i32 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_i64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 2147483647 || val < (-2147483647 - 1)) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (i32)val;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_u32(u32 *out, sv8 src, int flags)
{
	u64     val;
	ErrorSV8 err;

	if (out == (u32 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_u64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 0xFFFFFFFFU) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (u32)val;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_i16(i16 *out, sv8 src, int flags)
{
	i64     val;
	ErrorSV8 err;

	if (out == (i16 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_i64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 32767 || val < (-32767 - 1)) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (i16)val;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_u16(u16 *out, sv8 src, int flags)
{
	u64     val;
	ErrorSV8 err;

	if (out == (u16 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_u64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 0xFFFFU) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (u16)val;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_i8(i8 *out, sv8 src, int flags)
{
	i64     val;
	ErrorSV8 err;

	if (out == (i8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_i64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 127 || val < (-127 - 1)) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (i8)val;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_u8(u8 *out, sv8 src, int flags)
{
	u64     val;
	ErrorSV8 err;

	if (out == (u8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = sv8_get_u64(&val, src, flags);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	if (val > 0xFFU) {
		return SV8_ERROR_INCOMPLETE_DATA;
	}
	*out = (u8)val;
	return SV8_OK_OR_NEQ;
}


static ErrorSV8
sv8_get_f32(f32 *out, sv8 src)
{
	f32 v;

	if (out == (f32 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	if (!TSTD_SAFE_IS_FLOATING_POINT(src.data.cstr, src.len)) {
		return SV8_ERROR_SOURCE_IS_NOT_A_FLOATING_POINT;
	}
	v = TSTD_C8_TO_F32(src.data.cstr, src.len);
	*out = v;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_get_f64(f64 *out, sv8 src, int precision)
{
	f64 v;

	(void)precision;
	if (out == (f64 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	if (!TSTD_SAFE_IS_FLOATING_POINT(src.data.cstr, src.len)) {
		return SV8_ERROR_SOURCE_IS_NOT_A_FLOATING_POINT;
	}
	v = TSTD_C8_TO_F64(src.data.cstr, src.len);
	*out = v;
	return SV8_OK_OR_NEQ;
}

#endif /* INCLUDE_SV8_SV8_H */

