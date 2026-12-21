#ifndef INCLUDE_S8_SV8_EXTRA_H
#define INCLUDE_S8_SV8_EXTRA_H

#include "sv8.h"

/************************************************************************\
* For The Data Structures:     Goto Line N/A
* For The Function Prototypes: Goto Line 221
* 
* [DEPENDENCIES]
* sv8.h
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
* [NEW]
* This is the extra file! This will contain more functionality that isn't
* needed for every program but really nice to use if you need more string
* manipulation. This module focuses on the immutable aspects This is things
* like trim, find, rfind, and more!
*
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- [Inherited] #define TSTD_MEMCMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMEQ(s1, s2, len)
*	- [Inherited] #define TSTD_MEMICMP(s1, s2, len)
*	- [Inherited] #define TSTD_MEMIEQ(s1, s2, len)
*	- [   NEW   ] #define TAST_MEMRCHR(src, val, len)
*
* STRING DEFINES:
*	- [Inherited] #define TSTD_STRLEN(str)
*	- [Inherited] #define TSTD_STRNLEN(str, maxlen)
*	- [   New   ] #define TSTD_STRNCHR(str, maxlen)
*	- [   New   ] #define TSTD_STRNCSPN(str, maxlen, reject)
*
* TYPE VALIDATION DEFINES:
*   - [Inherited] #define TSTD_SAFE_IS_BINARY(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_OCTAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_INTEGER(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_HEXADECIMAL(dst, maxlen)
*   - [Inherited] #define TSTD_SAFE_IS_FLOATING_POINT(dst, maxlen)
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

/************************************\
* SV8 Prototypes: Search - C Strings *
\************************************/
static ErrorSV8
sv8_substr_cstr(sv8 *out, cstr str, usz cursor, usz sublen);

static ErrorSV8
sv8_find_cstr(usz *out_idx, sv8 haystack, cstr needle, usz start_cursor);

static ErrorSV8
sv8_rfind_cstr(usz *out_idx, sv8 haystack, cstr needle, usz end_cursor);

static ErrorSV8
sv8_contain_cstr(sv8 haystack, cstr needle);

static ErrorSV8
sv8_starts_with_cstr(sv8 haystack, cstr prefix);

static ErrorSV8
sv8_ends_with_cstr(sv8 haystack, cstr suffix);

/**************************************\
* SV8 Prototypes: Search - String View *
\**************************************/
static ErrorSV8
sv8_substr(sv8 *out, sv8 str, usz cursor, usz sublen);

static ErrorSV8
sv8_contain(sv8 haystack, sv8 needle);

static ErrorSV8
sv8_find(usz *out_idx, sv8 haystack, sv8 needle, usz start_cursor);

static ErrorSV8
sv8_rfind(usz *out_idx, sv8 haystack, sv8 needle, usz end_cursor);

static ErrorSV8
sv8_starts_with(sv8 haystack, sv8 prefix);

static ErrorSV8
sv8_ends_with(sv8 haystack, sv8 suffix);

/************************************************\
* SV8 Prototypes: Loc Manipulation - String View *
\************************************************/
static ErrorSV8
sv8_split(sv8 *out, usz *out_len, sv8 src, char delimiter);

static ErrorSV8
sv8_split_sv8(sv8 *out, usz *out_len, sv8 src, sv8 delimiter);

static ErrorSV8
sv8_split_cstr(sv8 *out, usz *out_len, sv8 src, cstr delimiter);

static ErrorSV8
sv8_split_any(sv8 *out, usz *out_len, sv8 src, sv8 delimiter);

static ErrorSV8
sv8_split_any_cstr(sv8 *out, usz *out_len, sv8 src, cstr delimiter);

static ErrorSV8
sv8_trim(sv8 *out, sv8 src);

static ErrorSV8
sv8_trim_left(sv8 *out, sv8 src);

static ErrorSV8
sv8_trim_right(sv8 *out, sv8 src);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef TSTD_MEMRCHR
	#define TSTD_MEMRCHR(src, val, len) __s8_scalar_mrchr(src, val, len)

	static void*
	__s8_scalar_mrchr(const void *src, int val, usz len)
	{
		const u8  *p;
		u8        b;
		usz       mask;
		usz       ones;
		usz       highs;
		const usz *w;

		p = (const u8 *)src + len;
		b = (u8)val;

		while (((usz)p & (sizeof(usz) - 1)) != 0 && len > 0) {
			p--;
			len--;
			if (*p == b) {
				return (void *)p;
			}
		}

		if (len >= sizeof(usz)) {
			ones = (usz)-1 / 255U;
			highs = ones << 7;
			mask = (usz)b * ones;
			w = (const usz *)p;

			while (len >= sizeof(usz)) {
				usz x;

				w--;
				x = *w ^ mask;
				if (((x - ones) & ~x & highs) != 0) {
					w++;
					break;
				}
				len -= sizeof(usz);
			}
			p = (const u8 *)w;
		}

		while (len > 0) {
			p--;
			len--;
			if (*p == b) {
				return (void *)p;
			}
		}

		return (void *)0;
	}
#endif /* TSTD_MEMRCHR */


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

#ifndef TSTD_STRNCSPN
	#define TSTD_STRNCSPN(dst, maxlen, reject) __s8_scalar_sncspn(dst, maxlen, reject)

	static usz
	__s8_scalar_sncspn(cstr str, usz max_len, cstr reject)
	{
		const u8 *s;
		const u8 *r;
		u8       bmap[32];
		usz      i;

		s = (const u8 *)str;
		if (max_len == 0 || s[0] == 0) {
			return 0;
		}

		for (i = 0; i < 32; i++) {
			bmap[i] = 0;
		}

		/* Byte 0 ('\0') is always a stop condition */
		bmap[0] = 1;

		r = (const u8 *)reject;
		while (*r != 0) {
			u8 c;

			c = *r;
			bmap[c >> 3] |= (u8)(1U << (c & 7U));
			r++;
		}

		i = 0;
		while (i < max_len) {
			u8 c;

			c = s[i];
			if ((bmap[c >> 3] & (u8)(1U << (c & 7U))) != 0) {
				return i;
			}
			i++;
		}

		return max_len;
	}
#endif /* TSTD_STRNCSPN */

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/************************************\
* SV8 Prototypes: Search - C Strings *
\************************************/
static ErrorSV8
sv8_substr_cstr(sv8 *out, cstr str, usz cursor, usz sublen)
{
	usz sl;
	sv8 full;

	if (out == (sv8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (str == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	/* Bound scan to cursor + sublen (with overflow guard) */
	if (sublen > ((usz)-1 - cursor)) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	sl = TSTD_STRNLEN(str, cursor + sublen);
	sv8_init(&full, str, sl);
	return sv8_substr(out, full, cursor, sublen);
}

static ErrorSV8
sv8_contain_cstr(sv8 haystack, cstr needle)
{
	sv8 nv;

	if (needle == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&nv, needle, TSTD_STRLEN(needle));
	return sv8_contain(haystack, nv);
}

static ErrorSV8
sv8_find_cstr(usz *out_idx, sv8 haystack, cstr needle, usz start_cursor)
{
	sv8 nv;

	if (needle == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&nv, needle, TSTD_STRLEN(needle));
	return sv8_find(out_idx, haystack, nv, start_cursor);
}

static ErrorSV8
sv8_rfind_cstr(usz *out_idx, sv8 haystack, cstr needle, usz end_cursor)
{
	sv8 nv;

	if (needle == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&nv, needle, TSTD_STRLEN(needle));
	return sv8_rfind(out_idx, haystack, nv, end_cursor);
}

static ErrorSV8
sv8_starts_with_cstr(sv8 haystack, cstr prefix)
{
	sv8 pv;

	if (prefix == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&pv, prefix, TSTD_STRLEN(prefix));
	return sv8_starts_with(haystack, pv);
}

static ErrorSV8
sv8_ends_with_cstr(sv8 haystack, cstr suffix)
{
	sv8 sv;

	if (suffix == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&sv, suffix, TSTD_STRLEN(suffix));
	return sv8_ends_with(haystack, sv);
}

/**************************************\
* SV8 Prototypes: Search - String View *
\**************************************/
static ErrorSV8
sv8_substr(sv8 *out, sv8 str, usz cursor, usz sublen)
{
	if (out == (sv8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (str.len > 0 && str.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (cursor > str.len || sublen > (str.len - cursor)) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}
	out->data.cstr = str.data.cstr + cursor;
	out->len = sublen;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_find(usz *out_idx, sv8 haystack, sv8 needle, usz start_cursor)
{
	const c8 *base;
	const c8 *scan;
	usz      rem;
	c8       first;

	if (out_idx == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (haystack.len > 0 && haystack.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (needle.len > 0 && needle.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (start_cursor > haystack.len) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}

	*out_idx = 0;
	if (needle.len == 0) {
		*out_idx = start_cursor;
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (needle.len > (haystack.len - start_cursor)) {
		return SV8_OK_OR_NEQ;
	}

	base = haystack.data.cstr;
	scan = base + start_cursor;
	rem = haystack.len - start_cursor;

	if (needle.len == 1) {
		const c8 *hit;

		hit = TSTD_STRNCHR(scan, needle.data.cstr[0], rem);
		if (hit != (const c8 *)0) {
			*out_idx = (usz)(hit - base);
			return SV8_CMP_GT_OR_ISEQ;
		}
		return SV8_OK_OR_NEQ;
	}

	first = needle.data.cstr[0];
	while (rem >= needle.len) {
		const c8 *hit;
		usz      step;

		hit = TSTD_STRNCHR(scan, first, rem - needle.len + 1);
		if (hit == (const c8 *)0) {
			return SV8_OK_OR_NEQ;
		}
		if (TSTD_MEMEQ(hit + 1, needle.data.cstr + 1, needle.len - 1)) {
			*out_idx = (usz)(hit - base);
			return SV8_CMP_GT_OR_ISEQ;
		}
		step = (usz)(hit - scan) + 1;
		scan += step;
		rem -= step;
	}

	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_rfind(usz *out_idx, sv8 haystack, sv8 needle, usz end_cursor)
{
	const c8 *base;
	const c8 *hit;
	usz      max_start;
	usz      pos;
	c8       first;

	if (out_idx == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (haystack.len > 0 && haystack.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (needle.len > 0 && needle.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (end_cursor != (usz)-1 && end_cursor > haystack.len) {
		return SV8_ERROR_PARAMETER_SOURCE_LENGTH_IS_INSUFFICIENT;
	}

	*out_idx = 0;
	if (needle.len == 0) {
		*out_idx = (end_cursor == (usz)-1) ? haystack.len : end_cursor;
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (needle.len > haystack.len) {
		return SV8_OK_OR_NEQ;
	}

	max_start = haystack.len - needle.len;
	if (end_cursor != (usz)-1 && end_cursor < max_start) {
		max_start = end_cursor;
	}

	base = haystack.data.cstr;
	first = needle.data.cstr[0];

	if (needle.len == 1) {
		hit = (const c8 *)TSTD_MEMRCHR(base, first, max_start + 1);
		if (hit != (const c8 *)0) {
			*out_idx = (usz)(hit - base);
			return SV8_CMP_GT_OR_ISEQ;
		}
		return SV8_OK_OR_NEQ;
	}

	pos = max_start + 1;
	while (pos > 0) {
		hit = (const c8 *)TSTD_MEMRCHR(base, first, pos);
		if (hit == (const c8 *)0) {
			return SV8_OK_OR_NEQ;
		}
		pos = (usz)(hit - base);
		if (TSTD_MEMEQ(hit + 1, needle.data.cstr + 1, needle.len - 1)) {
			*out_idx = pos;
			return SV8_CMP_GT_OR_ISEQ;
		}
	}

	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_contain(sv8 haystack, sv8 needle)
{
	usz idx;

	idx = 0;
	return sv8_find(&idx, haystack, needle, 0);
}

static ErrorSV8
sv8_starts_with(sv8 haystack, sv8 prefix)
{
	if (haystack.len > 0 && haystack.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (prefix.len > 0 && prefix.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (prefix.len == 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (prefix.len > haystack.len) {
		return SV8_OK_OR_NEQ;
	}
	return TSTD_MEMEQ(haystack.data.cstr, prefix.data.cstr, prefix.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_ends_with(sv8 haystack, sv8 suffix)
{
	usz offset;

	if (haystack.len > 0 && haystack.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (suffix.len > 0 && suffix.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (suffix.len == 0) {
		return SV8_CMP_GT_OR_ISEQ;
	}
	if (suffix.len > haystack.len) {
		return SV8_OK_OR_NEQ;
	}
	offset = haystack.len - suffix.len;
	return TSTD_MEMEQ(haystack.data.cstr + offset, suffix.data.cstr, suffix.len)
	       ? SV8_CMP_GT_OR_ISEQ : SV8_OK_OR_NEQ;
}

/************************************************\
* SV8 Prototypes: Loc Manipulation - String View *
\************************************************/
static ErrorSV8
sv8_trim(sv8 *out, sv8 src)
{
	ErrorSV8 err;
	sv8     tmp;

	err = sv8_trim_left(&tmp, src);
	if (err != SV8_OK_OR_NEQ) {
		return err;
	}
	return sv8_trim_right(out, tmp);
}

static ErrorSV8
sv8_trim_left(sv8 *out, sv8 src)
{
	usz start;

	if (out == (sv8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0 && src.len > 0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	start = 0;
	while (start < src.len && c8_is_whitespace(src.data.cstr[start])) {
		start++;
	}
	out->data.cstr = src.data.cstr + start;
	out->len = src.len - start;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_trim_right(sv8 *out, sv8 src)
{
	usz end;

	if (out == (sv8 *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.data.cstr == (cstr)0 && src.len > 0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	end = src.len;
	while (end > 0 && c8_is_whitespace(src.data.cstr[end - 1])) {
		end--;
	}
	out->data.cstr = src.data.cstr;
	out->len = end;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_split(sv8 *out, usz *out_len, sv8 src, char delimiter)
{
	const c8 *base;
	const c8 *scan;
	usz      rem;
	usz      count;
	usz      cap;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (src.len > 0 && src.data.cstr == (cstr)0) {
		return SV8_ERROR_PARAMETER_SOURCE_STRING_IS_NULL;
	}
	if (src.len == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	base = src.data.cstr;
	scan = base;
	rem = src.len;

	/* 1. Query State: count total tokens without writing */
	if (out == (sv8 *)0) {
		count = 1;
		while (rem > 0) {
			const c8 *hit;
			usz      step;

			hit = TSTD_STRNCHR(scan, delimiter, rem);
			if (hit == (const c8 *)0) {
				break;
			}
			count++;
			step = (usz)(hit - scan) + 1;
			scan += step;
			rem -= step;
		}
		*out_len = count;
		return SV8_OK_OR_NEQ;
	}

	/* 2. Fill State: populate up to *out_len tokens */
	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	count = 0;
	while (count + 1 < cap) {
		const c8 *hit;
		usz      tok_len;

		hit = TSTD_STRNCHR(scan, delimiter, rem);
		if (hit == (const c8 *)0) {
			break;
		}
		tok_len = (usz)(hit - scan);
		out[count].data.cstr = scan;
		out[count].len = tok_len;
		count++;

		scan = hit + 1;
		rem -= tok_len + 1;
	}

	/* Final slot captures remaining slice (or the only token if no delimiter) */
	out[count].data.cstr = scan;
	out[count].len = rem;
	count++;

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_split_sv8(sv8 *out, usz *out_len, sv8 src, sv8 delimiter)
{
	usz     cursor;
	usz     count;
	usz     cap;
	usz     idx;
	ErrorSV8 err;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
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

	cursor = 0;

	/* 1. Query State: count total tokens without writing */
	if (out == (sv8 *)0) {
		count = 1;
		while (cursor <= src.len) {
			err = sv8_find(&idx, src, delimiter, cursor);
			if (err != SV8_CMP_GT_OR_ISEQ) {
				break;
			}
			count++;
			cursor = idx + delimiter.len;
		}
		*out_len = count;
		return SV8_OK_OR_NEQ;
	}

	/* 2. Fill State: populate up to *out_len tokens */
	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	count = 0;
	while (count + 1 < cap && cursor <= src.len) {
		err = sv8_find(&idx, src, delimiter, cursor);
		if (err != SV8_CMP_GT_OR_ISEQ) {
			break;
		}
		out[count].data.cstr = src.data.cstr + cursor;
		out[count].len = idx - cursor;
		count++;
		cursor = idx + delimiter.len;
	}

	/* Final slot captures remaining slice */
	out[count].data.cstr = src.data.cstr + cursor;
	out[count].len = src.len - cursor;
	count++;

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_split_cstr(sv8 *out, usz *out_len, sv8 src, cstr delimiter)
{
	sv8 dv;

	if (delimiter == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&dv, delimiter, TSTD_STRLEN(delimiter));
	return sv8_split_sv8(out, out_len, src, dv);
}

static void
sv8_split_build_map(u8 bmap[32], sv8 delim_set)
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
sv8_split_scan_any(const c8 *scan, usz rem,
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
			/* Check whether sncspn stopped on a real delimiter or an embedded '\0' */
			{
				u8 c;

				c = (u8)scan[pos];
				if ((bmap[c >> 3] & (u8)(1U << (c & 7U))) != 0) {
					return pos;
				}
			}
			/* Embedded '\0' not in delimiter set: skip and continue */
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

static ErrorSV8
sv8_split_any(sv8 *out, usz *out_len, sv8 src, sv8 delimiter)
{
	const c8 *scan;
	const c8 *reject_ptr;
	c8       reject_buf[64];
	u8       bmap[32];
	usz      rem;
	usz      count;
	usz      cap;

	if (out_len == (usz *)0) {
		return SV8_ERROR_PARAMETER_OUT_IS_NULL;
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

	sv8_split_build_map(bmap, delimiter);

	/* Prepare NUL-terminated reject buffer for sncspn when < 64 bytes and no '\0' */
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

	/* 1. Query State: count total tokens without writing */
	if (out == (sv8 *)0) {
		count = 1;
		while (rem > 0) {
			usz tok_len;

			tok_len = sv8_split_scan_any(scan, rem,
			                             reject_ptr, bmap);
			if (tok_len >= rem) {
				break;
			}
			count++;
			scan += tok_len + 1;
			rem -= tok_len + 1;
		}
		*out_len = count;
		return SV8_OK_OR_NEQ;
	}

	/* 2. Fill State: populate up to *out_len tokens */
	cap = *out_len;
	if (cap == 0) {
		*out_len = 0;
		return SV8_OK_OR_NEQ;
	}

	count = 0;
	while (count + 1 < cap && rem > 0) {
		usz tok_len;

		tok_len = sv8_split_scan_any(scan, rem, reject_ptr, bmap);
		if (tok_len >= rem) {
			break;
		}
		out[count].data.cstr = scan;
		out[count].len = tok_len;
		count++;

		scan += tok_len + 1;
		rem -= tok_len + 1;
	}

	/* Final slot captures remaining slice */
	out[count].data.cstr = scan;
	out[count].len = rem;
	count++;

	*out_len = count;
	return SV8_OK_OR_NEQ;
}

static ErrorSV8
sv8_split_any_cstr(sv8 *out, usz *out_len, sv8 src, cstr delimiter)
{
	sv8 dv;

	if (delimiter == (cstr)0) {
		return SV8_ERROR_PARAMETER_STRING_IS_NULL;
	}
	sv8_init(&dv, delimiter, TSTD_STRLEN(delimiter));
	return sv8_split_any(out, out_len, src, dv);
}

#endif /* INCLUDE_SV8_SV8_EXTRA_H */

