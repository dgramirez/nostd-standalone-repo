#ifndef INCLUDE_ALLOC_LALLOC_H
#define INCLUDE_ALLOC_LALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 191
* For The Function Prototypes: Goto Line 293
* 
* LAlloc, or Linear Allocator, is a data structure for memory management.
* As the name suggests, it provides memory in a linear fashion. This is
* useful for things like temporary allocation, frame-based allocation,
* and anything that doesn't need persistent data that can get refreshed
* at the end or beginning of the loop.
*
* This file has these designs in mind:
*    - LAlloc usage should not be complex to use.
*    - LAlloc should be completely standalone with no external dependencies
*    - LAlloc setup should allow CPU features through defines.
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

/*****************\
* Data Structures *
\*****************/
#define LSLAB_MIN_SHIFT     4U   /* 16 bytes minimum slot */
#define LSLAB_MAX_SHIFT     13U  /* 8192 bytes maximum slab slot */
#define LSLAB_BUCKET_COUNT  10U  /* 16, 32, 64, 128, 256, 512, 1K, 2K, 4K, 8K */
#define LSLAB_DEFAULT_SLAB  16384U /* 16 KB default slab size */
#define LSLAB_MAGIC_TAG     0x534C4142U /* "SLAB" */
#define LSLAB_FREE_SENTINEL 0xF2EE5107U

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
} LAllocData;

typedef struct {
	LAllocData data;
	usz        blen;
	usz        poff;
	usz        coff;
} LAlloc;

typedef struct {
	LAlloc *la;
	usz     prev;
	usz     cur;
} TLAlloc;

typedef struct LSlabNode {
	struct LSlabNode *next;
} LSlabNode;

typedef struct LSlabHeader {
	struct LSlabHeader *next;      /* Next slab in the same size-class bucket */
	LSlabNode          *free_head; /* Intrusive LIFO free list of slots */
	usz                bucket_idx; /* Bucket index [0 .. LSLAB_BUCKET_COUNT - 1] */
	usz                slot_size;  /* Slot stride in bytes (power of two) */
	usz                capacity;   /* Total slots in this slab */
	usz                used_count; /* Currently active (allocated) slots */
	u32                magic;      /* Sanity tag identifying a valid LSlabHeader */
} LSlabHeader;

typedef struct {
	LAlloc      *backing;                    /* Backing linear arena */
	usz         slab_size;                   /* Power-of-two slab size (e.g. 16384) */
	LSlabHeader *buckets[LSLAB_BUCKET_COUNT]; /* Head of slab list per size class */
} LSlabAlloc;

/* Note: Modify Here! */
#define LALLOC_ERRCODE(X)       \
X(LALLOC_ERROR_PARAMETER_OUT_IS_NULL)                            \
X(LALLOC_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
X(LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                  \
X(LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL)                   \
X(LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED)        \
X(LALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO)                         \
X(LALLOC_ERROR_DOUBLE_FREE)                                      \
X(LALLOC_ERROR_OUT_OF_MEMORY)                                    \
X(LALLOC_ERROR_INVALID_POINTER)                                  \
X(LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)   \
X(LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)    \
X(LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)         \
X(LALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)     \
X(LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT)            \
X(LALLOC_ERROR_LAST)

/* Note: DO NOT MODIFY HERE */
#define LALLOC_ENUM_ITEM(name) name,
#define LALLOC_STRING_CASE(name) case name: return #name;

#define LALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                      \
	LALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	LALLOC_OK_OR_NEQ = 0,                                        \
	LALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(LALLOC_ENUM_ITEM)                                      \
	LALLOC_ERROR_COUNT                                           \
} EnumName;                                                  \
static const char *FunctionName(EnumName code)               \
{                                                            \
	switch (code) {                                          \
		case LALLOC_OK_OR_NEQ: return "No Error";                \
		Items(LALLOC_STRING_CASE)                                \
		case LALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                        \
}
LALLOC_CREATE_ERROR_CODES(ErrorLAlloc, lallocerr_tos, LALLOC_ERRCODE)

/*****************************\
* Linear Allocator Prototypes *
\*****************************/
static ErrorLAlloc
lalloc_init(LAlloc *out, void *buf, usz len, usz align);

static ErrorLAlloc
lalloc_alloc(void **out, LAlloc *arena, usz len, usz align);

static ErrorLAlloc
lalloc_realloc(void **out, LAlloc *arena, void *oldbuf, usz len, usz align);

static ErrorLAlloc
lalloc_reset(LAlloc *arena);

/***************************************\
* Temporary Linear Allocator Prototypes *
\***************************************/
static ErrorLAlloc
tlalloc_save(TLAlloc *out, LAlloc *arena);

static ErrorLAlloc
tlalloc_load(TLAlloc *temp);

/************************************\
* Linear Slab Allocator Prototypes   *
\************************************/
static ErrorLAlloc
lslab_init(LSlabAlloc *out, LAlloc *backing, usz slab_size);

static ErrorLAlloc
lslab_alloc(void **out, LSlabAlloc *cache, usz len, usz align);

static ErrorLAlloc
lslab_realloc(void **out, LSlabAlloc *cache, void *oldbuf, usz len, usz align);

static ErrorLAlloc
lslab_free(LSlabAlloc *cache, void *ptr);

static ErrorLAlloc
lslab_reset(LSlabAlloc *cache);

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

/*****************************\
* Linear Allocator Prototypes *
\*****************************/
static usz
lalloc_next_pow2(usz v)
{
	usz hi;

	if (v <= 1) {
		return 1;
	}

	/* Clamp values above highest power of two to avoid wrapping to 0 */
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

static ErrorLAlloc
lalloc_init(LAlloc *out, void *buf, usz len, usz align)
{
	usz pad;
	usz a;
	int warn_align;
	int warn_ptr;
	u8  *base;

	if (out == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = lalloc_next_pow2(a);
		warn_align = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* ZII: zero the entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;
	base = (u8 *)buf + pad;

	out->data.ptr = (void *)base;
	out->blen = len - pad;
	out->poff = 0;
	out->coff = 0;

	if (warn_ptr) {
		return LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align) {
		return LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	return LALLOC_OK_OR_NEQ;
}

static ErrorLAlloc
lalloc_alloc(void **out, LAlloc *arena, usz len, usz align)
{
	usz a;
	usz nlen;
	usz pad;
	usz start_off;
	int warn_align;
	int warn_len;
	u8  *res;

	if (out == (void **)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = lalloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)(arena->data.p8 + arena->coff), a);
	if (pad > (arena->blen - arena->coff)) {
		return LALLOC_ERROR_OUT_OF_MEMORY;
	}
	start_off = arena->coff + pad;
	if (nlen > (arena->blen - start_off)) {
		return LALLOC_ERROR_OUT_OF_MEMORY;
	}

	res = arena->data.p8 + start_off;
	TSTD_MEMZERO(res, nlen);

	arena->poff = start_off;
	arena->coff = start_off + nlen;
	*out = (void *)res;

	if (warn_align && warn_len) {
		return LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return LALLOC_OK_OR_NEQ;
}

static ErrorLAlloc
lalloc_realloc(void **out, LAlloc *arena, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         nlen;
	int         warn_align;
	int         warn_len;
	u8          *old_p;
	u8          *last_p;
	ErrorLAlloc err;

	if (out == (void **)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* If oldbuf is NULL, behave like lalloc_alloc with warning */
	if (oldbuf == (void *)0) {
		err = lalloc_alloc(out, arena, len, align);
		if (err >= LALLOC_OK_OR_NEQ &&
		    err < LALLOC_ERROR_LAST) {
			/* Preserve fatal errors; report ignored oldbuf on success */
			if (err == LALLOC_OK_OR_NEQ) {
				return LALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
			}
		}
		return err;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = lalloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	old_p = (u8 *)oldbuf;
	last_p = arena->data.p8 + arena->poff;

	/* Fast path: oldbuf is the most recent allocation AND satisfies align */
	if (arena->coff > 0 && old_p == last_p &&
	    TSTD_ALIGN_OVER((usz)old_p, a) == 0) {
		usz old_size;

		old_size = arena->coff - arena->poff;
		if (nlen > (arena->blen - arena->poff)) {
			return LALLOC_ERROR_OUT_OF_MEMORY;
		}
		if (nlen > old_size) {
			TSTD_MEMZERO(old_p + old_size, nlen - old_size);
		} else if (nlen < old_size) {
			TSTD_MEMZERO(old_p + nlen, old_size - nlen);
		}
		arena->coff = arena->poff + nlen;
		*out = (void *)old_p;

		if (warn_align && warn_len) {
			return LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return LALLOC_OK_OR_NEQ;
	}

	/* General path: allocate a fresh block and copy bounded old bytes */
	{
		void *new_ptr;
		usz  max_copy;

		new_ptr = (void *)0;
		err = lalloc_alloc(&new_ptr, arena, nlen, a);
		if (new_ptr == (void *)0) {
			return err;
		}

		/* Bound copy to available bytes between old_p and arena->poff */
		if (old_p >= arena->data.p8 &&
		    old_p < (arena->data.p8 + arena->poff)) {
			max_copy = (usz)((arena->data.p8 + arena->poff) - old_p);
		} else {
			max_copy = 0;
		}
		if (max_copy > 0) {
			TSTD_MEMCPY(new_ptr, old_p, TSTD_IMIN(max_copy, len));
		}

		*out = new_ptr;
		if (warn_align && warn_len) {
			return LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return LALLOC_OK_OR_NEQ;
	}
}

static ErrorLAlloc
lalloc_reset(LAlloc *arena)
{
	if (arena == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	arena->poff = 0;
	arena->coff = 0;
	return LALLOC_OK_OR_NEQ;
}

/***************************************\
* Temporary Linear Allocator Prototypes *
\***************************************/
static ErrorLAlloc
tlalloc_save(TLAlloc *out, LAlloc *arena)
{
	if (out == (TLAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (arena == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	out->la = arena;
	out->prev = arena->poff;
	out->cur = arena->coff;
	return LALLOC_OK_OR_NEQ;
}

static ErrorLAlloc
tlalloc_load(TLAlloc *temp)
{
	if (temp == (TLAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (temp->la == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (temp->la->data.ptr == (void *)0 || temp->la->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (temp->cur > temp->la->blen || temp->prev > temp->cur) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	temp->la->poff = temp->prev;
	temp->la->coff = temp->cur;
	return LALLOC_OK_OR_NEQ;
}

/************************************\
* Linear Slab Allocator Prototypes   *
\************************************/
#define LSLAB_MAGIC_TAG     0x534C4142U /* "SLAB" */
#define LSLAB_FREE_SENTINEL 0xF2EE5107U

static usz
lslab_bucket_index(usz eff_size)
{
	usz idx;
	usz cap;

	idx = 0;
	cap = (usz)1 << LSLAB_MIN_SHIFT;
	while (cap < eff_size && (idx + 1) < LSLAB_BUCKET_COUNT) {
		cap <<= 1;
		idx++;
	}
	return idx;
}

static LSlabHeader*
lslab_grow_bucket(LSlabAlloc *cache, usz bucket_idx, ErrorLAlloc *err_out)
{
	usz         slot_size;
	usz         hdr_pad;
	usz         first_slot_off;
	usz         count;
	usz         i;
	void        *raw_slab;
	u8          *base;
	LSlabHeader *hdr;
	LSlabNode   *head;

	slot_size = (usz)1 << (LSLAB_MIN_SHIFT + bucket_idx);
	hdr_pad = sizeof(LSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(LSlabHeader), slot_size);
	if (hdr_pad + slot_size > cache->slab_size) {
		*err_out = LALLOC_ERROR_OUT_OF_MEMORY;
		return (LSlabHeader *)0;
	}

	raw_slab = (void *)0;
	*err_out = lalloc_alloc(&raw_slab, cache->backing,
	                        cache->slab_size, cache->slab_size);
	if (raw_slab == (void *)0) {
		return (LSlabHeader *)0;
	}

	base = (u8 *)raw_slab;
	hdr = (LSlabHeader *)base;
	first_slot_off = hdr_pad;
	count = (cache->slab_size - first_slot_off) / slot_size;

	/* Thread all slots into the intrusive LIFO free list (in reverse so slot 0 pops first) */
	head = (LSlabNode *)0;
	i = count;
	while (i > 0) {
		u8        *slot_ptr;
		LSlabNode *node;
		u32       *tag;

		i--;
		slot_ptr = base + first_slot_off + (i * slot_size);
		node = (LSlabNode *)slot_ptr;
		node->next = head;
		tag = (u32 *)(slot_ptr + sizeof(void *));
		*tag = LSLAB_FREE_SENTINEL;
		head = node;
	}

	hdr->next = cache->buckets[bucket_idx];
	hdr->free_head = head;
	hdr->bucket_idx = bucket_idx;
	hdr->slot_size = slot_size;
	hdr->capacity = count;
	hdr->used_count = 0;
	hdr->magic = LSLAB_MAGIC_TAG;

	cache->buckets[bucket_idx] = hdr;
	*err_out = LALLOC_OK_OR_NEQ;
	return hdr;
}

static ErrorLAlloc
lslab_init(LSlabAlloc *out, LAlloc *backing, usz slab_size)
{
	usz ssz;
	usz i;
	int warn_align;

	if (out == (LSlabAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (backing == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (backing->data.ptr == (void *)0 || backing->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	warn_align = 0;
	ssz = (slab_size == 0) ? LSLAB_DEFAULT_SLAB : slab_size;
	if (!TSTD_IS_POW2(ssz)) {
		ssz = lalloc_next_pow2(ssz);
		warn_align = 1;
	}
	/* Ensure slab_size can hold at least 1 maximum-sized slot (8192B) + header */
	if (ssz < ((usz)1 << (LSLAB_MAX_SHIFT + 1))) {
		ssz = (usz)1 << (LSLAB_MAX_SHIFT + 1);
		warn_align = 1;
	}

	out->backing = backing;
	out->slab_size = ssz;
	for (i = 0; i < LSLAB_BUCKET_COUNT; i++) {
		out->buckets[i] = (LSlabHeader *)0;
	}

	return warn_align
	       ? LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : LALLOC_OK_OR_NEQ;
}

static ErrorLAlloc
lslab_reset(LSlabAlloc *cache)
{
	usz         i;
	ErrorLAlloc err;

	if (cache == (LSlabAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (LAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	for (i = 0; i < LSLAB_BUCKET_COUNT; i++) {
		cache->buckets[i] = (LSlabHeader *)0;
	}

	err = lalloc_reset(cache->backing);
	if (err == LALLOC_OK_OR_NEQ && cache->backing->blen > 0) {
		TSTD_MEMZERO(cache->backing->data.ptr, cache->backing->blen);
	}
	return err;
}

static ErrorLAlloc
lslab_alloc(void **out, LSlabAlloc *cache, usz len, usz align)
{
	usz         a;
	usz         eff;
	usz         bidx;
	int         warn_align;
	LSlabHeader *slab;
	LSlabNode   *node;
	ErrorLAlloc err;

	if (out == (void **)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (LSlabAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (LAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = lalloc_next_pow2(a);
		warn_align = 1;
	}

	/* Effective slot size must satisfy both requested len and alignment */
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << LSLAB_MIN_SHIFT)) {
		eff = (usz)1 << LSLAB_MIN_SHIFT;
	}

	/* Oversized allocations (> 8192B) pass straight through to backing LAlloc */
	if (eff > ((usz)1 << LSLAB_MAX_SHIFT)) {
		return lalloc_alloc(out, cache->backing, len, align);
	}

	bidx = lslab_bucket_index(eff);

	/* Find a slab in this bucket with an available free slot */
	slab = cache->buckets[bidx];
	while (slab != (LSlabHeader *)0 && slab->free_head == (LSlabNode *)0) {
		slab = slab->next;
	}

	if (slab == (LSlabHeader *)0) {
		slab = lslab_grow_bucket(cache, bidx, &err);
		if (slab == (LSlabHeader *)0) {
			return err;
		}
	}

	node = slab->free_head;
	slab->free_head = node->next;
	slab->used_count++;

	/* ZII: wipe intrusive free-list links before returning slot to caller */
	TSTD_MEMZERO((void *)node, slab->slot_size);
	*out = (void *)node;

	return warn_align
	       ? LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : LALLOC_OK_OR_NEQ;
}

static LSlabHeader*
lslab_find_owner(LSlabAlloc *cache, void *ptr, usz *slot_off_out)
{
	u8          *p;
	u8          *arena_start;
	u8          *arena_end;
	usz         mask;
	LSlabHeader *cand;
	usz         first_slot_off;
	usz         rel;

	p = (u8 *)ptr;
	arena_start = cache->backing->data.p8;
	arena_end = arena_start + cache->backing->coff;

	if (p < arena_start || p >= arena_end) {
		return (LSlabHeader *)0;
	}

	/* Locate slab base via power-of-two slab_size mask */
	mask = ~(cache->slab_size - 1);
	cand = (LSlabHeader *)((usz)p & mask);
	if ((u8 *)cand < arena_start ||
	    ((u8 *)cand + cache->slab_size) > arena_end ||
	    cand->magic != LSLAB_MAGIC_TAG ||
	    cand->bucket_idx >= LSLAB_BUCKET_COUNT) {
		return (LSlabHeader *)0;
	}

	first_slot_off = sizeof(LSlabHeader) +
	                 TSTD_ALIGN_PAD(sizeof(LSlabHeader), cand->slot_size);
	rel = (usz)(p - (u8 *)cand);
	if (rel < first_slot_off) {
		return (LSlabHeader *)0;
	}

	*slot_off_out = rel - first_slot_off;
	return cand;
}

static ErrorLAlloc
lslab_free(LSlabAlloc *cache, void *ptr)
{
	u8          *p;
	u8          *arena_start;
	u8          *arena_end;
	LSlabHeader *slab;
	usz         slot_rel;
	LSlabNode   *node;
	u32         *tag;

	if (cache == (LSlabAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (LAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return LALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	arena_start = cache->backing->data.p8;
	arena_end = arena_start + cache->backing->coff;

	if (p < arena_start || p >= arena_end) {
		return LALLOC_ERROR_INVALID_POINTER;
	}

	slot_rel = 0;
	slab = lslab_find_owner(cache, ptr, &slot_rel);
	if (slab == (LSlabHeader *)0) {
		/* Valid pointer inside backing LAlloc from oversized (> 8KB) pass-through */
		return LALLOC_OK_OR_NEQ;
	}

	/* Pointer must point exactly to the start of a slot */
	if ((slot_rel % slab->slot_size) != 0 ||
	    (slot_rel / slab->slot_size) >= slab->capacity) {
		return LALLOC_ERROR_INVALID_POINTER;
	}

	tag = (u32 *)(p + sizeof(void *));
	if (*tag == LSLAB_FREE_SENTINEL && slab->used_count == 0) {
		return LALLOC_ERROR_DOUBLE_FREE;
	}
	/* Verify slot is not already in the free list */
	{
		LSlabNode *cur;

		cur = slab->free_head;
		while (cur != (LSlabNode *)0) {
			if ((void *)cur == ptr) {
				return LALLOC_ERROR_DOUBLE_FREE;
			}
			cur = cur->next;
		}
	}

	/* ZII: wipe entire slot, then push onto slab's intrusive free list */
	TSTD_MEMZERO(ptr, slab->slot_size);
	node = (LSlabNode *)ptr;
	node->next = slab->free_head;
	*tag = LSLAB_FREE_SENTINEL;
	slab->free_head = node;
	slab->used_count--;

	return LALLOC_OK_OR_NEQ;
}

static ErrorLAlloc
lslab_realloc(void **out, LSlabAlloc *cache, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         eff;
	LSlabHeader *slab;
	usz         slot_rel;
	usz         old_cap;
	void        *new_ptr;
	ErrorLAlloc err;

	if (out == (void **)0) {
		return LALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (LSlabAlloc *)0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (LAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = lslab_alloc(out, cache, len, align);
		if (err == LALLOC_OK_OR_NEQ) {
			return LALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	a = TSTD_IS_POW2(align) ? align : lalloc_next_pow2(align);
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << LSLAB_MIN_SHIFT)) {
		eff = (usz)1 << LSLAB_MIN_SHIFT;
	}

	slot_rel = 0;
	slab = lslab_find_owner(cache, oldbuf, &slot_rel);
	if (slab != (LSlabHeader *)0) {
		if ((slot_rel % slab->slot_size) != 0 ||
		    (slot_rel / slab->slot_size) >= slab->capacity) {
			return LALLOC_ERROR_INVALID_POINTER;
		}
		old_cap = slab->slot_size;

		/* Fast path: new request still fits inside the same slab slot! */
		if (eff <= old_cap && TSTD_ALIGN_OVER((usz)oldbuf, a) == 0) {
			if (len < old_cap) {
				/* ZII: wipe shrunk tail inside slot */
				TSTD_MEMZERO((u8 *)oldbuf + len,
				             old_cap - len);
			}
			*out = oldbuf;
			return TSTD_IS_POW2(align)
			       ? LALLOC_OK_OR_NEQ
			       : LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
	} else {
		/* Oversized pass-through pointer inside backing LAlloc */
		if ((u8 *)oldbuf < cache->backing->data.p8 ||
		    (u8 *)oldbuf >= (cache->backing->data.p8 +
		                     cache->backing->coff)) {
			return LALLOC_ERROR_INVALID_POINTER;
		}
		old_cap = (usz)((cache->backing->data.p8 +
		                 cache->backing->coff) - (u8 *)oldbuf);
	}

	/* General path: allocate new slot/block, copy old data, and free old slot */
	new_ptr = (void *)0;
	err = lslab_alloc(&new_ptr, cache, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}

	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	if (slab != (LSlabHeader *)0) {
		lslab_free(cache, oldbuf);
	}

	*out = new_ptr;
	return err;
}

#endif /* INCLUDE_ALLOC_LALLOC_H */

