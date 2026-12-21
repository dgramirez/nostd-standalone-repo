#ifndef INCLUDE_S8_S8_H
#define INCLUDE_S8_S8_H

#include "sv8.h"

/************************************************************************\
* For The Data Structures:     Goto Line 222
* For The Function Prototypes: Goto Line 318
* 
* [DEPENDENCIES]
* sv8.h
*
* s8 (String - Ascii) is a data structure designed to be the basis
* of mutable strings. This contains not only the view, but a maximum
* length for absolute safety for using strings.
*
* This file has these designs in mind:
*    - s8 usage should not be complex to use.
*    - s8 should be completely standalone with no external dependencies
*    - s8 setup should allow CPU features through defines.
*        - The default is scalar if no defines is present
*
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- [Inherited] #define TSTD_MEMCMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMEQ(s1, s2, len)
*	- [Inherited] #define TSTD_MEMICMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMIEQ(s1, s2, len)
*	- [   NEW   ] #define TSTD_MEMCPY(dst, src, len)
*	- [   NEW   ] #define TSTD_MEMMOVE(dst, src, len)
*	- [   NEW   ] #define TSTD_MEMSET(dst, val, len)
*	- [   NEW   ] #define TSTD_MEMZERO(dst, len)
*
* STRING DEFINES:
*	- [Inherited] #define TSTD_STRLEN(str)
*	- [Inherited] #define TSTD_STRNLEN(str, maxlen)
*	- [   New   ] #define TSTD_C8_TO_UPPER(str, maxlen)
*
* TYPE VALIDATION DEFINES:
*   - [Inherited] #define TSTD_SAFE_IS_BINARY(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_OCTAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_INTEGER(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_HEXADECIMAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_FLOATING_POINT(dst, maxlen)
*
* STRING TO TYPE DEFINES:
*   - [   NEW   ] #define TSTD_U64_TO_C8(out, maxlen, value, base)
*   - [   NEW   ] #define TSTD_I64_TO_C8(out, maxlen, value, base)
*   - [   NEW   ] #define TSTD_F64_TO_C8(out, maxlen, value, precision)
*   - [   NEW   ] #define TSTD_F32_TO_C8(out, maxlen, value, precision)
*
* STRING TO TYPE DEFINES:
*   - [Inherited] #define TSTD_C8_TO_I64(str, maxlen, base)
*   - [Inherited] #define TSTD_C8_TO_U64(str, maxlen, base)
*   - [Inherited] #define TSTD_C8_TO_F64(str, maxlen)
*   - [Inherited] #define TSTD_C8_TO_F32(str, maxlen)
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
#define S8_BASE_MASK      0x003F

#define S8_BASE_DEC       0x000A
#define S8_BASE_HEX       0x0010
#define S8_BASE_OCT       0x0008
#define S8_BASE_BIN       0x0002

#define S8_PREFIX_ENABLE  0x0100  /* Emit 0x / 0o / 0b when base is 16, 8, or 2 */
#define S8_PREFIX_ISHEX   (S8_BASE_HEX | S8_PREFIX_ENABLE)
#define S8_PREFIX_ISOCT   (S8_BASE_OCT | S8_PREFIX_ENABLE)
#define S8_PREFIX_ISBIN   (S8_BASE_BIN | S8_PREFIX_ENABLE)

#define S8_PREFIX_UPPER   0x0200  /* 0X, 0O, 0B (default is lowercase 0x, 0o, 0b) */
#define S8_PREFIX_LOWER   0x0000

#define S8_VALUE_UPPER    0x0400  /* DEADBEEF (default is lowercase deadbeef) */
#define S8_VALUE_LOWER    0x0000

typedef struct {
	sv8 view;
	usz maxlen;
} s8;

/* Note: Modify Here! */
#define S8_ERRCODE(X)       \
    X(S8_ERROR_PARAMETER_OUT_IS_NULL)                            \
    X(S8_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
    X(S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL)                  \
    X(S8_ERROR_PARAMETER_STRING_IS_NULL)                         \
    X(S8_ERROR_PARAMETER_STRING_1_IS_NULL)                       \
    X(S8_ERROR_PARAMETER_STRING_1_STRING_IS_NULL)                \
    X(S8_ERROR_PARAMETER_STRING_2_IS_NULL)                       \
    X(S8_ERROR_PARAMETER_STRING_2_STRING_IS_NULL)                \
    X(S8_ERROR_PARAMETER_SOURCE_IS_NULL)                         \
    X(S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL)                  \
    X(S8_ERROR_PARAMETER_DESTINATION_IS_NULL)                    \
    X(S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL)             \
    X(S8_ERROR_PARAMETER_FORMAT_IS_NULL)                         \
    X(S8_ERROR_PARAMETER_BUFFER_LENGTH_IS_INSUFFICIENT)          \
    X(S8_ERROR_PARAMETER_STRING_LENGTH_IS_INSUFFICIENT)          \
    X(S8_ERROR_PARAMETER_STRING_1_LENGTH_IS_INSUFFICIENT)        \
    X(S8_ERROR_PARAMETER_STRING_2_LENGTH_IS_INSUFFICIENT)        \
    X(S8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT)          \
    X(S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT)     \
    X(S8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(S8_ERROR_PARAMETER_STRING_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(S8_ERROR_PARAMETER_STRING_1_MAX_LENGTH_IS_INSUFFICIENT)    \
    X(S8_ERROR_PARAMETER_STRING_2_MAX_LENGTH_IS_INSUFFICIENT)    \
    X(S8_ERROR_PARAMETER_SOURCE_MAX_LENGTH_IS_INSUFFICIENT)      \
    X(S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT) \
    X(S8_ERROR_PARAMETER_LENGTH_IS_INSUFFICIENT)                 \
    X(S8_ERROR_PARAMETER_BUFFER_LENGTH_WAS_ZERO)                 \
    X(S8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO)                 \
    X(S8_ERROR_PARAMETER_STRING_VIEWER_IS_NULL)                  \
    X(S8_ERROR_RESULT_VALUE_IS_POSITIVE_INF)                     \
    X(S8_ERROR_RESULT_VALUE_IS_POSITIVE_NAN)                     \
    X(S8_ERROR_RESULT_VALUE_IS_POSITIVE_NANQ)                    \
    X(S8_ERROR_RESULT_VALUE_IS_NEGATIVE_INF)                     \
    X(S8_ERROR_RESULT_VALUE_IS_NEGATIVE_NAN)                     \
    X(S8_ERROR_RESULT_VALUE_IS_NEGATIVE_NANQ)                    \
    X(S8_ERROR_SOURCE_IS_NOT_AN_INTEGER)                         \
    X(S8_ERROR_SOURCE_IS_NOT_A_FLOATING_POINT)                   \
    X(S8_ERROR_INCOMPLETE_DATA)                                  \
    X(S8_ERROR_S8TOK_NOT_INITIALIZED)                            \
    X(S8_ERROR_S8TOK_DIDNT_PARSE_YET)                            \
    X(S8_ERROR_S8TOK_NO_PREVIOUS_STRING)                         \
    X(S8_ERROR_S8TOK_PARSE_DONE)                                 \
    X(S8_ERROR_LAST)

/* Note: DO NOT MODIFY HERE */
#define S8_ENUM_ITEM(name) name,
#define S8_STRING_CASE(name) case name: return #name;

#define S8_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
    typedef enum EnumName {                                      \
		S8_CMP_LT_OR_ISEQ_NEG = -1,                              \
		S8_OK_OR_NEQ = 0,                                        \
		S8_CMP_GT_OR_ISEQ = 1,                                   \
		Items(S8_ENUM_ITEM)                                      \
		S8_ERROR_COUNT                                           \
	} EnumName;                                                  \
    static const char *FunctionName(EnumName code)               \
    {                                                            \
        switch (code) {                                          \
			case S8_OK_OR_NEQ: return "No Error";                \
            Items(S8_STRING_CASE)                                \
			case S8_ERROR_COUNT: return "Internal: Error Count"; \
            default: return "UNKNOWN_ERROR";                     \
        }                                                        \
    }
S8_CREATE_ERROR_CODES(ErrorS8, s8err_tos, S8_ERRCODE)

/*******************************\
* S8 Prototypes: Initialization *
\*******************************/
static ErrorS8
s8_init(s8 *dst, c8 *buffer, usz len);

/********************************************\
* S8 Prototypes: String Comparison (Wrapper) *
\********************************************/
static ErrorS8
s8_cmp(s8 s1, s8 s2, usz len);

static ErrorS8
s8_cmp_sv8(s8 s1, sv8 s2, usz len);

static ErrorS8
s8_cmp_cstr(s8 s1, cstr s2, usz len);

static ErrorS8
s8_eq(s8 s1, s8 s2, usz len);

static ErrorS8
s8_eq_sv8(s8 s1, sv8 s2, usz len);

static ErrorS8
s8_eq_cstr(s8 s1, cstr s2, usz len);

static ErrorS8
s8_icmp(s8 s1, s8 s2, usz len);

static ErrorS8
s8_icmp_sv8(s8 s1, sv8 s2, usz len);

static ErrorS8
s8_icmp_cstr(s8 s1, cstr s2, usz len);

static ErrorS8
s8_ieq(s8 s1, s8 s2, usz len);

static ErrorS8
s8_ieq_sv8(s8 s1, sv8 s2, usz len);

static ErrorS8
s8_ieq_cstr(s8 s1, cstr s2, usz len);

static ErrorSV8
s8_isbinary(s8 src);

static ErrorSV8
s8_isoctal(s8 src);

static ErrorSV8
s8_isinteger(s8 src);

static ErrorSV8
s8_ishex(s8 src);

static ErrorSV8
s8_isfloat(s8 src);

/*********************************************\
* SV8 Prototypes: String Comparison (Wrapper) *
\*********************************************/
static ErrorSV8
sv8_cmp_s8(sv8 s1, s8 s2, usz len);

static ErrorSV8
sv8_icmp_s8(sv8 s1, s8 s2, usz len);

static ErrorSV8
sv8_eq_s8(sv8 s1, s8 s2, usz len);

static ErrorSV8
sv8_ieq_s8(sv8 s1, s8 s2, usz len);

/***************************\
* S8 Prototypes: String Set *
\***************************/
static ErrorS8
s8_zero(s8 *dst);

static ErrorS8
s8_zero_tail(s8 *dst);

static ErrorS8
s8_set(s8 *dst, s8 src);

static ErrorS8
s8_set_sv8(s8 *dst, sv8 src);

static ErrorS8
s8_set_cstr(s8 *dst, cstr src);

static ErrorS8
s8_set_byte(s8 *dst, c8 val);

static ErrorS8
s8_set_i64(s8 *dst, i64 val, int flags);

static ErrorS8
s8_set_u64(s8 *dst, u64 val, int flags);

static ErrorS8
s8_set_i32(s8 *dst, i32 val, int flags);

static ErrorS8
s8_set_u32(s8 *dst, u32 val, int flags);

static ErrorS8
s8_set_i16(s8 *dst, i16 val, int flags);

static ErrorS8
s8_set_u16(s8 *dst, u16 val, int flags);

static ErrorS8
s8_set_i8(s8 *dst, i8 val, int flags);

static ErrorS8
s8_set_u8(s8 *dst, u8 val, int flags);

static ErrorS8
s8_set_f32(s8 *dst, f32 value);

static ErrorS8
s8_set_f64(s8 *dst, f64 value);

/******************************\
* S8 Prototypes: String Append *
\******************************/
static ErrorS8
s8_append(s8 *dst, s8 src);

static ErrorS8
s8_append_sv8(s8 *dst, sv8 src);

static ErrorS8
s8_append_cstr(s8 *dst, cstr src);

static ErrorS8
s8_append_byte(s8 *dst, c8 val);

static ErrorS8
s8_append_i64(s8 *dst, i64 val, int flags);

static ErrorS8
s8_append_u64(s8 *dst, u64 val, int flags);

static ErrorS8
s8_append_i32(s8 *dst, i32 val, int flags);

static ErrorS8
s8_append_u32(s8 *dst, u32 val, int flags);

static ErrorS8
s8_append_i16(s8 *dst, i16 val, int flags);

static ErrorS8
s8_append_u16(s8 *dst, u16 val, int flags);

static ErrorS8
s8_append_i8(s8 *dst, i8 val, int flags);

static ErrorS8
s8_append_u8(s8 *dst, u8 val, int flags);

static ErrorS8
s8_append_f32(s8 *dst, f32 value);

static ErrorS8
s8_append_f64(s8 *dst, f64 value);

static ErrorS8
s8_append_lf(s8 *dst);

static ErrorS8
s8_append_crlf(s8 *dst);

/*******************************\
* S8 Prototypes: String Prepend *
\*******************************/
static ErrorS8
s8_prepend(s8 *dst, s8 src);

static ErrorS8
s8_prepend_sv8(s8 *dst, sv8 src);

static ErrorS8
s8_prepend_cstr(s8 *dst, cstr src);

static ErrorS8
s8_prepend_byte(s8 *dst, c8 val);

static ErrorS8
s8_prepend_i64(s8 *dst, i64 val, int flags);

static ErrorS8
s8_prepend_u64(s8 *dst, u64 val, int flags);

static ErrorS8
s8_prepend_i32(s8 *dst, i32 val, int flags);

static ErrorS8
s8_prepend_u32(s8 *dst, u32 val, int flags);

static ErrorS8
s8_prepend_i16(s8 *dst, i16 val, int flags);

static ErrorS8
s8_prepend_u16(s8 *dst, u16 val, int flags);

static ErrorS8
s8_prepend_i8(s8 *dst, i8 val, int flags);

static ErrorS8
s8_prepend_u8(s8 *dst, u8 val, int flags);

static ErrorS8
s8_prepend_f32(s8 *dst, f32 value);

static ErrorS8
s8_prepend_f64(s8 *dst, f64 value);

static ErrorS8
s8_prepend_lf(s8 *dst);

static ErrorS8
s8_prepend_crlf(s8 *dst);

/*******************************\
* S8 Prototypes: String Insert *
\*******************************/
static ErrorS8
s8_insert(s8 *dst, s8 src, usz cursor);

static ErrorS8
s8_insert_sv8(s8 *dst, sv8 src, usz cursor);

static ErrorS8
s8_insert_cstr(s8 *dst, cstr src, usz cursor);

static ErrorS8
s8_insert_byte(s8 *dst, c8 val, usz cursor);

static ErrorS8
s8_insert_i64(s8 *dst, i64 val, int flags, usz cursor);

static ErrorS8
s8_insert_u64(s8 *dst, u64 val, int flags, usz cursor);

static ErrorS8
s8_insert_i32(s8 *dst, i32 val, int flags, usz cursor);

static ErrorS8
s8_insert_u32(s8 *dst, u32 val, int flags, usz cursor);

static ErrorS8
s8_insert_i16(s8 *dst, i16 val, int flags, usz cursor);

static ErrorS8
s8_insert_u16(s8 *dst, u16 val, int flags, usz cursor);

static ErrorS8
s8_insert_i8(s8 *dst, i8 val, int flags, usz cursor);

static ErrorS8
s8_insert_u8(s8 *dst, u8 val, int flags, usz cursor);

static ErrorS8
s8_insert_f32(s8 *dst, f32 value, usz cursor);

static ErrorS8
s8_insert_f64(s8 *dst, f64 value, usz cursor);

static ErrorS8
s8_insert_lf(s8 *dst, usz cursor);

static ErrorS8
s8_insert_crlf(s8 *dst, usz cursor);

/************************\
* S8 Prototypes: Sprintf *
\************************/
#ifndef TSTD_NO_VA_ARGS
#include <stdarg.h>

static ErrorS8
s8_sprintf(sv8 *out, s8 *buffer, cstr format, ...);

static ErrorS8
s8_asprintf(sv8 *out, s8 *buffer, cstr format, ...);

static ErrorS8
s8_psprintf(sv8 *out, s8 *buffer, cstr format, ...);

static ErrorS8
s8_isprintf(sv8 *out, s8 *buffer, cstr format, usz cursor, ...);
#endif

/****************************************\
* S8 Prototypes: Type Getters (Wrappers) *
\****************************************/
static ErrorS8
s8_get_i64(i64 *out, s8 src, int flags);

static ErrorS8
s8_get_u64(u64 *out, s8 src, int flags);

static ErrorS8
s8_get_i32(i32 *out, s8 src, int flags);

static ErrorS8
s8_get_u32(u32 *out, s8 src, int flags);

static ErrorS8
s8_get_i16(i16 *out, s8 src, int flags);

static ErrorS8
s8_get_u16(u16 *out, s8 src, int flags);

static ErrorS8
s8_get_i8(i8 *out, s8 src, int flags);

static ErrorS8
s8_get_u8(u8 *out, s8 src, int flags);

static ErrorS8
s8_get_f32(f32 *out, s8 src);

static ErrorS8
s8_get_f64(f64 *out, s8 src);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef TSTD_MEMCPY
	#define TSTD_MEMCPY(dst, src, len) __s8_scalar_mcpy(dst, src, len)
	static void*
	__s8_scalar_mcpy(void *dst, const void *src, usz len)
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
#endif /* TSTD_MEMCPY */

#ifndef TSTD_MEMMOVE
	#define TSTD_MEMMOVE(dst, src, len) __s8_scalar_mmov(dst, src, len)

	static void*
	__s8_scalar_mmov(void *dst, const void *src, usz len)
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
			return TSTD_MEMCPY(dst, src, len);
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
#endif /* TSTD_MEMMOVE */

#ifndef TSTD_MEMSET
	#define TSTD_MEMSET(dst, val, len) __s8_scalar_mset(dst, val, len)
	static void*
	__s8_scalar_mset(void *dst, int val, usz len)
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
#endif /* TSTD_MEMSET */

#ifndef TSTD_MEMZERO
	#define TSTD_MEMZERO(dst, size) TSTD_MEMSET(dst, 0, size)
#endif /* TSTD_MEMZERO */

#ifndef TSTD_U64_TO_C8
	#define TSTD_U64_TO_C8(out, maxlen, value, base) __s8_scalar_u64_tosn(out, maxlen, value, base)

	static const c8 __s8_dec_pairs[201] =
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

	static const c8 __s8_digits_36[37] =
		"0123456789abcdefghijklmnopqrstuvwxyz";

	static c8*
	__s8_scalar_u64_tosn(c8 *out, usz max_len, u64 value, int base)
	{
		c8  tmp[68];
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
				tmp[pos + 0] = __s8_dec_pairs[rem * 2U + 0];
				tmp[pos + 1] = __s8_dec_pairs[rem * 2U + 1];
			}
			if (value >= 10U) {
				u32 rem;

				rem = (u32)value;
				pos -= 2;
				tmp[pos + 0] = __s8_dec_pairs[rem * 2U + 0];
				tmp[pos + 1] = __s8_dec_pairs[rem * 2U + 1];
			} else {
				tmp[--pos] = (c8)('0' + (u32)value);
			}
		} else {
			u64 b;

			b = (u64)base;
			while (value != 0) {
				tmp[--pos] = __s8_digits_36[value % b];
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
#endif /* TSTD_U64_TO_C8 */

#ifndef TSTD_I64_TO_C8
	#define TSTD_I64_TO_C8(out, maxlen, value, base) __s8_scalar_i64_tosn(out, maxlen, value, base)

	static c8*
	__s8_scalar_i64_tosn(c8 *out, usz max_len, i64 value, int base)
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
			if (__s8_scalar_u64_tosn(out + 1, max_len - 1, mag, base) ==
			    (c8 *)0) {
				return (c8 *)0;
			}
			return out;
		}

		return __s8_scalar_u64_tosn(out, max_len, (u64)value, base);
	}
#endif /* TSTD_I64_TO_C8 */

#ifndef TSTD_F64_TO_C8
	#define TSTD_F64_TO_C8(out, maxlen, value, precision) __s8_scalar_f64_tosn(out, maxlen, value, precision)

	static c8*
	__s8_scalar_f64_tosn(c8 *out, usz max_len, f64 value, int precision)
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
			return __s8_scalar_i64_tosn(out, max_len,
			                       neg ? __S8_MNC_I64_MIN : __S8_MNC_I64_MAX, 10);
		}

		scale = __s8_pow10_pos[precision];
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

		if (__s8_scalar_u64_tosn(tmp + pos, sizeof(tmp) - pos, int_part, 10) ==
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
#endif /* TSTD_F64_TO_C8 */

#ifndef TSTD_F32_TO_C8
	#define TSTD_F32_TO_C8(out, maxlen, value, precision) __s8_scalar_f32_tosn(out, maxlen, value, precision)

	static c8*
	__s8_scalar_f32_tosn(c8 *out, usz max_len, f32 value, int precision)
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
			return __s8_scalar_i64_tosn(out, max_len,
			                       neg ? __S8_MNC_I64_MIN : __S8_MNC_I64_MAX, 10);
		}

		scale = __s8_pow10_pos_f32[precision];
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

		if (__s8_scalar_u64_tosn(tmp + pos, sizeof(tmp) - pos, int_part, 10) ==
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
#endif /* TSTD_F32_TO_C8 */

#ifndef TSTD_C8_TO_UPPER
	#define TSTD_C8_TO_UPPER(str, maxlen) __s8_scalar_snto_upper(str, maxlen)

	static c8*
	__s8_scalar_snto_upper(c8 *str, usz max_len)
	{
		u8  *p;
		usz i;

		p = (u8 *)str;
		for (i = 0; i < max_len && p[i] != 0; i++) {
			u8 c;

			c = p[i];
			if ((u8)(c - (u8)'a') <= (u8)('z' - 'a')) {
				p[i] = (u8)(c - 0x20U);
			}
		}
		return str;
	}
#endif /* TSTD_C8_TO_UPPER */


/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*******************************\
* S8 Prototypes: Initialization *
\*******************************/
static ErrorS8
s8_init(s8 *dst, c8 *buffer, usz len)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (buffer == (c8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return S8_ERROR_PARAMETER_BUFFER_LENGTH_WAS_ZERO;
	}
	dst->view.data.str = buffer;
	dst->view.len = 0;
	dst->maxlen = len;
	return S8_OK_OR_NEQ;
}

/**********************************\
* S8 Prototypes: String Comparison *
\**********************************/
static ErrorS8
s8_cmp(s8 s1, s8 s2, usz len)
{
	return (ErrorS8)sv8_cmp(s1.view, s2.view, len);
}

static ErrorS8
s8_cmp_sv8(s8 s1, sv8 s2, usz len)
{
	return (ErrorS8)sv8_cmp(s1.view, s2, len);
}

static ErrorS8
s8_cmp_cstr(s8 s1, cstr s2, usz len)
{
	return (ErrorS8)sv8_cmp_cstr(s1.view, s2, len);
}

static ErrorS8
s8_eq(s8 s1, s8 s2, usz len)
{
	return (ErrorS8)sv8_eq(s1.view, s2.view, len);
}

static ErrorS8
s8_eq_sv8(s8 s1, sv8 s2, usz len)
{
	return (ErrorS8)sv8_eq(s1.view, s2, len);
}

static ErrorS8
s8_eq_cstr(s8 s1, cstr s2, usz len)
{
	return (ErrorS8)sv8_eq_cstr(s1.view, s2, len);
}

static ErrorS8
s8_icmp(s8 s1, s8 s2, usz len)
{
	return (ErrorS8)sv8_icmp(s1.view, s2.view, len);
}

static ErrorS8
s8_icmp_sv8(s8 s1, sv8 s2, usz len)
{
	return (ErrorS8)sv8_icmp(s1.view, s2, len);
}

static ErrorS8
s8_icmp_cstr(s8 s1, cstr s2, usz len)
{
	return (ErrorS8)sv8_icmp_cstr(s1.view, s2, len);
}

static ErrorS8
s8_ieq(s8 s1, s8 s2, usz len)
{
	return (ErrorS8)sv8_ieq(s1.view, s2.view, len);
}

static ErrorS8
s8_ieq_sv8(s8 s1, sv8 s2, usz len)
{
	return (ErrorS8)sv8_ieq(s1.view, s2, len);
}

static ErrorS8
s8_ieq_cstr(s8 s1, cstr s2, usz len)
{
	return (ErrorS8)sv8_ieq_cstr(s1.view, s2, len);
}

static ErrorSV8
s8_isbinary(s8 src)
{
	return sv8_isbinary(src.view);
}

static ErrorSV8
s8_isoctal(s8 src)
{
	return sv8_isoctal(src.view);
}

static ErrorSV8
s8_isinteger(s8 src)
{
	return sv8_isinteger(src.view);
}

static ErrorSV8
s8_ishex(s8 src)
{
	return sv8_ishex(src.view);
}

static ErrorSV8
s8_isfloat(s8 src)
{
	return sv8_isfloat(src.view);
}

/*********************************************\
* SV8 Prototypes: String Comparison (Wrapper) *
\*********************************************/
static ErrorSV8
sv8_cmp_s8(sv8 s1, s8 s2, usz len)
{
	return sv8_cmp(s1, s2.view, len);
}

static ErrorSV8
sv8_icmp_s8(sv8 s1, s8 s2, usz len)
{
	return sv8_icmp(s1, s2.view, len);
}

static ErrorSV8
sv8_eq_s8(sv8 s1, s8 s2, usz len)
{
	return sv8_eq(s1, s2.view, len);
}

static ErrorSV8
sv8_ieq_s8(sv8 s1, s8 s2, usz len)
{
	return sv8_ieq(s1, s2.view, len);
}

/***************************\
* S8 Prototypes: String Set *
\***************************/
static ErrorS8
s8_zero(s8 *dst)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (dst->maxlen > 0) {
		TSTD_MEMZERO(dst->view.data.str, dst->maxlen);
	}
	dst->view.len = 0;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_zero_tail(s8 *dst)
{
	if (!dst)
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;

	if (dst->maxlen > dst->view.len) {
		TSTD_MEMZERO(dst->view.data.str + dst->view.len,
		     dst->maxlen - dst->view.len);
	}

	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set(s8 *dst, s8 src)
{
	return s8_set_sv8(dst, src.view);
}

static ErrorS8
s8_set_sv8(s8 *dst, sv8 src)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (src.len > 0) {
		TSTD_MEMCPY(dst->view.data.str, src.data.cstr, src.len);
	}
	dst->view.len = src.len;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_cstr(s8 *dst, cstr src)
{
	usz sl;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sl = TSTD_STRNLEN(src, dst->maxlen + 1);
	if (sl > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (sl > 0) {
		TSTD_MEMCPY(dst->view.data.str, src, sl);
	}
	dst->view.len = sl;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_byte(s8 *dst, c8 val)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (dst->maxlen < 1) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	dst->view.data.str[0] = val;
	dst->view.len = 1;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_i64(s8 *dst, i64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	u64 mag;
	int base;
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if (val < 0) {
		*p++ = '-';
		mag = (u64)(0U - (u64)val);
	} else {
		mag = (u64)val;
	}

	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), mag, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str, tmp, n);
	dst->view.len = n;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_u64(s8 *dst, u64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	int base;
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), val, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str, tmp, n);
	dst->view.len = n;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_i32(s8 *dst, i32 value, int flags)
{
	return s8_set_i64(dst, (i64)value, flags);
}

static ErrorS8
s8_set_u32(s8 *dst, u32 value, int flags)
{
	return s8_set_u64(dst, (u64)value, flags);
}

static ErrorS8
s8_set_i16(s8 *dst, i16 value, int flags)
{
	return s8_set_i64(dst, (i64)value, flags);
}

static ErrorS8
s8_set_u16(s8 *dst, u16 value, int flags)
{
	return s8_set_u64(dst, (u64)value, flags);
}

static ErrorS8
s8_set_i8(s8 *dst, i8 value, int flags)
{
	return s8_set_i64(dst, (i64)value, flags);
}

static ErrorS8
s8_set_u8(s8 *dst, u8 value, int flags)
{
	return s8_set_u64(dst, (u64)value, flags);
}

static ErrorS8
s8_set_f32(s8 *dst, f32 value)
{
	c8  tmp[64];
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F32_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str, tmp, n);
	dst->view.len = n;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_set_f64(s8 *dst, f64 value)
{
	c8  tmp[64];
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F64_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str, tmp, n);
	dst->view.len = n;
	s8_zero_tail(dst);
	return S8_OK_OR_NEQ;
}

/******************************\
* S8 Prototypes: String Append *
\******************************/
static ErrorS8
s8_append(s8 *dst, s8 src)
{
	return s8_append_sv8(dst, src.view);
}

static ErrorS8
s8_append_sv8(s8 *dst, sv8 src)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (src.len > 0) {
		TSTD_MEMCPY(dst->view.data.str + dst->view.len,
		     src.data.cstr, src.len);
		dst->view.len += src.len;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_cstr(s8 *dst, cstr src)
{
	usz sl;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sl = TSTD_STRLEN(src);
	if (sl > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (sl > 0) {
		TSTD_MEMCPY(dst->view.data.str + dst->view.len, src, sl);
		dst->view.len += sl;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_byte(s8 *dst, c8 val)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (dst->view.len >= dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	dst->view.data.str[dst->view.len++] = val;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_i64(s8 *dst, i64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	u64 mag;
	int base;
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if (val < 0) {
		*p++ = '-';
		mag = (u64)(0U - (u64)val);
	} else {
		mag = (u64)val;
	}

	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), mag, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str + dst->view.len, tmp, n);
	dst->view.len += n;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_u64(s8 *dst, u64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	int base;
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), val, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str + dst->view.len, tmp, n);
	dst->view.len += n;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_i32(s8 *dst, i32 val, int flags)
{
	return s8_append_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_append_u32(s8 *dst, u32 val, int flags)
{
	return s8_append_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_append_i16(s8 *dst, i16 val, int flags)
{
	return s8_append_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_append_u16(s8 *dst, u16 val, int flags)
{
	return s8_append_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_append_i8(s8 *dst, i8 val, int flags)
{
	return s8_append_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_append_u8(s8 *dst, u8 val, int flags)
{
	return s8_append_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_append_f32(s8 *dst, f32 value)
{
	c8  tmp[64];
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F32_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str + dst->view.len, tmp, n);
	dst->view.len += n;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_f64(s8 *dst, f64 value)
{
	c8  tmp[64];
	usz n;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F64_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	if (n > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	TSTD_MEMCPY(dst->view.data.str + dst->view.len, tmp, n);
	dst->view.len += n;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_append_lf(s8 *dst)
{
	return s8_append_byte(dst, '\n');
}

static ErrorS8
s8_append_crlf(s8 *dst)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (2 > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	dst->view.data.str[dst->view.len++] = '\r';
	dst->view.data.str[dst->view.len++] = '\n';
	return S8_OK_OR_NEQ;
}

/*******************************\
* S8 Prototypes: String Prepend *
\*******************************/
static ErrorS8
s8_prepend(s8 *dst, s8 src)
{
	return s8_prepend_sv8(dst, src.view);
}

static ErrorS8
s8_prepend_sv8(s8 *dst, sv8 src)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (src.len == 0) {
		return S8_OK_OR_NEQ;
	}

	if (dst->view.len > 0) {
		TSTD_MEMMOVE(dst->view.data.str + src.len,
		     dst->view.data.str, dst->view.len);
	}
	/* Use mmov in case src was a sub-slice inside dst */
	TSTD_MEMMOVE(dst->view.data.str, src.data.cstr, src.len);
	dst->view.len += src.len;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_prepend_cstr(s8 *dst, cstr src)
{
	sv8 v;

	if (src == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sv8_init(&v, src, TSTD_STRLEN(src));
	return s8_prepend_sv8(dst, v);
}

static ErrorS8
s8_prepend_byte(s8 *dst, c8 val)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (dst->view.len >= dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (dst->view.len > 0) {
		TSTD_MEMMOVE(dst->view.data.str + 1,
		     dst->view.data.str, dst->view.len);
	}
	dst->view.data.str[0] = val;
	dst->view.len++;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_prepend_i64(s8 *dst, i64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	u64 mag;
	int base;
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if (val < 0) {
		*p++ = '-';
		mag = (u64)(0U - (u64)val);
	} else {
		mag = (u64)val;
	}

	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), mag, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_prepend_sv8(dst, v);
}

static ErrorS8
s8_prepend_u64(s8 *dst, u64 val, int flags)
{
	c8  tmp[128];
	c8  *p;
	int base;
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), val, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_prepend_sv8(dst, v);
}

static ErrorS8
s8_prepend_i32(s8 *dst, i32 val, int flags)
{
	return s8_prepend_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_prepend_u32(s8 *dst, u32 val, int flags)
{
	return s8_prepend_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_prepend_i16(s8 *dst, i16 val, int flags)
{
	return s8_prepend_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_prepend_u16(s8 *dst, u16 val, int flags)
{
	return s8_prepend_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_prepend_i8(s8 *dst, i8 val, int flags)
{
	return s8_prepend_i64(dst, (i64)val, flags);
}

static ErrorS8
s8_prepend_u8(s8 *dst, u8 val, int flags)
{
	return s8_prepend_u64(dst, (u64)val, flags);
}

static ErrorS8
s8_prepend_f32(s8 *dst, f32 value)
{
	c8  tmp[64];
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F32_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_prepend_sv8(dst, v);
}

static ErrorS8
s8_prepend_f64(s8 *dst, f64 value)
{
	c8  tmp[64];
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F64_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_prepend_sv8(dst, v);
}

static ErrorS8
s8_prepend_lf(s8 *dst)
{
	return s8_prepend_byte(dst, '\n');
}

static ErrorS8
s8_prepend_crlf(s8 *dst)
{
	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (2 > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (dst->view.len > 0) {
		TSTD_MEMMOVE(dst->view.data.str + 2,
		     dst->view.data.str, dst->view.len);
	}
	dst->view.data.str[0] = '\r';
	dst->view.data.str[1] = '\n';
	dst->view.len += 2;
	return S8_OK_OR_NEQ;
}

/*******************************\
* S8 Prototypes: String Insert *
\*******************************/
static ErrorS8
s8_insert(s8 *dst, s8 src, usz cursor)
{
	return s8_insert_sv8(dst, src.view, cursor);
}

static ErrorS8
s8_insert_sv8(s8 *dst, sv8 src, usz cursor)
{
	usz tail;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (cursor > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor == 0) {
		return s8_prepend_sv8(dst, src);
	}
	if (cursor >= dst->view.len) {
		return s8_append_sv8(dst, src);
	}
	if (src.len > (dst->maxlen - dst->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (src.len == 0) {
		return S8_OK_OR_NEQ;
	}

	tail = dst->view.len - cursor;
	TSTD_MEMMOVE(dst->view.data.str + cursor + src.len,
	     dst->view.data.str + cursor, tail);
	TSTD_MEMMOVE(dst->view.data.str + cursor, src.data.cstr, src.len);
	dst->view.len += src.len;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_insert_cstr(s8 *dst, cstr src, usz cursor)
{
	sv8 v;

	if (src == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sv8_init(&v, src, TSTD_STRLEN(src));
	return s8_insert_sv8(dst, v, cursor);
}

static ErrorS8
s8_insert_byte(s8 *dst, c8 val, usz cursor)
{
	usz tail;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (cursor > dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor == 0) {
		return s8_prepend_byte(dst, val);
	}
	if (cursor >= dst->view.len) {
		return s8_append_byte(dst, val);
	}
	if (dst->view.len >= dst->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}

	tail = dst->view.len - cursor;
	TSTD_MEMMOVE(dst->view.data.str + cursor + 1,
	     dst->view.data.str + cursor, tail);
	dst->view.data.str[cursor] = val;
	dst->view.len++;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_insert_i64(s8 *dst, i64 val, int flags, usz cursor)
{
	c8  tmp[128];
	c8  *p;
	u64 mag;
	int base;
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if (val < 0) {
		*p++ = '-';
		mag = (u64)(0U - (u64)val);
	} else {
		mag = (u64)val;
	}

	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), mag, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_insert_sv8(dst, v, cursor);
}

static ErrorS8
s8_insert_u64(s8 *dst, u64 val, int flags, usz cursor)
{
	c8  tmp[128];
	c8  *p;
	int base;
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	base = flags & S8_BASE_MASK;
	if (base == 0) {
		base = 10;
	}
	if (base < 2 || base > 36) {
		return S8_ERROR_INCOMPLETE_DATA;
	}

	p = tmp;
	if ((flags & S8_PREFIX_ENABLE) != 0) {
		int p_up;

		p_up = ((flags & S8_PREFIX_UPPER) != 0) ? 1 : 0;
		if (base == 16) {
			*p++ = '0';
			*p++ = p_up ? 'X' : 'x';
		} else if (base == 8) {
			*p++ = '0';
			*p++ = p_up ? 'O' : 'o';
		} else if (base == 2) {
			*p++ = '0';
			*p++ = p_up ? 'B' : 'b';
		}
	}

	if (TSTD_U64_TO_C8(p, sizeof(tmp) - (usz)(p - tmp), val, base) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	if ((flags & S8_VALUE_UPPER) != 0) {
		TSTD_C8_TO_UPPER(p, (usz)-1);
	}

	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_insert_sv8(dst, v, cursor);
}

static ErrorS8
s8_insert_i32(s8 *dst, i32 val, int flags, usz cursor)
{
	return s8_insert_i64(dst, (i64)val, flags, cursor);
}

static ErrorS8
s8_insert_u32(s8 *dst, u32 val, int flags, usz cursor)
{
	return s8_insert_u64(dst, (u64)val, flags, cursor);
}

static ErrorS8
s8_insert_i16(s8 *dst, i16 val, int flags, usz cursor)
{
	return s8_insert_i64(dst, (i64)val, flags, cursor);
}

static ErrorS8
s8_insert_u16(s8 *dst, u16 val, int flags, usz cursor)
{
	return s8_insert_u64(dst, (u64)val, flags, cursor);
}

static ErrorS8
s8_insert_i8(s8 *dst, i8 val, int flags, usz cursor)
{
	return s8_insert_i64(dst, (i64)val, flags, cursor);
}

static ErrorS8
s8_insert_u8(s8 *dst, u8 val, int flags, usz cursor)
{
	return s8_insert_u64(dst, (u64)val, flags, cursor);
}

static ErrorS8
s8_insert_f32(s8 *dst, f32 value, usz cursor)
{
	c8  tmp[64];
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F32_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_insert_sv8(dst, v, cursor);
}

static ErrorS8
s8_insert_f64(s8 *dst, f64 value, usz cursor)
{
	c8  tmp[64];
	usz n;
	sv8 v;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (TSTD_F64_TO_C8(tmp, sizeof(tmp), value, -1) == (c8 *)0) {
		return S8_ERROR_INCOMPLETE_DATA;
	}
	n = TSTD_STRNLEN(tmp, sizeof(tmp));
	sv8_init(&v, tmp, n);
	return s8_insert_sv8(dst, v, cursor);
}

static ErrorS8
s8_insert_lf(s8 *dst, usz cursor)
{
	return s8_insert_byte(dst, '\n', cursor);
}

static ErrorS8
s8_insert_crlf(s8 *dst, usz cursor)
{
	sv8 v;

	sv8_init(&v, "\r\n", 2);
	return s8_insert_sv8(dst, v, cursor);
}

/************************\
* S8 Prototypes: Sprintf *
\************************/
#ifndef TSTD_NO_VA_ARGS

#define S8_SPF_LEFT   0x01U
#define S8_SPF_PLUS   0x02U
#define S8_SPF_SPACE  0x04U
#define S8_SPF_ZERO   0x08U
#define S8_SPF_ALT    0x10U

typedef struct {
	s8  *dst;
	usz start;
	int overflow;
} S8SpfState;

static void
s8_spf_putc(S8SpfState *st, c8 ch)
{
	if (st->overflow) {
		return;
	}
	if (st->dst->view.len + 1 > st->dst->maxlen) {
		st->overflow = 1;
		return;
	}
	st->dst->view.data.str[st->dst->view.len++] = ch;
}

static void
s8_spf_putn(S8SpfState *st, cstr src, usz len)
{
	usz i;

	if (st->overflow || len == 0) {
		return;
	}
	if (st->dst->view.len + len > st->dst->maxlen) {
		st->overflow = 1;
		return;
	}
	for (i = 0; i < len; i++) {
		st->dst->view.data.str[st->dst->view.len + i] = src[i];
	}
	st->dst->view.len += len;
}

static void
s8_spf_pad(S8SpfState *st, c8 ch, usz count)
{
	usz i;

	if (st->overflow || count == 0) {
		return;
	}
	if (st->dst->view.len + count > st->dst->maxlen) {
		st->overflow = 1;
		return;
	}
	for (i = 0; i < count; i++) {
		st->dst->view.data.str[st->dst->view.len + i] = ch;
	}
	st->dst->view.len += count;
}

static void
s8_spf_emit(S8SpfState *st, cstr pfx, usz plen,
            cstr body, usz blen, u32 flags, int width)
{
	usz total;
	usz pad;

	total = plen + blen;
	pad = (width > 0 && (usz)width > total) ? ((usz)width - total) : 0;

	if ((flags & S8_SPF_LEFT) != 0) {
		s8_spf_putn(st, pfx, plen);
		s8_spf_putn(st, body, blen);
		s8_spf_pad(st, ' ', pad);
	} else if ((flags & S8_SPF_ZERO) != 0) {
		s8_spf_putn(st, pfx, plen);
		s8_spf_pad(st, '0', pad);
		s8_spf_putn(st, body, blen);
	} else {
		s8_spf_pad(st, ' ', pad);
		s8_spf_putn(st, pfx, plen);
		s8_spf_putn(st, body, blen);
	}
}

static usz
s8_spf_u64_buf(c8 *out, u64 val, int base, int upper)
{
	static const c8 dig_lo[37] = "0123456789abcdefghijklmnopqrstuvwxyz";
	static const c8 dig_hi[37] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
	const c8 *dig;
	c8       tmp[68];
	usz      pos;
	usz      len;
	usz      i;

	dig = upper ? dig_hi : dig_lo;
	pos = sizeof(tmp);
	if (val == 0) {
		tmp[--pos] = '0';
	} else {
		u64 b;

		b = (u64)base;
		while (val != 0) {
			tmp[--pos] = dig[val % b];
			val /= b;
		}
	}
	len = sizeof(tmp) - pos;
	for (i = 0; i < len; i++) {
		out[i] = tmp[pos + i];
	}
	return len;
}

static usz
s8_spf_f64_buf(c8 *out, f64 val, int prec, int upper)
{
	static const f64 p10[18] = {
		1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,
		1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17
	};
	union { u64 u; f64 f; } bits;
	int neg;
	u64 exp_bits;
	u64 frac_bits;
	f64 mag;
	f64 scale;
	u64 ipart;
	u64 fpart;
	usz pos;

	bits.f = val;
	neg = ((bits.u >> 63) != 0) ? 1 : 0;
	exp_bits = (bits.u >> 52) & 0x7FFU;
	frac_bits = bits.u & (((u64)0x000FFFFFU << 32) | 0xFFFFFFFFU);

	if (exp_bits == 0x7FFU) {
		if (frac_bits != 0) {
			out[0] = upper ? 'N' : 'n';
			out[1] = upper ? 'A' : 'a';
			out[2] = upper ? 'N' : 'n';
			return 3;
		}
		pos = 0;
		if (neg) {
			out[pos++] = '-';
		}
		out[pos++] = upper ? 'I' : 'i';
		out[pos++] = upper ? 'N' : 'n';
		out[pos++] = upper ? 'F' : 'f';
		return pos;
	}

	if (prec < 0) {
		prec = 6;
	} else if (prec > 17) {
		prec = 17;
	}

	mag = neg ? -val : val;
	scale = p10[prec];
	ipart = (u64)mag;
	fpart = (u64)((mag - (f64)ipart) * scale + 0.5000000000001);
	if ((f64)fpart >= scale) {
		ipart++;
		fpart = 0;
	}

	pos = 0;
	if (neg) {
		out[pos++] = '-';
	}
	pos += s8_spf_u64_buf(out + pos, ipart, 10, 0);

	if (prec > 0) {
		int p;

		out[pos++] = '.';
		for (p = prec - 1; p >= 0; p--) {
			out[pos + (usz)p] = (c8)('0' + (u32)(fpart % 10U));
			fpart /= 10U;
		}
		pos += (usz)prec;
	}
	return pos;
}

static void
s8_rev_range(c8 *p, usz start, usz end)
{
	while (start + 1 < end) {
		c8 tmp;

		end--;
		tmp = p[start];
		p[start] = p[end];
		p[end] = tmp;
		start++;
	}
}

static ErrorS8
s8_vsprintf(sv8 *out, s8 *buffer, cstr format, va_list ap)
{
	S8SpfState st;
	usz        saved_len;
	const c8   *fmt;

	if (buffer == (s8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (buffer->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL;
	}
	if (format == (cstr)0) {
		return S8_ERROR_PARAMETER_FORMAT_IS_NULL;
	}

	saved_len = buffer->view.len;
	buffer->view.len = 0;

	st.dst = buffer;
	st.start = 0;
	st.overflow = 0;
	fmt = format;

	while (*fmt != '\0' && !st.overflow) {
		u32 flags;
		int width;
		int prec;
		int has_prec;
		int len_mod;
		c8  spec;

		if (*fmt != '%') {
			const c8 *lit;

			lit = fmt;
			while (*fmt != '\0' && *fmt != '%') {
				fmt++;
			}
			s8_spf_putn(&st, lit, (usz)(fmt - lit));
			continue;
		}

		fmt++;
		if (*fmt == '\0') {
			break;
		}
		if (*fmt == '%') {
			s8_spf_putc(&st, '%');
			fmt++;
			continue;
		}

		flags = 0;
		for (;;) {
			if (*fmt == '-') {
				flags |= S8_SPF_LEFT;
			} else if (*fmt == '+') {
				flags |= S8_SPF_PLUS;
			} else if (*fmt == ' ') {
				flags |= S8_SPF_SPACE;
			} else if (*fmt == '0') {
				flags |= S8_SPF_ZERO;
			} else if (*fmt == '#') {
				flags |= S8_SPF_ALT;
			} else {
				break;
			}
			fmt++;
		}
		if ((flags & S8_SPF_LEFT) != 0) {
			flags &= ~S8_SPF_ZERO;
		}

		width = 0;
		if (*fmt == '*') {
			width = va_arg(ap, int);
			if (width < 0) {
				flags |= S8_SPF_LEFT;
				flags &= ~S8_SPF_ZERO;
				width = -width;
			}
			fmt++;
		} else {
			while (*fmt >= '0' && *fmt <= '9') {
				width = width * 10 + (int)(*fmt - '0');
				fmt++;
			}
		}

		prec = 0;
		has_prec = 0;
		if (*fmt == '.') {
			has_prec = 1;
			fmt++;
			if (*fmt == '*') {
				prec = va_arg(ap, int);
				if (prec < 0) {
					has_prec = 0;
					prec = 0;
				}
				fmt++;
			} else {
				while (*fmt >= '0' && *fmt <= '9') {
					prec = prec * 10 + (int)(*fmt - '0');
					fmt++;
				}
			}
		}

		len_mod = 0;
		if (*fmt == 'h') {
			fmt++;
			if (*fmt == 'h') {
				len_mod = 1;
				fmt++;
			} else {
				len_mod = 2;
			}
		} else if (*fmt == 'l') {
			fmt++;
			if (*fmt == 'l') {
				len_mod = 4;
				fmt++;
			} else {
				len_mod = 3;
			}
		} else if (*fmt == 'z' || *fmt == 't') {
			len_mod = 5;
			fmt++;
		}

		spec = *fmt;
		if (spec == '\0') {
			break;
		}
		fmt++;

		if (spec == 'c') {
			c8 ch;

			ch = (c8)va_arg(ap, int);
			s8_spf_emit(&st, "", 0, &ch, 1,
			            flags & ~S8_SPF_ZERO, width);
		} else if (spec == 's') {
			cstr sarg;
			usz  slen_v;

			sarg = va_arg(ap, cstr);
			if (sarg == (cstr)0) {
				sarg = "(null)";
			}
			slen_v = 0;
			if (has_prec) {
				while (slen_v < (usz)prec &&
				       sarg[slen_v] != '\0') {
					slen_v++;
				}
			} else {
				while (sarg[slen_v] != '\0') {
					slen_v++;
				}
			}
			s8_spf_emit(&st, "", 0, sarg, slen_v,
			            flags & ~S8_SPF_ZERO, width);
		} else if (spec == 'd' || spec == 'i') {
			i64 sval;
			u64 mag;
			c8  num[68];
			c8  pfx[2];
			usz plen;
			usz blen;

			if (len_mod == 4) {
				sval = va_arg(ap, i64);
			} else if (len_mod == 3) {
				sval = (i64)va_arg(ap, long);
			} else if (len_mod == 5) {
				sval = (i64)va_arg(ap, isz);
			} else if (len_mod == 1) {
				sval = (i64)(i8)va_arg(ap, int);
			} else if (len_mod == 2) {
				sval = (i64)(i16)va_arg(ap, int);
			} else {
				sval = (i64)va_arg(ap, int);
			}

			plen = 0;
			if (sval < 0) {
				pfx[plen++] = '-';
				mag = (u64)(0U - (u64)sval);
			} else {
				if ((flags & S8_SPF_PLUS) != 0) {
					pfx[plen++] = '+';
				} else if ((flags & S8_SPF_SPACE) != 0) {
					pfx[plen++] = ' ';
				}
				mag = (u64)sval;
			}

			if (has_prec) {
				flags &= ~S8_SPF_ZERO;
			}
			blen = (has_prec && prec == 0 && mag == 0)
			       ? 0 : s8_spf_u64_buf(num, mag, 10, 0);

			if (has_prec && (usz)prec > blen) {
				usz zpad;
				usz total;
				usz spad;

				zpad = (usz)prec - blen;
				total = plen + zpad + blen;
				spad = (width > 0 && (usz)width > total)
				       ? ((usz)width - total) : 0;
				if ((flags & S8_SPF_LEFT) == 0) {
					s8_spf_pad(&st, ' ', spad);
				}
				s8_spf_putn(&st, pfx, plen);
				s8_spf_pad(&st, '0', zpad);
				s8_spf_putn(&st, num, blen);
				if ((flags & S8_SPF_LEFT) != 0) {
					s8_spf_pad(&st, ' ', spad);
				}
			} else {
				s8_spf_emit(&st, pfx, plen, num, blen,
				            flags, width);
			}
		} else if (spec == 'u' || spec == 'x' || spec == 'X' ||
		           spec == 'o' || spec == 'b' || spec == 'B' ||
		           spec == 'p') {
			u64 uval;
			int base;
			c8  num[68];
			c8  pfx[2];
			usz plen;
			usz blen;

			if (spec == 'p') {
				uval = (u64)(usz)va_arg(ap, void *);
				base = 16;
				flags |= S8_SPF_ALT;
			} else {
				if (len_mod == 4) {
					uval = va_arg(ap, u64);
				} else if (len_mod == 3) {
					uval = (u64)va_arg(ap, unsigned long);
				} else if (len_mod == 5) {
					uval = (u64)va_arg(ap, usz);
				} else if (len_mod == 1) {
					uval = (u64)(u8)va_arg(ap, unsigned int);
				} else if (len_mod == 2) {
					uval = (u64)(u16)va_arg(ap, unsigned int);
				} else {
					uval = (u64)va_arg(ap, unsigned int);
				}

				if (spec == 'x' || spec == 'X') {
					base = 16;
				} else if (spec == 'o') {
					base = 8;
				} else if (spec == 'b' || spec == 'B') {
					base = 2;
				} else {
					base = 10;
				}
			}

			plen = 0;
			if ((flags & S8_SPF_ALT) != 0 &&
			    (uval != 0 || spec == 'p')) {
				if (base == 16) {
					pfx[plen++] = '0';
					pfx[plen++] = (spec == 'X') ? 'X' : 'x';
				} else if (base == 8) {
					pfx[plen++] = '0';
				} else if (base == 2) {
					pfx[plen++] = '0';
					pfx[plen++] = (spec == 'B') ? 'B' : 'b';
				}
			}

			if (has_prec) {
				flags &= ~S8_SPF_ZERO;
			}
			blen = (has_prec && prec == 0 && uval == 0)
			       ? 0 : s8_spf_u64_buf(num, uval, base,
			                            (spec == 'X') ? 1 : 0);

			if (has_prec && (usz)prec > blen) {
				usz zpad;
				usz total;
				usz spad;

				zpad = (usz)prec - blen;
				total = plen + zpad + blen;
				spad = (width > 0 && (usz)width > total)
				       ? ((usz)width - total) : 0;
				if ((flags & S8_SPF_LEFT) == 0) {
					s8_spf_pad(&st, ' ', spad);
				}
				s8_spf_putn(&st, pfx, plen);
				s8_spf_pad(&st, '0', zpad);
				s8_spf_putn(&st, num, blen);
				if ((flags & S8_SPF_LEFT) != 0) {
					s8_spf_pad(&st, ' ', spad);
				}
			} else {
				s8_spf_emit(&st, pfx, plen, num, blen,
				            flags, width);
			}
		} else if (spec == 'f' || spec == 'F') {
			f64 fval;
			c8  fbuf[64];
			c8  pfx[1];
			usz plen;
			usz blen;

			fval = va_arg(ap, f64);
			blen = s8_spf_f64_buf(fbuf, fval, has_prec ? prec : 6,
			                      (spec == 'F') ? 1 : 0);
			plen = 0;
			if (fbuf[0] != '-' &&
			    ((flags & (S8_SPF_PLUS | S8_SPF_SPACE)) != 0)) {
				pfx[0] = ((flags & S8_SPF_PLUS) != 0)
					 ? '+' : ' ';
				plen = 1;
			}
			s8_spf_emit(&st, pfx, plen, fbuf, blen, flags, width);
		} else if (spec == 'n') {
			if (len_mod == 5) {
				usz *np;

				np = va_arg(ap, usz *);
				if (np != (usz *)0) {
					*np = buffer->view.len;
				}
			} else {
				int *np;

				np = va_arg(ap, int *);
				if (np != (int *)0) {
					*np = (int)buffer->view.len;
				}
			}
		} else {
			s8_spf_putc(&st, '%');
			s8_spf_putc(&st, spec);
		}
	}

	if (st.overflow) {
		buffer->view.len = saved_len;
		if (out != (sv8 *)0) {
			out->data.str = (c8 *)0;
			out->len = 0;
		}
		return S8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT;
	}

	s8_zero_tail(buffer);

	if (out != (sv8 *)0) {
		out->data.str = buffer->view.data.str;
		out->len = buffer->view.len;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_vasprintf(sv8 *out, s8 *buffer, cstr format, va_list ap)
{
	S8SpfState st;
	const c8   *fmt;

	if (buffer == (s8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (buffer->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL;
	}
	if (format == (cstr)0) {
		return S8_ERROR_PARAMETER_FORMAT_IS_NULL;
	}
	if (buffer->view.len > buffer->maxlen) {
		return S8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT;
	}

	st.dst = buffer;
	st.start = buffer->view.len;
	st.overflow = 0;
	fmt = format;

	while (*fmt != '\0' && !st.overflow) {
		u32 flags;
		int width;
		int prec;
		int has_prec;
		int len_mod;
		c8  spec;

		if (*fmt != '%') {
			const c8 *lit;

			lit = fmt;
			while (*fmt != '\0' && *fmt != '%') {
				fmt++;
			}
			s8_spf_putn(&st, lit, (usz)(fmt - lit));
			continue;
		}

		fmt++;
		if (*fmt == '\0') {
			break;
		}
		if (*fmt == '%') {
			s8_spf_putc(&st, '%');
			fmt++;
			continue;
		}

		flags = 0;
		for (;;) {
			if (*fmt == '-') {
				flags |= S8_SPF_LEFT;
			} else if (*fmt == '+') {
				flags |= S8_SPF_PLUS;
			} else if (*fmt == ' ') {
				flags |= S8_SPF_SPACE;
			} else if (*fmt == '0') {
				flags |= S8_SPF_ZERO;
			} else if (*fmt == '#') {
				flags |= S8_SPF_ALT;
			} else {
				break;
			}
			fmt++;
		}
		if ((flags & S8_SPF_LEFT) != 0) {
			flags &= ~S8_SPF_ZERO;
		}

		width = 0;
		if (*fmt == '*') {
			width = va_arg(ap, int);
			if (width < 0) {
				flags |= S8_SPF_LEFT;
				flags &= ~S8_SPF_ZERO;
				width = -width;
			}
			fmt++;
		} else {
			while (*fmt >= '0' && *fmt <= '9') {
				width = width * 10 + (int)(*fmt - '0');
				fmt++;
			}
		}

		prec = 0;
		has_prec = 0;
		if (*fmt == '.') {
			has_prec = 1;
			fmt++;
			if (*fmt == '*') {
				prec = va_arg(ap, int);
				if (prec < 0) {
					has_prec = 0;
					prec = 0;
				}
				fmt++;
			} else {
				while (*fmt >= '0' && *fmt <= '9') {
					prec = prec * 10 + (int)(*fmt - '0');
					fmt++;
				}
			}
		}

		len_mod = 0;
		if (*fmt == 'h') {
			fmt++;
			if (*fmt == 'h') {
				len_mod = 1;
				fmt++;
			} else {
				len_mod = 2;
			}
		} else if (*fmt == 'l') {
			fmt++;
			if (*fmt == 'l') {
				len_mod = 4;
				fmt++;
			} else {
				len_mod = 3;
			}
		} else if (*fmt == 'z' || *fmt == 't') {
			len_mod = 5;
			fmt++;
		}

		spec = *fmt;
		if (spec == '\0') {
			break;
		}
		fmt++;

		if (spec == 'c') {
			c8 ch;

			ch = (c8)va_arg(ap, int);
			s8_spf_emit(&st, "", 0, &ch, 1,
			            flags & ~S8_SPF_ZERO, width);
		} else if (spec == 's') {
			cstr sarg;
			usz  slen_v;

			sarg = va_arg(ap, cstr);
			if (sarg == (cstr)0) {
				sarg = "(null)";
			}
			slen_v = 0;
			if (has_prec) {
				while (slen_v < (usz)prec &&
				       sarg[slen_v] != '\0') {
					slen_v++;
				}
			} else {
				while (sarg[slen_v] != '\0') {
					slen_v++;
				}
			}
			s8_spf_emit(&st, "", 0, sarg, slen_v,
			            flags & ~S8_SPF_ZERO, width);
		} else if (spec == 'd' || spec == 'i') {
			i64 sval;
			u64 mag;
			c8  num[68];
			c8  pfx[2];
			usz plen;
			usz blen;

			if (len_mod == 4) {
				sval = va_arg(ap, i64);
			} else if (len_mod == 3) {
				sval = (i64)va_arg(ap, long);
			} else if (len_mod == 5) {
				sval = (i64)va_arg(ap, isz);
			} else if (len_mod == 1) {
				sval = (i64)(i8)va_arg(ap, int);
			} else if (len_mod == 2) {
				sval = (i64)(i16)va_arg(ap, int);
			} else {
				sval = (i64)va_arg(ap, int);
			}

			plen = 0;
			if (sval < 0) {
				pfx[plen++] = '-';
				mag = (u64)(0U - (u64)sval);
			} else {
				if ((flags & S8_SPF_PLUS) != 0) {
					pfx[plen++] = '+';
				} else if ((flags & S8_SPF_SPACE) != 0) {
					pfx[plen++] = ' ';
				}
				mag = (u64)sval;
			}

			if (has_prec) {
				flags &= ~S8_SPF_ZERO;
			}
			blen = (has_prec && prec == 0 && mag == 0)
			       ? 0 : s8_spf_u64_buf(num, mag, 10, 0);

			if (has_prec && (usz)prec > blen) {
				usz zpad;
				usz total;
				usz spad;

				zpad = (usz)prec - blen;
				total = plen + zpad + blen;
				spad = (width > 0 && (usz)width > total)
				       ? ((usz)width - total) : 0;
				if ((flags & S8_SPF_LEFT) == 0) {
					s8_spf_pad(&st, ' ', spad);
				}
				s8_spf_putn(&st, pfx, plen);
				s8_spf_pad(&st, '0', zpad);
				s8_spf_putn(&st, num, blen);
				if ((flags & S8_SPF_LEFT) != 0) {
					s8_spf_pad(&st, ' ', spad);
				}
			} else {
				s8_spf_emit(&st, pfx, plen, num, blen,
				            flags, width);
			}
		} else if (spec == 'u' || spec == 'x' || spec == 'X' ||
		           spec == 'o' || spec == 'b' || spec == 'B' ||
		           spec == 'p') {
			u64 uval;
			int base;
			c8  num[68];
			c8  pfx[2];
			usz plen;
			usz blen;

			if (spec == 'p') {
				uval = (u64)(usz)va_arg(ap, void *);
				base = 16;
				flags |= S8_SPF_ALT;
			} else {
				if (len_mod == 4) {
					uval = va_arg(ap, u64);
				} else if (len_mod == 3) {
					uval = (u64)va_arg(ap, unsigned long);
				} else if (len_mod == 5) {
					uval = (u64)va_arg(ap, usz);
				} else if (len_mod == 1) {
					uval = (u64)(u8)va_arg(ap, unsigned int);
				} else if (len_mod == 2) {
					uval = (u64)(u16)va_arg(ap, unsigned int);
				} else {
					uval = (u64)va_arg(ap, unsigned int);
				}

				if (spec == 'x' || spec == 'X') {
					base = 16;
				} else if (spec == 'o') {
					base = 8;
				} else if (spec == 'b' || spec == 'B') {
					base = 2;
				} else {
					base = 10;
				}
			}

			plen = 0;
			if ((flags & S8_SPF_ALT) != 0 &&
			    (uval != 0 || spec == 'p')) {
				if (base == 16) {
					pfx[plen++] = '0';
					pfx[plen++] = (spec == 'X') ? 'X' : 'x';
				} else if (base == 8) {
					pfx[plen++] = '0';
				} else if (base == 2) {
					pfx[plen++] = '0';
					pfx[plen++] = (spec == 'B') ? 'B' : 'b';
				}
			}

			if (has_prec) {
				flags &= ~S8_SPF_ZERO;
			}
			blen = (has_prec && prec == 0 && uval == 0)
			       ? 0 : s8_spf_u64_buf(num, uval, base,
			                            (spec == 'X') ? 1 : 0);

			if (has_prec && (usz)prec > blen) {
				usz zpad;
				usz total;
				usz spad;

				zpad = (usz)prec - blen;
				total = plen + zpad + blen;
				spad = (width > 0 && (usz)width > total)
				       ? ((usz)width - total) : 0;
				if ((flags & S8_SPF_LEFT) == 0) {
					s8_spf_pad(&st, ' ', spad);
				}
				s8_spf_putn(&st, pfx, plen);
				s8_spf_pad(&st, '0', zpad);
				s8_spf_putn(&st, num, blen);
				if ((flags & S8_SPF_LEFT) != 0) {
					s8_spf_pad(&st, ' ', spad);
				}
			} else {
				s8_spf_emit(&st, pfx, plen, num, blen,
				            flags, width);
			}
		} else if (spec == 'f' || spec == 'F') {
			f64 fval;
			c8  fbuf[64];
			c8  pfx[1];
			usz plen;
			usz blen;

			fval = va_arg(ap, f64);
			blen = s8_spf_f64_buf(fbuf, fval, has_prec ? prec : 6,
			                      (spec == 'F') ? 1 : 0);
			plen = 0;
			if (fbuf[0] != '-' &&
			    ((flags & (S8_SPF_PLUS | S8_SPF_SPACE)) != 0)) {
				pfx[0] = ((flags & S8_SPF_PLUS) != 0)
					 ? '+' : ' ';
				plen = 1;
			}
			s8_spf_emit(&st, pfx, plen, fbuf, blen, flags, width);
		} else if (spec == 'n') {
			if (len_mod == 5) {
				usz *np;

				np = va_arg(ap, usz *);
				if (np != (usz *)0) {
					*np = buffer->view.len;
				}
			} else {
				int *np;

				np = va_arg(ap, int *);
				if (np != (int *)0) {
					*np = (int)buffer->view.len;
				}
			}
		} else {
			s8_spf_putc(&st, '%');
			s8_spf_putc(&st, spec);
		}
	}

	if (st.overflow) {
		buffer->view.len = st.start;
		if (out != (sv8 *)0) {
			out->data.str = (c8 *)0;
			out->len = 0;
		}
		return S8_ERROR_PARAMETER_BUFFER_MAX_LENGTH_IS_INSUFFICIENT;
	}

	if (out != (sv8 *)0) {
		out->data.str = buffer->view.data.str + st.start;
		out->len = buffer->view.len - st.start;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_vpsprintf(sv8 *out, s8 *buffer, cstr format, va_list ap)
{
	usz     old_len;
	usz     total_len;
	usz     written;
	sv8     appended;
	ErrorS8 err;

	if (buffer == (s8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (buffer->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL;
	}
	if (format == (cstr)0) {
		return S8_ERROR_PARAMETER_FORMAT_IS_NULL;
	}

	old_len = buffer->view.len;

	/* Format into free tail space [old_len .. maxlen) first */
	err = s8_vasprintf(&appended, buffer, format, ap);
	if (err != S8_OK_OR_NEQ) {
		if (out != (sv8 *)0) {
			out->data.str = (c8 *)0;
			out->len = 0;
		}
		return err;
	}

	written = appended.len;
	total_len = buffer->view.len;

	/* Rotate [0 .. old_len) and [old_len .. total_len) in-place */
	if (old_len > 0 && written > 0) {
		s8_rev_range(buffer->view.data.str, 0, old_len);
		s8_rev_range(buffer->view.data.str, old_len, total_len);
		s8_rev_range(buffer->view.data.str, 0, total_len);
	}

	if (out != (sv8 *)0) {
		out->data.str = buffer->view.data.str;
		out->len = written;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_visprintf(sv8 *out, s8 *buffer, cstr format, usz cursor, va_list ap)
{
	usz     old_len;
	usz     total_len;
	usz     written;
	sv8     appended;
	ErrorS8 err;

	if (buffer == (s8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (buffer->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL;
	}
	if (format == (cstr)0) {
		return S8_ERROR_PARAMETER_FORMAT_IS_NULL;
	}
	if (cursor > buffer->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor == 0) {
		return s8_vpsprintf(out, buffer, format, ap);
	}
	if (cursor >= buffer->view.len) {
		return s8_vasprintf(out, buffer, format, ap);
	}

	old_len = buffer->view.len;

	/* Format into free tail space [old_len .. maxlen) first */
	err = s8_vasprintf(&appended, buffer, format, ap);
	if (err != S8_OK_OR_NEQ) {
		if (out != (sv8 *)0) {
			out->data.str = (c8 *)0;
			out->len = 0;
		}
		return err;
	}

	written = appended.len;
	total_len = buffer->view.len;

	/* Rotate [cursor .. old_len) and [old_len .. total_len) in-place */
	if (written > 0) {
		s8_rev_range(buffer->view.data.str, cursor, old_len);
		s8_rev_range(buffer->view.data.str, old_len, total_len);
		s8_rev_range(buffer->view.data.str, cursor, total_len);
	}

	if (out != (sv8 *)0) {
		out->data.str = buffer->view.data.str + cursor;
		out->len = written;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_sprintf(sv8 *out, s8 *buffer, cstr format, ...)
{
	va_list ap;
	ErrorS8 err;

	va_start(ap, format);
	err = s8_vsprintf(out, buffer, format, ap);
	va_end(ap);
	return err;
}

static ErrorS8
s8_asprintf(sv8 *out, s8 *buffer, cstr format, ...)
{
	va_list ap;
	ErrorS8 err;

	va_start(ap, format);
	err = s8_vasprintf(out, buffer, format, ap);
	va_end(ap);
	return err;
}

static ErrorS8
s8_psprintf(sv8 *out, s8 *buffer, cstr format, ...)
{
	va_list ap;
	ErrorS8 err;

	va_start(ap, format);
	err = s8_vpsprintf(out, buffer, format, ap);
	va_end(ap);
	return err;
}

static ErrorS8
s8_isprintf(sv8 *out, s8 *buffer, cstr format, usz cursor, ...)
{
	va_list ap;
	ErrorS8 err;

	va_start(ap, cursor);
	err = s8_visprintf(out, buffer, format, cursor, ap);
	va_end(ap);
	return err;
}

#endif

/****************************************\
* S8 Prototypes: Type Getters (Wrappers) *
\****************************************/
static ErrorS8
s8_get_i64(i64 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_i64(out, src.view, flags);
}

static ErrorS8
s8_get_u64(u64 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_u64(out, src.view, flags);
}

static ErrorS8
s8_get_i32(i32 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_i32(out, src.view, flags);
}

static ErrorS8
s8_get_u32(u32 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_u32(out, src.view, flags);
}

static ErrorS8
s8_get_i16(i16 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_i16(out, src.view, flags);
}

static ErrorS8
s8_get_u16(u16 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_u16(out, src.view, flags);
}

static ErrorS8
s8_get_i8(i8 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_i8(out, src.view, flags);
}

static ErrorS8
s8_get_u8(u8 *out, s8 src, int flags)
{
	return (ErrorS8)sv8_get_u8(out, src.view, flags);
}

static ErrorS8
s8_get_f32(f32 *out, s8 src)
{
	return (ErrorS8)sv8_get_f32(out, src.view);
}

static ErrorS8
s8_get_f64(f64 *out, s8 src)
{
	return (ErrorS8)sv8_get_f64(out, src.view, 0);
}

#endif /* INCLUDE_S8_S8_H */

