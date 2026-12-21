#ifndef INCLUDE_ALLOC_BALLOC_H
#define INCLUDE_ALLOC_BALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 191
* For The Function Prototypes: Goto Line 295
* 
* BAlloc, or Buddyr Allocator, is a data structure for memory management.
* As the name suggests, it provides memory by breaking down pairs of memory
* by the power of 2. The beauty of this is no matter what, you can break
* down memory into page sizes (As page sizes are also power of 2).
* 
*
* This file has these designs in mind:
*    - BAlloc usage should not be complex to use.
*    - BAlloc should be completely standalone with no external dependencies
*    - BAlloc setup should allow CPU features through defines.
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
#define BUDDY_MIN_SHIFT  5U   /* 32 bytes minimum leaf block */
#define BUDDY_MAX_ORDERS 26U  /* Up to 32B * 2^25 = 1 GB buddy arena */
#define BSLAB_MIN_SHIFT     4U     /* 16 bytes minimum slot */
#define BSLAB_MAX_SHIFT     13U    /* 8192 bytes maximum slab slot */
#define BSLAB_BUCKET_COUNT  10U    /* 16, 32, 64, 128, 256, 512, 1K, 2K, 4K, 8K */
#define BSLAB_DEFAULT_SLAB  16384U /* 16 KB default slab size */
#define BSLAB_MAGIC_TAG     0x42534C42U /* "BSLB" */
#define BSLAB_FREE_SENTINEL 0xF2EE9004U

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
} BuddyData;

typedef struct BuddyNode {
	struct BuddyNode *prev;
	struct BuddyNode *next;
} BuddyNode;

typedef struct {
	BuddyData data;                        /* Power-of-two aligned buddy heap base */
	usz       blen;                        /* Power-of-two buddy heap size */
	usz       min_shift;                   /* Log2 of leaf block size (default 5 -> 32B) */
	usz       max_order;                   /* Highest order (blen == 1 << (min_shift + max_order)) */
	u8        *split_bits;                 /* 1 bit per tree node: 1 if split */
	u8        *free_bits;                  /* 1 bit per tree node: 1 if in free_lists */
	BuddyNode *free_lists[BUDDY_MAX_ORDERS]; /* Segregated free list per order */
} BuddyAlloc;

typedef struct BSlabNode {
	struct BSlabNode *next;
} BSlabNode;

typedef struct BSlabHeader {
	struct BSlabHeader *prev;      /* Previous slab in same bucket */
	struct BSlabHeader *next;      /* Next slab in same bucket */
	BSlabNode          *free_head; /* Intrusive LIFO free list of slots */
	usz                bucket_idx; /* Bucket index [0 .. BSLAB_BUCKET_COUNT - 1] */
	usz                slot_size;  /* Slot stride in bytes (power of two) */
	usz                capacity;   /* Total slots in this slab */
	usz                used_count; /* Currently active (allocated) slots */
	u32                magic;      /* Sanity tag identifying a valid BSlabHeader */
} BSlabHeader;

typedef struct {
	BuddyAlloc  *backing;                    /* Backing buddy allocator */
	usz         slab_size;                   /* Power-of-two slab size (e.g. 16384) */
	BSlabHeader *buckets[BSLAB_BUCKET_COUNT]; /* Head of slab list per size class */
} BSlabAlloc;

#define BUDDY_ERRCODE(X)                                         \
X(BUDDY_ERROR_PARAMETER_OUT_IS_NULL)                             \
X(BUDDY_ERROR_PARAMETER_BUFFER_IS_NULL)                          \
X(BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                   \
X(BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL)                     \
X(BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED)          \
X(BUDDY_ERROR_OUT_OF_MEMORY)                                     \
X(BUDDY_ERROR_INVALID_POINTER)                                   \
X(BUDDY_ERROR_DOUBLE_FREE)                                       \
X(BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)    \
X(BUDDY_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)     \
X(BUDDY_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)          \
X(BUDDY_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)      \
X(BUDDY_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT)             \
X(BUDDY_ERROR_LAST)

#define BUDDY_ENUM_ITEM(name) name,
#define BUDDY_STRING_CASE(name) case name: return #name;

#define BUDDY_CREATE_ERROR_CODES(EnumName, FunctionName, Items)      \
typedef enum EnumName {                                              \
	BUDDY_CMP_LT_OR_ISEQ_NEG = -1,                               \
	BUDDY_OK_OR_NEQ = 0,                                         \
	BUDDY_CMP_GT_OR_ISEQ = 1,                                    \
	Items(BUDDY_ENUM_ITEM)                                       \
	BUDDY_ERROR_COUNT                                            \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case BUDDY_OK_OR_NEQ: return "No Error";             \
		Items(BUDDY_STRING_CASE)                             \
		case BUDDY_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
BUDDY_CREATE_ERROR_CODES(ErrorBuddy, buddyerr_tos, BUDDY_ERRCODE)

/*****************************\
* Buddy Allocator Prototypes  *
\*****************************/
static ErrorBuddy
buddy_init(BuddyAlloc *out, void *buf, usz len, usz align);

static ErrorBuddy
buddy_alloc(void **out, BuddyAlloc *arena, usz len, usz align);

static ErrorBuddy
buddy_realloc(void **out, BuddyAlloc *arena, void *oldbuf, usz len, usz align);

static ErrorBuddy
buddy_free(BuddyAlloc *arena, void *ptr);

static ErrorBuddy
buddy_reset(BuddyAlloc *arena);

/************************************\
* Buddy Slab Allocator Prototypes    *
\************************************/
static ErrorBuddy
bslab_init(BSlabAlloc *out, BuddyAlloc *backing, usz slab_size);

static ErrorBuddy
bslab_alloc(void **out, BSlabAlloc *cache, usz len, usz align);

static ErrorBuddy
bslab_realloc(void **out, BSlabAlloc *cache, void *oldbuf, usz len, usz align);

static ErrorBuddy
bslab_free(BSlabAlloc *cache, void *ptr);

static ErrorBuddy
bslab_reset(BSlabAlloc *cache);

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
buddy_next_pow2(usz v)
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
buddy_prev_pow2(usz v)
{
	if (v == 0) {
		return 0;
	}
	if (TSTD_IS_POW2(v)) {
		return v;
	}
	return buddy_next_pow2(v) >> 1;
}

static int
buddy_bit_get(const u8 *bits, usz idx)
{
	return (int)((bits[idx >> 3] >> (idx & 7U)) & 1U);
}

static void
buddy_bit_set(u8 *bits, usz idx)
{
	bits[idx >> 3] |= (u8)((u8)1 << (idx & 7U));
}

static void
buddy_bit_clr(u8 *bits, usz idx)
{
	bits[idx >> 3] &= (u8)~((u8)1 << (idx & 7U));
}

static usz
buddy_node_index(const BuddyAlloc *arena, usz order, usz offset)
{
	usz level;
	usz idx_in_level;

	level = arena->max_order - order;
	idx_in_level = offset >> (arena->min_shift + order);
	return ((usz)1 << level) + idx_in_level;
}

static void
buddy_list_push(BuddyAlloc *arena, usz order, usz offset)
{
	BuddyNode *node;
	usz       nidx;

	node = (BuddyNode *)(arena->data.p8 + offset);
	node->prev = (BuddyNode *)0;
	node->next = arena->free_lists[order];
	if (arena->free_lists[order] != (BuddyNode *)0) {
		arena->free_lists[order]->prev = node;
	}
	arena->free_lists[order] = node;

	nidx = buddy_node_index(arena, order, offset);
	buddy_bit_set(arena->free_bits, nidx);
}

static void
buddy_list_remove(BuddyAlloc *arena, usz order, usz offset)
{
	BuddyNode *node;
	usz       nidx;

	node = (BuddyNode *)(arena->data.p8 + offset);
	if (node->prev != (BuddyNode *)0) {
		node->prev->next = node->next;
	} else {
		arena->free_lists[order] = node->next;
	}
	if (node->next != (BuddyNode *)0) {
		node->next->prev = node->prev;
	}
	node->prev = (BuddyNode *)0;
	node->next = (BuddyNode *)0;

	nidx = buddy_node_index(arena, order, offset);
	buddy_bit_clr(arena->free_bits, nidx);
}

static ErrorBuddy
buddy_init(BuddyAlloc *out, void *buf, usz len, usz align)
{
	usz a;
	usz pad;
	usz rem;
	usz heap_sz;
	usz num_leaves;
	usz bit_bytes;
	usz max_ord;
	usz i;
	int warn_align;
	int warn_ptr;

	if (out == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (buf == (void *)0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = (align < ((usz)1 << BUDDY_MIN_SHIFT))
	    ? ((usz)1 << BUDDY_MIN_SHIFT) : align;
	if (!TSTD_IS_POW2(a)) {
		a = buddy_next_pow2(a);
		warn_align = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)buf, a);
	if (pad >= len) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	rem = len - pad;
	heap_sz = buddy_prev_pow2(rem);
	if (heap_sz < ((usz)1 << BUDDY_MIN_SHIFT)) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	/* Ensure heap_sz + (split_bits + free_bits) fits inside rem; step down 1 order if needed */
	num_leaves = heap_sz >> BUDDY_MIN_SHIFT;
	bit_bytes = ((num_leaves * 2) + 7) >> 3;
	if ((heap_sz + (bit_bytes * 2)) > rem) {
		heap_sz >>= 1;
		if (heap_sz < ((usz)1 << BUDDY_MIN_SHIFT)) {
			return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
		}
		num_leaves = heap_sz >> BUDDY_MIN_SHIFT;
		bit_bytes = ((num_leaves * 2) + 7) >> 3;
	}

	max_ord = 0;
	while (((usz)1 << (BUDDY_MIN_SHIFT + max_ord)) < heap_sz &&
	       (max_ord + 1) < BUDDY_MAX_ORDERS) {
		max_ord++;
	}

	/* ZII: zero entire caller-supplied buffer [buf .. buf + len) */
	TSTD_MEMZERO(buf, len);

	warn_ptr = (pad > 0) ? 1 : 0;

	out->data.ptr = (void *)((u8 *)buf + pad);
	out->blen = heap_sz;
	out->min_shift = BUDDY_MIN_SHIFT;
	out->max_order = max_ord;
	out->split_bits = out->data.p8 + heap_sz;
	out->free_bits = out->split_bits + bit_bytes;

	for (i = 0; i < BUDDY_MAX_ORDERS; i++) {
		out->free_lists[i] = (BuddyNode *)0;
	}
	buddy_list_push(out, max_ord, 0);

	if (warn_ptr) {
		return BUDDY_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT;
	}
	if (warn_align) {
		return BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
buddy_reset(BuddyAlloc *arena)
{
	usz num_leaves;
	usz bit_bytes;
	usz i;

	if (arena == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}

	num_leaves = arena->blen >> arena->min_shift;
	bit_bytes = ((num_leaves * 2) + 7) >> 3;

	TSTD_MEMZERO(arena->data.ptr, arena->blen + (bit_bytes * 2));
	for (i = 0; i < BUDDY_MAX_ORDERS; i++) {
		arena->free_lists[i] = (BuddyNode *)0;
	}
	buddy_list_push(arena, arena->max_order, 0);
	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
buddy_alloc(void **out, BuddyAlloc *arena, usz len, usz align)
{
	usz a;
	usz eff;
	usz target_order;
	usz cur_order;
	usz offset;
	int warn_align;
	int warn_len;

	if (out == (void **)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = buddy_next_pow2(a);
		warn_align = 1;
	}

	/* Power-of-two buddy block size >= max(len, a, 32) guarantees alignment */
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << arena->min_shift)) {
		eff = (usz)1 << arena->min_shift;
	}
	eff = buddy_next_pow2(eff);
	warn_len = (eff != len) ? 1 : 0;

	if (eff > arena->blen) {
		return BUDDY_ERROR_OUT_OF_MEMORY;
	}

	target_order = 0;
	while (((usz)1 << (arena->min_shift + target_order)) < eff) {
		target_order++;
	}

	/* Find smallest available order >= target_order */
	cur_order = target_order;
	while (cur_order <= arena->max_order &&
	       arena->free_lists[cur_order] == (BuddyNode *)0) {
		cur_order++;
	}
	if (cur_order > arena->max_order) {
		return BUDDY_ERROR_OUT_OF_MEMORY;
	}

	offset = (usz)((u8 *)arena->free_lists[cur_order] - arena->data.p8);
	buddy_list_remove(arena, cur_order, offset);

	/* Split down to target_order, pushing right buddies onto free_lists */
	while (cur_order > target_order) {
		usz parent_idx;
		usz half_sz;

		parent_idx = buddy_node_index(arena, cur_order, offset);
		buddy_bit_set(arena->split_bits, parent_idx);

		cur_order--;
		half_sz = (usz)1 << (arena->min_shift + cur_order);
		buddy_list_push(arena, cur_order, offset + half_sz);
	}

	/* ZII: wipe intrusive BuddyNode pointers before returning block */
	TSTD_MEMZERO(arena->data.p8 + offset, eff);
	*out = (void *)(arena->data.p8 + offset);

	if (warn_align && warn_len) {
		return BUDDY_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return BUDDY_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
buddy_find_alloc_order(const BuddyAlloc *arena, usz offset, usz *order_out)
{
	usz order;

	/* Must at least be aligned to leaf block size */
	if ((offset & (((usz)1 << arena->min_shift) - 1)) != 0) {
		return BUDDY_ERROR_INVALID_POINTER;
	}

	/* Walk upward from leaf order 0 until we find a split parent or max_order */
	order = 0;
	while (order < arena->max_order) {
		usz blk_sz;
		usz parent_idx;

		blk_sz = (usz)1 << (arena->min_shift + order);
		if ((offset & (blk_sz - 1)) != 0) {
			return BUDDY_ERROR_INVALID_POINTER;
		}
		parent_idx = buddy_node_index(arena, order + 1,
		                              offset & ~((blk_sz << 1) - 1));
		if (buddy_bit_get(arena->split_bits, parent_idx) != 0) {
			break;
		}
		order++;
	}

	*order_out = order;
	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
buddy_free(BuddyAlloc *arena, void *ptr)
{
	u8         *p;
	usz        offset;
	usz        order;
	usz        nidx;
	usz        blk_sz;
	ErrorBuddy err;

	if (arena == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return BUDDY_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	if (p < arena->data.p8 || p >= (arena->data.p8 + arena->blen)) {
		return BUDDY_ERROR_INVALID_POINTER;
	}

	offset = (usz)(p - arena->data.p8);
	order = 0;
	err = buddy_find_alloc_order(arena, offset, &order);
	if (err != BUDDY_OK_OR_NEQ) {
		return err;
	}

	nidx = buddy_node_index(arena, order, offset);
	if (buddy_bit_get(arena->free_bits, nidx) != 0) {
		return BUDDY_ERROR_DOUBLE_FREE;
	}

	blk_sz = (usz)1 << (arena->min_shift + order);
	/* ZII: wipe freed payload before XOR coalescing */
	TSTD_MEMZERO(p, blk_sz);

	/* XOR buddy coalescing upward while buddy is free */
	while (order < arena->max_order) {
		usz buddy_off;
		usz buddy_idx;
		usz parent_off;
		usz parent_idx;

		blk_sz = (usz)1 << (arena->min_shift + order);
		buddy_off = offset ^ blk_sz;
		buddy_idx = buddy_node_index(arena, order, buddy_off);

		if (buddy_bit_get(arena->free_bits, buddy_idx) == 0) {
			break;
		}

		buddy_list_remove(arena, order, buddy_off);
		parent_off = offset & ~blk_sz;
		parent_idx = buddy_node_index(arena, order + 1, parent_off);
		buddy_bit_clr(arena->split_bits, parent_idx);

		offset = parent_off;
		order++;
	}

	buddy_list_push(arena, order, offset);
	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
buddy_realloc(void **out, BuddyAlloc *arena, void *oldbuf, usz len, usz align)
{
	u8         *p;
	usz        offset;
	usz        order;
	usz        old_cap;
	usz        a;
	usz        eff;
	void       *new_ptr;
	ErrorBuddy err;

	if (out == (void **)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = buddy_alloc(out, arena, len, align);
		if (err == BUDDY_OK_OR_NEQ) {
			return BUDDY_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	p = (u8 *)oldbuf;
	if (p < arena->data.p8 || p >= (arena->data.p8 + arena->blen)) {
		return BUDDY_ERROR_INVALID_POINTER;
	}

	offset = (usz)(p - arena->data.p8);
	order = 0;
	err = buddy_find_alloc_order(arena, offset, &order);
	if (err != BUDDY_OK_OR_NEQ) {
		return err;
	}
	if (buddy_bit_get(arena->free_bits,
	                  buddy_node_index(arena, order, offset)) != 0) {
		return BUDDY_ERROR_DOUBLE_FREE;
	}

	old_cap = (usz)1 << (arena->min_shift + order);
	a = TSTD_IS_POW2(align) ? align : buddy_next_pow2(align);
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << arena->min_shift)) {
		eff = (usz)1 << arena->min_shift;
	}
	eff = buddy_next_pow2(eff);

	/* Fast path: existing power-of-two buddy block already satisfies size & align */
	if (eff <= old_cap && TSTD_ALIGN_OVER((usz)p, a) == 0) {
		if (len < old_cap) {
			TSTD_MEMZERO(p + len, old_cap - len);
		}
		*out = oldbuf;
		return TSTD_IS_POW2(align)
		       ? BUDDY_OK_OR_NEQ
		       : BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}

	new_ptr = (void *)0;
	err = buddy_alloc(&new_ptr, arena, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}

	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	buddy_free(arena, oldbuf);

	*out = new_ptr;
	return err;
}

static usz
bslab_bucket_index(usz eff_size)
{
	usz idx;
	usz cap;

	idx = 0;
	cap = (usz)1 << BSLAB_MIN_SHIFT;
	while (cap < eff_size && (idx + 1) < BSLAB_BUCKET_COUNT) {
		cap <<= 1;
		idx++;
	}
	return idx;
}

static BSlabHeader*
bslab_grow_bucket(BSlabAlloc *cache, usz bucket_idx, ErrorBuddy *err_out)
{
	usz         slot_size;
	usz         hdr_pad;
	usz         count;
	usz         i;
	void        *raw_slab;
	u8          *base;
	BSlabHeader *hdr;
	BSlabNode   *head;

	slot_size = (usz)1 << (BSLAB_MIN_SHIFT + bucket_idx);
	hdr_pad = sizeof(BSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(BSlabHeader), slot_size);
	if (hdr_pad + slot_size > cache->slab_size) {
		*err_out = BUDDY_ERROR_OUT_OF_MEMORY;
		return (BSlabHeader *)0;
	}

	raw_slab = (void *)0;
	*err_out = buddy_alloc(&raw_slab, cache->backing,
	                       cache->slab_size, cache->slab_size);
	if (raw_slab == (void *)0) {
		return (BSlabHeader *)0;
	}

	base = (u8 *)raw_slab;
	hdr = (BSlabHeader *)base;
	count = (cache->slab_size - hdr_pad) / slot_size;

	head = (BSlabNode *)0;
	i = count;
	while (i > 0) {
		u8        *slot_ptr;
		BSlabNode *node;
		u32       *tag;

		i--;
		slot_ptr = base + hdr_pad + (i * slot_size);
		node = (BSlabNode *)slot_ptr;
		node->next = head;
		tag = (u32 *)(slot_ptr + sizeof(void *));
		*tag = BSLAB_FREE_SENTINEL;
		head = node;
	}

	hdr->prev = (BSlabHeader *)0;
	hdr->next = cache->buckets[bucket_idx];
	if (cache->buckets[bucket_idx] != (BSlabHeader *)0) {
		cache->buckets[bucket_idx]->prev = hdr;
	}
	hdr->free_head = head;
	hdr->bucket_idx = bucket_idx;
	hdr->slot_size = slot_size;
	hdr->capacity = count;
	hdr->used_count = 0;
	hdr->magic = BSLAB_MAGIC_TAG;

	cache->buckets[bucket_idx] = hdr;
	*err_out = BUDDY_OK_OR_NEQ;
	return hdr;
}

static ErrorBuddy
bslab_init(BSlabAlloc *out, BuddyAlloc *backing, usz slab_size)
{
	usz ssz;
	usz i;
	int warn_align;

	if (out == (BSlabAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (backing == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (backing->data.ptr == (void *)0 || backing->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}

	warn_align = 0;
	ssz = (slab_size == 0) ? BSLAB_DEFAULT_SLAB : slab_size;
	if (!TSTD_IS_POW2(ssz)) {
		ssz = buddy_next_pow2(ssz);
		warn_align = 1;
	}
	if (ssz < ((usz)1 << (BSLAB_MAX_SHIFT + 1))) {
		ssz = (usz)1 << (BSLAB_MAX_SHIFT + 1);
		warn_align = 1;
	}

	out->backing = backing;
	out->slab_size = ssz;
	for (i = 0; i < BSLAB_BUCKET_COUNT; i++) {
		out->buckets[i] = (BSlabHeader *)0;
	}

	return warn_align
	       ? BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
bslab_reset(BSlabAlloc *cache)
{
	usz i;

	if (cache == (BSlabAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (cache->backing == (BuddyAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}

	for (i = 0; i < BSLAB_BUCKET_COUNT; i++) {
		cache->buckets[i] = (BSlabHeader *)0;
	}
	return buddy_reset(cache->backing);
}

static ErrorBuddy
bslab_alloc(void **out, BSlabAlloc *cache, usz len, usz align)
{
	usz         a;
	usz         eff;
	usz         bidx;
	int         warn_align;
	BSlabHeader *slab;
	BSlabNode   *node;
	ErrorBuddy  err;

	if (out == (void **)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (BSlabAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (cache->backing == (BuddyAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = buddy_next_pow2(a);
		warn_align = 1;
	}

	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << BSLAB_MIN_SHIFT)) {
		eff = (usz)1 << BSLAB_MIN_SHIFT;
	}

	/* Oversized allocations (> 8192B) pass straight through to BuddyAlloc */
	if (eff > ((usz)1 << BSLAB_MAX_SHIFT)) {
		return buddy_alloc(out, cache->backing, len, align);
	}

	bidx = bslab_bucket_index(eff);

	slab = cache->buckets[bidx];
	while (slab != (BSlabHeader *)0 && slab->free_head == (BSlabNode *)0) {
		slab = slab->next;
	}

	if (slab == (BSlabHeader *)0) {
		slab = bslab_grow_bucket(cache, bidx, &err);
		if (slab == (BSlabHeader *)0) {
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
	       ? BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO
	       : BUDDY_OK_OR_NEQ;
}

static BSlabHeader*
bslab_find_owner(BSlabAlloc *cache, void *ptr, usz *slot_off_out)
{
	u8          *p;
	u8          *heap_start;
	u8          *heap_end;
	usz         mask;
	BSlabHeader *cand;
	usz         hdr_pad;
	usz         rel;

	p = (u8 *)ptr;
	heap_start = cache->backing->data.p8;
	heap_end = heap_start + cache->backing->blen;

	if (p < heap_start || p >= heap_end) {
		return (BSlabHeader *)0;
	}

	mask = ~(cache->slab_size - 1);
	cand = (BSlabHeader *)((usz)p & mask);
	if ((u8 *)cand < heap_start ||
	    ((u8 *)cand + cache->slab_size) > heap_end ||
	    cand->magic != BSLAB_MAGIC_TAG ||
	    cand->bucket_idx >= BSLAB_BUCKET_COUNT) {
		return (BSlabHeader *)0;
	}

	hdr_pad = sizeof(BSlabHeader) +
	          TSTD_ALIGN_PAD(sizeof(BSlabHeader), cand->slot_size);
	rel = (usz)(p - (u8 *)cand);
	if (rel < hdr_pad) {
		return (BSlabHeader *)0;
	}

	*slot_off_out = rel - hdr_pad;
	return cand;
}

static ErrorBuddy
bslab_free(BSlabAlloc *cache, void *ptr)
{
	u8          *p;
	u8          *heap_start;
	u8          *heap_end;
	BSlabHeader *slab;
	usz         slot_rel;
	BSlabNode   *node;
	u32         *tag;

	if (cache == (BSlabAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (cache->backing == (BuddyAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (ptr == (void *)0) {
		return BUDDY_OK_OR_NEQ;
	}

	p = (u8 *)ptr;
	heap_start = cache->backing->data.p8;
	heap_end = heap_start + cache->backing->blen;

	if (p < heap_start || p >= heap_end) {
		return BUDDY_ERROR_INVALID_POINTER;
	}

	slot_rel = 0;
	slab = bslab_find_owner(cache, ptr, &slot_rel);
	if (slab == (BSlabHeader *)0) {
		/* Large (> 8KB) blocks are always aligned to at least slab_size */
		if (((usz)(p - heap_start) & (cache->slab_size - 1)) != 0) {
			return BUDDY_ERROR_DOUBLE_FREE;
		}
		return buddy_free(cache->backing, ptr);
	}

	if ((slot_rel % slab->slot_size) != 0 ||
	    (slot_rel / slab->slot_size) >= slab->capacity) {
		return BUDDY_ERROR_INVALID_POINTER;
	}

	tag = (u32 *)(p + sizeof(void *));
	if (*tag == BSLAB_FREE_SENTINEL) {
		BSlabNode *cur;

		cur = slab->free_head;
		while (cur != (BSlabNode *)0) {
			if ((void *)cur == ptr) {
				return BUDDY_ERROR_DOUBLE_FREE;
			}
			cur = cur->next;
		}
	}

	/* ZII: wipe freed slot, then push onto slab's intrusive free list */
	TSTD_MEMZERO(ptr, slab->slot_size);
	node = (BSlabNode *)ptr;
	node->next = slab->free_head;
	*tag = BSLAB_FREE_SENTINEL;
	slab->free_head = node;
	slab->used_count--;

	/* Reclaim empty slab back to BuddyAlloc so XOR buddy coalescing runs! */
	if (slab->used_count == 0) {
		if (slab->prev != (BSlabHeader *)0) {
			slab->prev->next = slab->next;
		} else {
			cache->buckets[slab->bucket_idx] = slab->next;
		}
		if (slab->next != (BSlabHeader *)0) {
			slab->next->prev = slab->prev;
		}
		return buddy_free(cache->backing, (void *)slab);
	}

	return BUDDY_OK_OR_NEQ;
}

static ErrorBuddy
bslab_realloc(void **out, BSlabAlloc *cache, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         eff;
	BSlabHeader *slab;
	usz         slot_rel;
	usz         old_cap;
	void        *new_ptr;
	ErrorBuddy  err;

	if (out == (void **)0) {
		return BUDDY_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (cache == (BSlabAlloc *)0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL;
	}
	if (cache->backing == (BuddyAlloc *)0 ||
	    cache->backing->data.ptr == (void *)0 ||
	    cache->backing->blen == 0) {
		return BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = bslab_alloc(out, cache, len, align);
		if (err == BUDDY_OK_OR_NEQ) {
			return BUDDY_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	a = TSTD_IS_POW2(align) ? align : buddy_next_pow2(align);
	eff = (len > a) ? len : a;
	if (eff < ((usz)1 << BSLAB_MIN_SHIFT)) {
		eff = (usz)1 << BSLAB_MIN_SHIFT;
	}

	slot_rel = 0;
	slab = bslab_find_owner(cache, oldbuf, &slot_rel);
	if (slab != (BSlabHeader *)0) {
		if ((slot_rel % slab->slot_size) != 0 ||
		    (slot_rel / slab->slot_size) >= slab->capacity) {
			return BUDDY_ERROR_INVALID_POINTER;
		}
		old_cap = slab->slot_size;

		if (eff <= old_cap && TSTD_ALIGN_OVER((usz)oldbuf, a) == 0) {
			if (len < old_cap) {
				TSTD_MEMZERO((u8 *)oldbuf + len,
				             old_cap - len);
			}
			*out = oldbuf;
			return TSTD_IS_POW2(align)
			       ? BUDDY_OK_OR_NEQ
			       : BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
	} else {
		/* Oversized pass-through block -> delegate directly to buddy_realloc */
		return buddy_realloc(out, cache->backing, oldbuf, len, align);
	}

	new_ptr = (void *)0;
	err = bslab_alloc(&new_ptr, cache, len, align);
	if (new_ptr == (void *)0) {
		return err;
	}

	TSTD_MEMCPY(new_ptr, oldbuf, TSTD_IMIN(old_cap, len));
	bslab_free(cache, oldbuf);

	*out = new_ptr;
	return err;
}

#endif /* INCLUDE_ALLOC_BALLOC_H */

