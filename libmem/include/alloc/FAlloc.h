#ifndef INCLUDE_ALLOC_FALLOC_H
#define INCLUDE_ALLOC_FALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 193
* For The Function Prototypes: Goto Line 300
* 
* FAlloc, or Free-List Allocator, is a data structure for memory management.
* Unlike what the name suggests (Because what is a "Free List"?), this is
* your generic memory allocator (kinda like malloc). Now, this is designed
* for speed, having O(1) Alloc Time, O(1) Free + Coalesce Time, and Best
* for cache & branch behavior. This sacrifices Memory Size (Linked List)
* and "Best Fit" [ie. Fragmentation], which is the Red-Black Tree.
*
* This file has these designs in mind:
*    - FAlloc usage should not be complex to use.
*    - FAlloc should be completely standalone with no external dependencies
*    - FAlloc setup should allow CPU features through defines.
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
#define FALLOC_MIN_SHIFT     5U   /* 32 bytes minimum block size */
#define FALLOC_BUCKET_COUNT  24U  /* 32B .. 256MB+ */
#define FALLOC_FLAG_IN_USE   ((usz)1)
#define FALLOC_FLAG_PREV_FREE ((usz)2)
#define FALLOC_SIZE_MASK     (~((usz)3))
#define FALLOC_HDR_ALLOC_SZ (sizeof(usz))
#define FALLOC_MIN_BLOCK    (sizeof(FAllocHeader) + sizeof(usz))
#define FSLAB_MIN_SHIFT     4U     /* 16 bytes minimum slot */
#define FSLAB_MAX_SHIFT     13U    /* 8192 bytes maximum slab slot */
#define FSLAB_BUCKET_COUNT  10U    /* 16, 32, 64, 128, 256, 512, 1K, 2K, 4K, 8K */
#define FSLAB_DEFAULT_SLAB  16384U /* 16 KB default slab size */
#define FSLAB_MAGIC_TAG     0x46534C42U /* "FSLB" */
#define FSLAB_FREE_SENTINEL 0xF2EE9003U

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
} FAllocData;

typedef struct FAllocHeader {
	usz                 size_flags; /* Block size (including header) | flags */
	struct FAllocHeader *prev_free; /* Intrusive doubly-linked bucket prev */
	struct FAllocHeader *next_free; /* Intrusive doubly-linked bucket next */
} FAllocHeader;

typedef struct {
	FAllocData   data;                        /* Aligned base of usable heap */
	usz          blen;                        /* Total usable aligned heap bytes */
	u32          free_bitmap;                 /* Bit i == 1 iff buckets[i] != NULL */
	FAllocHeader *buckets[FALLOC_BUCKET_COUNT]; /* Segregated free list heads */
} FAlloc;

typedef struct FSlabNode {
	struct FSlabNode *next;
} FSlabNode;

typedef struct FSlabHeader {
	struct FSlabHeader *prev;      /* Previous slab in same bucket */
	struct FSlabHeader *next;      /* Next slab in same bucket */
	FSlabNode          *free_head; /* Intrusive LIFO free list of slots */
	usz                bucket_idx; /* Bucket index [0 .. FSLAB_BUCKET_COUNT - 1] */
	usz                slot_size;  /* Slot stride in bytes (power of two) */
	usz                capacity;   /* Total slots in this slab */
	usz                used_count; /* Currently active (allocated) slots */
	u32                magic;      /* Sanity tag identifying a valid FSlabHeader */
} FSlabHeader;

typedef struct {
	FAlloc      *backing;                    /* Backing free-list heap */
	usz         slab_size;                   /* Power-of-two slab size (e.g. 16384) */
	FSlabHeader *buckets[FSLAB_BUCKET_COUNT]; /* Head of slab list per size class */
} FSlabAlloc;

#define FALLOC_ERRCODE(X)                                        \
X(FALLOC_ERROR_PARAMETER_OUT_IS_NULL)                            \
X(FALLOC_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
X(FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                  \
X(FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL)                   \
X(FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED)        \
X(FALLOC_ERROR_OUT_OF_MEMORY)                                    \
X(FALLOC_ERROR_INVALID_POINTER)                                  \
X(FALLOC_ERROR_DOUBLE_FREE)                                      \
X(FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)   \
X(FALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)    \
X(FALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)         \
X(FALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)     \
X(FALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT)            \
X(FALLOC_ERROR_LAST)

#define FALLOC_ENUM_ITEM(name) name,
#define FALLOC_STRING_CASE(name) case name: return #name;

#define FALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                              \
	FALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	FALLOC_OK_OR_NEQ = 0,                                        \
	FALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(FALLOC_ENUM_ITEM)                                      \
	FALLOC_ERROR_COUNT                                           \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case FALLOC_OK_OR_NEQ: return "No Error";            \
		Items(FALLOC_STRING_CASE)                            \
		case FALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
FALLOC_CREATE_ERROR_CODES(ErrorFAlloc, fallocerr_tos, FALLOC_ERRCODE)

/********************************\
* Free-List Allocator Prototypes *
\********************************/
static ErrorFAlloc
falloc_init(FAlloc *out, void *buf, usz len, usz align);

static ErrorFAlloc
falloc_alloc(void **out, FAlloc *arena, usz len, usz align);

static ErrorFAlloc
falloc_realloc(void **out, FAlloc *arena, void *oldbuf, usz len, usz align);

static ErrorFAlloc
falloc_free(FAlloc *arena, void *ptr);

static ErrorFAlloc
falloc_reset(FAlloc *arena);

/************************************\
* Free-List Slab Allocator Prototypes *
\************************************/
static ErrorFAlloc
fslab_init(FSlabAlloc *out, FAlloc *backing, usz slab_size);

static ErrorFAlloc
fslab_alloc(void **out, FSlabAlloc *cache, usz len, usz align);

static ErrorFAlloc
fslab_realloc(void **out, FSlabAlloc *cache, void *oldbuf, usz len, usz align);

static ErrorFAlloc
fslab_free(FSlabAlloc *cache, void *ptr);

static ErrorFAlloc
fslab_reset(FSlabAlloc *cache);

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


static usz
falloc_next_pow2(usz v)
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

static usz
falloc_bucket_for_size(usz block_size)
{
	usz idx;
	usz cap;

	idx = 0;
	cap = (usz)1 << FALLOC_MIN_SHIFT;
	while ((cap << 1) <= block_size && (idx + 1) < FALLOC_BUCKET_COUNT) {
		cap <<= 1;
		idx++;
	}
	return idx;
}

static u32
falloc_ctz32(u32 x)
{
	static const u8 debruijn[32] = {
		0, 1, 28, 2, 29, 14, 24, 3, 30, 22, 20, 15, 25, 17, 4, 8,
		31, 27, 13, 23, 21, 19, 16, 7, 26, 12, 18, 6, 11, 5, 10, 9
	};

	return (u32)debruijn[((u32)((x & (0U - x)) * 0x077CB531U)) >> 27];
}

static void
falloc_write_footer(FAllocHeader *blk, usz sz)
{
	usz *ftr;

	ftr = (usz *)((u8 *)blk + sz - sizeof(usz));
	*ftr = sz;
}

static void
falloc_insert_free(FAlloc *arena, FAllocHeader *blk)
{
	usz sz;
	usz bidx;

	sz = blk->size_flags & FALLOC_SIZE_MASK;
	bidx = falloc_bucket_for_size(sz);

	blk->prev_free = (FAllocHeader *)0;
	blk->next_free = arena->buckets[bidx];
	if (arena->buckets[bidx] != (FAllocHeader *)0) {
		arena->buckets[bidx]->prev_free = blk;
	}
	arena->buckets[bidx] = blk;
	arena->free_bitmap |= ((u32)1 << bidx);
	falloc_write_footer(blk, sz);
}

static void
falloc_remove_free(FAlloc *arena, FAllocHeader *blk)
{
	usz sz;
	usz bidx;

	sz = blk->size_flags & FALLOC_SIZE_MASK;
	bidx = falloc_bucket_for_size(sz);

	if (blk->prev_free != (FAllocHeader *)0) {
		blk->prev_free->next_free = blk->next_free;
	} else {
		arena->buckets[bidx] = blk->next_free;
	}
	if (blk->next_free != (FAllocHeader *)0) {
		blk->next_free->prev_free = blk->prev_free;
	}
	if (arena->buckets[bidx] == (FAllocHeader *)0) {
		arena->free_bitmap &= ~((u32)1 << bidx);
	}
	blk->prev_free = (FAllocHeader *)0;
	blk->next_free = (FAllocHeader *)0;
}

static ErrorFAlloc
falloc_init(FAlloc *out, void *buf, usz len, usz align)
{
	usz          a;
	usz          pad;
	usz          usable;
	usz          i;
	int          warn_align;
	int          warn_ptr;
	FAllocHeader *initial;

	if (out == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = (align < sizeof(usz)) ? sizeof(usz) : align;
	if (!TSTD_IS_POW2(a)) {
		a = falloc_next_pow2(a);
		warn_align = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	usable = (len - pad) & ~(sizeof(usz) - 1);
	if (usable < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* ZII: zero entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;

	out->data.ptr = (void *)((u8 *)buf + pad);
	out->blen = usable;
	out->free_bitmap = 0;
	for (i = 0; i < FALLOC_BUCKET_COUNT; i++) {
		out->buckets[i] = (FAllocHeader *)0;
	}

	initial = (FAllocHeader *)out->data.ptr;
	initial->size_flags = usable;
	falloc_insert_free(out, initial);

	if (warn_ptr) {
		return FALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align) {
		return FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	return FALLOC_OK_OR_NEQ;
}

static ErrorFAlloc
falloc_reset(FAlloc *arena)
{
	usz          i;
	FAllocHeader *initial;

	if (arena == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	TSTD_MEMZERO(arena->data.ptr, arena->blen);
	arena->free_bitmap = 0;
	for (i = 0; i < FALLOC_BUCKET_COUNT; i++) {
		arena->buckets[i] = (FAllocHeader *)0;
	}

	initial = (FAllocHeader *)arena->data.ptr;
	initial->size_flags = arena->blen;
	falloc_insert_free(arena, initial);
	return FALLOC_OK_OR_NEQ;
}

static FAllocHeader*
falloc_find_fit(FAlloc *arena, usz total_needed)
{
	usz          bidx;
	u32          mask;
	FAllocHeader *cur;

	/* Start at the bucket that holds blocks of size total_needed */
	bidx = falloc_bucket_for_size(total_needed);

	/* 1. Scan blocks in bidx (sizes [2^(bidx+5) .. 2^(bidx+6) - 1]) */
	cur = arena->buckets[bidx];
	while (cur != (FAllocHeader *)0) {
		if ((cur->size_flags & FALLOC_SIZE_MASK) >= total_needed) {
			return cur;
		}
		cur = cur->next_free;
	}

	/* 2. Any non-empty bucket > bidx is 100% guaranteed to fit in O(1) */
	if (bidx + 1 < FALLOC_BUCKET_COUNT) {
		mask = arena->free_bitmap & (~0U << (bidx + 1));
		if (mask != 0) {
			return arena->buckets[falloc_ctz32(mask)];
		}
	}

	return (FAllocHeader *)0;
}

static ErrorFAlloc
falloc_alloc(void **out, FAlloc *arena, usz len, usz align)
{
	usz          a;
	usz          nlen;
	usz          align_pad;
	usz          needed;
	int          warn_align;
	int          warn_len;
	FAllocHeader *blk;
	usz          blk_sz;
	usz          prev_flag;
	u8           *pay_ptr;
	usz          front_split;
	FAllocHeader *next_phys;

	if (out == (void **)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = falloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	needed = (FALLOC_HDR_ALLOC_SZ + nlen + (sizeof(usz) - 1)) &
	         ~(sizeof(usz) - 1);
	if (needed < FALLOC_MIN_BLOCK) {
	    needed = FALLOC_MIN_BLOCK;
	}

	/* Worst-case front-split cushion when alignment exceeds sizeof(usz) */
	align_pad = (a > sizeof(usz)) ? (FALLOC_MIN_BLOCK + a) : 0;

	blk = falloc_find_fit(arena, needed + align_pad);
	if (blk == (FAllocHeader *)0) {
		return FALLOC_ERROR_OUT_OF_MEMORY;
	}

	falloc_remove_free(arena, blk);
	blk_sz = blk->size_flags & FALLOC_SIZE_MASK;
	prev_flag = blk->size_flags & FALLOC_FLAG_PREV_FREE;

	/* Compute aligned payload address inside blk */
	pay_ptr = (u8 *)blk + FALLOC_HDR_ALLOC_SZ;
	front_split = TSTD_ALIGN_PAD((usz)pay_ptr, a);
	while (front_split > 0 && front_split < FALLOC_MIN_BLOCK) {
		front_split += a;
	}

	if (front_split >= FALLOC_MIN_BLOCK &&
	    blk_sz >= (front_split + needed)) {
		FAllocHeader *new_blk;

		if ((prev_flag & FALLOC_FLAG_PREV_FREE) != 0) {
			usz          prev_sz;
			FAllocHeader *prev_phys;
			usz          pflags;

			prev_sz = *((usz *)((u8 *)blk - sizeof(usz)));
			prev_phys = (FAllocHeader *)((u8 *)blk - prev_sz);
			pflags = prev_phys->size_flags & FALLOC_FLAG_PREV_FREE;

			falloc_remove_free(arena, prev_phys);
			TSTD_MEMZERO(blk, sizeof(FAllocHeader));
			prev_phys->size_flags = (prev_sz + front_split) | pflags;
			falloc_insert_free(arena, prev_phys);
		} else {
			blk->size_flags = front_split;
			falloc_insert_free(arena, blk);
		}

		new_blk = (FAllocHeader *)((u8 *)blk + front_split);
		blk_sz -= front_split;
		blk = new_blk;
		prev_flag = FALLOC_FLAG_PREV_FREE;
		pay_ptr = (u8 *)blk + FALLOC_HDR_ALLOC_SZ;
	}

	/* Safe unsigned check: split tail only if blk_sz >= needed + FALLOC_MIN_BLOCK */
	if (blk_sz >= (needed + FALLOC_MIN_BLOCK)) {
		usz          rem;
		FAllocHeader *tail_blk;

		rem = blk_sz - needed;
		tail_blk = (FAllocHeader *)((u8 *)blk + needed);
		tail_blk->size_flags = rem;
		falloc_insert_free(arena, tail_blk);

		next_phys = (FAllocHeader *)((u8 *)tail_blk + rem);
		if ((u8 *)next_phys < (arena->data.p8 + arena->blen)) {
			next_phys->size_flags |= FALLOC_FLAG_PREV_FREE;
		}
		blk_sz = needed;
	} else {
		next_phys = (FAllocHeader *)((u8 *)blk + blk_sz);
		if ((u8 *)next_phys < (arena->data.p8 + arena->blen)) {
			next_phys->size_flags &= ~FALLOC_FLAG_PREV_FREE;
		}
	}

	blk->size_flags = blk_sz | FALLOC_FLAG_IN_USE | prev_flag;

	/* ZII: zero-initialize entire allocated payload */
	TSTD_MEMZERO(pay_ptr, blk_sz - FALLOC_HDR_ALLOC_SZ);
	*out = (void *)pay_ptr;

	if (warn_align && warn_len) {
		return FALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return FALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return FALLOC_OK_OR_NEQ;
}

static ErrorFAlloc
falloc_free(FAlloc *arena, void *ptr)
{
	u8           *p;
	u8           *heap_start;
	u8           *heap_end;
	FAllocHeader *blk;
	usz          blk_sz;
	FAllocHeader *next_phys;

	if (arena == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return FALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	heap_start = arena->data.p8;
	heap_end = heap_start + arena->blen;

	if (p < (heap_start + FALLOC_HDR_ALLOC_SZ) || p >= heap_end ||
	    TSTD_ALIGN_OVER((usz)p, sizeof(usz)) != 0) {
		return FALLOC_ERROR_INVALID_POINTER;
	}

	blk = (FAllocHeader *)(p - FALLOC_HDR_ALLOC_SZ);
	blk_sz = blk->size_flags & FALLOC_SIZE_MASK;

	if (blk_sz == 0) {
		return FALLOC_ERROR_DOUBLE_FREE;
	}
	if (blk_sz < FALLOC_MIN_BLOCK ||
	    ((u8 *)blk + blk_sz) > heap_end) {
		return FALLOC_ERROR_INVALID_POINTER;
	}
	if ((blk->size_flags & FALLOC_FLAG_IN_USE) == 0) {
		return FALLOC_ERROR_DOUBLE_FREE;
	}

	/* ZII: wipe payload bytes before coalescing */
	TSTD_MEMZERO(p, blk_sz - FALLOC_HDR_ALLOC_SZ);
	blk->size_flags &= ~FALLOC_FLAG_IN_USE;

	/* 1. Coalesce with right physical neighbor if free */
	next_phys = (FAllocHeader *)((u8 *)blk + blk_sz);
	if ((u8 *)next_phys < heap_end &&
	    (next_phys->size_flags & FALLOC_FLAG_IN_USE) == 0) {
		usz next_sz;

		next_sz = next_phys->size_flags & FALLOC_SIZE_MASK;
		falloc_remove_free(arena, next_phys);
		TSTD_MEMZERO(next_phys, sizeof(FAllocHeader));
		blk_sz += next_sz;
	}

	/* 2. Coalesce with left physical neighbor if PREV_FREE is set */
	if ((blk->size_flags & FALLOC_FLAG_PREV_FREE) != 0) {
		usz          prev_sz;
		FAllocHeader *prev_phys;
		usz          prev_flags;

		prev_sz = *((usz *)((u8 *)blk - sizeof(usz)));
		prev_phys = (FAllocHeader *)((u8 *)blk - prev_sz);
		prev_flags = prev_phys->size_flags & FALLOC_FLAG_PREV_FREE;

		falloc_remove_free(arena, prev_phys);
		TSTD_MEMZERO(blk, sizeof(FAllocHeader));
		blk = prev_phys;
		blk_sz += prev_sz;
		blk->size_flags = blk_sz | prev_flags;
	} else {
		blk->size_flags = blk_sz;
	}

	/* Notify next physical neighbor that its left neighbor is now free */
	next_phys = (FAllocHeader *)((u8 *)blk + blk_sz);
	if ((u8 *)next_phys < heap_end) {
		next_phys->size_flags |= FALLOC_FLAG_PREV_FREE;
	}

	falloc_insert_free(arena, blk);
	return FALLOC_OK_OR_NEQ;
}

static ErrorFAlloc
falloc_realloc(void **out, FAlloc *arena, void *oldbuf, usz len, usz align)
{
	u8           *p;
	u8           *heap_start;
	u8           *heap_end;
	FAllocHeader *blk;
	usz          blk_sz;
	usz          old_cap;
	usz          a;
	usz          nlen;
	void         *new_ptr;
	ErrorFAlloc  err;

	if (out == (void **)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = falloc_alloc(out, arena, len, align);
		if (err == FALLOC_OK_OR_NEQ) {
			return FALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	p = (u8 *)oldbuf;
	heap_start = arena->data.p8;
	heap_end = heap_start + arena->blen;

	if (p < (heap_start + FALLOC_HDR_ALLOC_SZ) || p >= heap_end ||
	    TSTD_ALIGN_OVER((usz)p, sizeof(usz)) != 0) {
		return FALLOC_ERROR_INVALID_POINTER;
	}

	blk = (FAllocHeader *)(p - FALLOC_HDR_ALLOC_SZ);
	blk_sz = blk->size_flags & FALLOC_SIZE_MASK;
	if (blk_sz < FALLOC_MIN_BLOCK || ((u8 *)blk + blk_sz) > heap_end ||
	    (blk->size_flags & FALLOC_FLAG_IN_USE) == 0) {
		return FALLOC_ERROR_INVALID_POINTER;
	}

	old_cap = blk_sz - FALLOC_HDR_ALLOC_SZ;
	a = TSTD_IS_POW2(align) ? align : falloc_next_pow2(align);
	nlen = (TSTD_ALIGN_OVER(len, a) != 0)
	       ? (len + TSTD_ALIGN_PAD(len, a)) : len;

	/* Fast path: existing block already satisfies alignment and size */
	if (nlen <= old_cap && TSTD_ALIGN_OVER((usz)p, a) == 0) {
		if (len < old_cap) {
			/* ZII: wipe shrunk tail bytes [len .. old_cap) */
			TSTD_MEMZERO(p + len, old_cap - len);
		}
		*out = oldbuf;
		return TSTD_IS_POW2(align)
		       ? FALLOC_OK_OR_NEQ
		       : FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}

	/* General path: allocate new block, copy old data, and free old block */
	new_ptr = (void *)0;
	err = falloc_alloc(&new_ptr, arena, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}

	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	falloc_free(arena, oldbuf);

	*out = new_ptr;
	return err;
}

static usz
fslab_bucket_index(usz eff_size)
{
	usz idx;
	usz cap;

	idx = 0;
	cap = (usz)1 << FSLAB_MIN_SHIFT;
	while (cap < eff_size && (idx + 1) < FSLAB_BUCKET_COUNT) {
		cap <<= 1;
		idx++;
	}
	return idx;
}

static FSlabHeader*
fslab_grow_bucket(FSlabAlloc *cache, usz bucket_idx, ErrorFAlloc *err_out)
{
	usz         slot_size;
	usz         hdr_pad;
	usz         count;
	usz         i;
	void        *raw_slab;
	u8          *base;
	FSlabHeader *hdr;
	FSlabNode   *head;

	slot_size = (usz)1 << (FSLAB_MIN_SHIFT + bucket_idx);
	hdr_pad = sizeof(FSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(FSlabHeader), slot_size);
	if (hdr_pad + slot_size > cache->slab_size) {
		*err_out = FALLOC_ERROR_OUT_OF_MEMORY;
		return (FSlabHeader *)0;
	}

	raw_slab = (void *)0;
	*err_out = falloc_alloc(&raw_slab, cache->backing,
	                        cache->slab_size, cache->slab_size);
	if (raw_slab == (void *)0) {
		return (FSlabHeader *)0;
	}

	base = (u8 *)raw_slab;
	hdr = (FSlabHeader *)base;
	count = (cache->slab_size - hdr_pad) / slot_size;

	head = (FSlabNode *)0;
	i = count;
	while (i > 0) {
		u8        *slot_ptr;
		FSlabNode *node;
		u32       *tag;

		i--;
		slot_ptr = base + hdr_pad + (i * slot_size);
		node = (FSlabNode *)slot_ptr;
		node->next = head;
		tag = (u32 *)(slot_ptr + sizeof(void *));
		*tag = FSLAB_FREE_SENTINEL;
		head = node;
	}

	hdr->prev = (FSlabHeader *)0;
	hdr->next = cache->buckets[bucket_idx];
	if (cache->buckets[bucket_idx] != (FSlabHeader *)0) {
		cache->buckets[bucket_idx]->prev = hdr;
	}
	hdr->free_head = head;
	hdr->bucket_idx = bucket_idx;
	hdr->slot_size = slot_size;
	hdr->capacity = count;
	hdr->used_count = 0;
	hdr->magic = FSLAB_MAGIC_TAG;

	cache->buckets[bucket_idx] = hdr;
	*err_out = FALLOC_OK_OR_NEQ;
	return hdr;
}

static ErrorFAlloc
fslab_init(FSlabAlloc *out, FAlloc *backing, usz slab_size)
{
	usz ssz;
	usz i;
	int warn_align;

	if (out == (FSlabAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (backing == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (backing->data.ptr == (void *)0 || backing->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	warn_align = 0;
	ssz = (slab_size == 0) ? FSLAB_DEFAULT_SLAB : slab_size;
	if (!TSTD_IS_POW2(ssz)) {
		ssz = falloc_next_pow2(ssz);
		warn_align = 1;
	}
	if (ssz < ((usz)1 << (FSLAB_MAX_SHIFT + 1))) {
		ssz = (usz)1 << (FSLAB_MAX_SHIFT + 1);
		warn_align = 1;
	}

	out->backing = backing;
	out->slab_size = ssz;
	for (i = 0; i < FSLAB_BUCKET_COUNT; i++) {
		out->buckets[i] = (FSlabHeader *)0;
	}

	return warn_align
	       ? FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : FALLOC_OK_OR_NEQ;
}

static ErrorFAlloc
fslab_reset(FSlabAlloc *cache)
{
	usz i;

	if (cache == (FSlabAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (FAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	for (i = 0; i < FSLAB_BUCKET_COUNT; i++) {
		cache->buckets[i] = (FSlabHeader *)0;
	}
	return falloc_reset(cache->backing);
}

static ErrorFAlloc
fslab_alloc(void **out, FSlabAlloc *cache, usz len, usz align)
{
	usz         a;
	usz         eff;
	usz         bidx;
	int         warn_align;
	FSlabHeader *slab;
	FSlabNode   *node;
	ErrorFAlloc err;

	if (out == (void **)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (FSlabAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (FAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = falloc_next_pow2(a);
		warn_align = 1;
	}

	

eff = (len > a) ? len : a;
	if (eff < ((usz)1 << FSLAB_MIN_SHIFT)) {
		eff = (usz)1 << FSLAB_MIN_SHIFT;
	}

	/* Oversized allocations (> 8192B) pass straight through to backing FAlloc */
	if (eff > ((usz)1 << FSLAB_MAX_SHIFT)) {
		return falloc_alloc(out, cache->backing, len, align);
	}

	bidx = fslab_bucket_index(eff);

	slab = cache->buckets[bidx];
	while (slab != (FSlabHeader *)0 && slab->free_head == (FSlabNode *)0) {
		slab = slab->next;
	}

	if (slab == (FSlabHeader *)0) {
		slab = fslab_grow_bucket(cache, bidx, &err);
		if (slab == (FSlabHeader *)0) {
			return err;
		}
	}

	node = slab->free_head;
	slab->free_head = node->next;
	slab->used_count++;

	/* ZII: wipe intrusive free-list links before returning slot */
	TSTD_MEMZERO((void *)node, slab->slot_size);
	*out = (void *)node;

	return warn_align
	       ? FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : FALLOC_OK_OR_NEQ;
}

static FSlabHeader*
fslab_find_owner(FSlabAlloc *cache, void *ptr, usz *slot_off_out)
{
	u8          *p;
	u8          *heap_start;
	u8          *heap_end;
	usz         mask;
	FSlabHeader *cand;
	usz         hdr_pad;
	usz         rel;

	p = (u8 *)ptr;
	heap_start = cache->backing->data.p8;
	heap_end = heap_start + cache->backing->blen;

	if (p < heap_start || p >= heap_end) {
		return (FSlabHeader *)0;
	}

	mask = ~(cache->slab_size - 1);
	cand = (FSlabHeader *)((usz)p & mask);
	if ((u8 *)cand < heap_start ||
	    ((u8 *)cand + cache->slab_size) > heap_end ||
	    cand->magic != FSLAB_MAGIC_TAG ||
	    cand->bucket_idx >= FSLAB_BUCKET_COUNT) {
		return (FSlabHeader *)0;
	}

	hdr_pad = sizeof(FSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(FSlabHeader), cand->slot_size);
	rel = (usz)(p - (u8 *)cand);
	if (rel < hdr_pad) {
		return (FSlabHeader *)0;
	}

	*slot_off_out = rel - hdr_pad;
	return cand;
}

static ErrorFAlloc
fslab_free(FSlabAlloc *cache, void *ptr)
{
	u8          *p;
	u8          *heap_start;
	u8          *heap_end;
	FSlabHeader *slab;
	usz         slot_rel;
	FSlabNode   *node;
	u32         *tag;

	if (cache == (FSlabAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (FAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return FALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	heap_start = cache->backing->data.p8;
	heap_end = heap_start + cache->backing->blen;

	if (p < heap_start || p >= heap_end) {
		return FALLOC_ERROR_INVALID_POINTER;
	}

	slot_rel = 0;
	slab = fslab_find_owner(cache, ptr, &slot_rel);
	if (slab == (FSlabHeader *)0) {
		/* Check if ptr is a valid FAlloc pass-through block header (blk_sz != 0) */
		if (p >= (heap_start + FALLOC_HDR_ALLOC_SZ) &&
		    TSTD_ALIGN_OVER((usz)p, sizeof(usz)) == 0) {
			FAllocHeader *blk;
			usz          blk_sz;

			blk = (FAllocHeader *)(p - FALLOC_HDR_ALLOC_SZ);
			blk_sz = blk->size_flags & FALLOC_SIZE_MASK;
			if (blk_sz >= FALLOC_MIN_BLOCK &&
			    ((u8 *)blk + blk_sz) <= heap_end) {
				return falloc_free(cache->backing, ptr);
			}
		}
		return FALLOC_ERROR_DOUBLE_FREE;
	}

	if ((slot_rel % slab->slot_size) != 0 ||
	    (slot_rel / slab->slot_size) >= slab->capacity) {
		return FALLOC_ERROR_INVALID_POINTER;
	}

	tag = (u32 *)(p + sizeof(void *));
	if (*tag == FSLAB_FREE_SENTINEL) {
		FSlabNode *cur;

		cur = slab->free_head;
		while (cur != (FSlabNode *)0) {
			if ((void *)cur == ptr) {
				return FALLOC_ERROR_DOUBLE_FREE;
			}
			cur = cur->next;
		}
	}

	/* ZII: wipe freed slot, then push onto slab's intrusive free list */
	TSTD_MEMZERO(ptr, slab->slot_size);
	node = (FSlabNode *)ptr;
	node->next = slab->free_head;
	*tag = FSLAB_FREE_SENTINEL;
	slab->free_head = node;
	slab->used_count--;

	/* Reclaim empty slab back to FAlloc so adjacent slabs can coalesce! */
	if (slab->used_count == 0) {
		if (slab->prev != (FSlabHeader *)0) {
			slab->prev->next = slab->next;
		} else {
			cache->buckets[slab->bucket_idx] = slab->next;
		}
		if (slab->next != (FSlabHeader *)0) {
			slab->next->prev = slab->prev;
		}
		return falloc_free(cache->backing, (void *)slab);
	}

	return FALLOC_OK_OR_NEQ;
}

static ErrorFAlloc
fslab_realloc(void **out, FSlabAlloc *cache, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         eff;
	FSlabHeader *slab;
	usz         slot_rel;
	usz         old_cap;
	void        *new_ptr;
	ErrorFAlloc err;

	if (out == (void **)0) {
		return FALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (FSlabAlloc *)0) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (FAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen < FALLOC_MIN_BLOCK) {
		return FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = fslab_alloc(out, cache, len, align);
		if (err == FALLOC_OK_OR_NEQ) {
			return FALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	a = TSTD_IS_POW2(align) ? align : falloc_next_pow2(align);
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << FSLAB_MIN_SHIFT)) {
		eff = (usz)1 << FSLAB_MIN_SHIFT;
	}

	slot_rel = 0;
	slab = fslab_find_owner(cache, oldbuf, &slot_rel);
	if (slab != (FSlabHeader *)0) {
		if ((slot_rel % slab->slot_size) != 0 ||
		    (slot_rel / slab->slot_size) >= slab->capacity) {
			return FALLOC_ERROR_INVALID_POINTER;
		}
		old_cap = slab->slot_size;

		if (eff <= old_cap && TSTD_ALIGN_OVER((usz)oldbuf, a) == 0) {
			if (len < old_cap) {
				TSTD_MEMZERO((u8 *)oldbuf + len,
				             old_cap - len);
			}
			*out = oldbuf;
			return TSTD_IS_POW2(align)
			       ? FALLOC_OK_OR_NEQ
			       : FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
	} else {
		/* Oversized pass-through block -> delegate directly to falloc_realloc */
		return falloc_realloc(out, cache->backing, oldbuf, len, align);
	}

	new_ptr = (void *)0;
	err = fslab_alloc(&new_ptr, cache, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}

	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	fslab_free(cache, oldbuf);

	*out = new_ptr;
	return err;
}

#endif /* INCLUDE_ALLOC_FALLOC_H */

