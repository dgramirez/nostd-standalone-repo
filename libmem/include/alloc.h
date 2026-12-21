#ifndef INCLUDE_ALLOC_H
#define INCLUDE_ALLOC_H

#include "alloc/LAlloc.h"
#include "alloc/SAlloc.h"
#include "alloc/PAlloc.h"
#include "alloc/FAlloc.h"
#include "alloc/BAlloc.h"
#include "alloc/VAlloc.h"

/************************************************************************\
* For The Data Structures:     Goto Line 206
* For The Function Prototypes: Goto Line 257
*
* [Dependencies] (Must have at least one)
* alloc/LAlloc.h                Linear Allocator
* alloc/SAlloc.h                Stack Allocator
* alloc/PAlloc.h                Pool Allocator
* alloc/FAlloc.h                Free-List Allocator
* alloc/BAlloc.h                Buddy Allocator
* alloc/VAlloc.h                Virtual Allocator (OS Layer)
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

/*****************\
* Data Structures *
\*****************/
#define ALLOC_ERRCODE(X)                                         \
X(ALLOC_ERROR_PARAMETER_OUT_IS_NULL)                             \
X(ALLOC_ERROR_PARAMETER_ALLOCATOR_IS_NULL)                       \
X(ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED)               \
X(ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO)                          \
X(ALLOC_ERROR_OUT_OF_MEMORY)                                     \
X(ALLOC_ERROR_INVALID_POINTER)                                   \
X(ALLOC_ERROR_DOUBLE_FREE)                                       \
X(ALLOC_ERROR_NOT_TOP_OF_STACK)                                  \
X(ALLOC_ERROR_UNSUPPORTED_OPERATION)                             \
X(ALLOC_ERROR_OS_FAILURE)                                        \
X(ALLOC_ERROR_LAST)

#define ALLOC_ENUM_ITEM(name) name,
#define ALLOC_STRING_CASE(name) case name: return #name;

#define ALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)      \
typedef enum EnumName {                                              \
	ALLOC_CMP_LT_OR_ISEQ_NEG = -1,                               \
	ALLOC_OK_OR_NEQ = 0,                                         \
	ALLOC_CMP_GT_OR_ISEQ = 1,                                    \
	Items(ALLOC_ENUM_ITEM)                                       \
	ALLOC_ERROR_COUNT                                            \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case ALLOC_OK_OR_NEQ: return "No Error";             \
		Items(ALLOC_STRING_CASE)                             \
		case ALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
ALLOC_CREATE_ERROR_CODES(ErrorAlloc, allocerr_tos, ALLOC_ERRCODE)

typedef struct AllocatorVTable {
	ErrorAlloc (*alloc)(void **out, void *ctx, usz len, usz align);
	ErrorAlloc (*realloc)(void **out, void *ctx, void *oldbuf, usz len, usz align);
	ErrorAlloc (*free)(void *ctx, void *ptr);
	ErrorAlloc (*reset)(void *ctx);
} AllocatorVTable;

typedef struct {
	void                  *ctx;
	const AllocatorVTable *vtable;
} Allocator;

/***************************************\
* Unified Allocator Interface Prototypes *
\***************************************/
static ErrorAlloc
allocator_alloc(void **out, Allocator a, usz len, usz align);

static ErrorAlloc
allocator_realloc(void **out, Allocator a, void *oldbuf, usz len, usz align);

static ErrorAlloc
allocator_free(Allocator a, void *ptr);

static ErrorAlloc
allocator_reset(Allocator a);

/***************************************\
* Engine-to-Allocator Adapter Prototypes *
\***************************************/
#if defined(TSTD_LALLOC_H)
static Allocator
lalloc_allocator(LAlloc *arena);

static Allocator
lslab_allocator(LSlabAlloc *cache);
#endif

#if defined(TSTD_SALLOC_H)
static Allocator
salloc_allocator(SAlloc *arena);

static Allocator
dsalloc_allocator(DSAlloc *arena);
#endif

#if defined(TSTD_PALLOC_H)
static Allocator
palloc_allocator(PAlloc *pool);

static Allocator
pslab_allocator(PSlabAlloc *cache);
#endif

#if defined(TSTD_FALLOC_H)
static Allocator
falloc_allocator(FAlloc *arena);

static Allocator
fslab_allocator(FSlabAlloc *cache);
#endif

#if defined(TSTD_BUDDY_H)
static Allocator
buddy_allocator(BuddyAlloc *arena);

static Allocator
bslab_allocator(BSlabAlloc *cache);
#endif

#if defined(TSTD_VALLOC_H)
static Allocator
valloc_allocator(VAlloc *arena);
#endif

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static ErrorAlloc
allocator_alloc(void **out, Allocator a, usz len, usz align)
{
	if (out == (void **)0) {
		return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;
	if (a.ctx == (void *)0 || a.vtable == (const AllocatorVTable *)0 ||
	    a.vtable->alloc == 0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	return a.vtable->alloc(out, a.ctx, len, align);
}

static ErrorAlloc
allocator_realloc(void **out, Allocator a, void *oldbuf, usz len, usz align)
{
	if (out == (void **)0) {
		return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;
	if (a.ctx == (void *)0 || a.vtable == (const AllocatorVTable *)0 ||
	    a.vtable->realloc == 0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	return a.vtable->realloc(out, a.ctx, oldbuf, len, align);
}

static ErrorAlloc
allocator_free(Allocator a, void *ptr)
{
	if (a.ctx == (void *)0 || a.vtable == (const AllocatorVTable *)0 ||
	    a.vtable->free == 0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	return a.vtable->free(a.ctx, ptr);
}

static ErrorAlloc
allocator_reset(Allocator a)
{
	if (a.ctx == (void *)0 || a.vtable == (const AllocatorVTable *)0 ||
	    a.vtable->reset == 0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	return a.vtable->reset(a.ctx);
}

#if defined(INCLUDE_ALLOC_LALLOC_H)
static ErrorAlloc
__alloc_map_lalloc_err(ErrorLAlloc e)
{
	switch (e) {
		case LALLOC_OK_OR_NEQ:
		case LALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case LALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case LALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case LALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
		case LALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT:
			return ALLOC_OK_OR_NEQ;
		case LALLOC_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NULL:
		case LALLOC_ERROR_PARAMETER_LALLOC_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case LALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case LALLOC_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case LALLOC_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		case LALLOC_ERROR_DOUBLE_FREE:
			return ALLOC_ERROR_DOUBLE_FREE;
		default:
			return ALLOC_ERROR_OUT_OF_MEMORY;
	}
}

static ErrorAlloc
__alloc_lalloc_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_lalloc_err(lalloc_alloc(out, (LAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_lalloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_lalloc_err(lalloc_realloc(out, (LAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_lalloc_free(void *ctx, void *ptr)
{
	(void)ctx;
	(void)ptr;
	return ALLOC_OK_OR_NEQ;
}

static ErrorAlloc
__alloc_lalloc_reset(void *ctx)
{
	return __alloc_map_lalloc_err(lalloc_reset((LAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_lalloc = {
	__alloc_lalloc_alloc,
	__alloc_lalloc_realloc,
	__alloc_lalloc_free,
	__alloc_lalloc_reset
};

static Allocator
lalloc_allocator(LAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_lalloc;
	return a;
}

static ErrorAlloc
__alloc_lslab_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_lalloc_err(lslab_alloc(out, (LSlabAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_lslab_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_lalloc_err(lslab_realloc(out, (LSlabAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_lslab_free(void *ctx, void *ptr)
{
	return __alloc_map_lalloc_err(lslab_free((LSlabAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_lslab_reset(void *ctx)
{
	return __alloc_map_lalloc_err(lslab_reset((LSlabAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_lslab = {
	__alloc_lslab_alloc,
	__alloc_lslab_realloc,
	__alloc_lslab_free,
	__alloc_lslab_reset
};

static Allocator
lslab_allocator(LSlabAlloc *cache)
{
	Allocator a;

	a.ctx = (void *)cache;
	a.vtable = &__alloc_vtable_lslab;
	return a;
}
#endif /* INCLUDE_ALLOC_LALLOC_H */

#if defined(INCLUDE_ALLOC_SALLOC_H)
static ErrorAlloc
__alloc_map_salloc_err(ErrorSAlloc e)
{
	switch (e) {
		case SALLOC_OK_OR_NEQ:
		case SALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case SALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case SALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case SALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
		case SALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT:
			return ALLOC_OK_OR_NEQ;
		case SALLOC_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NULL:
		case SALLOC_ERROR_PARAMETER_SALLOC_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case SALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case SALLOC_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case SALLOC_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		case SALLOC_ERROR_NOT_TOP_OF_STACK:
			return ALLOC_ERROR_NOT_TOP_OF_STACK;
		default:
			return ALLOC_ERROR_OUT_OF_MEMORY;
	}
}

static ErrorAlloc
__alloc_salloc_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_salloc_err(salloc_alloc(out, (SAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_salloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_salloc_err(salloc_realloc(out, (SAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_salloc_free(void *ctx, void *ptr)
{
	return __alloc_map_salloc_err(salloc_free((SAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_salloc_reset(void *ctx)
{
	return __alloc_map_salloc_err(salloc_reset((SAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_salloc = {
	__alloc_salloc_alloc,
	__alloc_salloc_realloc,
	__alloc_salloc_free,
	__alloc_salloc_reset
};

static Allocator
salloc_allocator(SAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_salloc;
	return a;
}

static ErrorAlloc
__alloc_dsalloc_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_salloc_err(dsalloc_alloc_front(out, (DSAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_dsalloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_salloc_err(dsalloc_realloc_front(out, (DSAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_dsalloc_free(void *ctx, void *ptr)
{
	return __alloc_map_salloc_err(dsalloc_free((DSAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_dsalloc_reset(void *ctx)
{
	return __alloc_map_salloc_err(dsalloc_reset((DSAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_dsalloc = {
	__alloc_dsalloc_alloc,
	__alloc_dsalloc_realloc,
	__alloc_dsalloc_free,
	__alloc_dsalloc_reset
};

static Allocator
dsalloc_allocator(DSAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_dsalloc;
	return a;
}
#endif /* INCLUDE_ALLOC_SALLOC_H */

#if defined(INCLUDE_ALLOC_PALLOC_H)
static ErrorAlloc
__alloc_map_palloc_err(ErrorPAlloc e)
{
	switch (e) {
		case PALLOC_OK_OR_NEQ:
		case PALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case PALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case PALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case PALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
		case PALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT:
			return ALLOC_OK_OR_NEQ;
		case PALLOC_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NULL:
		case PALLOC_ERROR_PARAMETER_PALLOC_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case PALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case PALLOC_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case PALLOC_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		case PALLOC_ERROR_DOUBLE_FREE:
			return ALLOC_ERROR_DOUBLE_FREE;
		default:
			return ALLOC_ERROR_OUT_OF_MEMORY;
	}
}

static ErrorAlloc
__alloc_palloc_alloc(void **out, void *ctx, usz len, usz align)
{
	PAlloc *pool;

	pool = (PAlloc *)ctx;
	if (pool == (PAlloc *)0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	if (len == 0) {
		return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
	}
	if (len > pool->slot_size || align > pool->align) {
		return ALLOC_ERROR_OUT_OF_MEMORY;
	}
	return __alloc_map_palloc_err(palloc_alloc(out, pool));
}

static ErrorAlloc
__alloc_palloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	PAlloc *pool;

	pool = (PAlloc *)ctx;
	if (pool == (PAlloc *)0) {
		return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
	}
	if (align > pool->align) {
		return ALLOC_ERROR_OUT_OF_MEMORY;
	}
	return __alloc_map_palloc_err(palloc_realloc(out, pool, oldbuf, len));
}

static ErrorAlloc
__alloc_palloc_free(void *ctx, void *ptr)
{
	return __alloc_map_palloc_err(palloc_free((PAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_palloc_reset(void *ctx)
{
	return __alloc_map_palloc_err(palloc_reset((PAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_palloc = {
	__alloc_palloc_alloc,
	__alloc_palloc_realloc,
	__alloc_palloc_free,
	__alloc_palloc_reset
};

static Allocator
palloc_allocator(PAlloc *pool)
{
	Allocator a;

	a.ctx = (void *)pool;
	a.vtable = &__alloc_vtable_palloc;
	return a;
}

static ErrorAlloc
__alloc_pslab_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_palloc_err(pslab_alloc(out, (PSlabAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_pslab_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_palloc_err(pslab_realloc(out, (PSlabAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_pslab_free(void *ctx, void *ptr)
{
	return __alloc_map_palloc_err(pslab_free((PSlabAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_pslab_reset(void *ctx)
{
	return __alloc_map_palloc_err(pslab_reset((PSlabAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_pslab = {
	__alloc_pslab_alloc,
	__alloc_pslab_realloc,
	__alloc_pslab_free,
	__alloc_pslab_reset
};

static Allocator
pslab_allocator(PSlabAlloc *cache)
{
	Allocator a;

	a.ctx = (void *)cache;
	a.vtable = &__alloc_vtable_pslab;
	return a;
}
#endif /* INCLUDE_ALLOC_PALLOC_H */

#if defined(INCLUDE_ALLOC_FALLOC_H)
static ErrorAlloc
__alloc_map_falloc_err(ErrorFAlloc e)
{
	switch (e) {
		case FALLOC_OK_OR_NEQ:
		case FALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case FALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case FALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case FALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
		case FALLOC_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT:
			return ALLOC_OK_OR_NEQ;
		case FALLOC_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NULL:
		case FALLOC_ERROR_PARAMETER_FALLOC_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case FALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case FALLOC_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case FALLOC_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		case FALLOC_ERROR_DOUBLE_FREE:
			return ALLOC_ERROR_DOUBLE_FREE;
		default:
			return ALLOC_ERROR_OUT_OF_MEMORY;
	}
}

static ErrorAlloc
__alloc_falloc_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_falloc_err(falloc_alloc(out, (FAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_falloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_falloc_err(falloc_realloc(out, (FAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_falloc_free(void *ctx, void *ptr)
{
	return __alloc_map_falloc_err(falloc_free((FAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_falloc_reset(void *ctx)
{
	return __alloc_map_falloc_err(falloc_reset((FAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_falloc = {
	__alloc_falloc_alloc,
	__alloc_falloc_realloc,
	__alloc_falloc_free,
	__alloc_falloc_reset
};

static Allocator
falloc_allocator(FAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_falloc;
	return a;
}

static ErrorAlloc
__alloc_fslab_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_falloc_err(fslab_alloc(out, (FSlabAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_fslab_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_falloc_err(fslab_realloc(out, (FSlabAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_fslab_free(void *ctx, void *ptr)
{
	return __alloc_map_falloc_err(fslab_free((FSlabAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_fslab_reset(void *ctx)
{
	return __alloc_map_falloc_err(fslab_reset((FSlabAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_fslab = {
	__alloc_fslab_alloc,
	__alloc_fslab_realloc,
	__alloc_fslab_free,
	__alloc_fslab_reset
};

static Allocator
fslab_allocator(FSlabAlloc *cache)
{
	Allocator a;

	a.ctx = (void *)cache;
	a.vtable = &__alloc_vtable_fslab;
	return a;
}
#endif /* INCLUDE_ALLOC_FALLOC_H */

#if defined(INCLUDE_ALLOC_BALLOC_H)
static ErrorAlloc
__alloc_map_buddy_err(ErrorBuddy e)
{
	switch (e) {
		case BUDDY_OK_OR_NEQ:
		case BUDDY_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case BUDDY_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case BUDDY_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case BUDDY_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
		case BUDDY_WARNING_KEEP_BUFFER_POINTER_FIXED_ALIGNMENT:
			return ALLOC_OK_OR_NEQ;
		case BUDDY_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NULL:
		case BUDDY_ERROR_PARAMETER_BUDDY_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case BUDDY_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case BUDDY_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case BUDDY_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		case BUDDY_ERROR_DOUBLE_FREE:
			return ALLOC_ERROR_DOUBLE_FREE;
		default:
			return ALLOC_ERROR_OUT_OF_MEMORY;
	}
}

static ErrorAlloc
__alloc_buddy_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_buddy_err(buddy_alloc(out, (BuddyAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_buddy_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_buddy_err(buddy_realloc(out, (BuddyAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_buddy_free(void *ctx, void *ptr)
{
	return __alloc_map_buddy_err(buddy_free((BuddyAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_buddy_reset(void *ctx)
{
	return __alloc_map_buddy_err(buddy_reset((BuddyAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_buddy = {
	__alloc_buddy_alloc,
	__alloc_buddy_realloc,
	__alloc_buddy_free,
	__alloc_buddy_reset
};

static Allocator
buddy_allocator(BuddyAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_buddy;
	return a;
}

static ErrorAlloc
__alloc_bslab_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_buddy_err(bslab_alloc(out, (BSlabAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_bslab_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_buddy_err(bslab_realloc(out, (BSlabAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_bslab_free(void *ctx, void *ptr)
{
	return __alloc_map_buddy_err(bslab_free((BSlabAlloc *)ctx, ptr));
}

static ErrorAlloc
__alloc_bslab_reset(void *ctx)
{
	return __alloc_map_buddy_err(bslab_reset((BSlabAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_bslab = {
	__alloc_bslab_alloc,
	__alloc_bslab_realloc,
	__alloc_bslab_free,
	__alloc_bslab_reset
};

static Allocator
bslab_allocator(BSlabAlloc *cache)
{
	Allocator a;

	a.ctx = (void *)cache;
	a.vtable = &__alloc_vtable_bslab;
	return a;
}
#endif /* INCLUDE_ALLOC_BALLOC_H */

#if defined(INCLUDE_ALLOC_VALLOC_H)
static ErrorAlloc
__alloc_map_valloc_err(ErrorVAlloc e)
{
	switch (e) {
		case VALLOC_OK_OR_NEQ:
		case VALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO:
		case VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT:
		case VALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED:
		case VALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED:
			return ALLOC_OK_OR_NEQ;
		case VALLOC_ERROR_PARAMETER_OUT_IS_NULL:
			return ALLOC_ERROR_PARAMETER_OUT_IS_NULL;
		case VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL:
		case VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED:
			return ALLOC_ERROR_PARAMETER_ALLOCATOR_NOT_INITIALIZED;
		case VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO:
			return ALLOC_ERROR_PARAMETER_LENGTH_IS_ZERO;
		case VALLOC_ERROR_OUT_OF_MEMORY:
			return ALLOC_ERROR_OUT_OF_MEMORY;
		case VALLOC_ERROR_INVALID_POINTER:
			return ALLOC_ERROR_INVALID_POINTER;
		default:
			return ALLOC_ERROR_OS_FAILURE;
	}
}

static ErrorAlloc
__alloc_valloc_alloc(void **out, void *ctx, usz len, usz align)
{
	return __alloc_map_valloc_err(valloc_alloc(out, (VAlloc *)ctx, len, align));
}

static ErrorAlloc
__alloc_valloc_realloc(void **out, void *ctx, void *oldbuf, usz len, usz align)
{
	return __alloc_map_valloc_err(valloc_realloc(out, (VAlloc *)ctx, oldbuf, len, align));
}

static ErrorAlloc
__alloc_valloc_free(void *ctx, void *ptr)
{
	(void)ctx;
	(void)ptr;
	return ALLOC_OK_OR_NEQ;
}

static ErrorAlloc
__alloc_valloc_reset(void *ctx)
{
	return __alloc_map_valloc_err(valloc_reset((VAlloc *)ctx));
}

static const AllocatorVTable __alloc_vtable_valloc = {
	__alloc_valloc_alloc,
	__alloc_valloc_realloc,
	__alloc_valloc_free,
	__alloc_valloc_reset
};

static Allocator
valloc_allocator(VAlloc *arena)
{
	Allocator a;

	a.ctx = (void *)arena;
	a.vtable = &__alloc_vtable_valloc;
	return a;
}
#endif /* INCLUDE_ALLOC_VALLOC_H */

#endif /* INCLUDE_ALLOC_H */

