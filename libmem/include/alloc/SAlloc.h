#ifndef INCLUDE_ALLOC_SALLOC_H
#define INCLUDE_ALLOC_SALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 193
* For The Function Prototypes: Goto Line 275
* 
* SAlloc, or Stack Allocation, is a data structure for memory management.
* As the name suggests, it provides memory in a linear fashion, however
* the difference is that it works just like a stack, in a First In First Out
* fashion. There is also DSAlloc, which does both the front and back end of
* the stack memory, ensuring the memory is has the potential of being fully
* utilized.
*
* This file has these designs in mind:
*    - SAlloc usage should not be complex to use.
*    - SAlloc should be completely standalone with no external dependencies
*    - SAlloc setup should allow CPU features through defines.
*          - The default is scalar if no defines is present
*
* Here are the defines that the user can change. Just ensure that it
* matches what it is supposed to do:
*
* MEMORY DEFINES:
*	- #define TSTD_MEMCPY(dst, src, len)
*	- #define TSTD_MEMMOVE(dst, src, len)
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

/*****************\
* Data Structures *
\*****************/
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
} SAllocData;

typedef struct {
	usz prev_coff; /* Stack offset before header + alignment padding */
	usz prev_poff; /* Previous top-of-stack payload offset (0 when none) */
	usz size;      /* Aligned payload byte size */
} SAllocHeader;

typedef struct {
	SAllocData data;
	usz        blen;
	usz        poff; /* Offset of current top-of-stack payload (0 when empty) */
	usz        coff; /* Current top-of-stack end offset */
} SAlloc;

typedef struct {
	SAllocData data;
	usz        blen;
	usz        front_poff; /* Front top-of-stack payload offset (0 when empty) */
	usz        front_coff; /* Front stack end offset (grows up from 0) */
	usz        back_poff;  /* Back top-of-stack payload offset (blen when empty) */
	usz        back_coff;  /* Back stack start offset (grows down from blen) */
} DSAlloc;

/* Note: Modify Here! */
#define SALLOC_ERRCODE(X)                                        \
X(SALLOC_ERROR_PARAMETER_OUT_IS_NULL)                            \
X(SALLOC_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
X(SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                  \
X(SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL)                   \
X(SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED)        \
X(SALLOC_ERROR_OUT_OF_MEMORY)                                    \
X(SALLOC_ERROR_INVALID_POINTER)                                  \
X(SALLOC_ERROR_NOT_TOP_OF_STACK)                                 \
X(SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)   \
X(SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)    \
X(SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)         \
X(SALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)     \
X(SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT)            \
X(SALLOC_ERROR_LAST)

#define SALLOC_ENUM_ITEM(name) name,
#define SALLOC_STRING_CASE(name) case name: return #name;

#define SALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                              \
	SALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	SALLOC_OK_OR_NEQ = 0,                                        \
	SALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(SALLOC_ENUM_ITEM)                                      \
	SALLOC_ERROR_COUNT                                           \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case SALLOC_OK_OR_NEQ: return "No Error";            \
		Items(SALLOC_STRING_CASE)                            \
		case SALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
SALLOC_CREATE_ERROR_CODES(ErrorSAlloc, sallocerr_tos, SALLOC_ERRCODE)

/****************************\
* Stack Allocator Prototypes *
\****************************/
static ErrorSAlloc
salloc_init(SAlloc *out, void *buf, usz len, usz align);

static ErrorSAlloc
salloc_alloc(void **out, SAlloc *arena, usz len, usz align);

static ErrorSAlloc
salloc_realloc(void **out, SAlloc *arena, void *oldbuf, usz len, usz align);

static ErrorSAlloc
salloc_free(SAlloc *arena, void *ptr);

static ErrorSAlloc
salloc_reset(SAlloc *arena);

/***********************************\
* Double Stack Allocator Prototypes *
\***********************************/
static ErrorSAlloc
dsalloc_init(DSAlloc *out, void *buf, usz len, usz align);

static ErrorSAlloc
dsalloc_alloc_front(void **out, DSAlloc *arena, usz len, usz align);

static ErrorSAlloc
dsalloc_alloc_back(void **out, DSAlloc *arena, usz len, usz align);

static ErrorSAlloc
dsalloc_realloc_front(void **out, DSAlloc *arena, void *oldbuf,
                      usz len, usz align);

static ErrorSAlloc
dsalloc_realloc_back(void **out, DSAlloc *arena, void *oldbuf,
                     usz len, usz align);

static ErrorSAlloc
dsalloc_free_front(DSAlloc *arena, void *ptr);

static ErrorSAlloc
dsalloc_free_back(DSAlloc *arena, void *ptr);

static ErrorSAlloc
dsalloc_free(DSAlloc *arena, void *ptr);

static ErrorSAlloc
dsalloc_reset(DSAlloc *arena);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef TSTD_IS_POW2
	#define TSTD_IS_POW2(x) ((x) && !((x) & ((x) - 1)))
#endif

#ifndef TSTD_IMIN
	#ifndef TSTD_MINMAX_BITS
		#define TSTD_MINMAX_BITS(x, y) (((x) ^ (y)) & -((x) < (y)))
	#endif
	#define TSTD_IMIN(x, y) ((y) ^ TSTD_MINMAX_BITS((x), (y)))
#endif

#ifndef TSTD_ALIGN_PAD
	#ifndef TSTD_ALIGN_OVER
		#define TSTD_ALIGN_OVER(p, a) ((usz)(p) & ((a) - 1))
	#endif
	#define TSTD_ALIGN_PAD(p, a) \
		(((a) - TSTD_ALIGN_OVER(p, a)) & ((a) - 1))
#endif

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


/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
static usz
salloc_next_pow2(usz v)
{
	usz hi;

	if (v <= 1) {
		return 1;
	}
	hi = (usz)1 << (sizeof(usz) * 8 - 1);
	if (v > hi) {
		return hi;
	}
	v--;
	v |= v >> 1;
	v |= v >> 2;
	v |= v >> 4;
	v |= v >> 8;
	v |= v >> 16;
	if (sizeof(usz) > 4) {
		v |= v >> 32;
	}
	return v + 1;
}

static ErrorSAlloc
salloc_init(SAlloc *out, void *buf, usz len, usz align)
{
	usz pad;
	usz a;
	int warn_align;
	int warn_ptr;
	u8  *base;

	if (out == (SAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* ZII: zero entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;
	base = (u8 *)buf + pad;

	out->data.ptr = (void *)base;
	out->blen = len - pad;
	out->poff = 0;
	out->coff = 0;

	if (warn_ptr) {
		return SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
salloc_reset(SAlloc *arena)
{
	if (arena == (SAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (arena->coff > 0) {
		TSTD_MEMZERO(arena->data.ptr, arena->coff);
	}
	arena->poff = 0;
	arena->coff = 0;
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
salloc_alloc(void **out, SAlloc *arena, usz len, usz align)
{
	usz          a;
	usz          eff_align;
	usz          nlen;
	usz          hdr_sz;
	usz          pad;
	usz          payload_off;
	int          warn_align;
	int          warn_len;
	u8           *res;
	SAllocHeader *hdr;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (SAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	/* Ensure payload satisfies both requested align and SAllocHeader alignment */
	eff_align = (a < sizeof(usz)) ? sizeof(usz) : a;
	hdr_sz = sizeof(SAllocHeader);

	if (hdr_sz > (arena->blen - arena->coff)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}
	pad = TSTD_ALIGN_PAD((usz)(arena->data.p8 + arena->coff + hdr_sz),
	                     eff_align);
	if ((hdr_sz + pad) > (arena->blen - arena->coff)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}
	payload_off = arena->coff + hdr_sz + pad;
	if (nlen > (arena->blen - payload_off)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}

	res = arena->data.p8 + payload_off;
	hdr = (SAllocHeader *)(res - hdr_sz);
	hdr->prev_coff = arena->coff;
	hdr->prev_poff = arena->poff;
	hdr->size = nlen;

	/* ZII: guarantee zero-initialized payload */
	TSTD_MEMZERO(res, nlen);

	arena->poff = payload_off;
	arena->coff = payload_off + nlen;
	*out = (void *)res;

	if (warn_align && warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
salloc_free(SAlloc *arena, void *ptr)
{
	u8           *p;
	u8           *top_p;
	SAllocHeader *hdr;
	usz          prev_end;
	usz          prev_pay;

	if (arena == (SAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return SALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p < arena->data.p8 || p >= (arena->data.p8 + arena->coff)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	top_p = arena->data.p8 + arena->poff;
	if (arena->coff == 0 || p != top_p) {
		return SALLOC_ERROR_NOT_TOP_OF_STACK;
	}

	hdr = (SAllocHeader *)(top_p - sizeof(SAllocHeader));
	prev_end = hdr->prev_coff;
	prev_pay = hdr->prev_poff;

	/* ZII: wipe freed header + payload bytes */
	TSTD_MEMZERO(arena->data.p8 + prev_end, arena->coff - prev_end);

	arena->coff = prev_end;
	arena->poff = prev_pay;

	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
salloc_realloc(void **out, SAlloc *arena, void *oldbuf, usz len, usz align)
{
	usz          a;
	usz          nlen;
	int          warn_align;
	int          warn_len;
	u8           *old_p;
	u8           *top_p;
	ErrorSAlloc  err;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (SAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = salloc_alloc(out, arena, len, align);
		if (err == SALLOC_OK_OR_NEQ) {
			return SALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	old_p = (u8 *)oldbuf;
	if (old_p < (arena->data.p8 + sizeof(SAllocHeader)) ||
	    old_p >= (arena->data.p8 + arena->coff)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	top_p = arena->data.p8 + arena->poff;

	/* Fast path: top-of-stack allocation matching alignment resizes in place */
	if (arena->coff > 0 && old_p == top_p &&
	    TSTD_ALIGN_OVER((usz)old_p, a) == 0) {
		SAllocHeader *hdr;
		usz          old_size;

		hdr = (SAllocHeader *)(old_p - sizeof(SAllocHeader));
		old_size = hdr->size;

		if (nlen > (arena->blen - arena->poff)) {
			return SALLOC_ERROR_OUT_OF_MEMORY;
		}
		if (nlen > old_size) {
			/* ZII: zero-initialize newly extended tail */
			TSTD_MEMZERO(old_p + old_size, nlen - old_size);
		} else if (nlen < old_size) {
			/* ZII: wipe shrunk tail bytes */
			TSTD_MEMZERO(old_p + nlen, old_size - nlen);
		}

		hdr->size = nlen;
		arena->coff = arena->poff + nlen;
		*out = (void *)old_p;

		if (warn_align && warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return SALLOC_OK_OR_NEQ;
	}

	/* General path: allocate new top block and copy bounded old payload */
	{
		void         *new_ptr;
		SAllocHeader *old_hdr;
		usz          copy_len;

		new_ptr = (void *)0;
		err = salloc_alloc(&new_ptr, arena, nlen, a);
		if (new_ptr == (void *)0) {
			return err;
		}

		old_hdr = (SAllocHeader *)(old_p - sizeof(SAllocHeader));
		copy_len = TSTD_IMIN(old_hdr->size, len);
		if (copy_len > 0) {
			TSTD_MEMCPY(new_ptr, old_p, copy_len);
		}

		*out = new_ptr;
		if (warn_align && warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return SALLOC_OK_OR_NEQ;
	}
}

/***************************************\
* Double Stack Allocator Implementation *
\***************************************/
static ErrorSAlloc
dsalloc_init(DSAlloc *out, void *buf, usz len, usz align)
{
	usz pad;
	usz a;
	int warn_align;
	int warn_ptr;
	u8  *base;

	if (out == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* ZII: zero entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;
	base = (u8 *)buf + pad;

	out->data.ptr = (void *)base;
	out->blen = len - pad;
	out->front_poff = 0;
	out->front_coff = 0;
	out->back_poff = out->blen;
	out->back_coff = out->blen;

	if (warn_ptr) {
		return SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_reset(DSAlloc *arena)
{
	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (arena->front_coff > 0) {
		TSTD_MEMZERO(arena->data.ptr, arena->front_coff);
	}
	if (arena->back_coff < arena->blen) {
		TSTD_MEMZERO(arena->data.p8 + arena->back_coff,
		     arena->blen - arena->back_coff);
	}
	arena->front_poff = 0;
	arena->front_coff = 0;
	arena->back_poff = arena->blen;
	arena->back_coff = arena->blen;
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_alloc_front(void **out, DSAlloc *arena, usz len, usz align)
{
	usz          a;
	usz          eff_align;
	usz          nlen;
	usz          hdr_sz;
	usz          pad;
	usz          payload_off;
	int          warn_align;
	int          warn_len;
	u8           *res;
	SAllocHeader *hdr;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	eff_align = (a < sizeof(usz)) ? sizeof(usz) : a;
	hdr_sz = sizeof(SAllocHeader);

	if (hdr_sz > (arena->back_coff - arena->front_coff)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}
	pad = TSTD_ALIGN_PAD((usz)(arena->data.p8 + arena->front_coff + hdr_sz),
	                     eff_align);
	if ((hdr_sz + pad) > (arena->back_coff - arena->front_coff)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}
	payload_off = arena->front_coff + hdr_sz + pad;
	if (nlen > (arena->back_coff - payload_off)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}

	res = arena->data.p8 + payload_off;
	hdr = (SAllocHeader *)(res - hdr_sz);
	hdr->prev_coff = arena->front_coff;
	hdr->prev_poff = arena->front_poff;
	hdr->size = nlen;

	TSTD_MEMZERO(res, nlen);

	arena->front_poff = payload_off;
	arena->front_coff = payload_off + nlen;
	*out = (void *)res;

	if (warn_align && warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_alloc_back(void **out, DSAlloc *arena, usz len, usz align)
{
	usz          a;
	usz          eff_align;
	usz          nlen;
	usz          hdr_sz;
	usz          avail;
	usz          raw_payload;
	usz          over;
	usz          payload_off;
	int          warn_align;
	int          warn_len;
	u8           *res;
	SAllocHeader *hdr;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	eff_align = (a < sizeof(usz)) ? sizeof(usz) : a;
	hdr_sz = sizeof(SAllocHeader);
	avail = arena->back_coff - arena->front_coff;

	if ((hdr_sz + nlen) > avail) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}

	/* Place [SAllocHeader][aligned payload] at the bottom of the back stack:
	   hdr = (SAllocHeader *)(res - hdr_sz), identical to front stack! */
	raw_payload = arena->back_coff - nlen;
	over = TSTD_ALIGN_OVER((usz)(arena->data.p8 + raw_payload), eff_align);
	if ((over + hdr_sz) > (raw_payload - arena->front_coff)) {
		return SALLOC_ERROR_OUT_OF_MEMORY;
	}

	payload_off = raw_payload - over;
	res = arena->data.p8 + payload_off;
	hdr = (SAllocHeader *)(res - hdr_sz);
	hdr->prev_coff = arena->back_coff;
	hdr->size = arena->back_coff - payload_off;

	TSTD_MEMZERO(res, hdr->size);

	arena->back_poff = payload_off;
	arena->back_coff = payload_off - hdr_sz;
	*out = (void *)res;

	if (warn_align && warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_free_front(DSAlloc *arena, void *ptr)
{
	u8           *p;
	u8           *top_p;
	SAllocHeader *hdr;
	usz          prev_end;
	usz          prev_pay;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return SALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p < arena->data.p8 || p >= (arena->data.p8 + arena->front_coff)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	top_p = arena->data.p8 + arena->front_poff;
	if (arena->front_coff == 0 || p != top_p) {
		return SALLOC_ERROR_NOT_TOP_OF_STACK;
	}

	hdr = (SAllocHeader *)(top_p - sizeof(SAllocHeader));
	prev_end = hdr->prev_coff;
	prev_pay = hdr->prev_poff;

	TSTD_MEMZERO(arena->data.p8 + prev_end, arena->front_coff - prev_end);

	arena->front_coff = prev_end;
	arena->front_poff = prev_pay;

	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_free_back(DSAlloc *arena, void *ptr)
{
	u8           *p;
	u8           *top_p;
	SAllocHeader *hdr;
	usz          prev_start;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return SALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p < (arena->data.p8 + arena->back_coff) ||
	    p >= (arena->data.p8 + arena->blen)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	top_p = arena->data.p8 + arena->back_poff;
	if (arena->back_coff == arena->blen || p != top_p) {
		return SALLOC_ERROR_NOT_TOP_OF_STACK;
	}

	hdr = (SAllocHeader *)(top_p - sizeof(SAllocHeader));
	prev_start = hdr->prev_coff;

	TSTD_MEMZERO(arena->data.p8 + arena->back_coff,
	             prev_start - arena->back_coff);

	arena->back_coff = prev_start;
	if (prev_start == arena->blen) {
		arena->back_poff = arena->blen;
	} else {
		arena->back_poff = prev_start + sizeof(SAllocHeader);
	}

	return SALLOC_OK_OR_NEQ;
}

static ErrorSAlloc
dsalloc_free(DSAlloc *arena, void *ptr)
{
	u8 *p;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return SALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p >= arena->data.p8 &&
	    p < (arena->data.p8 + arena->front_coff)) {
		return dsalloc_free_front(arena, ptr);
	}
	if (p >= (arena->data.p8 + arena->back_coff) &&
	    p < (arena->data.p8 + arena->blen)) {
		return dsalloc_free_back(arena, ptr);
	}
	return SALLOC_ERROR_INVALID_POINTER;
}

static ErrorSAlloc
dsalloc_realloc_front(void **out, DSAlloc *arena, void *oldbuf,
                      usz len, usz align)
{
	usz          a;
	usz          nlen;
	int          warn_align;
	int          warn_len;
	u8           *old_p;
	u8           *top_p;
	ErrorSAlloc  err;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = dsalloc_alloc_front(out, arena, len, align);
		if (err == SALLOC_OK_OR_NEQ) {
			return SALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	old_p = (u8 *)oldbuf;
	if (old_p < (arena->data.p8 + sizeof(SAllocHeader)) ||
	    old_p >= (arena->data.p8 + arena->front_coff)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	top_p = arena->data.p8 + arena->front_poff;
	if (arena->front_coff > 0 && old_p == top_p &&
	    TSTD_ALIGN_OVER((usz)old_p, a) == 0) {
		SAllocHeader *hdr;
		usz          old_size;

		hdr = (SAllocHeader *)(old_p - sizeof(SAllocHeader));
		old_size = hdr->size;

		if (nlen > (arena->back_coff - arena->front_poff)) {
			return SALLOC_ERROR_OUT_OF_MEMORY;
		}
		if (nlen > old_size) {
			TSTD_MEMZERO(old_p + old_size, nlen - old_size);
		} else if (nlen < old_size) {
			TSTD_MEMZERO(old_p + nlen, old_size - nlen);
		}

		hdr->size = nlen;
		arena->front_coff = arena->front_poff + nlen;
		*out = (void *)old_p;

		if (warn_align && warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return SALLOC_OK_OR_NEQ;
	}

	{
		void         *new_ptr;
		SAllocHeader *old_hdr;
		usz          copy_len;

		new_ptr = (void *)0;
		err = dsalloc_alloc_front(&new_ptr, arena, nlen, a);
		if (new_ptr == (void *)0) {
			return err;
		}

		old_hdr = (SAllocHeader *)(old_p - sizeof(SAllocHeader));
		copy_len = TSTD_IMIN(old_hdr->size, len);
		if (copy_len > 0) {
			TSTD_MEMCPY(new_ptr, old_p, copy_len);
		}

		*out = new_ptr;
		if (warn_align && warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return SALLOC_OK_OR_NEQ;
	}
}

static ErrorSAlloc
dsalloc_realloc_back(void **out, DSAlloc *arena, void *oldbuf,
                     usz len, usz align)
{
	usz          a;
	usz          nlen;
	int          warn_align;
	int          warn_len;
	u8           *old_p;
	void         *new_ptr;
	ErrorSAlloc  err;

	if (out == (void **)0) {
		return SALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (DSAlloc *)0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = dsalloc_alloc_back(out, arena, len, align);
		if (err == SALLOC_OK_OR_NEQ) {
			return SALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	old_p = (u8 *)oldbuf;
	if (old_p < (arena->data.p8 + arena->back_coff) ||
	    old_p >= (arena->data.p8 + arena->blen)) {
		return SALLOC_ERROR_INVALID_POINTER;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = salloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	/* Fast path: top-of-stack back allocation matching alignment resizes in place */
	if (arena->back_coff < arena->blen &&
	    old_p == (arena->data.p8 + arena->back_poff) &&
	    TSTD_ALIGN_OVER((usz)old_p, a) == 0) {
		SAllocHeader *old_hdr;
		usz          old_size;
		usz          old_end;
		usz          hdr_sz;
		usz          raw_pay;
		usz          over;
		usz          new_pay;
		usz          new_size;
		u8           *new_p;
		SAllocHeader *new_hdr;

		hdr_sz = sizeof(SAllocHeader);
		old_hdr = (SAllocHeader *)(old_p - hdr_sz);
		old_size = old_hdr->size;
		old_end = old_hdr->prev_coff;

		if (nlen > (old_end - arena->front_coff)) {
			return SALLOC_ERROR_OUT_OF_MEMORY;
		}
		raw_pay = old_end - nlen;
		over = TSTD_ALIGN_OVER((usz)(arena->data.p8 + raw_pay), a);
		if ((over + hdr_sz) > (raw_pay - arena->front_coff)) {
			return SALLOC_ERROR_OUT_OF_MEMORY;
		}

		new_pay = raw_pay - over;
		new_size = old_end - new_pay;
		new_p = arena->data.p8 + new_pay;

		if (new_pay != arena->back_poff) {
			usz copy_len;

			copy_len = TSTD_IMIN(old_size, len);
			if (copy_len > 0) {
				TSTD_MEMMOVE(new_p, old_p, copy_len);
			}
			if (new_size > copy_len) {
				TSTD_MEMZERO(new_p + copy_len,
				             new_size - copy_len);
			}
			if (new_pay > arena->back_poff) {
				/* Shrunk: wipe vacated bytes below new header */
				TSTD_MEMZERO(arena->data.p8 + arena->back_coff,
				             (new_pay - hdr_sz) -
				             arena->back_coff);
			}
		}

		new_hdr = (SAllocHeader *)(new_p - hdr_sz);
		new_hdr->prev_coff = old_end;
		new_hdr->size = new_size;
		arena->back_poff = new_pay;
		arena->back_coff = new_pay - hdr_sz;
		*out = (void *)new_p;

		if (warn_align && warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return SALLOC_OK_OR_NEQ;
	}

	/* General path: allocate new back block and copy bounded old payload */
	new_ptr = (void *)0;
	err = dsalloc_alloc_back(&new_ptr, arena, nlen, a);
	if (new_ptr == (void *)0) {
		return err;
	}

	{
		SAllocHeader *old_hdr;
		usz          copy_len;

		old_hdr = (SAllocHeader *)(old_p - sizeof(SAllocHeader));
		copy_len = TSTD_IMIN(old_hdr->size, len);
		if (copy_len > 0) {
			TSTD_MEMCPY(new_ptr, old_p, copy_len);
		}
	}

	*out = new_ptr;
	if (warn_align && warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return SALLOC_OK_OR_NEQ;
}

#endif /* INCLUDE_ALLOC_SALLOC_H */
