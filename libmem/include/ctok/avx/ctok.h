#ifndef LIBMEM_STANDALONE_INCLUDE_CTOK_SSE42_CTOK_H
#define LIBMEM_STANDALONE_INCLUDE_CTOK_SSE42_CTOK_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* ctok (C Tokens) is a set of functions that can replace the C Standard
* Library Version of the <ctype.h> for ascii, along with c string validation
* versions. There is a lot of magic that goes on here with tables and such.
* Please read the Data Structures Section [Which also contains Magical Data
* and defines] for more information. This is the AVX Version, so its
* faster than the scalar version and SSE versions but not faster than the
* later cpu features.
*
* [Trivia]
* Naming this was hard, and its kinda not final (yet). I initially called
* it ctypes to match the header <ctype.h>, but it evolved into a string
* validation, keeping the names. I did the unfortunate thing and ask AI
* if it was a good idea to continue calling it ctypes and it disagreed. So,
* it gave me a few names (ascii/sascii/cascii, sclass/cclass, lex/slex,
* text/stext, chr/schr, tok/stok, and scase/cops). While I like cops (its
* like a pun with the word cops and even cooler "c ops", which i thought
* about special forces for c devs.) It felt too broad (in fact they all
* felt either broad or narrow). It basically came down to begrudgingly lex
* until i thought about ctok (C Tokens). Thats where i landed the name ctok.
* Thankfully this is just a header file with no dependencies.
*
* [MAJOR NOTE: stok]
* Due to the nature on how stok works, it is unavailable in this header
* file. If this is something you need, It will be in the library version
* of libmem. This file will remain free of dependencies, and stok requires
* a mutex to ensure it is thread safe. Sorry for the Inconvenience.
*
* This file has these designs in mind:
*    - s* usage should not be complex to use.
*    - s* should be completely standalone with no external dependencies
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

/******************************\
* [SSE2] CPU Feature Defines   *
\******************************/
#ifndef LIBMEM_AVX_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX_FN __attribute__((target("avx")))
	#else
		#define LIBMEM_AVX_FN
	#endif
#endif

#ifndef LIBMEM_AVX_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX_HELPER __attribute__((target("avx"), unused))
	#else
		#define LIBMEM_AVX_HELPER
	#endif
#endif

#if LIBMEM_AVX_GCC_VERSION > 0 && LIBMEM_AVX_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

/*****************************\
* [SSE2] Character Validation *
\*****************************/
enum {
	AVX_CTOK_BIN      = 1U << 0,
	AVX_CTOK_OCT      = 1U << 1,
	AVX_CTOK_NUM      = 1U << 2,
	AVX_CTOK_HEX      = 1U << 3,
	AVX_CTOK_LOWER    = 1U << 4,
	AVX_CTOK_UPPER    = 1U << 5,
	AVX_CTOK_BLANK    = 1U << 6,
	AVX_CTOK_CTRL     = 1U << 7,
	AVX_CTOK_SYMBOL   = 1U << 8,
	AVX_CTOK_SPACE    = 1U << 9,
	AVX_CTOK_KB_NOWS  = 1U << 10,
	AVX_CTOK_KB_WS    = 1U << 11
};

#define AVX_CTOK_ALPHA    (AVX_CTOK_LOWER | AVX_CTOK_UPPER)
#define AVX_CTOK_ALPHANUM (AVX_CTOK_ALPHA | AVX_CTOK_NUM)

static const u16 avx_ctok_lut[256] = {
	/* 0x00 - 0x07 */
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	/* 0x08 - 0x0F */
	AVX_CTOK_CTRL,
	AVX_CTOK_CTRL | AVX_CTOK_BLANK | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	AVX_CTOK_CTRL | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	AVX_CTOK_CTRL | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	AVX_CTOK_CTRL | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	AVX_CTOK_CTRL | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	/* 0x10 - 0x1F */
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL, AVX_CTOK_CTRL,
	/* 0x20 */
	AVX_CTOK_BLANK | AVX_CTOK_SPACE | AVX_CTOK_KB_WS,
	/* 0x21 - 0x2F */
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x30 - 0x31 */
	AVX_CTOK_BIN | AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_BIN | AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x32 - 0x37 */
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_OCT | AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x38 - 0x39 */
	AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_NUM | AVX_CTOK_HEX | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x3A - 0x40 */
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x41 - 0x46 */
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x47 - 0x5A */
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_UPPER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x5B - 0x60 */
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x61 - 0x66 */
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_HEX | AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x67 - 0x7A */
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_LOWER | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x7B - 0x7E */
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	AVX_CTOK_SYMBOL | AVX_CTOK_KB_NOWS | AVX_CTOK_KB_WS,
	/* 0x7F */
	AVX_CTOK_CTRL
};

static const u8 avx_ctok_debruijn32[32] = {
	 0,  1, 28,  2, 29, 14, 24,  3,
	30, 22, 20, 15, 25, 17,  4,  8,
	31, 27, 13, 23, 21, 19, 16,  7,
	26, 12, 18,  6, 11,  5, 10,  9
};

/****************************\
* [AVX] Character Validation *
\****************************/
static LIBMEM_AVX_FN int
avx_cis_bin(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_oct(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_num(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_hex(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_alpha(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_alphanum(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_kbchr(c8 ch, int include_whitespace);

static LIBMEM_AVX_FN int
avx_cis_lower(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_upper(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_blank(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_ctrl(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_symbol(c8 ch);

static LIBMEM_AVX_FN int
avx_cis_space(c8 ch);

static LIBMEM_AVX_FN c8  
avx_cto_lower(c8 ch);

static LIBMEM_AVX_FN c8  
avx_cto_upper(c8 ch);


/****************************************\
* [AVX] Character Validation (In String) *
\****************************************/
static LIBMEM_AVX_FN int
avx_sis_bin(cstr str);

static LIBMEM_AVX_FN int
avx_sis_oct(cstr str);

static LIBMEM_AVX_FN int
avx_sis_int(cstr str);

static LIBMEM_AVX_FN int
avx_sis_hex(cstr str);

static LIBMEM_AVX_FN int
avx_sis_fp(cstr str);

static LIBMEM_AVX_FN int
avx_sis_num(cstr str);

static LIBMEM_AVX_FN int
avx_sis_alpha(cstr str);

static LIBMEM_AVX_FN int
avx_sis_alphanum(cstr str);

static LIBMEM_AVX_FN int
avx_sis_kbchr(cstr str, int include_whitespace);

static LIBMEM_AVX_FN int
avx_sis_lower(cstr str);

static LIBMEM_AVX_FN int
avx_sis_upper(cstr str);

static LIBMEM_AVX_FN int
avx_sis_blank(cstr str);

static LIBMEM_AVX_FN int
avx_sis_ctrl(cstr str);

static LIBMEM_AVX_FN int
avx_sis_symbol(cstr str);

static LIBMEM_AVX_FN int
avx_sis_space(cstr str);

static LIBMEM_AVX_FN c8 *
avx_sto_lower(c8 *str);

static LIBMEM_AVX_FN c8 *
avx_sto_upper(c8 *str);


/************************************************\
* [AVX] Character Validation (In Counted String) *
\************************************************/
static LIBMEM_AVX_FN int
avx_snis_bin(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_oct(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_int(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_hex(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_fp(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_num(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_alpha(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_alphanum(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_kbchr(cstr str, usz max_len, int include_whitespace);

static LIBMEM_AVX_FN int
avx_snis_lower(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_upper(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_blank(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_ctrl(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_symbol(cstr str, usz max_len);

static LIBMEM_AVX_FN int
avx_snis_space(cstr str, usz max_len);

static LIBMEM_AVX_FN c8 *
avx_snto_lower(c8 *str, usz max_len);

static LIBMEM_AVX_FN c8 *
avx_snto_upper(c8 *str, usz max_len);


/**************************************************\
* [AVX] Character Validation (In String, Cursored) *
\**************************************************/
static LIBMEM_AVX_FN int
avx_sis_binc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_octc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_intc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_hexc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_fpc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_numc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_alphac(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_alphanumc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_kbchrc(cstr str, usz cursor, usz cursor_len, int include_whitespace);

static LIBMEM_AVX_FN int
avx_sis_lowerc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_upperc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_blankc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_ctrlc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_symbolc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_sis_spacec(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN c8 *
avx_sto_lowerc(c8 *str, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN c8 *
avx_sto_upperc(c8 *str, usz cursor, usz cursor_len);


/**********************************************************\
* [AVX] Character Validation (In Counted String, Cursored) *
\**********************************************************/
static LIBMEM_AVX_FN int
avx_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
	            int include_whitespace);

static LIBMEM_AVX_FN int
avx_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN int
avx_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN c8 *
avx_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX_FN c8 *
avx_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX_HELPER u32
avx_ctok_ctz32(u32 x)
{
	u32 prod;

	prod = (x & (0U - x)) * 0x077CB531U;
	return (u32)avx_ctok_debruijn32[(prod >> 27) & 31U];
}

static LIBMEM_AVX_HELPER usz
avx_ctok_snlen(const c8 *str, usz max_len)
{
	const u8 *s;
	const u8 *p;
	usz       rem;
	__m128i   v_zero;

	s = (const u8 *)str;
	p = s;
	rem = max_len;

	while (((usz)p & 15U) != 0 && rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	v_zero = _mm_setzero_si128();
	while (rem >= 32 && (((usz)p + 31U) & 4095U) >= 31U) {
		__m128i v0;
		__m128i v1;
		u32     m0;
		u32     m1;

		v0 = _mm_load_si128((const __m128i *)p);
		v1 = _mm_load_si128((const __m128i *)(p + 16));
		m0 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero));
		m1 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero));
		if ((m0 | m1) != 0) {
			return (usz)(p - s) + (usz)avx_ctok_ctz32(m0 | (m1 << 16));
		}
		p += 32;
		rem -= 32;
	}

	while (rem >= 16) {
		__m128i v;
		u32     m;

		v = _mm_load_si128((const __m128i *)p);
		m = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v, v_zero));
		if (m != 0) {
			return (usz)(p - s) + (usz)avx_ctok_ctz32(m);
		}
		p += 16;
		rem -= 16;
	}

	while (rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	return max_len;
}

static LIBMEM_AVX_HELPER unsigned int
avx_ctok_match_vec(__m128i v, u16 mask)
{
	__m128i rng;
	__m128i res;

	switch (mask) {
	case AVX_CTOK_NUM:
		rng = _mm_setr_epi8('0', '9', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_LOWER:
		rng = _mm_setr_epi8('a', 'z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_UPPER:
		rng = _mm_setr_epi8('A', 'Z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_ALPHA:
		rng = _mm_setr_epi8('A', 'Z', 'a', 'z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_ALPHANUM:
		rng = _mm_setr_epi8('0', '9', 'A', 'Z', 'a', 'z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_HEX:
		rng = _mm_setr_epi8('0', '9', 'A', 'F', 'a', 'f', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_SPACE:
		rng = _mm_setr_epi8(0x09, 0x0D, 0x20, 0x20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_BLANK:
		rng = _mm_setr_epi8(0x09, 0x09, 0x20, 0x20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_CTRL:
		rng = _mm_setr_epi8(0x01, 0x1F, 0x7F, 0x7F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		res = _mm_cmpistrm(rng, v, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_BIT_MASK);
		return (unsigned int)_mm_cvtsi128_si32(res) |
		       (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(v, _mm_setzero_si128()));

	case AVX_CTOK_KB_NOWS:
		rng = _mm_setr_epi8(0x21, 0x7E, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_KB_WS:
		rng = _mm_setr_epi8(0x09, 0x0D, 0x20, 0x7E, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
		break;

	case AVX_CTOK_SYMBOL:
		rng = _mm_setr_epi8(0x21, 0x2F, 0x3A, 0x40, 0x5B, 0x60, 0x7B, 0x7E,
		                    0, 0, 0, 0, 0, 0, 0, 0);
		break;

	default:
		return 0;
	}

	res = _mm_cmpistrm(rng, v, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_BIT_MASK);
	return (unsigned int)_mm_cvtsi128_si32(res) & 0xFFFFU;
}

static LIBMEM_AVX_HELPER int
avx_ctok_sis_mask(cstr str, u16 mask, int empty_res)
{
	const u8 *p;
	__m128i   v_zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	while (((usz)p & 15U) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
	}

	v_zero = _mm_setzero_si128();
	for (;;) {
		__m128i v0;
		__m128i v1;
		u32     z0;
		u32     z1;
		u32     m0;
		u32     m1;

		v0 = _mm_load_si128((const __m128i *)p);
		z0 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero));
		m0 = (u32)avx_ctok_match_vec(v0, mask);
		if (z0 != 0) {
			u32 first_z;
			u32 valid_bits;

			first_z = avx_ctok_ctz32(z0);
			valid_bits = (1U << first_z) - 1U;
			return ((m0 & valid_bits) == valid_bits) ? 1 : 0;
		}
		if (m0 != 0xFFFFU) {
			return 0;
		}

		v1 = _mm_load_si128((const __m128i *)(p + 16));
		z1 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero));
		m1 = (u32)avx_ctok_match_vec(v1, mask);
		if (z1 != 0) {
			u32 first_z;
			u32 valid_bits;

			first_z = avx_ctok_ctz32(z1);
			valid_bits = (1U << first_z) - 1U;
			return ((m1 & valid_bits) == valid_bits) ? 1 : 0;
		}
		if (m1 != 0xFFFFU) {
			return 0;
		}

		p += 32;
	}
}

static LIBMEM_AVX_HELPER int
avx_ctok_snis_mask(cstr str, usz max_len, u16 mask, int empty_res)
{
	const u8 *p;
	usz       rem;
	__m128i   v_zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	rem = max_len;
	v_zero = _mm_setzero_si128();

	while (rem >= 32) {
		__m128i v0;
		__m128i v1;
		u32     z0;
		u32     z1;
		u32     m0;
		u32     m1;

		v0 = _mm_loadu_si128((const __m128i *)p);
		v1 = _mm_loadu_si128((const __m128i *)(p + 16));
		z0 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero));
		z1 = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero));
		m0 = (u32)avx_ctok_match_vec(v0, mask);
		m1 = (u32)avx_ctok_match_vec(v1, mask);

		if ((z0 | z1) != 0) {
			u32 z_all;
			u32 m_all;
			u32 first_z;
			u32 valid_bits;

			z_all = z0 | (z1 << 16);
			m_all = m0 | (m1 << 16);
			first_z = avx_ctok_ctz32(z_all);
			valid_bits = (1U << first_z) - 1U;
			return ((m_all & valid_bits) == valid_bits) ? 1 : 0;
		}

		if ((m0 & m1) != 0xFFFFU) {
			return 0;
		}
		p += 32;
		rem -= 32;
	}

	while (rem >= 16) {
		__m128i v;
		u32     zmask;
		u32     mmask;

		v = _mm_loadu_si128((const __m128i *)p);
		zmask = (u32)_mm_movemask_epi8(_mm_cmpeq_epi8(v, v_zero));
		mmask = (u32)avx_ctok_match_vec(v, mask);

		if (zmask != 0) {
			u32 first_z;
			u32 valid_bits;

			first_z = avx_ctok_ctz32(zmask);
			valid_bits = (1U << first_z) - 1U;
			return ((mmask & valid_bits) == valid_bits) ? 1 : 0;
		}

		if (mmask != 0xFFFFU) {
			return 0;
		}
		p += 16;
		rem -= 16;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	return 1;
}

static LIBMEM_AVX_HELPER int
avx_ctok_parse_int_suffix(const u8 *p, usz rem)
{
	usz u_cnt;
	usz l_cnt;

	u_cnt = 0;
	l_cnt = 0;

	while (rem > 0) {
		u8 c;

		c = (u8)(*p | 0x20U);
		if (c == (u8)'u') {
			if (u_cnt > 0) {
				return 0;
			}
			u_cnt = 1;
			p++;
			rem--;
		} else if (c == (u8)'l') {
			if (l_cnt > 0) {
				return 0;
			}
			l_cnt = 1;
			p++;
			rem--;
			if (rem > 0 && (u8)(*p | 0x20U) == (u8)'l') {
				l_cnt = 2;
				p++;
				rem--;
			}
		} else {
			return 0;
		}
	}

	return 1;
}

static LIBMEM_AVX_HELPER int
avx_ctok_snis_radix_int(cstr str, usz max_len, u16 digit_mask, u8 pfx_char)
{
	const u8 *p;
	usz       rem;
	usz       digits;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	rem = avx_ctok_snlen(str, max_len);
	if (rem == 0) {
		return 0;
	}

	if (*p == (u8)'+' || *p == (u8)'-') {
		p++;
		rem--;
		if (rem == 0) {
			return 0;
		}
	}

	if (rem >= 2 && p[0] == (u8)'0' && (u8)(p[1] | 0x20U) == pfx_char) {
		p += 2;
		rem -= 2;
		if (rem == 0) {
			return 0;
		}
	}

	digits = 0;
	if (digit_mask == AVX_CTOK_NUM || digit_mask == AVX_CTOK_HEX) {
		while (rem >= 16) {
			__m128i      v;
			unsigned int mmask;

			v = _mm_loadu_si128((const __m128i *)p);
			mmask = avx_ctok_match_vec(v, digit_mask);
			if (mmask != 0xFFFFU) {
				u32 run;

				run = avx_ctok_ctz32(mmask ^ 0xFFFFU);
				p += run;
				rem -= run;
				digits += run;
				goto radix_tail;
			}
			p += 16;
			rem -= 16;
			digits += 16;
		}
	}

radix_tail:
	while (rem > 0 && (avx_ctok_lut[*p] & digit_mask) != 0) {
		p++;
		rem--;
		digits++;
	}

	if (digits == 0) {
		return 0;
	}

	if (rem == 0) {
		return 1;
	}

	return avx_ctok_parse_int_suffix(p, rem);
}

static LIBMEM_AVX_HELPER int
avx_ctok_snis_fp_impl(cstr str, usz max_len)
{
	const u8 *p;
	usz       rem;
	usz       int_digits;
	usz       frac_digits;
	int       has_dot;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	rem = avx_ctok_snlen(str, max_len);
	if (rem == 0) {
		return 0;
	}

	if (*p == (u8)'+' || *p == (u8)'-') {
		p++;
		rem--;
		if (rem == 0) {
			return 0;
		}
	}

	if (rem == 3) {
		u8 c0;
		u8 c1;
		u8 c2;

		c0 = (u8)(p[0] | 0x20U);
		c1 = (u8)(p[1] | 0x20U);
		c2 = (u8)(p[2] | 0x20U);
		if ((c0 == (u8)'i' && c1 == (u8)'n' && c2 == (u8)'f') ||
		    (c0 == (u8)'n' && c1 == (u8)'a' && c2 == (u8)'n')) {
			return 1;
		}
	} else if (rem == 8) {
		if ((u8)(p[0] | 0x20U) == (u8)'i' &&
		    (u8)(p[1] | 0x20U) == (u8)'n' &&
		    (u8)(p[2] | 0x20U) == (u8)'f' &&
		    (u8)(p[3] | 0x20U) == (u8)'i' &&
		    (u8)(p[4] | 0x20U) == (u8)'n' &&
		    (u8)(p[5] | 0x20U) == (u8)'i' &&
		    (u8)(p[6] | 0x20U) == (u8)'t' &&
		    (u8)(p[7] | 0x20U) == (u8)'y') {
			return 1;
		}
	}

	if (rem >= 2 && p[0] == (u8)'0') {
		u8 pfx;

		pfx = (u8)(p[1] | 0x20U);
		if (pfx == (u8)'b' || pfx == (u8)'o' ||
		    pfx == (u8)'d' || pfx == (u8)'x') {
			return 0;
		}
	}

	int_digits = 0;
	while (rem >= 16) {
		__m128i      v;
		unsigned int mmask;

		v = _mm_loadu_si128((const __m128i *)p);
		mmask = avx_ctok_match_vec(v, AVX_CTOK_NUM);
		if (mmask != 0xFFFFU) {
			u32 run;

			run = avx_ctok_ctz32(mmask ^ 0xFFFFU);
			p += run;
			rem -= run;
			int_digits += run;
			goto fp_int_tail;
		}
		p += 16;
		rem -= 16;
		int_digits += 16;
	}

fp_int_tail:
	while (rem > 0 && (u8)(*p - (u8)'0') < 10U) {
		p++;
		rem--;
		int_digits++;
	}

	if (int_digits == 0) {
		return 0;
	}

	has_dot = 0;
	frac_digits = 0;
	if (rem > 0 && *p == (u8)'.') {
		has_dot = 1;
		p++;
		rem--;
		while (rem >= 16) {
			__m128i      v;
			unsigned int mmask;

			v = _mm_loadu_si128((const __m128i *)p);
			mmask = avx_ctok_match_vec(v, AVX_CTOK_NUM);
			if (mmask != 0xFFFFU) {
				u32 run;

				run = avx_ctok_ctz32(mmask ^ 0xFFFFU);
				p += run;
				rem -= run;
				frac_digits += run;
				goto fp_frac_tail;
			}
			p += 16;
			rem -= 16;
			frac_digits += 16;
		}

fp_frac_tail:
		while (rem > 0 && (u8)(*p - (u8)'0') < 10U) {
			p++;
			rem--;
			frac_digits++;
		}
		if (frac_digits == 0) {
			return 0;
		}
	}

	if (rem > 0 && (u8)(*p | 0x20U) == (u8)'e') {
		usz exp_digits;

		p++;
		rem--;
		if (rem > 0 && (*p == (u8)'+' || *p == (u8)'-')) {
			p++;
			rem--;
		}
		exp_digits = 0;
		while (rem > 0 && (u8)(*p - (u8)'0') < 10U) {
			p++;
			rem--;
			exp_digits++;
		}
		if (exp_digits == 0) {
			return 0;
		}
	}

	if (rem == 0) {
		return 1;
	}

	if (rem == 1 && has_dot != 0 && frac_digits > 0) {
		u8 sfx;

		sfx = (u8)(*p | 0x20U);
		if (sfx == (u8)'f' || sfx == (u8)'l') {
			return 1;
		}
	}

	return 0;
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/****************************\
* [AVX] Character Validation *
\****************************/
static LIBMEM_AVX_FN int
avx_cis_bin(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 2U;
}

static LIBMEM_AVX_FN int
avx_cis_oct(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 8U;
}

static LIBMEM_AVX_FN int
avx_cis_num(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 10U;
}

static LIBMEM_AVX_FN int
avx_cis_hex(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_HEX) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_alpha(c8 ch)
{
	return (u8)(((u8)ch | 0x20U) - (u8)'a') < 26U;
}

static LIBMEM_AVX_FN int
avx_cis_alphanum(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_ALPHANUM) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_kbchr(c8 ch, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX_CTOK_KB_WS : (u16)AVX_CTOK_KB_NOWS;
	return (avx_ctok_lut[(u8)ch] & m) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_lower(c8 ch)
{
	return (u8)((u8)ch - (u8)'a') < 26U;
}

static LIBMEM_AVX_FN int
avx_cis_upper(c8 ch)
{
	return (u8)((u8)ch - (u8)'A') < 26U;
}

static LIBMEM_AVX_FN int
avx_cis_blank(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_BLANK) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_ctrl(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_CTRL) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_symbol(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_SYMBOL) != 0;
}

static LIBMEM_AVX_FN int
avx_cis_space(c8 ch)
{
	return (avx_ctok_lut[(u8)ch] & AVX_CTOK_SPACE) != 0;
}

static LIBMEM_AVX_FN c8
avx_cto_lower(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'A') < 26U) {
		return (c8)(u | 0x20U);
	}
	return ch;
}

static LIBMEM_AVX_FN c8
avx_cto_upper(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'a') < 26U) {
		return (c8)(u & ~0x20U);
	}
	return ch;
}

/****************************************\
* [AVX] Character Validation (In String) *
\****************************************/
static LIBMEM_AVX_FN int
avx_sis_bin(cstr str)
{
	return avx_ctok_snis_radix_int(str, (usz)-1, (u16)AVX_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX_FN int
avx_sis_oct(cstr str)
{
	return avx_ctok_snis_radix_int(str, (usz)-1, (u16)AVX_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX_FN int
avx_sis_int(cstr str)
{
	return avx_ctok_snis_radix_int(str, (usz)-1, (u16)AVX_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX_FN int
avx_sis_hex(cstr str)
{
	return avx_ctok_snis_radix_int(str, (usz)-1, (u16)AVX_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX_FN int
avx_sis_fp(cstr str)
{
	return avx_ctok_snis_fp_impl(str, (usz)-1);
}

static LIBMEM_AVX_FN int
avx_sis_num(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_NUM, 0);
}

static LIBMEM_AVX_FN int
avx_sis_alpha(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_ALPHA, 0);
}

static LIBMEM_AVX_FN int
avx_sis_alphanum(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX_FN int
avx_sis_kbchr(cstr str, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX_CTOK_KB_WS : (u16)AVX_CTOK_KB_NOWS;
	return avx_ctok_sis_mask(str, m, 0);
}

static LIBMEM_AVX_FN int
avx_sis_lower(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_LOWER, 0);
}

static LIBMEM_AVX_FN int
avx_sis_upper(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_UPPER, 0);
}

static LIBMEM_AVX_FN int
avx_sis_blank(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_BLANK, 0);
}

static LIBMEM_AVX_FN int
avx_sis_ctrl(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_CTRL, 1);
}

static LIBMEM_AVX_FN int
avx_sis_symbol(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX_FN int
avx_sis_space(cstr str)
{
	return avx_ctok_sis_mask(str, (u16)AVX_CTOK_SPACE, 0);
}

static LIBMEM_AVX_FN c8 *
avx_sto_lower(c8 *str)
{
	u8      *p;
	__m128i  v_zero;
	__m128i  rng;
	__m128i  bit20;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 15U) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'A') < 26U) {
			*p = (u8)(c | 0x20U);
		}
		p++;
	}

	v_zero = _mm_setzero_si128();
	rng    = _mm_setr_epi8('A', 'Z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	bit20  = _mm_set1_epi8(0x20);

	for (;;) {
		__m128i v0;
		__m128i v1;
		__m128i is_up0;
		__m128i is_up1;

		v0 = _mm_load_si128((const __m128i *)p);
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero)) != 0) {
			break;
		}
		v1 = _mm_load_si128((const __m128i *)(p + 16));
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero)) != 0) {
			is_up0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
			v0 = _mm_blendv_epi8(v0, _mm_or_si128(v0, bit20), is_up0);
			_mm_store_si128((__m128i *)p, v0);
			p += 16;
			break;
		}
		is_up0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		is_up1 = _mm_cmpistrm(rng, v1, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v0 = _mm_blendv_epi8(v0, _mm_or_si128(v0, bit20), is_up0);
		v1 = _mm_blendv_epi8(v1, _mm_or_si128(v1, bit20), is_up1);
		_mm_store_si128((__m128i *)p, v0);
		_mm_store_si128((__m128i *)(p + 16), v1);
		p += 32;
	}

	for (;;) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'A') < 26U) {
			*p = (u8)(c | 0x20U);
		}
		p++;
	}
}

static LIBMEM_AVX_FN c8 *
avx_sto_upper(c8 *str)
{
	u8      *p;
	__m128i  v_zero;
	__m128i  rng;
	__m128i  mask_df;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 15U) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'a') < 26U) {
			*p = (u8)(c & ~0x20U);
		}
		p++;
	}

	v_zero  = _mm_setzero_si128();
	rng     = _mm_setr_epi8('a', 'z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	mask_df = _mm_set1_epi8((char)0xDF);

	for (;;) {
		__m128i v0;
		__m128i v1;
		__m128i is_lo0;
		__m128i is_lo1;

		v0 = _mm_load_si128((const __m128i *)p);
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero)) != 0) {
			break;
		}
		v1 = _mm_load_si128((const __m128i *)(p + 16));
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero)) != 0) {
			is_lo0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
			v0 = _mm_blendv_epi8(v0, _mm_and_si128(v0, mask_df), is_lo0);
			_mm_store_si128((__m128i *)p, v0);
			p += 16;
			break;
		}
		is_lo0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		is_lo1 = _mm_cmpistrm(rng, v1, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v0 = _mm_blendv_epi8(v0, _mm_and_si128(v0, mask_df), is_lo0);
		v1 = _mm_blendv_epi8(v1, _mm_and_si128(v1, mask_df), is_lo1);
		_mm_store_si128((__m128i *)p, v0);
		_mm_store_si128((__m128i *)(p + 16), v1);
		p += 32;
	}

	for (;;) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'a') < 26U) {
			*p = (u8)(c & ~0x20U);
		}
		p++;
	}
}

/************************************************\
* [AVX] Character Validation (In Counted String) *
\************************************************/
static LIBMEM_AVX_FN int
avx_snis_bin(cstr str, usz max_len)
{
	return avx_ctok_snis_radix_int(str, max_len, (u16)AVX_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX_FN int
avx_snis_oct(cstr str, usz max_len)
{
	return avx_ctok_snis_radix_int(str, max_len, (u16)AVX_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX_FN int
avx_snis_int(cstr str, usz max_len)
{
	return avx_ctok_snis_radix_int(str, max_len, (u16)AVX_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX_FN int
avx_snis_hex(cstr str, usz max_len)
{
	return avx_ctok_snis_radix_int(str, max_len, (u16)AVX_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX_FN int
avx_snis_fp(cstr str, usz max_len)
{
	return avx_ctok_snis_fp_impl(str, max_len);
}

static LIBMEM_AVX_FN int
avx_snis_num(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_NUM, 0);
}

static LIBMEM_AVX_FN int
avx_snis_alpha(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_ALPHA, 0);
}

static LIBMEM_AVX_FN int
avx_snis_alphanum(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX_FN int
avx_snis_kbchr(cstr str, usz max_len, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX_CTOK_KB_WS : (u16)AVX_CTOK_KB_NOWS;
	return avx_ctok_snis_mask(str, max_len, m, 0);
}

static LIBMEM_AVX_FN int
avx_snis_lower(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_LOWER, 0);
}

static LIBMEM_AVX_FN int
avx_snis_upper(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_UPPER, 0);
}

static LIBMEM_AVX_FN int
avx_snis_blank(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_BLANK, 0);
}

static LIBMEM_AVX_FN int
avx_snis_ctrl(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_CTRL, 1);
}

static LIBMEM_AVX_FN int
avx_snis_symbol(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX_FN int
avx_snis_space(cstr str, usz max_len)
{
	return avx_ctok_snis_mask(str, max_len, (u16)AVX_CTOK_SPACE, 0);
}

static LIBMEM_AVX_FN c8 *
avx_snto_lower(c8 *str, usz max_len)
{
	u8      *p;
	usz      rem;
	__m128i  v_zero;
	__m128i  rng;
	__m128i  bit20;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero = _mm_setzero_si128();
	rng    = _mm_setr_epi8('A', 'Z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	bit20  = _mm_set1_epi8(0x20);

	while (rem >= 32) {
		__m128i v0;
		__m128i v1;
		__m128i is_up0;
		__m128i is_up1;

		v0 = _mm_loadu_si128((const __m128i *)p);
		v1 = _mm_loadu_si128((const __m128i *)(p + 16));
		if ((_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero)) |
		     _mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero))) != 0) {
			break;
		}
		is_up0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		is_up1 = _mm_cmpistrm(rng, v1, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v0 = _mm_blendv_epi8(v0, _mm_or_si128(v0, bit20), is_up0);
		v1 = _mm_blendv_epi8(v1, _mm_or_si128(v1, bit20), is_up1);
		_mm_storeu_si128((__m128i *)p, v0);
		_mm_storeu_si128((__m128i *)(p + 16), v1);
		p += 32;
		rem -= 32;
	}

	while (rem >= 16) {
		__m128i v;
		__m128i is_up;

		v = _mm_loadu_si128((const __m128i *)p);
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		is_up = _mm_cmpistrm(rng, v, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v = _mm_blendv_epi8(v, _mm_or_si128(v, bit20), is_up);
		_mm_storeu_si128((__m128i *)p, v);
		p += 16;
		rem -= 16;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'A') < 26U) {
			*p = (u8)(c | 0x20U);
		}
		p++;
		rem--;
	}

	return str;
}

static LIBMEM_AVX_FN c8 *
avx_snto_upper(c8 *str, usz max_len)
{
	u8      *p;
	usz      rem;
	__m128i  v_zero;
	__m128i  rng;
	__m128i  mask_df;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero  = _mm_setzero_si128();
	rng     = _mm_setr_epi8('a', 'z', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	mask_df = _mm_set1_epi8((char)0xDF);

	while (rem >= 32) {
		__m128i v0;
		__m128i v1;
		__m128i is_lo0;
		__m128i is_lo1;

		v0 = _mm_loadu_si128((const __m128i *)p);
		v1 = _mm_loadu_si128((const __m128i *)(p + 16));
		if ((_mm_movemask_epi8(_mm_cmpeq_epi8(v0, v_zero)) |
		     _mm_movemask_epi8(_mm_cmpeq_epi8(v1, v_zero))) != 0) {
			break;
		}
		is_lo0 = _mm_cmpistrm(rng, v0, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		is_lo1 = _mm_cmpistrm(rng, v1, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v0 = _mm_blendv_epi8(v0, _mm_and_si128(v0, mask_df), is_lo0);
		v1 = _mm_blendv_epi8(v1, _mm_and_si128(v1, mask_df), is_lo1);
		_mm_storeu_si128((__m128i *)p, v0);
		_mm_storeu_si128((__m128i *)(p + 16), v1);
		p += 32;
		rem -= 32;
	}

	while (rem >= 16) {
		__m128i v;
		__m128i is_lo;

		v = _mm_loadu_si128((const __m128i *)p);
		if (_mm_movemask_epi8(_mm_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		is_lo = _mm_cmpistrm(rng, v, _SIDD_UBYTE_OPS | _SIDD_CMP_RANGES | _SIDD_UNIT_MASK);
		v = _mm_blendv_epi8(v, _mm_and_si128(v, mask_df), is_lo);
		_mm_storeu_si128((__m128i *)p, v);
		p += 16;
		rem -= 16;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return str;
		}
		if ((u8)(c - (u8)'a') < 26U) {
			*p = (u8)(c & ~0x20U);
		}
		p++;
		rem--;
	}

	return str;
}

/**************************************************\
* [AVX] Character Validation (In String, Cursored) *
\**************************************************/
static LIBMEM_AVX_FN int
avx_sis_binc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_bin(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_octc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_oct(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_intc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_int(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_hexc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_hex(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_fpc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_fp(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_numc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_num(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_alphac(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_alpha(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_alphanumc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_alphanum(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_kbchrc(cstr str, usz cursor, usz cursor_len,
               int include_whitespace)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_kbchr(str + cursor, cursor_len, include_whitespace);
}

static LIBMEM_AVX_FN int
avx_sis_lowerc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_upperc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_upper(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_blankc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_blank(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_ctrlc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_ctrl(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_symbolc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_symbol(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN int
avx_sis_spacec(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx_snis_space(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN c8 *
avx_sto_lowerc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx_snto_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX_FN c8 *
avx_sto_upperc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx_snto_upper(str + cursor, cursor_len);
}

/**********************************************************\
* [AVX] Character Validation (In Counted String, Cursored) *
\**********************************************************/
static LIBMEM_AVX_FN int
avx_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_bin(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_oct(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_int(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_hex(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_fp(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_num(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_alpha(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_alphanum(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                int include_whitespace)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_kbchr(str + cursor,
	                      (cursor_len < rem) ? cursor_len : rem,
	                      include_whitespace);
}

static LIBMEM_AVX_FN int
avx_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_blank(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_ctrl(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_symbol(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN int
avx_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx_snis_space(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN c8 *
avx_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx_snto_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX_FN c8 *
avx_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx_snto_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CTOK_SSE42_CTOK_H */

