#ifndef INCLUDE_ALLOC_PALLOC_H
#define INCLUDE_ALLOC_PALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 193
* For The Function Prototypes: Goto Line 297
* 
* PAlloc, or Pool Allocation, is a data structure for memory management.
* As the name suggests, it provides memory in a pool, which is fixed size
* based on the provided chunk size. The beauty of this data structure is
* that obtaining memory is VERY Fast [O(1) with very little instructions].
* This can be used for reusing data and freeing them when you are done,
* unlike LAlloc which resets all the memory and SAlloc which pops the memory
*
* This file has these designs in mind:
*    - PAlloc usage should not be complex to use.
*    - PAlloc should be completely standalone with no external dependencies
*    - PAlloc setup should allow CPU features through defines.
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
#define PALLOC_FREE_SENTINEL 0xF2EE9001U

#define PSLAB_MIN_SHIFT     4U   /* 16 bytes minimum slot */
#define PSLAB_MAX_SHIFT     13U  /* 8192 bytes maximum slab slot */
#define PSLAB_BUCKET_COUNT  10U  /* 16, 32, 64, 128, 256, 512, 1K, 2K, 4K, 8K */
#define PSLAB_MAGIC_TAG     0x50534C42U /* "PSLB" */
#define PSLAB_FREE_SENTINEL 0xF2EE9002U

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
} PAllocData;

typedef struct PAllocNode {
	struct PAllocNode *next;
} PAllocNode;

typedef struct {
	PAllocData data;       /* Aligned base of usable slot array */
	PAllocNode *free_head; /* Head of O(1) intrusive LIFO free list */
	usz        blen;       /* Total usable aligned buffer length */
	usz        slot_size;  /* Aligned stride per slot in bytes */
	usz        align;      /* Effective power-of-two slot alignment */
	usz        capacity;   /* Total number of slots in pool */
	usz        used_count; /* Number of currently allocated slots */
} PAlloc;

typedef struct PSlabNode {
	struct PSlabNode *next;
} PSlabNode;

typedef struct PSlabHeader {
	struct PSlabHeader *prev;      /* Previous slab in same bucket */
	struct PSlabHeader *next;      /* Next slab in same bucket */
	PSlabNode          *free_head; /* Intrusive LIFO free list of slots */
	usz                bucket_idx; /* Bucket index [0 .. PSLAB_BUCKET_COUNT - 1] */
	usz                slot_size;  /* Slot stride in bytes (power of two) */
	usz                capacity;   /* Total slots in this slab */
	usz                used_count; /* Currently active (allocated) slots */
	u32                magic;      /* Sanity tag identifying a valid PSlabHeader */
} PSlabHeader;

typedef struct {
	PAlloc      *backing;                    /* Backing page-frame PAlloc */
	usz         slab_size;                   /* Equals backing->slot_size */
	PSlabHeader *buckets[PSLAB_BUCKET_COUNT]; /* Head of slab list per size class */
} PSlabAlloc;

/* Note: Modify Here! */
#define PALLOC_ERRCODE(X)                                        \
X(PALLOC_ERROR_PARAMETER_OUT_IS_NULL)                            \
X(PALLOC_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
X(PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                  \
X(PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL)                   \
X(PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED)        \
X(PALLOC_ERROR_OUT_OF_MEMORY)                                    \
X(PALLOC_ERROR_INVALID_POINTER)                                  \
X(PALLOC_ERROR_DOUBLE_FREE)                                      \
X(PALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)   \
X(PALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)    \
X(PALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)         \
X(PALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)     \
X(PALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT)            \
X(PALLOC_ERROR_LAST)


#define PALLOC_ENUM_ITEM(name) name,
#define PALLOC_STRING_CASE(name) case name: return #name;

#define PALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                              \
	PALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	PALLOC_OK_OR_NEQ = 0,                                        \
	PALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(PALLOC_ENUM_ITEM)                                      \
	PALLOC_ERROR_COUNT                                           \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case PALLOC_OK_OR_NEQ: return "No Error";            \
		Items(PALLOC_STRING_CASE)                            \
		case PALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
PALLOC_CREATE_ERROR_CODES(ErrorPAlloc, pallocerr_tos, PALLOC_ERRCODE)

/***************************\
* Pool Allocator Prototypes *
\***************************/
static ErrorPAlloc
palloc_init(PAlloc *out, void *buf, usz len, usz chunk_size, usz align);

static ErrorPAlloc
palloc_alloc(void **out, PAlloc *pool);

static ErrorPAlloc
palloc_realloc(void **out, PAlloc *pool, void *oldbuf, usz len);

static ErrorPAlloc
palloc_free(PAlloc *pool, void *ptr);

static ErrorPAlloc
palloc_reset(PAlloc *pool);

/***********************************\
* Pool Slab Allocator Prototypes    *
\***********************************/
static ErrorPAlloc
pslab_init(PSlabAlloc *out, PAlloc *backing);

static ErrorPAlloc
pslab_alloc(void **out, PSlabAlloc *cache, usz len, usz align);

static ErrorPAlloc
pslab_realloc(void **out, PSlabAlloc *cache, void *oldbuf, usz len, usz align);

static ErrorPAlloc
pslab_free(PSlabAlloc *cache, void *ptr);

static ErrorPAlloc
pslab_reset(PSlabAlloc *cache);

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
palloc_next_pow2(usz v)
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

static void
palloc_rebuild_freelist(PAlloc *pool)
{
	PAllocNode *head;
	usz        i;

	head = (PAllocNode *)0;
	i = pool->capacity;
	while (i > 0) {
		u8         *slot_ptr;
		PAllocNode *node;
		u32        *tag;

		i--;
		slot_ptr = pool->data.p8 + (i * pool->slot_size);
		node = (PAllocNode *)slot_ptr;
		node->next = head;
		tag = (u32 *)(slot_ptr + sizeof(void *));
		*tag = PALLOC_FREE_SENTINEL;
		head = node;
	}
	pool->free_head = head;
	pool->used_count = 0;
}

static ErrorPAlloc
palloc_init(PAlloc *out, void *buf, usz len, usz chunk_size, usz align)
{
	usz a;
	usz min_stride;
	usz stride;
	usz pad;
	usz usable;
	usz cap;
	int warn_align;
	int warn_len;
	int warn_ptr;

	if (out == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0 || chunk_size == 0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = palloc_next_pow2(a);
		warn_align = 1;
	}

	/* Ensure each free slot can store PAllocNode + u32 double-free sentinel */
	min_stride = sizeof(void *) + sizeof(u32);
	stride = (chunk_size < min_stride) ? min_stride : chunk_size;
	warn_len = (stride != chunk_size) ? 1 : 0;

	if (TSTD_ALIGN_OVER(stride, a) != 0) {
		stride += TSTD_ALIGN_PAD(stride, a);
		warn_len = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	usable = len - pad;
	cap = usable / stride;
	if (cap == 0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* ZII: zero entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;

	out->data.ptr = (void *)((u8 *)buf + pad);
	out->blen = cap * stride;
	out->slot_size = stride;
	out->align = a;
	out->capacity = cap;
	palloc_rebuild_freelist(out);

	if (warn_ptr) {
		return PALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align && warn_len) {
		return PALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return PALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return PALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
palloc_reset(PAlloc *pool)
{
	if (pool == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (pool->data.ptr == (void *)0 || pool->blen == 0 ||
	    pool->slot_size == 0 || pool->capacity == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	TSTD_MEMZERO(pool->data.ptr, pool->blen);
	palloc_rebuild_freelist(pool);
	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
palloc_alloc(void **out, PAlloc *pool)
{
	PAllocNode *node;

	if (out == (void **)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (pool == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (pool->data.ptr == (void *)0 || pool->blen == 0 ||
	    pool->slot_size == 0 || pool->capacity == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (pool->free_head == (PAllocNode *)0 ||
	    pool->used_count >= pool->capacity) {
		return PALLOC_ERROR_OUT_OF_MEMORY;
	}

	node = pool->free_head;
	pool->free_head = node->next;
	pool->used_count++;

	/* ZII: wipe intrusive free-list pointer & sentinel before returning */
	TSTD_MEMZERO((void *)node, pool->slot_size);
	*out = (void *)node;
	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
palloc_free(PAlloc *pool, void *ptr)
{
	u8         *p;
	usz        rel;
	u32        *tag;
	PAllocNode *node;

	if (pool == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (pool->data.ptr == (void *)0 || pool->blen == 0 ||
	    pool->slot_size == 0 || pool->capacity == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return PALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p < pool->data.p8 || p >= (pool->data.p8 + pool->blen)) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	rel = (usz)(p - pool->data.p8);
	if ((rel % pool->slot_size) != 0) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	tag = (u32 *)(p + sizeof(void *));
	if (*tag == PALLOC_FREE_SENTINEL) {
		PAllocNode *cur;

		cur = pool->free_head;
		while (cur != (PAllocNode *)0) {
			if ((void *)cur == ptr) {
				return PALLOC_ERROR_DOUBLE_FREE;
			}
			cur = cur->next;
		}
	}

	/* ZII: wipe freed slot, then push onto intrusive LIFO free list */
	TSTD_MEMZERO(ptr, pool->slot_size);
	node = (PAllocNode *)ptr;
	node->next = pool->free_head;
	*tag = PALLOC_FREE_SENTINEL;
	pool->free_head = node;
	pool->used_count--;

	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
palloc_realloc(void **out, PAlloc *pool, void *oldbuf, usz len)
{
	u8          *p;
	usz         rel;
	ErrorPAlloc err;

	if (out == (void **)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (pool == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (pool->data.ptr == (void *)0 || pool->blen == 0 ||
	    pool->slot_size == 0 || pool->capacity == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		if (len > pool->slot_size) {
			return PALLOC_ERROR_OUT_OF_MEMORY;
		}
		err = palloc_alloc(out, pool);
		if (err == PALLOC_OK_OR_NEQ) {
			return PALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	p = (u8 *)oldbuf;
	if (p < pool->data.p8 || p >= (pool->data.p8 + pool->blen)) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	rel = (usz)(p - pool->data.p8);
	if ((rel % pool->slot_size) != 0) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	/* Fixed-size pool cannot grow an allocation beyond slot_size */
	if (len > pool->slot_size) {
		return PALLOC_ERROR_OUT_OF_MEMORY;
	}

	/* ZII: zero-initialize shrunk tail bytes [len .. slot_size) */
	if (len < pool->slot_size) {
		TSTD_MEMZERO(p + len, pool->slot_size - len);
	}

	*out = oldbuf;
	return PALLOC_OK_OR_NEQ;
}

#define PSLAB_MAGIC_TAG     0x50534C42U /* "PSLB" */
#define PSLAB_FREE_SENTINEL 0xF2EE9002U

static usz
pslab_bucket_index(usz eff_size)
{
	usz idx;
	usz cap;

	idx = 0;
	cap = (usz)1 << PSLAB_MIN_SHIFT;
	while (cap < eff_size && (idx + 1) < PSLAB_BUCKET_COUNT) {
		cap <<= 1;
		idx++;
	}
	return idx;
}

static PSlabHeader*
pslab_grow_bucket(PSlabAlloc *cache, usz bucket_idx, ErrorPAlloc *err_out)
{
	usz         slot_size;
	usz         hdr_pad;
	usz         count;
	usz         i;
	void        *raw_slab;
	u8          *base;
	PSlabHeader *hdr;
	PSlabNode   *head;

	slot_size = (usz)1 << (PSLAB_MIN_SHIFT + bucket_idx);
	hdr_pad = sizeof(PSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(PSlabHeader), slot_size);
	if (hdr_pad + slot_size > cache->slab_size) {
		*err_out = PALLOC_ERROR_OUT_OF_MEMORY;
		return (PSlabHeader *)0;
	}

	raw_slab = (void *)0;
	*err_out = palloc_alloc(&raw_slab, cache->backing);
	if (raw_slab == (void *)0) {
		return (PSlabHeader *)0;
	}

	base = (u8 *)raw_slab;
	hdr = (PSlabHeader *)base;
	count = (cache->slab_size - hdr_pad) / slot_size;

	head = (PSlabNode *)0;
	i = count;
	while (i > 0) {
		u8        *slot_ptr;
		PSlabNode *node;
		u32       *tag;

		i--;
		slot_ptr = base + hdr_pad + (i * slot_size);
		node = (PSlabNode *)slot_ptr;
		node->next = head;
		tag = (u32 *)(slot_ptr + sizeof(void *));
		*tag = PSLAB_FREE_SENTINEL;
		head = node;
	}

	hdr->prev = (PSlabHeader *)0;
	hdr->next = cache->buckets[bucket_idx];
	if (cache->buckets[bucket_idx] != (PSlabHeader *)0) {
		cache->buckets[bucket_idx]->prev = hdr;
	}
	hdr->free_head = head;
	hdr->bucket_idx = bucket_idx;
	hdr->slot_size = slot_size;
	hdr->capacity = count;
	hdr->used_count = 0;
	hdr->magic = PSLAB_MAGIC_TAG;

	cache->buckets[bucket_idx] = hdr;
	*err_out = PALLOC_OK_OR_NEQ;
	return hdr;
}

static ErrorPAlloc
pslab_init(PSlabAlloc *out, PAlloc *backing)
{
	usz i;
	usz min_slab;

	if (out == (PSlabAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (backing == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (backing->data.ptr == (void *)0 || backing->blen == 0 ||
	    backing->slot_size == 0 || backing->capacity == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	/* Backing pool slot_size must hold at least sizeof(PSlabHeader) + 16B */
	min_slab = sizeof(PSlabHeader) +
	           TSTD_ALIGN_PAD(sizeof(PSlabHeader), 16) + 16;
	if (backing->slot_size < min_slab) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	out->backing = backing;
	out->slab_size = backing->slot_size;
	for (i = 0; i < PSLAB_BUCKET_COUNT; i++) {
		out->buckets[i] = (PSlabHeader *)0;
	}

	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
pslab_reset(PSlabAlloc *cache)
{
	usz i;

	if (cache == (PSlabAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (PAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	for (i = 0; i < PSLAB_BUCKET_COUNT; i++) {
		cache->buckets[i] = (PSlabHeader *)0;
	}
	return palloc_reset(cache->backing);
}

static ErrorPAlloc
pslab_alloc(void **out, PSlabAlloc *cache, usz len, usz align)
{
	usz         a;
	usz         eff;
	usz         bidx;
	int         warn_align;
	PSlabHeader *slab;
	PSlabNode   *node;
	ErrorPAlloc err;

	if (out == (void **)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (PSlabAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (PAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = palloc_next_pow2(a);
		warn_align = 1;
	}

	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << PSLAB_MIN_SHIFT)) {
		eff = (usz)1 << PSLAB_MIN_SHIFT;
	}

	/* If object fits directly in a whole backing pool slot (when > 8KB), pass through */
	if (eff > ((usz)1 << PSLAB_MAX_SHIFT)) {
		if (eff > cache->slab_size || a > cache->backing->align) {
			return PALLOC_ERROR_OUT_OF_MEMORY;
		}
		return palloc_alloc(out, cache->backing);
	}

	bidx = pslab_bucket_index(eff);

	slab = cache->buckets[bidx];
	while (slab != (PSlabHeader *)0 && slab->free_head == (PSlabNode *)0) {
		slab = slab->next;
	}

	if (slab == (PSlabHeader *)0) {
		slab = pslab_grow_bucket(cache, bidx, &err);
		if (slab == (PSlabHeader *)0) {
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
	       ? PALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : PALLOC_OK_OR_NEQ;
}

static PSlabHeader*
pslab_find_owner(PSlabAlloc *cache, void *ptr, usz *slot_off_out)
{
	u8          *p;
	u8          *pool_start;
	u8          *pool_end;
	usz         frame_idx;
	PSlabHeader *cand;
	usz         hdr_pad;
	usz         rel;

	p = (u8 *)ptr;
	pool_start = cache->backing->data.p8;
	pool_end = pool_start + cache->backing->blen;

	if (p < pool_start || p >= pool_end) {
		return (PSlabHeader *)0;
	}

	/* Locate owning PAlloc slot base via integer division by slab_size */
	frame_idx = (usz)(p - pool_start) / cache->slab_size;
	cand = (PSlabHeader *)(pool_start + (frame_idx * cache->slab_size));

	if (cand->magic != PSLAB_MAGIC_TAG ||
	    cand->bucket_idx >= PSLAB_BUCKET_COUNT) {
		return (PSlabHeader *)0;
	}

	hdr_pad = sizeof(PSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(PSlabHeader), cand->slot_size);
	rel = (usz)(p - (u8 *)cand);
	if (rel < hdr_pad) {
		return (PSlabHeader *)0;
	}

	*slot_off_out = rel - hdr_pad;
	return cand;
}

static ErrorPAlloc
pslab_free(PSlabAlloc *cache, void *ptr)
{
	u8          *p;
	u8          *pool_start;
	u8          *pool_end;
	PSlabHeader *slab;
	usz         slot_rel;
	PSlabNode   *node;
	u32         *tag;

	if (cache == (PSlabAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (PAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return PALLOC_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	pool_start = cache->backing->data.p8;
	pool_end = pool_start + cache->backing->blen;

	if (p < pool_start || p >= pool_end) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	slot_rel = 0;
	slab = pslab_find_owner(cache, ptr, &slot_rel);
	if (slab == (PSlabHeader *)0) {
		/* Whole-frame pass-through must be aligned to slab_size;
		   an unaligned interior pointer means its slab was already reclaimed! */
		if (((usz)(p - pool_start) % cache->slab_size) != 0) {
			return PALLOC_ERROR_DOUBLE_FREE;
		}
		return palloc_free(cache->backing, ptr);
	}

	if ((slot_rel % slab->slot_size) != 0 ||
	    (slot_rel / slab->slot_size) >= slab->capacity) {
		return PALLOC_ERROR_INVALID_POINTER;
	}

	tag = (u32 *)(p + sizeof(void *));
	if (*tag == PSLAB_FREE_SENTINEL) {
		PSlabNode *cur;

		cur = slab->free_head;
		while (cur != (PSlabNode *)0) {
			if ((void *)cur == ptr) {
				return PALLOC_ERROR_DOUBLE_FREE;
			}
			cur = cur->next;
		}
	}

	/* ZII: wipe freed slot, then push onto slab's intrusive free list */
	TSTD_MEMZERO(ptr, slab->slot_size);
	node = (PSlabNode *)ptr;
	node->next = slab->free_head;
	*tag = PSLAB_FREE_SENTINEL;
	slab->free_head = node;
	slab->used_count--;

	/* Cross-size-class reclamation: return completely empty slab to backing PAlloc! */
	if (slab->used_count == 0) {
		if (slab->prev != (PSlabHeader *)0) {
			slab->prev->next = slab->next;
		} else {
			cache->buckets[slab->bucket_idx] = slab->next;
		}
		if (slab->next != (PSlabHeader *)0) {
			slab->next->prev = slab->prev;
		}
		return palloc_free(cache->backing, (void *)slab);
	}

	return PALLOC_OK_OR_NEQ;
}

static ErrorPAlloc
pslab_realloc(void **out, PSlabAlloc *cache, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         eff;
	PSlabHeader *slab;
	usz         slot_rel;
	usz         old_cap;
	void        *new_ptr;
	ErrorPAlloc err;

	if (out == (void **)0) {
		return PALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (PSlabAlloc *)0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL;
	}
	if (cache->backing == (PAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = pslab_alloc(out, cache, len, align);
		if (err == PALLOC_OK_OR_NEQ) {
			return PALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	a = TSTD_IS_POW2(align) ? align : palloc_next_pow2(align);
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << PSLAB_MIN_SHIFT)) {
		eff = (usz)1 << PSLAB_MIN_SHIFT;
	}

	slot_rel = 0;
	slab = pslab_find_owner(cache, oldbuf, &slot_rel);
	if (slab != (PSlabHeader *)0) {
		if ((slot_rel % slab->slot_size) != 0 ||
		    (slot_rel / slab->slot_size) >= slab->capacity) {
			return PALLOC_ERROR_INVALID_POINTER;
		}
		old_cap = slab->slot_size;

		if (eff <= old_cap && TSTD_ALIGN_OVER((usz)oldbuf, a) == 0) {
			if (len < old_cap) {
				TSTD_MEMZERO((u8 *)oldbuf + len,
				             old_cap - len);
			}
			*out = oldbuf;
			return TSTD_IS_POW2(align)
			       ? PALLOC_OK_OR_NEQ
			       : PALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
	} else {
		u8  *pool_start;
		usz rel;

		pool_start = cache->backing->data.p8;
		if ((u8 *)oldbuf < pool_start ||
		    (u8 *)oldbuf >= (pool_start + cache->backing->blen)) {
			return PALLOC_ERROR_INVALID_POINTER;
		}
		rel = (usz)((u8 *)oldbuf - pool_start);
		if ((rel % cache->slab_size) != 0) {
			return PALLOC_ERROR_INVALID_POINTER;
		}
		old_cap = cache->slab_size;
	}

	new_ptr = (void *)0;
	err = pslab_alloc(&new_ptr, cache, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}
	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	pslab_free(cache, oldbuf);
	*out = new_ptr;
	return err;
}

#endif /* INCLUDE_ALLOC_PALLOC_H */

