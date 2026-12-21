#ifndef INCLUDE_S8_S8_EXTRA_H
#define INCLUDE_S8_S8_EXTRA_H

#include "sv8.h"
#include "sv8_extra.h"
#include "s8.h"

/************************************************************************\
* For The Data Structures:     Goto Line 232
* For The Function Prototypes: Goto Line 247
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
* [NEW]
* This is the extra file! This will contain more functionality that isn't
* needed for every program but really nice to use if you need more string
* manipulation. This module focuses on the mutable aspects This is things
* like remove, replace, to_upper / to_lower, true trimming, etc.
**
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- [Inherited] #define TSTD_MEMCMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMEQ(s1, s2, len)
*	- [Inherited] #define TSTD_MEMICMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMIEQ(s1, s2, len)
*	- [Inherited] #define TAST_MEMCPY(dst, src, len)
*	- [Inherited] #define TAST_MEMMOVE(dst, src, len)
*	- [Inherited] #define TAST_MEMSET(dst, val, len)
*	- [Inherited] #define TAST_MEMZERO(dst, len)
*
* STRING DEFINES:
*	- [Inherited] #define TSTD_STRLEN(str)
*	- [Inherited] #define TSTD_STRNLEN(str, maxlen)
*	- [   NEW   ] #define TSTD_STRNCHR(str, maxlen)
*	- [Inherited] #define TSTD_C8_TO_UPPER(str, maxlen)
*	- [   NEW   ] #define TSTD_C8_TO_LOWER(str, maxlen)
*
* TYPE VALIDATION DEFINES:
*   - [Inherited] #define TSTD_SAFE_IS_BINARY(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_OCTAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_INTEGER(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_HEXADECIMAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_FLOATING_POINT(dst, maxlen)
*
* STRING TO TYPE DEFINES:
*   - [Inherited] #define TSTD_U64_TO_C8(out, maxlen, value, base)
*   - [Inherited] #define TSTD_I64_TO_C8(out, maxlen, value, base)
*   - [Inherited] #define TSTD_F64_TO_C8(out, maxlen, value, precision)
*   - [Inherited] #define TSTD_F32_TO_C8(out, maxlen, value, precision)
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
typedef struct {
	sv8 source;      /* Full buffer being tokenized */
	usz cursor;      /* Next unread byte index in source */
	sv8 current;     /* Most recently parsed token */
	sv8 previous;    /* Token prior to current */
	u8  initialized; /* 1 after s8tok_init* */
	u8  has_current; /* 1 after first s8tok_parse* */
	u8  has_prev;    /* 1 after second s8tok_parse* */
	u8  done;        /* 1 after emitting final empty token */
	u8  trailing_delim;
} S8Tok;

/*************************************************************\
* SV8 Prototypes: String Removal & Replacement (+ Find Combo) *
\*************************************************************/
static ErrorS8
s8_remove(s8 *haystack, usz cursor, usz len);

static ErrorS8
s8_remove_cstr(s8 *haystack, cstr needle, usz cursor, int replace_all);

static ErrorS8
s8_remove_sv8(s8 *haystack, sv8 needle, usz cursor, int replace_all);

static ErrorS8
s8_remove_s8(s8 *haystack, s8 needle, usz cursor, int replace_all);

static ErrorS8
s8_find_and_remove(usz *out_count, s8 *dst, s8 needle,
                   usz start_cursor, int remove_all);

static ErrorS8
s8_find_and_remove_cstr(usz *out_count, s8 *dst, cstr needle,
                        usz start_cursor, int remove_all);

static ErrorS8
s8_find_and_remove_sv8(usz *out_count, s8 *dst, sv8 needle,
                       usz start_cursor, int remove_all);

static ErrorS8
s8_replace(s8 *haystack, usz cursor, usz len, sv8 replacement);

static ErrorS8
s8_replace_cstr(s8 *haystack, cstr needle, cstr replacement,
                usz cursor, int replace_all);

static ErrorS8
s8_replace_sv8(s8 *haystack, sv8 needle, sv8 replacement,
                usz cursor, int replace_all);

static ErrorS8
s8_replace_s8(s8 *haystack, s8 needle, s8 replacement,
                usz cursor, int replace_all);

static ErrorS8
s8_find_and_replace(usz *out_count, s8 *dst, s8 needle,
                    s8 replacement, usz start_cursor, int replace_all);

static ErrorS8
s8_find_and_replace_sv8(usz *out_count, s8 *dst, sv8 needle,
                        sv8 replacement,usz start_cursor, int replace_all);

static ErrorS8
s8_find_and_replace_cstr(usz *out_count, s8 *dst,
                         cstr needle, cstr replacement,
                         usz start_cursor, int replace_all);

/*************************************\
* SV8 Prototypes: String Manipulation *
\*************************************/
/* Note To AI: The trim function is NOT going to be a wrapper!  */
/* This should actually remove the trimmed data from the buffer */
/* instead of doint pointer manipulation or data length change. */
static ErrorS8
s8_trim(s8 *out);

static ErrorS8
s8_trim_left(s8 *out);

static ErrorS8
s8_trim_right(s8 *out);

static ErrorS8
s8_pad(s8 *out, s8 pad);

static ErrorS8
s8_pad_left(s8 *out, s8 pad);

static ErrorS8
s8_pad_right(s8 *out, s8 pad);

static ErrorS8
s8_pad_c8(s8 *out, c8 pad, usz count);

static ErrorS8
s8_pad_c8_left(s8 *out, c8 pad, usz count);

static ErrorS8
s8_pad_c8_right(s8 *out, c8 pad, usz count);

static ErrorS8
s8_pad_cstr(s8 *out, cstr pad);

static ErrorS8
s8_pad_cstr_left(s8 *out, cstr pad);

static ErrorS8
s8_pad_cstr_right(s8 *out, cstr pad);

static ErrorS8
s8_pad_sv8(s8 *out, sv8 pad);

static ErrorS8
s8_pad_sv8_left(s8 *out, sv8 pad);

static ErrorS8
s8_pad_sv8_right(s8 *out, sv8 pad);

static ErrorS8
s8_to_upper(s8 *out, usz cursor, usz len);

static ErrorS8
s8_to_lower(s8 *out, usz cursor, usz len);

static ErrorS8
s8_join(s8 *out, s8 *src_array, usz src_arraylen, c8 delimiter);

static ErrorS8
s8_join_s8(s8 *out, s8 *src_array, usz src_arraylen, s8 delimiters);

static ErrorS8
s8_join_cstr(s8 *out, s8 *src_array, usz src_arraylen, cstr delimiters);

static ErrorS8
s8_join_sv8(s8 *out, s8 *src_array, usz src_arraylen, sv8 delimiters);

/*******************************************\
* SV8 Prototypes: String Token Manipulation *
\*******************************************/
static ErrorS8
s8tok_init(S8Tok *out, s8 buffer);

static ErrorS8
s8tok_init_sv8(S8Tok *out, sv8 buffer);

static ErrorS8
s8tok_init_cstr(S8Tok *out, cstr str, usz maxlen);

static ErrorS8
s8tok_reset(S8Tok *state);

static ErrorS8
s8tok_get_current(sv8 *out, const S8Tok *state);

static ErrorS8
s8tok_get_previous(sv8 *out, const S8Tok *state);

static ErrorS8
s8tok_parse(sv8 *out, S8Tok *state, char delimiter);

static ErrorS8
s8tok_parse_sv8(sv8 *out, S8Tok *state, sv8 delim);

static ErrorS8
s8tok_parse_cstr(sv8 *out, S8Tok *state, cstr delim, usz delim_len);

static ErrorS8
s8tok_parse_any_sv8(sv8 *out, S8Tok *state, sv8 delim);

static ErrorS8
s8tok_parse_any_cstr(sv8 *out, S8Tok *state, cstr delim, usz delim_len);

/*********************************************\
* S8 Prototypes: Search - C Strings (Wrapper) *
\*********************************************/
static ErrorS8
s8_substr_cstr(s8 *out, cstr str, usz cursor, usz sublen);

static ErrorS8
s8_find_cstr(usz *out_idx, s8 haystack, cstr needle, usz start_cursor);

static ErrorS8
s8_rfind_cstr(usz *out_idx, s8 haystack, cstr needle, usz end_cursor);

static ErrorS8
s8_contain_cstr(s8 haystack, cstr needle);

static ErrorS8
s8_starts_with_cstr(s8 haystack, cstr prefix);

static ErrorS8
s8_ends_with_cstr(s8 haystack, cstr suffix);

/***********************************************\
* S8 Prototypes: Search - String View (Wrapper) *
\***********************************************/
static ErrorS8
s8_substr(s8 *out, sv8 str, usz cursor, usz sublen);

static ErrorS8
s8_contain(s8 haystack, sv8 needle);

static ErrorS8
s8_find(usz *out_idx, s8 haystack, sv8 needle, usz start_cursor);

static ErrorS8
s8_rfind(usz *out_idx, s8 haystack, sv8 needle, usz end_cursor);

static ErrorS8
s8_starts_with(s8 haystack, sv8 prefix);

static ErrorS8
s8_ends_with(s8 haystack, sv8 suffix);

/**********************************************\
* SV8 Prototypes: Search - C Strings (Wrapper) *
\**********************************************/
static ErrorS8
sv8_substr_s8(sv8 *out, s8 str, usz cursor, usz sublen);

static ErrorS8
sv8_find_s8(usz *out_idx, sv8 haystack, s8 needle, usz start_cursor);

static ErrorS8
sv8_rfind_s8(usz *out_idx, sv8 haystack, s8 needle, usz end_cursor);

static ErrorS8
sv8_contain_s8(sv8 haystack, s8 needle);

static ErrorS8
sv8_starts_with_s8(sv8 haystack, s8 prefix);

static ErrorS8
sv8_ends_with_s8(sv8 haystack, s8 suffix);

/*********************************************************\
* S8 Prototypes: Loc Manipulation - String View (Wrapper) *
\*********************************************************/
static ErrorSV8
s8_split(s8 *out, usz *out_len, sv8 src, char delimiter);

static ErrorSV8
s8_split_s8(s8 *out, usz *out_len, sv8 src, s8 delimiter);

static ErrorSV8
s8_split_sv8(s8 *out, usz *out_len, sv8 src, sv8 delimiter);

static ErrorSV8
s8_split_cstr(s8 *out, usz *out_len, sv8 src, cstr delimiter);

static ErrorSV8
s8_split_any(s8 *out, usz *out_len, sv8 src, s8 delimiter);

static ErrorSV8
s8_split_any_sv8(s8 *out, usz *out_len, sv8 src, sv8 delimiter);

static ErrorSV8
s8_split_any_cstr(s8 *out, usz *out_len, sv8 src, cstr delimiter);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef TSTD_STRNCHR
	#define TSTD_STRNCHR(str, ch, maxlen) __s8_scalar_snchr(str, ch, maxlen)

	static cstr
	__s8_scalar_snchr(cstr str, int ch, usz max_len)
	{
		const u8  *p;
		const usz *w;
		usz       rem;
		usz       ones;
		usz       highs;
		usz       mask;
		u8        target;

		p = (const u8 *)str;
		rem = max_len;
		target = (u8)ch;

		while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
			u8 c;

			c = *p;
			if (c == target) {
				return (cstr)p;
			}
			if (c == 0) {
				return (cstr)0;
			}
			p++;
			rem--;
		}

		ones = (usz)-1 / 255U;
		highs = ones << 7;
		mask = ones * (usz)target;
		w = (const usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;
			usz y;

			x = *w;
			y = x ^ mask;
			if ((((x - ones) & ~x & highs) != 0) ||
			    (((y - ones) & ~y & highs) != 0)) {
				break;
			}
			w++;
			rem -= sizeof(usz);
		}

		p = (const u8 *)w;
		while (rem > 0) {
			u8 c;

			c = *p;
			if (c == target) {
				return (cstr)p;
			}
			if (c == 0) {
				return (cstr)0;
			}
			p++;
			rem--;
		}

		return (cstr)0;
	}
#endif /* TSTD_STRNCHR */

#ifndef TSTD_C8_TO_LOWER
	#define TSTD_C8_TO_LOWER(str, maxlen) __s8_scalar_snto_lower(str, maxlen)

	static c8*
	__s8_scalar_snto_lower(c8 *str, usz max_len)
	{
		u8  *p;
		usz i;

		p = (u8 *)str;
		for (i = 0; i < max_len && p[i] != 0; i++) {
			u8 c;

			c = p[i];
			if ((u8)(c - (u8)'A') <= (u8)('Z' - 'A')) {
				p[i] = (u8)(c + 0x20U);
			}
		}
		return str;
	}
#endif /* TSTD_C8_TO_LOWER */

/*************************************************************\
* SV8 Prototypes: String Removal & Replacement (+ Find Combo) *
\*************************************************************/
static ErrorS8
s8_remove(s8 *haystack, usz cursor, usz len)
{
	usz rem;
	usz tail;

	if (haystack == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (haystack->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (cursor > haystack->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor > haystack->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}
	if (len == 0 || cursor == haystack->view.len) {
		return S8_OK_OR_NEQ;
	}

	rem = haystack->view.len - cursor;
	if (len >= rem) {
		haystack->view.len = cursor;
		return S8_OK_OR_NEQ;
	}

	tail = rem - len;
	TSTD_MEMMOVE(haystack->view.data.str + cursor,
	     haystack->view.data.str + cursor + len, tail);
	haystack->view.len -= len;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_remove_sv8(s8 *haystack, sv8 needle, usz cursor, int replace_all)
{
	return s8_find_and_remove_sv8((usz *)0, haystack, needle,
	                              cursor, replace_all);
}

static ErrorS8
s8_remove_s8(s8 *haystack, s8 needle, usz cursor, int replace_all)
{
	return s8_find_and_remove_sv8((usz *)0, haystack, needle.view,
	                              cursor, replace_all);
}

static ErrorS8
s8_remove_cstr(s8 *haystack, cstr needle, usz cursor, int replace_all)
{
	return s8_find_and_remove_cstr((usz *)0, haystack, needle,
	                               cursor, replace_all);
}

static ErrorS8
s8_find_and_remove(usz *out_count, s8 *dst, s8 needle,
                   usz start_cursor, int remove_all)
{
	return s8_find_and_remove_sv8(out_count, dst, needle.view,
	                              start_cursor, remove_all);
}

static ErrorS8
s8_find_and_remove_cstr(usz *out_count, s8 *dst, cstr needle,
                        usz start_cursor, int remove_all)
{
	sv8 nv;

	if (needle == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&nv, needle, TSTD_STRLEN(needle));
	return s8_find_and_remove_sv8(out_count, dst, nv,
	                              start_cursor, remove_all);
}

static ErrorS8
s8_find_and_remove_sv8(usz *out_count, s8 *dst, sv8 needle,
                       usz start_cursor, int remove_all)
{
	usz     cursor;
	usz     idx;
	usz     count;
	ErrorS8 err;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (needle.len > 0 && needle.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (start_cursor > dst->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}
	if (out_count != (usz *)0) {
		*out_count = 0;
	}
	if (needle.len == 0) {
		return S8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO;
	}

	cursor = start_cursor;
	count = 0;

	while (cursor <= dst->view.len) {
		err = (ErrorS8)sv8_find(&idx, dst->view, needle, cursor);
		if (err == S8_OK_OR_NEQ) {
			break;
		}
		if (err != S8_CMP_GT_OR_ISEQ) {
			return err;
		}

		err = s8_remove(dst, idx, needle.len);
		if (err != S8_OK_OR_NEQ) {
			if (out_count != (usz *)0) {
				*out_count = count;
			}
			return err;
		}

		count++;
		cursor = idx;

		if (!remove_all) {
			break;
		}
	}

	if (out_count != (usz *)0) {
		*out_count = count;
	}
	return (count > 0) ? S8_CMP_GT_OR_ISEQ : S8_OK_OR_NEQ;
}

static ErrorS8
s8_replace(s8 *haystack, usz cursor, usz len, sv8 replacement)
{
	usz rem;
	usz tail;
	usz new_len;

	if (haystack == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (haystack->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (replacement.len > 0 && replacement.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (cursor > haystack->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor > haystack->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}

	rem = haystack->view.len - cursor;
	if (len > rem) {
		len = rem;
	}

	if (replacement.len > len &&
	    (replacement.len - len) > (haystack->maxlen - haystack->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}

	tail = rem - len;
	new_len = haystack->view.len - len + replacement.len;

	if (tail > 0 && replacement.len != len) {
		TSTD_MEMMOVE(haystack->view.data.str + cursor + replacement.len,
		     haystack->view.data.str + cursor + len, tail);
	}
	if (replacement.len > 0) {
		TSTD_MEMMOVE(haystack->view.data.str + cursor,
		     replacement.data.cstr, replacement.len);
	}

	haystack->view.len = new_len;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_replace_cstr(s8 *haystack, cstr needle, cstr replacement,
                usz cursor, int replace_all)
{
	return s8_find_and_replace_cstr((usz *)0, haystack, needle, replacement,
	                                cursor, replace_all);
}

static ErrorS8
s8_replace_sv8(s8 *haystack, sv8 needle, sv8 replacement,
                usz cursor, int replace_all)
{
	return s8_find_and_replace_sv8((usz *)0, haystack, needle, replacement,
	                               cursor, replace_all);
}

static ErrorS8
s8_replace_s8(s8 *haystack, s8 needle, s8 replacement,
                usz cursor, int replace_all)
{
	return s8_find_and_replace_sv8((usz *)0, haystack, needle.view,
	                               replacement.view, cursor, replace_all);
}

static ErrorS8
s8_find_and_replace(usz *out_count, s8 *dst, s8 needle,
                    s8 replacement, usz start_cursor, int replace_all)
{
	return s8_find_and_replace_sv8(out_count, dst, needle.view,
	                               replacement.view, start_cursor,
	                               replace_all);
}

static ErrorS8
s8_find_and_replace_sv8(usz *out_count, s8 *dst, sv8 needle,
                        sv8 replacement,usz start_cursor, int replace_all)
{
	usz     cursor;
	usz     idx;
	usz     count;
	ErrorS8 err;

	if (dst == (s8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (dst->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (needle.len > 0 && needle.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (replacement.len > 0 && replacement.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (start_cursor > dst->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}
	if (out_count != (usz *)0) {
		*out_count = 0;
	}
	if (needle.len == 0) {
		return S8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO;
	}

	cursor = start_cursor;
	count = 0;

	while (cursor <= dst->view.len) {
		err = (ErrorS8)sv8_find(&idx, dst->view, needle, cursor);
		if (err == S8_OK_OR_NEQ) {
			break;
		}
		if (err != S8_CMP_GT_OR_ISEQ) {
			return err;
		}

		err = s8_replace(dst, idx, needle.len, replacement);
		if (err != S8_OK_OR_NEQ) {
			if (out_count != (usz *)0) {
				*out_count = count;
			}
			return err;
		}

		count++;
		cursor = idx + replacement.len;

		if (!replace_all) {
			break;
		}
	}

	if (out_count != (usz *)0) {
		*out_count = count;
	}
	return (count > 0) ? S8_CMP_GT_OR_ISEQ : S8_OK_OR_NEQ;
}

static ErrorS8
s8_find_and_replace_cstr(usz *out_count, s8 *dst,
                         cstr needle, cstr replacement,
                         usz start_cursor, int replace_all)
{
	sv8 nv;
	sv8 rv;

	if (needle == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (replacement == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	sv8_init(&nv, needle, TSTD_STRLEN(needle));
	sv8_init(&rv, replacement, TSTD_STRLEN(replacement));
	return s8_find_and_replace_sv8(out_count, dst, nv, rv,
	                               start_cursor, replace_all);
}

/*************************************\
* SV8 Prototypes: String Manipulation *
\*************************************/
static ErrorS8
s8_trim(s8 *out)
{
	usz start;
	usz end;
	usz rem;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (out->view.len == 0) {
		return S8_OK_OR_NEQ;
	}

	start = 0;
	while (start < out->view.len &&
	       c8_is_whitespace(out->view.data.str[start])) {
		start++;
	}

	end = out->view.len;
	while (end > start && c8_is_whitespace(out->view.data.str[end - 1])) {
		end--;
	}

	rem = end - start;
	if (start > 0 && rem > 0) {
		TSTD_MEMMOVE(out->view.data.str, out->view.data.str + start, rem);
	}
	out->view.len = rem;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_trim_left(s8 *out)
{
	usz start;
	usz rem;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (out->view.len == 0) {
		return S8_OK_OR_NEQ;
	}

	start = 0;
	while (start < out->view.len &&
	       c8_is_whitespace(out->view.data.str[start])) {
		start++;
	}

	if (start > 0) {
		rem = out->view.len - start;
		if (rem > 0) {
			TSTD_MEMMOVE(out->view.data.str,
			     out->view.data.str + start, rem);
		}
		out->view.len = rem;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_trim_right(s8 *out)
{
	usz end;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}

	end = out->view.len;
	while (end > 0 && c8_is_whitespace(out->view.data.str[end - 1])) {
		end--;
	}
	out->view.len = end;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_pad(s8 *out, s8 pad)
{
	return s8_pad_sv8(out, pad.view);
}

static ErrorS8
s8_pad_left(s8 *out, s8 pad)
{
	return s8_pad_sv8_left(out, pad.view);
}

static ErrorS8
s8_pad_right(s8 *out, s8 pad)
{
	return s8_pad_sv8_right(out, pad.view);
}

static ErrorS8
s8_pad_c8(s8 *out, c8 pad, usz count)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (count > (out->maxlen - out->view.len) / 2) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (count == 0) {
		return S8_OK_OR_NEQ;
	}
	if (out->view.len > 0) {
		TSTD_MEMMOVE(out->view.data.str + count,
		     out->view.data.str, out->view.len);
	}
	TSTD_MEMSET(out->view.data.str, (int)(u8)pad, count);
	TSTD_MEMSET(out->view.data.str + count + out->view.len, (int)(u8)pad, count);
	out->view.len += count * 2;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_pad_c8_left(s8 *out, c8 pad, usz count)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (count > (out->maxlen - out->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (count == 0) {
		return S8_OK_OR_NEQ;
	}
	if (out->view.len > 0) {
		TSTD_MEMMOVE(out->view.data.str + count,
		     out->view.data.str, out->view.len);
	}
	TSTD_MEMSET(out->view.data.str, (int)(u8)pad, count);
	out->view.len += count;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_pad_c8_right(s8 *out, c8 pad, usz count)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (count > (out->maxlen - out->view.len)) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (count == 0) {
		return S8_OK_OR_NEQ;
	}
	TSTD_MEMSET(out->view.data.str + out->view.len, (int)(u8)pad, count);
	out->view.len += count;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_pad_cstr(s8 *out, cstr pad)
{
	sv8 pv;

	if (pad == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sv8_init(&pv, pad, TSTD_STRLEN(pad));
	return s8_pad_sv8(out, pv);
}

static ErrorS8
s8_pad_cstr_left(s8 *out, cstr pad)
{
	sv8 pv;

	if (pad == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sv8_init(&pv, pad, TSTD_STRLEN(pad));
	return s8_pad_sv8_left(out, pv);
}

static ErrorS8
s8_pad_cstr_right(s8 *out, cstr pad)
{
	sv8 pv;

	if (pad == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	sv8_init(&pv, pad, TSTD_STRLEN(pad));
	return s8_pad_sv8_right(out, pv);
}

static ErrorS8
s8_pad_sv8(s8 *out, sv8 pad)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (pad.len > 0 && pad.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (pad.len == 0) {
		return S8_OK_OR_NEQ;
	}
	/* Needs room for pad on BOTH left and right (2 * pad.len) */
	if (pad.len > (out->maxlen - out->view.len) / 2) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}

	if (out->view.len > 0) {
		TSTD_MEMMOVE(out->view.data.str + pad.len,
		     out->view.data.str, out->view.len);
	}
	TSTD_MEMCPY(out->view.data.str, pad.data.cstr, pad.len);
	TSTD_MEMCPY(out->view.data.str + pad.len + out->view.len,
	     pad.data.cstr, pad.len);
	out->view.len += pad.len * 2;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_pad_sv8_left(s8 *out, sv8 pad)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	return s8_prepend_sv8(out, pad);
}

static ErrorS8
s8_pad_sv8_right(s8 *out, sv8 pad)
{
	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	return s8_append_sv8(out, pad);
}

static ErrorS8
s8_to_upper(s8 *out, usz cursor, usz len)
{
	usz rem;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (cursor > out->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor > out->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}

	rem = out->view.len - cursor;
	if (len == 0 || len > rem) {
		len = rem;
	}
	if (len > 0) {
		TSTD_C8_TO_UPPER(out->view.data.str + cursor, len);
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_to_lower(s8 *out, usz cursor, usz len)
{
	usz rem;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (cursor > out->maxlen) {
		return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
	}
	if (cursor > out->view.len) {
		return S8_ERROR_PARAMETER_DESTINATION_LENGTH_IS_INSUFFICIENT;
	}

	rem = out->view.len - cursor;
	if (len == 0 || len > rem) {
		len = rem;
	}
	if (len > 0) {
		TSTD_C8_TO_LOWER(out->view.data.str + cursor, len);
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8_join(s8 *out, s8 *src_array, usz src_arraylen, c8 delimiter)
{
	sv8 dv;

	sv8_init(&dv, &delimiter, 1);
	return s8_join_sv8(out, src_array, src_arraylen, dv);
}

static ErrorS8
s8_join_s8(s8 *out, s8 *src_array, usz src_arraylen, s8 delimiters)
{
	return s8_join_sv8(out, src_array, src_arraylen, delimiters.view);
}

static ErrorS8
s8_join_cstr(s8 *out, s8 *src_array, usz src_arraylen, cstr delimiters)
{
	sv8 dv;

	if (delimiters == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&dv, delimiters, TSTD_STRLEN(delimiters));
	return s8_join_sv8(out, src_array, src_arraylen, dv);
}

static ErrorS8
s8_join_sv8(s8 *out, s8 *src_array, usz src_arraylen, sv8 delimiters)
{
	usz total_needed;
	usz i;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out->view.data.str == (c8 *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_STRING_IS_NULL;
	}
	if (src_arraylen > 0 && src_array == (s8 *)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	if (delimiters.len > 0 && delimiters.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (src_arraylen == 0) {
		return S8_OK_OR_NEQ;
	}

	/* Pre-validate elements & total required capacity before writing */
	total_needed = 0;
	for (i = 0; i < src_arraylen; i++) {
		if (src_array[i].view.len > 0 &&
		    src_array[i].view.data.cstr == (cstr)0) {
			return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
		}
		if (src_array[i].view.len >
		    (out->maxlen - out->view.len - total_needed)) {
			return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
		}
		total_needed += src_array[i].view.len;
		if (i + 1 < src_arraylen) {
			if (delimiters.len >
			    (out->maxlen - out->view.len - total_needed)) {
				return S8_ERROR_PARAMETER_DESTINATION_MAX_LENGTH_IS_INSUFFICIENT;
			}
			total_needed += delimiters.len;
		}
	}

	for (i = 0; i < src_arraylen; i++) {
		if (src_array[i].view.len > 0) {
			TSTD_MEMCPY(out->view.data.str + out->view.len,
			     src_array[i].view.data.cstr,
			     src_array[i].view.len);
			out->view.len += src_array[i].view.len;
		}
		if (i + 1 < src_arraylen && delimiters.len > 0) {
			TSTD_MEMCPY(out->view.data.str + out->view.len,
			     delimiters.data.cstr, delimiters.len);
			out->view.len += delimiters.len;
		}
	}

	return S8_OK_OR_NEQ;
}

/*******************************************\
* SV8 Prototypes: String Token Manipulation *
\*******************************************/
static ErrorS8
s8tok_commit(sv8 *out, S8Tok *state, const c8 *base, usz tok_len, usz skip_len)
{
	sv8 next_tok;

	next_tok.data.cstr = base;
	next_tok.len = tok_len;
	state->cursor += tok_len + skip_len;
	state->current = next_tok;
	state->has_current = 1;
	state->trailing_delim = (skip_len > 0 &&
	                         state->cursor == state->source.len) ? 1 : 0;

	if (out != (sv8 *)0) {
		*out = next_tok;
	}
	return S8_OK_OR_NEQ;
}

static int
s8tok_begin_step(sv8 *out, S8Tok *state, ErrorS8 *err_out)
{
	if (state == (S8Tok *)0) {
		*err_out = S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
		return 0;
	}
	if (!state->initialized) {
		*err_out = S8_ERROR_S8TOK_NOT_INITIALIZED;
		return 0;
	}
	if (state->done) {
		*err_out = S8_ERROR_S8TOK_PARSE_DONE;
		return 0;
	}

	if (state->has_current) {
		state->previous = state->current;
		state->has_prev = 1;
	}

	if (state->cursor >= state->source.len) {
		sv8 tok_v;

		if (state->trailing_delim) {
			state->trailing_delim = 0;
			tok_v.data.cstr = state->source.data.cstr +
			                  state->source.len;
			tok_v.len = 0;
			state->current = tok_v;
			state->has_current = 1;
			if (out != (sv8 *)0) {
				*out = tok_v;
			}
			*err_out = S8_OK_OR_NEQ;
			return 0;
		}

		tok_v.data.cstr = (cstr)0;
		tok_v.len = 0;
		state->current = tok_v;
		state->has_current = 1;
		state->done = 1;
		if (out != (sv8 *)0) {
			*out = tok_v;
		}
		*err_out = S8_OK_OR_NEQ;
		return 0;
	}

	return 1;
}

static void
s8tok_build_map(u8 bmap[32], sv8 delim_set)
{
	usz i;

	for (i = 0; i < 32; i++) {
		bmap[i] = 0;
	}
	for (i = 0; i < delim_set.len; i++) {
		u8 c;

		c = (u8)delim_set.data.cstr[i];
		bmap[c >> 3] |= (u8)(1U << (c & 7U));
	}
}

static usz
s8tok_scan_any(const c8 *scan, usz rem,
               const c8 *reject_cstr, const u8 bmap[32])
{
	usz pos;

	if (reject_cstr != (const c8 *)0) {
		pos = 0;
		while (pos < rem) {
			usz step;

			step = TSTD_STRNCSPN(scan + pos, rem - pos, reject_cstr);
			pos += step;
			if (pos >= rem) {
				return rem;
			}
			{
				u8 c;

				c = (u8)scan[pos];
				if ((bmap[c >> 3] & (u8)(1U << (c & 7U))) != 0) {
					return pos;
				}
			}
			pos++;
		}
		return rem;
	}

	pos = 0;
	while (pos < rem) {
		u8 c;

		c = (u8)scan[pos];
		if ((bmap[c >> 3] & (u8)(1U << (c & 7U))) != 0) {
			return pos;
		}
		pos++;
	}
	return rem;
}

static ErrorS8
s8tok_init(S8Tok *out, s8 buffer)
{
	return s8tok_init_sv8(out, buffer.view);
}

static ErrorS8
s8tok_init_sv8(S8Tok *out, sv8 buffer)
{
	if (out == (S8Tok *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buffer.len > 0 && buffer.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_BUFFER_STRING_IS_NULL;
	}
	out->source = buffer;
	out->initialized = 1;
	out->trailing_delim = 1;
	return s8tok_reset(out);
}

static ErrorS8
s8tok_init_cstr(S8Tok *out, cstr str, usz maxlen)
{
	sv8 v;

	if (out == (S8Tok *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (str == (cstr)0) {
		return S8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&v, str, (maxlen == (usz)-1) ? TSTD_STRLEN(str) : TSTD_STRNLEN(str, maxlen));
	return s8tok_init_sv8(out, v);
}

static ErrorS8
s8tok_reset(S8Tok *state)
{
	if (state == (S8Tok *)0) {
		return S8_ERROR_PARAMETER_DESTINATION_IS_NULL;
	}
	if (!state->initialized) {
		return S8_ERROR_S8TOK_NOT_INITIALIZED;
	}
	state->cursor = 0;
	state->current.data.cstr = (cstr)0;
	state->current.len = 0;
	state->previous.data.cstr = (cstr)0;
	state->previous.len = 0;
	state->has_current = 0;
	state->has_prev = 0;
	state->done = 0;
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8tok_get_current(sv8 *out, const S8Tok *state)
{
	if (state == (const S8Tok *)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	if (!state->initialized) {
		return S8_ERROR_S8TOK_NOT_INITIALIZED;
	}
	if (!state->has_current) {
		return S8_ERROR_S8TOK_DIDNT_PARSE_YET;
	}
	if (out != (sv8 *)0) {
		*out = state->current;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8tok_get_previous(sv8 *out, const S8Tok *state)
{
	if (state == (const S8Tok *)0) {
		return S8_ERROR_PARAMETER_SOURCE_IS_NULL;
	}
	if (!state->initialized) {
		return S8_ERROR_S8TOK_NOT_INITIALIZED;
	}
	if (!state->has_current) {
		return S8_ERROR_S8TOK_DIDNT_PARSE_YET;
	}
	if (!state->has_prev) {
		return S8_ERROR_S8TOK_NO_PREVIOUS_STRING;
	}
	if (out != (sv8 *)0) {
		*out = state->previous;
	}
	return S8_OK_OR_NEQ;
}

static ErrorS8
s8tok_parse(sv8 *out, S8Tok *state, char delimiter)
{
	ErrorS8  err;
	const c8 *base;
	const c8 *hit;
	usz      rem;

	if (!s8tok_begin_step(out, state, &err)) {
		return err;
	}

	base = state->source.data.cstr + state->cursor;
	rem = state->source.len - state->cursor;
	hit = TSTD_STRNCHR(base, delimiter, rem);

	if (hit != (const c8 *)0) {
		return s8tok_commit(out, state, base, (usz)(hit - base), 1);
	}
	return s8tok_commit(out, state, base, rem, 0);
}

static ErrorS8
s8tok_parse_sv8(sv8 *out, S8Tok *state, sv8 delim)
{
	ErrorS8 err;
	usz     idx;
	usz     start;

	if (delim.len > 0 && delim.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (delim.len == 0) {
		return S8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	if (!s8tok_begin_step(out, state, &err)) {
		return err;
	}

	start = state->cursor;
	idx = 0;
	err = (ErrorS8)sv8_find(&idx, state->source, delim, start);
	if (err == S8_CMP_GT_OR_ISEQ) {
		return s8tok_commit(out, state,
		                    state->source.data.cstr + start,
		                    idx - start, delim.len);
	}
	return s8tok_commit(out, state,
	                    state->source.data.cstr + start,
	                    state->source.len - start, 0);
}

static ErrorS8
s8tok_parse_cstr(sv8 *out, S8Tok *state, cstr delim, usz delim_len)
{
	sv8 dv;

	if (delim == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	sv8_init(&dv, delim,
	         (delim_len == (usz)-1) ? TSTD_STRLEN(delim) : TSTD_STRNLEN(delim, delim_len));
	return s8tok_parse_sv8(out, state, dv);
}

static ErrorS8
s8tok_parse_any_sv8(sv8 *out, S8Tok *state, sv8 delim)
{
	ErrorS8  err;
	const c8 *base;
	const c8 *reject_ptr;
	c8       reject_buf[64];
	u8       bmap[32];
	usz      rem;
	usz      tok_len;

	if (delim.len > 0 && delim.data.cstr == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (delim.len == 0) {
		return S8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	if (!s8tok_begin_step(out, state, &err)) {
		return err;
	}

	s8tok_build_map(bmap, delim);

	reject_ptr = (const c8 *)0;
	if (delim.len < sizeof(reject_buf)) {
		usz i;
		int has_nul;

		has_nul = 0;
		for (i = 0; i < delim.len; i++) {
			if (delim.data.cstr[i] == '\0') {
				has_nul = 1;
				break;
			}
			reject_buf[i] = delim.data.cstr[i];
		}
		if (!has_nul) {
			reject_buf[delim.len] = '\0';
			reject_ptr = reject_buf;
		}
	}

	base = state->source.data.cstr + state->cursor;
	rem = state->source.len - state->cursor;
	tok_len = s8tok_scan_any(base, rem, reject_ptr, bmap);

	if (tok_len < rem) {
		return s8tok_commit(out, state, base, tok_len, 1);
	}
	return s8tok_commit(out, state, base, rem, 0);
}

static ErrorS8
s8tok_parse_any_cstr(sv8 *out, S8Tok *state, cstr delim, usz delim_len)
{
	sv8 dv;

	if (delim == (cstr)0) {
		return S8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	sv8_init(&dv, delim,
	         (delim_len == (usz)-1) ? TSTD_STRLEN(delim) : TSTD_STRNLEN(delim, delim_len));
	return s8tok_parse_any_sv8(out, state, dv);
}

/*********************************************\
* S8 Prototypes: Search - C Strings (Wrapper) *
\*********************************************/
static ErrorS8
s8_substr_cstr(s8 *out, cstr str, usz cursor, usz sublen)
{
	sv8     sub;
	ErrorS8 err;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = (ErrorS8)sv8_substr_cstr(&sub, str, cursor, sublen);
	if (err != S8_OK_OR_NEQ) {
		return err;
	}
	return s8_set_sv8(out, sub);
}

static ErrorS8
s8_find_cstr(usz *out_idx, s8 haystack, cstr needle, usz start_cursor)
{
	return (ErrorS8)sv8_find_cstr(out_idx, haystack.view, needle,
	                              start_cursor);
}

static ErrorS8
s8_rfind_cstr(usz *out_idx, s8 haystack, cstr needle, usz end_cursor)
{
	return (ErrorS8)sv8_rfind_cstr(out_idx, haystack.view, needle,
	                               end_cursor);
}

static ErrorS8
s8_contain_cstr(s8 haystack, cstr needle)
{
	return (ErrorS8)sv8_contain_cstr(haystack.view, needle);
}

static ErrorS8
s8_starts_with_cstr(s8 haystack, cstr prefix)
{
	return (ErrorS8)sv8_starts_with_cstr(haystack.view, prefix);
}

static ErrorS8
s8_ends_with_cstr(s8 haystack, cstr suffix)
{
	return (ErrorS8)sv8_ends_with_cstr(haystack.view, suffix);
}

/***********************************************\
* S8 Prototypes: Search - String View (Wrapper) *
\***********************************************/
static ErrorS8
s8_substr(s8 *out, sv8 str, usz cursor, usz sublen)
{
	sv8     sub;
	ErrorS8 err;

	if (out == (s8 *)0) {
		return S8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	err = (ErrorS8)sv8_substr(&sub, str, cursor, sublen);
	if (err != S8_OK_OR_NEQ) {
		return err;
	}
	return s8_set_sv8(out, sub);
}

static ErrorS8
s8_contain(s8 haystack, sv8 needle)
{
	return (ErrorS8)sv8_contain(haystack.view, needle);
}

static ErrorS8
s8_find(usz *out_idx, s8 haystack, sv8 needle, usz start_cursor)
{
	return (ErrorS8)sv8_find(out_idx, haystack.view, needle, start_cursor);
}

static ErrorS8
s8_rfind(usz *out_idx, s8 haystack, sv8 needle, usz end_cursor)
{
	return (ErrorS8)sv8_rfind(out_idx, haystack.view, needle, end_cursor);
}

static ErrorS8
s8_starts_with(s8 haystack, sv8 prefix)
{
	return (ErrorS8)sv8_starts_with(haystack.view, prefix);
}

static ErrorS8
s8_ends_with(s8 haystack, sv8 suffix)
{
	return (ErrorS8)sv8_ends_with(haystack.view, suffix);
}

/**********************************************\
* SV8 Prototypes: Search - C Strings (Wrapper) *
\**********************************************/
static ErrorS8
sv8_substr_s8(sv8 *out, s8 str, usz cursor, usz sublen)
{
	return (ErrorS8)sv8_substr(out, str.view, cursor, sublen);
}

static ErrorS8
sv8_find_s8(usz *out_idx, sv8 haystack, s8 needle, usz start_cursor)
{
	return (ErrorS8)sv8_find(out_idx, haystack, needle.view, start_cursor);
}

static ErrorS8
sv8_rfind_s8(usz *out_idx, sv8 haystack, s8 needle, usz end_cursor)
{
	return (ErrorS8)sv8_rfind(out_idx, haystack, needle.view, end_cursor);
}

static ErrorS8
sv8_contain_s8(sv8 haystack, s8 needle)
{
	return (ErrorS8)sv8_contain(haystack, needle.view);
}

static ErrorS8
sv8_starts_with_s8(sv8 haystack, s8 prefix)
{
	return (ErrorS8)sv8_starts_with(haystack, prefix.view);
}

static ErrorS8
sv8_ends_with_s8(sv8 haystack, s8 suffix)
{
	return (ErrorS8)sv8_ends_with(haystack, suffix.view);
}

/*********************************************************\
* S8 Prototypes: Loc Manipulation - String View (Wrapper) *
\*********************************************************/
static ErrorSV8
s8_split(s8 *out, usz *out_len, sv8 src, char delimiter)
{
	const c8 *scan;
	usz      rem;
	usz      count;
	usz      cap;
	ErrorS8  err;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out == (s8 *)0) {
		return sv8_split((sv8 *)0, out_len, src, delimiter);
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	scan = src.data.cstr;
	rem = src.len;
	count = 0;

	while (count + 1 < cap) {
		const c8 *hit;
		usz      tok_len;
		sv8      tok;

		hit = TSTD_STRNCHR(scan, delimiter, rem);
		if (hit == (const c8 *)0) {
			break;
		}
		tok_len = (usz)(hit - scan);
		sv8_init(&tok, scan, tok_len);
		err = s8_set_sv8(&out[count], tok);
		if (err != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)err;
		}
		count++;
		scan = hit + 1;
		rem -= tok_len + 1;
	}

	{
		sv8 tail_tok;

		sv8_init(&tail_tok, scan, rem);
		err = s8_set_sv8(&out[count], tail_tok);
		if (err != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)err;
		}
		count++;
	}

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
s8_split_sv8(s8 *out, usz *out_len, sv8 src, sv8 delimiter)
{
	usz      cursor;
	usz      count;
	usz      cap;
	usz      idx;
	ErrorSV8 ferr;
	ErrorS8  serr;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out == (s8 *)0) {
		return sv8_split_sv8((sv8 *)0, out_len, src, delimiter);
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (delimiter.len > 0 && delimiter.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (delimiter.len == 0) {
		return SV8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO;
	}
	if (src.len == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	cursor = 0;
	count = 0;
	while (count + 1 < cap && cursor <= src.len) {
		sv8 tok;

		ferr = sv8_find(&idx, src, delimiter, cursor);
		if (ferr != SV8_CMP_GT_OR_ISEQ) {
			break;
		}
		sv8_init(&tok, src.data.cstr + cursor, idx - cursor);
		serr = s8_set_sv8(&out[count], tok);
		if (serr != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)serr;
		}
		count++;
		cursor = idx + delimiter.len;
	}

	{
		sv8 tail_tok;

		sv8_init(&tail_tok, src.data.cstr + cursor, src.len - cursor);
		serr = s8_set_sv8(&out[count], tail_tok);
		if (serr != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)serr;
		}
		count++;
	}

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
s8_split_s8(s8 *out, usz *out_len, sv8 src, s8 delimiter)
{
	return s8_split_sv8(out, out_len, src, delimiter.view);
}

static ErrorSV8
s8_split_cstr(s8 *out, usz *out_len, sv8 src, cstr delimiter)
{
	sv8 dv;

	if (delimiter == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&dv, delimiter, TSTD_STRLEN(delimiter));
	return s8_split_sv8(out, out_len, src, dv);
}

static ErrorSV8
s8_split_any_sv8(s8 *out, usz *out_len, sv8 src, sv8 delimiter)
{
	const c8 *scan;
	const c8 *reject_ptr;
	c8       reject_buf[64];
	u8       bmap[32];
	usz      rem;
	usz      count;
	usz      cap;
	ErrorS8  serr;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (out == (s8 *)0) {
		return sv8_split_any((sv8 *)0, out_len, src, delimiter);
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (delimiter.len > 0 && delimiter.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (delimiter.len == 0) {
		return SV8_ERROR_PARAMETER_STRING_LENGTH_WAS_ZERO;
	}
	if (src.len == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	s8tok_build_map(bmap, delimiter);
	reject_ptr = (const c8 *)0;
	if (delimiter.len < sizeof(reject_buf)) {
		usz i;
		int has_nul;

		has_nul = 0;
		for (i = 0; i < delimiter.len; i++) {
			if (delimiter.data.cstr[i] == '\0') {
				has_nul = 1;
				break;
			}
			reject_buf[i] = delimiter.data.cstr[i];
		}
		if (!has_nul) {
			reject_buf[delimiter.len] = '\0';
			reject_ptr = reject_buf;
		}
	}

	scan = src.data.cstr;
	rem = src.len;
	count = 0;

	while (count + 1 < cap && rem > 0) {
		usz tok_len;
		sv8 tok;

		tok_len = s8tok_scan_any(scan, rem, reject_ptr, bmap);
		if (tok_len >= rem) {
			break;
		}
		sv8_init(&tok, scan, tok_len);
		serr = s8_set_sv8(&out[count], tok);
		if (serr != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)serr;
		}
		count++;
		scan += tok_len + 1;
		rem -= tok_len + 1;
	}

	{
		sv8 tail_tok;

		sv8_init(&tail_tok, scan, rem);
		serr = s8_set_sv8(&out[count], tail_tok);
		if (serr != S8_OK_OR_NEQ) {
			*out_len = count;
			return (ErrorSV8)serr;
		}
		count++;
	}

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
s8_split_any(s8 *out, usz *out_len, sv8 src, s8 delimiter)
{
	return s8_split_any_sv8(out, out_len, src, delimiter.view);
}

static ErrorSV8
s8_split_any_cstr(s8 *out, usz *out_len, sv8 src, cstr delimiter)
{
	sv8 dv;

	if (delimiter == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&dv, delimiter, TSTD_STRLEN(delimiter));
	return s8_split_any_sv8(out, out_len, src, dv);
}

#endif /* INCLUDE_S8_S8_EXTRA_H */
