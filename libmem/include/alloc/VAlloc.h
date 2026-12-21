#ifndef INCLUDE_ALLOC_VALLOC_H
#define INCLUDE_ALLOC_VALLOC_H

/************************************************************************\
* For The Data Structures:     Goto Line 223
* For The Function Prototypes: Goto Line 302
* 
* VAlloc, or Virtual Allocator, is NOT a data structure for memory management.
* It is instead, a wrapper for the OS Level memory allocation. The Primary
* targets is Windows (XP, 7, 10 and current), Linux, and Web Assembly.
* Other Targets may include MacOS, iOS and Android. This helps with memory
* reservation, commitment, and guard pages.
*
* This file has these designs in mind:
*    - VAlloc usage should not be complex to use.
*    - [This rules**must** be broken since its an OS layer library]
*    - VAlloc setup should allow CPU features through defines.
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

/**********************\
*  Platform Detection  *
\**********************/
#if defined(_WIN32)
	#define VALLOC_PLAT_WINDOWS 1
	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif
	#include <windows.h>
#elif defined(__EMSCRIPTEN__) || defined(__wasm__)
	#define VALLOC_PLAT_WASM 1
	#if defined(__EMSCRIPTEN__)
		#include <sys/mman.h>
		#include <unistd.h>
	#endif
#elif defined(__APPLE__) || defined(__linux__) || defined(__ANDROID__) || defined(__unix__)
	#define VALLOC_PLAT_POSIX 1
	#include <sys/mman.h>
	#include <unistd.h>
	#if !defined(MAP_ANONYMOUS)
		#if defined(MAP_ANON)
			#define MAP_ANONYMOUS MAP_ANON
		#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
			#define MAP_ANONYMOUS 0x1000
		#else
			#define MAP_ANONYMOUS 0x20
		#endif
	#endif
#else
	#error "VAlloc.h: Unsupported OS target. Add a vmem_* backend."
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
} VAllocData;

typedef struct {
	VAllocData data;          /* Base virtual address of reservation */
	usz        reserved_len;  /* Total reserved virtual bytes (page-aligned) */
	usz        committed_len; /* Currently committed physical bytes */
	usz        commit_step;   /* Commit granularity per growth step */
	usz        page_size;     /* OS hardware page size */
	usz        poff;          /* Offset of most recent allocation */
	usz        coff;          /* Current bump cursor offset */
} VAlloc;

typedef struct {
	VAlloc *va;
	usz    prev;
	usz    cur;
} TVAlloc;

/* Error & Warning Codes */
#define VALLOC_ERRCODE(X)                                        \
X(VALLOC_ERROR_PARAMETER_OUT_IS_NULL)                            \
X(VALLOC_ERROR_PARAMETER_BUFFER_IS_NULL)                         \
X(VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO)                  \
X(VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL)                   \
X(VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED)        \
X(VALLOC_ERROR_OS_RESERVE_FAILED)                                \
X(VALLOC_ERROR_OS_COMMIT_FAILED)                                 \
X(VALLOC_ERROR_OS_DECOMMIT_FAILED)                               \
X(VALLOC_ERROR_OS_RELEASE_FAILED)                                \
X(VALLOC_ERROR_OS_PROTECT_FAILED)                                \
X(VALLOC_ERROR_OUT_OF_MEMORY)                                    \
X(VALLOC_ERROR_INVALID_POINTER)                                  \
X(VALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO)   \
X(VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT)    \
X(VALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED)         \
X(VALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED)     \
X(VALLOC_ERROR_LAST)

#define VALLOC_ENUM_ITEM(name) name,
#define VALLOC_STRING_CASE(name) case name: return #name;

#define VALLOC_CREATE_ERROR_CODES(EnumName, FunctionName, Items)     \
typedef enum EnumName {                                              \
	VALLOC_CMP_LT_OR_ISEQ_NEG = -1,                              \
	VALLOC_OK_OR_NEQ = 0,                                        \
	VALLOC_CMP_GT_OR_ISEQ = 1,                                   \
	Items(VALLOC_ENUM_ITEM)                                      \
	VALLOC_ERROR_COUNT                                           \
} EnumName;                                                          \
static const char *FunctionName(EnumName code)                       \
{                                                                    \
	switch (code) {                                              \
		case VALLOC_OK_OR_NEQ: return "No Error";            \
		Items(VALLOC_STRING_CASE)                            \
		case VALLOC_ERROR_COUNT: return "Internal: Error Count"; \
		default: return "UNKNOWN_ERROR";                     \
	}                                                            \
}
VALLOC_CREATE_ERROR_CODES(ErrorVAlloc, vallocerr_tos, VALLOC_ERRCODE)

/*****************************************\
* OS Virtual Memory Primitives Prototypes *
\*****************************************/
static usz
vmem_page_size(void);

static ErrorVAlloc
vmem_reserve(void **out, usz len);

static ErrorVAlloc
vmem_commit(void *ptr, usz len);

static ErrorVAlloc
vmem_decommit(void *ptr, usz len);

static ErrorVAlloc
vmem_release(void *base, usz total_len);

static ErrorVAlloc
vmem_guard(void *ptr, usz len);

/*****************************************\
* Virtual Linear Allocator Prototypes     *
\*****************************************/
static ErrorVAlloc
valloc_init(VAlloc *out, usz reserve_len, usz commit_step);

static ErrorVAlloc
valloc_alloc(void **out, VAlloc *arena, usz len, usz align);

static ErrorVAlloc
valloc_realloc(void **out, VAlloc *arena, void *oldbuf, usz len, usz align);

static ErrorVAlloc
valloc_reset(VAlloc *arena);

static ErrorVAlloc
valloc_destroy(VAlloc *arena);

static ErrorVAlloc
tvalloc_save(TVAlloc *out, VAlloc *arena);

static ErrorVAlloc
tvalloc_load(TVAlloc *temp);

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
valloc_next_pow2(usz v)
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
valloc_align_up(usz v, usz align)
{
	usz over;

	over = TSTD_ALIGN_OVER(v, align);
	return (over == 0) ? v : (v + (align - over));
}

static usz
vmem_page_size(void)
{
#if defined(VALLOC_PLAT_WINDOWS)
	SYSTEM_INFO si;

	GetSystemInfo(&si);
	return (si.dwPageSize > 0) ? (usz)si.dwPageSize : (usz)4096;
#elif defined(VALLOC_PLAT_WASM)
	return (usz)65536;
#elif defined(VALLOC_PLAT_POSIX)
	long ps;

	ps = sysconf(_SC_PAGESIZE);
	return (ps > 0) ? (usz)ps : (usz)4096;
#endif
}

static ErrorVAlloc
vmem_reserve(void **out, usz len)
{
	void *p;

	if (out == (void **)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

#if defined(VALLOC_PLAT_WINDOWS)
	p = VirtualAlloc((LPVOID)0, (SIZE_T)len, MEM_RESERVE, PAGE_NOACCESS);
	if (p == (void *)0) {
		return VALLOC_ERROR_OS_RESERVE_FAILED;
	}
	*out = p;
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_WASM)
	#if defined(__EMSCRIPTEN__)
		p = mmap((void *)0, len, PROT_NONE,
		         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (p == MAP_FAILED) {
			return VALLOC_ERROR_OS_RESERVE_FAILED;
		}
		*out = p;
		return VALLOC_OK_OR_NEQ;
	#else
		{
			usz pages;
			long prev_pages;

			pages = (len + 65535U) >> 16;
			prev_pages = __builtin_wasm_memory_grow(0, pages);
			if (prev_pages < 0) {
				return VALLOC_ERROR_OS_RESERVE_FAILED;
			}
			p = (void *)((usz)prev_pages << 16);
			TSTD_MEMZERO(p, pages << 16);
			*out = p;
			return VALLOC_OK_OR_NEQ;
		}
	#endif
#elif defined(VALLOC_PLAT_POSIX)
	p = mmap((void *)0, len, PROT_NONE,
	         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (p == MAP_FAILED) {
		return VALLOC_ERROR_OS_RESERVE_FAILED;
	}
	*out = p;
	return VALLOC_OK_OR_NEQ;
#endif
}

static ErrorVAlloc
vmem_commit(void *ptr, usz len)
{
	if (ptr == (void *)0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

#if defined(VALLOC_PLAT_WINDOWS)
	if (VirtualAlloc((LPVOID)ptr, (SIZE_T)len,
	                 MEM_COMMIT, PAGE_READWRITE) == (LPVOID)0) {
		return VALLOC_ERROR_OS_COMMIT_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_WASM)
	#if defined(__EMSCRIPTEN__)
		if (mprotect(ptr, len, PROT_READ | PROT_WRITE) != 0) {
			return VALLOC_ERROR_OS_COMMIT_FAILED;
		}
	#endif
	TSTD_MEMZERO(ptr, len);
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_POSIX)
	if (mprotect(ptr, len, PROT_READ | PROT_WRITE) != 0) {
		return VALLOC_ERROR_OS_COMMIT_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#endif
}

static ErrorVAlloc
vmem_decommit(void *ptr, usz len)
{
	if (ptr == (void *)0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

#if defined(VALLOC_PLAT_WINDOWS)
	if (!VirtualFree((LPVOID)ptr, (SIZE_T)len, MEM_DECOMMIT)) {
		return VALLOC_ERROR_OS_DECOMMIT_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_WASM)
	TSTD_MEMZERO(ptr, len);
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_POSIX)
	#if defined(MADV_DONTNEED)
		madvise(ptr, len, MADV_DONTNEED);
	#endif
	if (mprotect(ptr, len, PROT_NONE) != 0) {
		return VALLOC_ERROR_OS_DECOMMIT_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#endif
}

static ErrorVAlloc
vmem_release(void *base, usz total_len)
{
	if (base == (void *)0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (total_len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

#if defined(VALLOC_PLAT_WINDOWS)
	(void)total_len;
	if (!VirtualFree((LPVOID)base, 0, MEM_RELEASE)) {
		return VALLOC_ERROR_OS_RELEASE_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_WASM)
	#if defined(__EMSCRIPTEN__)
		if (munmap(base, total_len) != 0) {
			return VALLOC_ERROR_OS_RELEASE_FAILED;
		}
	#else
		(void)total_len;
	#endif
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_POSIX)
	if (munmap(base, total_len) != 0) {
		return VALLOC_ERROR_OS_RELEASE_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#endif
}

static ErrorVAlloc
vmem_guard(void *ptr, usz len)
{
	if (ptr == (void *)0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_IS_NULL;
	}
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

#if defined(VALLOC_PLAT_WINDOWS)
	{
		DWORD old_prot;

		old_prot = 0;
		if (!VirtualProtect((LPVOID)ptr, (SIZE_T)len,
		                    PAGE_NOACCESS, &old_prot)) {
			return VALLOC_ERROR_OS_PROTECT_FAILED;
		}
		return VALLOC_OK_OR_NEQ;
	}
#elif defined(VALLOC_PLAT_WASM)
	#if defined(__EMSCRIPTEN__)
		if (mprotect(ptr, len, PROT_NONE) != 0) {
			return VALLOC_ERROR_OS_PROTECT_FAILED;
		}
	#endif
	return VALLOC_OK_OR_NEQ;
#elif defined(VALLOC_PLAT_POSIX)
	if (mprotect(ptr, len, PROT_NONE) != 0) {
		return VALLOC_ERROR_OS_PROTECT_FAILED;
	}
	return VALLOC_OK_OR_NEQ;
#endif
}

static ErrorVAlloc
valloc_init(VAlloc *out, usz reserve_len, usz commit_step)
{
	usz         ps;
	usz         res_aligned;
	usz         step_aligned;
	void        *base;
	ErrorVAlloc err;

	if (out == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (reserve_len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	ps = vmem_page_size();
	res_aligned = valloc_align_up(reserve_len, ps);
	step_aligned = (commit_step == 0)
	               ? (ps * 16) : valloc_align_up(commit_step, ps);
	if (step_aligned > res_aligned) {
		step_aligned = res_aligned;
	}

	base = (void *)0;
	err = vmem_reserve(&base, res_aligned);
	if (err != VALLOC_OK_OR_NEQ || base == (void *)0) {
		return err;
	}

	/* Commit initial chunk and enforce ZII */
	err = vmem_commit(base, step_aligned);
	if (err != VALLOC_OK_OR_NEQ) {
		vmem_release(base, res_aligned);
		return err;
	}
	TSTD_MEMZERO(base, step_aligned);

	out->data.ptr = base;
	out->reserved_len = res_aligned;
	out->committed_len = step_aligned;
	out->commit_step = step_aligned;
	out->page_size = ps;
	out->poff = 0;
	out->coff = 0;

	return (res_aligned != reserve_len)
	       ? VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT
	       : VALLOC_OK_OR_NEQ;
}

static ErrorVAlloc
valloc_ensure_committed(VAlloc *arena, usz required_end)
{
	usz         target;
	usz         delta;
	u8          *commit_ptr;
	ErrorVAlloc err;

	if (required_end <= arena->committed_len) {
		return VALLOC_OK_OR_NEQ;
	}
	if (required_end > arena->reserved_len) {
		return VALLOC_ERROR_OUT_OF_MEMORY;
	}

	target = valloc_align_up(required_end, arena->commit_step);
	if (target > arena->reserved_len) {
		target = arena->reserved_len;
	}

	delta = target - arena->committed_len;
	commit_ptr = arena->data.p8 + arena->committed_len;
	err = vmem_commit((void *)commit_ptr, delta);
	if (err != VALLOC_OK_OR_NEQ) {
		return err;
	}

	/* ZII: guarantee newly committed pages are zeroed */
	TSTD_MEMZERO((void *)commit_ptr, delta);
	arena->committed_len = target;
	return VALLOC_OK_OR_NEQ;
}

static ErrorVAlloc
valloc_alloc(void **out, VAlloc *arena, usz len, usz align)
{
	usz         a;
	usz         nlen;
	usz         pad;
	usz         start_off;
	usz         end_off;
	int         warn_align;
	int         warn_len;
	u8          *res;
	ErrorVAlloc err;

	if (out == (void **)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = valloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	pad = TSTD_ALIGN_PAD((usz)(arena->data.p8 + arena->coff), a);
	if (pad > (arena->reserved_len - arena->coff)) {
		return VALLOC_ERROR_OUT_OF_MEMORY;
	}
	start_off = arena->coff + pad;
	if (nlen > (arena->reserved_len - start_off)) {
		return VALLOC_ERROR_OUT_OF_MEMORY;
	}
	end_off = start_off + nlen;

	err = valloc_ensure_committed(arena, end_off);
	if (err != VALLOC_OK_OR_NEQ) {
		return err;
	}

	res = arena->data.p8 + start_off;
	TSTD_MEMZERO((void *)res, nlen);

	arena->poff = start_off;
	arena->coff = end_off;
	*out = (void *)res;

	if (warn_align && warn_len) {
		return VALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
	}
	if (warn_align) {
		return VALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
	}
	if (warn_len) {
		return VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
	}
	return VALLOC_OK_OR_NEQ;
}

static ErrorVAlloc
valloc_realloc(void **out, VAlloc *arena, void *oldbuf, usz len, usz align)
{
	usz         a;
	usz         nlen;
	int         warn_align;
	int         warn_len;
	u8          *old_p;
	u8          *last_p;
	ErrorVAlloc err;

	if (out == (void **)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	*out = (void *)0;

	if (arena == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (len == 0) {
		return VALLOC_ERROR_PARAMETER_BUFFER_LENGTH_IS_ZERO;
	}

	if (oldbuf == (void *)0) {
		err = valloc_alloc(out, arena, len, align);
		if (err == VALLOC_OK_OR_NEQ) {
			return VALLOC_WARNING_PARAMETER_OLD_BUFFER_IGNORED_HAS_ALLOCATED;
		}
		return err;
	}

	old_p = (u8 *)oldbuf;
	if (old_p < arena->data.p8 ||
	    old_p >= (arena->data.p8 + arena->coff)) {
		return VALLOC_ERROR_INVALID_POINTER;
	}

	warn_align = 0;
	a = align;
	if (!TSTD_IS_POW2(a)) {
		a = valloc_next_pow2(a);
		warn_align = 1;
	}

	warn_len = 0;
	nlen = len;
	if (TSTD_ALIGN_OVER(nlen, a) != 0) {
		nlen += TSTD_ALIGN_PAD(nlen, a);
		warn_len = 1;
	}

	last_p = arena->data.p8 + arena->poff;
	if (arena->coff > 0 && old_p == last_p &&
	    TSTD_ALIGN_OVER((usz)old_p, a) == 0) {
		usz old_size;
		usz new_end;

		old_size = arena->coff - arena->poff;
		if (nlen > (arena->reserved_len - arena->poff)) {
			return VALLOC_ERROR_OUT_OF_MEMORY;
		}
		new_end = arena->poff + nlen;
		err = valloc_ensure_committed(arena, new_end);
		if (err != VALLOC_OK_OR_NEQ) {
			return err;
		}

		if (nlen > old_size) {
			TSTD_MEMZERO(old_p + old_size, nlen - old_size);
		} else if (nlen < old_size) {
			TSTD_MEMZERO(old_p + nlen, old_size - nlen);
		}

		arena->coff = new_end;
		*out = (void *)old_p;

		if (warn_align && warn_len) {
			return VALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return VALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return VALLOC_OK_OR_NEQ;
	}

	{
		void *new_ptr;
		usz  max_copy;

		new_ptr = (void *)0;
		err = valloc_alloc(&new_ptr, arena, nlen, a);
		if (new_ptr == (void *)0) {
			return err;
		}

		max_copy = (usz)((arena->data.p8 + arena->poff) - old_p);
		if (max_copy > 0) {
			TSTD_MEMCPY(new_ptr, old_p, TSTD_IMIN(max_copy, len));
		}

		*out = new_ptr;
		if (warn_align && warn_len) {
			return VALLOC_WARNING_PARAMETER_LENGTH_AND_ALIGNMENT_UPDATED;
		}
		if (warn_align) {
			return VALLOC_WARNING_PARAMETER_ALIGNMENT_FIXED_TO_BE_POWER_OF_TWO;
		}
		if (warn_len) {
			return VALLOC_WARNING_PARAMETER_LENGTH_UPDATED_TO_MATCH_ALIGNMENT;
		}
		return VALLOC_OK_OR_NEQ;
	}
}

static ErrorVAlloc
valloc_reset(VAlloc *arena)
{
	ErrorVAlloc err;

	if (arena == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	/* Decommit all extra pages beyond initial commit_step back to the OS */
	if (arena->committed_len > arena->commit_step) {
		err = vmem_decommit(arena->data.p8 + arena->commit_step,
		                    arena->committed_len - arena->commit_step);
		if (err != VALLOC_OK_OR_NEQ) {
			return err;
		}
		arena->committed_len = arena->commit_step;
	}

	/* ZII: zero-initialize the retained first commit_step chunk */
	if (arena->coff > 0) {
		usz wipe_len;

		wipe_len = (arena->coff < arena->committed_len)
		           ? arena->coff : arena->committed_len;
		TSTD_MEMZERO(arena->data.ptr, wipe_len);
	}

	arena->poff = 0;
	arena->coff = 0;
	return VALLOC_OK_OR_NEQ;
}

static ErrorVAlloc
valloc_destroy(VAlloc *arena)
{
	ErrorVAlloc err;

	if (arena == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	err = vmem_release(arena->data.ptr, arena->reserved_len);
	arena->data.ptr = (void *)0;
	arena->reserved_len = 0;
	arena->committed_len = 0;
	arena->commit_step = 0;
	arena->page_size = 0;
	arena->poff = 0;
	arena->coff = 0;
	return err;
}

static ErrorVAlloc
tvalloc_save(TVAlloc *out, VAlloc *arena)
{
	if (out == (TVAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (arena == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (arena->data.ptr == (void *)0 || arena->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	out->va = arena;
	out->prev = arena->poff;
	out->cur = arena->coff;
	return VALLOC_OK_OR_NEQ;
}

static ErrorVAlloc
tvalloc_load(TVAlloc *temp)
{
	if (temp == (TVAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_OUT_IS_NULL;
	}
	if (temp->va == (VAlloc *)0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NULL;
	}
	if (temp->va->data.ptr == (void *)0 || temp->va->reserved_len == 0) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}
	if (temp->cur > temp->va->committed_len || temp->prev > temp->cur) {
		return VALLOC_ERROR_PARAMETER_VALLOC_ARENA_IS_NOT_INITIALIZED;
	}

	/* ZII: zero-initialize rewound region [temp->cur .. temp->va->coff) */
	if (temp->va->coff > temp->cur) {
		TSTD_MEMZERO(temp->va->data.p8 + temp->cur,
		             temp->va->coff - temp->cur);
	}
	temp->va->poff = temp->prev;
	temp->va->coff = temp->cur;
	return VALLOC_OK_OR_NEQ;
}

#endif /* INCLUDE_ALLOC_VALLOC_H */

