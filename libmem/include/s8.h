#ifndef INCLUDE_S8_H
#define INCLUDE_S8_H

#include "s8/s8.h"
#include "alloc.h"

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 205
*
* [Dependencies] (Must have at least one)
* s8/s8.h                    String (Ascii)
*     - s8/sv8.h             String Viewer (Ascii)
* alloc.h                    Unified Allocator
*     - alloc/LAlloc.h       Linear Allocator
*     - alloc/SAlloc.h       Stack Allocator
*     - alloc/PAlloc.h       Pool Allocator
*     - alloc/FAlloc.h       Free-List Allocator
*     - alloc/BAlloc.h       Buddy Allocator
*     - alloc/VAlloc.h       Virtual Allocator (OS Layer)
*
* Alloc is a unified allocator for all the allocators within the alloc
* directory. This makes it very easy to just slap in an allocator and use
* it. It is something that still manages memory, but it manages the memory
* structures (LAlloc, SAlloc, PAlloc, FAlloc, BAlloc with VAlloc support)
* while those individual allocators help with memory management.
*
* This file has these designs in mind:
*    - Alloc usage should not be complex to use.
*    - Alloc should be completely standalone with no external dependencies
*    - Alloc setup should allow CPU features through defines.
*          - The default is scalar if no defines is present
*
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- #define TSTD_MEMCPY(dst, src, len)
*	- #define TSTD_MEMSET(dst, val, len)
*	- #define TSTD_MEMZERO(dst, len)
*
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

#define S8ALLOC_ERRCODE(X)                                       \
X(S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL)                           \
X(S8ALLOC_ERROR_PARAMETER_STRING_IS_NULL)                        \
X(S8ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED)             \
X(S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO)                        \
X(S8ALLOC_ERROR_OUT_OF_MEMORY)                                   \
X(S8ALLOC_ERROR_ALLOCATOR_FAILURE)                               \
X(S8ALLOC_ERROR_LAST)

#define S8ALLOC_ENUM_ITEM(name) name,
#define S8ALLOC_STRING_CASE(name) case name: return #name;

#define S8ALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                               \
	S8ALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	S8ALLOC_OK_OR_NEQ = 0,                                        \
	S8ALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(S8ALLOC_ENUM_ITEM)                                      \
	S8ALLOC_ERROR_COUNT                                           \
} EnumName;                                                           \
static const char *FunctionName(EnumName code)                        \
{                                                                     \
	switch (code) {                                               \
		case S8ALLOC_OK_OR_NEQ: return "No Error";            \
		Items(S8ALLOC_STRING_CASE)                            \
		case S8ALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                      \
	}                                                             \
}
S8ALLOC_CREATE_ERROR_CODES(ErrorS8Alloc, s8allocerr_tos, S8ALLOC_ERRCODE)

/****************************************\
* String + Allocator Bridge Prototypes   *
\****************************************/
static ErrorS8Alloc
s8_alloc(s8 *out, Allocator a, usz cap);

static ErrorS8Alloc
s8_free(s8 *s, Allocator a);

static ErrorS8Alloc
s8_grow(s8 *s, Allocator a, usz min_cap);

static ErrorS8Alloc
s8_dup_sv8(s8 *out, Allocator a, sv8 src);

static ErrorS8Alloc
s8_dup_cstr(s8 *out, Allocator a, const char *cstr);

static ErrorS8Alloc
s8_to_cstr_alloc(char **out, Allocator a, sv8 src);

static ErrorS8Alloc
s8_append_sv8_alloc(s8 *dst, Allocator a, sv8 suffix);

static ErrorS8Alloc
s8_append_c8_alloc(s8 *dst, Allocator a, c8 ch);

static ErrorS8Alloc
s8_join_alloc(s8 *out, Allocator a, const sv8 *parts, usz count, sv8 sep);

static ErrorS8Alloc
sv8_split_alloc(sv8 **out_parts, usz *out_count, Allocator a,
                sv8 src, sv8 delim);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
static ErrorS8Alloc
__s8alloc_map_err(ErrorAlloc e)
{
	if (e == ALLOC_OK_OR_NEQ) {
		return S8ALLOC_OK_OR_NEQ;
	}
	if (e == ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED) {
		return S8ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	if (e == ALLOC_ERROR_OUT_OF_MEMORY) {
		return S8ALLOC_ERROR_OUT_OF_MEMORY;
	}
	return S8ALLOC_ERROR_ALLOCATOR_FAILURE;
}

static ErrorS8Alloc
s8_alloc(s8 *out, Allocator a, usz cap)
{
	void       *buf;
	ErrorAlloc err;

	if (out == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	out->view.data.ptr = (void *)0;
	out->view.len = 0;
	out->maxlen = 0;

	if (cap == 0) {
		return S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
	}

	/* Allocate cap + 1 bytes so out->view.data.str[out->view.len] = '\0' is safe */
	buf = (void *)0;
	err = allocator_alloc(&buf, a, cap + 1, sizeof(usz));
	if (err != ALLOC_OK_OR_NEQ || buf == (void *)0) {
		return __s8alloc_map_err(err);
	}

	out->view.data.ptr = buf;
	out->view.len = 0;
	out->maxlen = cap;
	out->view.data.str[0] = '\0';
	return S8ALLOC_OK_OR_NEQ;
}

static ErrorS8Alloc
s8_free(s8 *s, Allocator a)
{
	ErrorAlloc err;

	if (s == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (s->view.data.ptr == (void *)0) {
		s->view.len = 0;
		s->maxlen = 0;
		return S8ALLOC_OK_OR_NEQ;
	}

	err = allocator_free(a, s->view.data.ptr);
	s->view.data.ptr = (void *)0;
	s->view.len = 0;
	s->maxlen = 0;
	return __s8alloc_map_err(err);
}

static ErrorS8Alloc
s8_grow(s8 *s, Allocator a, usz min_cap)
{
	usz        new_cap;
	void       *new_buf;
	ErrorAlloc err;

	if (s == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (min_cap == 0) {
		return S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
	}
	if (s->view.data.ptr != (void *)0 && s->maxlen >= min_cap) {
		return S8ALLOC_OK_OR_NEQ;
	}

	if (s->view.data.ptr == (void *)0 || s->maxlen == 0) {
		return s8_alloc(s, a, min_cap);
	}

	new_cap = s->maxlen * 2;
	if (new_cap < min_cap) {
		new_cap = min_cap;
	}

	new_buf = (void *)0;
	err = allocator_realloc(&new_buf, a, s->view.data.ptr,
	                        new_cap + 1, sizeof(usz));
	if (err != ALLOC_OK_OR_NEQ || new_buf == (void *)0) {
		return __s8alloc_map_err(err);
	}

	s->view.data.ptr = new_buf;
	s->maxlen = new_cap;
	s->view.data.str[s->view.len] = '\0';
	return S8ALLOC_OK_OR_NEQ;
}

static ErrorS8Alloc
s8_dup_sv8(s8 *out, Allocator a, sv8 src)
{
	usz          alloc_cap;
	ErrorS8Alloc err;

	if (out == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	alloc_cap = (src.len > 0) ? src.len : 1;
	err = s8_alloc(out, a, alloc_cap);
	if (err != S8ALLOC_OK_OR_NEQ) {
		return err;
	}

	if (src.len > 0 && src.data.cptr != (const void *)0) {
		TSTD_MEMCPY(out->view.data.ptr, src.data.cptr, src.len);
	}
	out->view.len = src.len;
	out->view.data.str[out->view.len] = '\0';
	return S8ALLOC_OK_OR_NEQ;
}

static ErrorS8Alloc
s8_dup_cstr(s8 *out, Allocator a, const char *cstr)
{
	usz len;
	sv8 view;

	if (out == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	len = 0;
	if (cstr != (const char *)0) {
		while (cstr[len] != '\0') {
			len++;
		}
	}
	view.data.cstr = cstr;
	view.len = len;
	return s8_dup_sv8(out, a, view);
}

static ErrorS8Alloc
s8_to_cstr_alloc(char **out, Allocator a, sv8 src)
{
	void       *buf;
	ErrorAlloc err;

	if (out == (char **)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (char *)0;

	buf = (void *)0;
	err = allocator_alloc(&buf, a, src.len + 1, 1);
	if (err != ALLOC_OK_OR_NEQ || buf == (void *)0) {
		return __s8alloc_map_err(err);
	}

	if (src.len > 0 && src.data.cptr != (const void *)0) {
		TSTD_MEMCPY(buf, src.data.cptr, src.len);
	}
	((char *)buf)[src.len] = '\0';
	*out = (char *)buf;
	return S8ALLOC_OK_OR_NEQ;
}

static ErrorS8Alloc
s8_append_sv8_alloc(s8 *dst, Allocator a, sv8 suffix)
{
	usz          needed;
	ErrorS8Alloc err;

	if (dst == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_STRING_IS_NULL;
	}
	if (suffix.len == 0) {
		return S8ALLOC_OK_OR_NEQ;
	}
	if (suffix.data.cptr == (const void *)0) {
		return S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
	}

	needed = dst->view.len + suffix.len;
	if (dst->view.data.ptr == (void *)0 || dst->maxlen < needed) {
		err = s8_grow(dst, a, needed);
		if (err != S8ALLOC_OK_OR_NEQ) {
			return err;
		}
	}

	TSTD_MEMCPY(dst->view.data.str + dst->view.len,
	            suffix.data.cptr, suffix.len);
	dst->view.len = needed;
	dst->view.data.str[dst->view.len] = '\0';
	return S8ALLOC_OK_OR_NEQ;
}

static ErrorS8Alloc
s8_append_c8_alloc(s8 *dst, Allocator a, c8 ch)
{
	sv8 one;

	one.data.cstr = (const char *)&ch;
	one.len = 1;
	return s8_append_sv8_alloc(dst, a, one);
}

static ErrorS8Alloc
s8_join_alloc(s8 *out, Allocator a, const sv8 *parts, usz count, sv8 sep)
{
	usz          total_len;
	usz          i;
	usz          pos;
	ErrorS8Alloc err;

	if (out == (s8 *)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	out->view.data.ptr = (void *)0;
	out->view.len = 0;
	out->maxlen = 0;

	if (count == 0 || parts == (const sv8 *)0) {
		return s8_alloc(out, a, 1);
	}

	total_len = 0;
	for (i = 0; i < count; i++) {
		total_len += parts[i].len;
		if (i + 1 < count) {
			total_len += sep.len;
		}
	}

	err = s8_alloc(out, a, (total_len > 0) ? total_len : 1);
	if (err != S8ALLOC_OK_OR_NEQ) {
		return err;
	}

	pos = 0;
	for (i = 0; i < count; i++) {
		if (parts[i].len > 0 && parts[i].data.cptr != (const void *)0) {
			TSTD_MEMCPY(out->view.data.str + pos,
			            parts[i].data.cptr, parts[i].len);
			pos += parts[i].len;
		}
		if (i + 1 < count && sep.len > 0 &&
		    sep.data.cptr != (const void *)0) {
			TSTD_MEMCPY(out->view.data.str + pos,
			            sep.data.cptr, sep.len);
			pos += sep.len;
		}
	}

	out->view.len = pos;
	out->view.data.str[pos] = '\0';
	return S8ALLOC_OK_OR_NEQ;
}

static usz
__s8alloc_find_sub(sv8 hay, usz start, sv8 needle)
{
	usz i;
	usz limit;

	if (needle.len == 0 || start + needle.len > hay.len) {
		return hay.len;
	}
	limit = hay.len - needle.len;
	for (i = start; i <= limit; i++) {
		usz j;

		j = 0;
		while (j < needle.len &&
		       hay.data.cstr[i + j] == needle.data.cstr[j]) {
			j++;
		}
		if (j == needle.len) {
			return i;
		}
	}
	return hay.len;
}

static ErrorS8Alloc
sv8_split_alloc(sv8 **out_parts, usz *out_count, Allocator a,
                sv8 src, sv8 delim)
{
	usz        count;
	usz        pos;
	void       *arr_buf;
	sv8        *arr;
	usz        idx;
	ErrorAlloc err;

	if (out_parts == (sv8 **)0 || out_count == (usz *)0) {
		return S8ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out_parts = (sv8 *)0;
	*out_count = 0;

	if (delim.len == 0 || delim.data.cptr == (const void *)0) {
		return S8ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
	}

	/* Pass 1: count exact number of split segments */
	count = 1;
	pos = 0;
	while (pos <= src.len) {
		usz found;

		found = __s8alloc_find_sub(src, pos, delim);
		if (found == src.len) {
			break;
		}
		count++;
		pos = found + delim.len;
	}

	arr_buf = (void *)0;
	err = allocator_alloc(&arr_buf, a, count * sizeof(sv8), sizeof(usz));
	if (err != ALLOC_OK_OR_NEQ || arr_buf == (void *)0) {
		return __s8alloc_map_err(err);
	}

	/* Pass 2: populate segments in a single pass with zero reallocations */
	arr = (sv8 *)arr_buf;
	idx = 0;
	pos = 0;
	while (idx < count) {
		usz found;

		found = __s8alloc_find_sub(src, pos, delim);
		arr[idx].data.cstr = (src.data.cstr != (const char *)0)
		                     ? (src.data.cstr + pos)
		                     : (const char *)0;
		arr[idx].len = found - pos;
		idx++;
		if (found == src.len) {
			break;
		}
		pos = found + delim.len;
	}

	*out_parts = arr;
	*out_count = count;
	return S8ALLOC_OK_OR_NEQ;
}

#endif /* INCLUDE_S8_H */
