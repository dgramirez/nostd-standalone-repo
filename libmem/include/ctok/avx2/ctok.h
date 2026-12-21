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
* and defines] for more information. This is the AVX2 Version, so its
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
#ifndef LIBMEM_AVX2_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX2_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX2_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX2_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX2_FN __attribute__((target("avx2")))
	#else
		#define LIBMEM_AVX2_FN
	#endif
#endif

#ifndef LIBMEM_AVX2_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX2_HELPER __attribute__((target("avx2"), unused))
	#else
		#define LIBMEM_AVX2_HELPER
	#endif
#endif

#if LIBMEM_AVX2_GCC_VERSION > 0 && LIBMEM_AVX2_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx2")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

/*****************************\
* [SSE2] Character Validation *
\*****************************/
enum {
	AVX2_CTOK_BIN      = 1U << 0,
	AVX2_CTOK_OCT      = 1U << 1,
	AVX2_CTOK_NUM      = 1U << 2,
	AVX2_CTOK_HEX      = 1U << 3,
	AVX2_CTOK_LOWER    = 1U << 4,
	AVX2_CTOK_UPPER    = 1U << 5,
	AVX2_CTOK_BLANK    = 1U << 6,
	AVX2_CTOK_CTRL     = 1U << 7,
	AVX2_CTOK_SYMBOL   = 1U << 8,
	AVX2_CTOK_SPACE    = 1U << 9,
	AVX2_CTOK_KB_NOWS  = 1U << 10,
	AVX2_CTOK_KB_WS    = 1U << 11
};

#define AVX2_CTOK_ALPHA    (AVX2_CTOK_LOWER | AVX2_CTOK_UPPER)
#define AVX2_CTOK_ALPHANUM (AVX2_CTOK_ALPHA | AVX2_CTOK_NUM)

static const u16 avx2_ctok_lut[256] = {
	/* 0x00 - 0x07 */
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	/* 0x08 - 0x0F */
	AVX2_CTOK_CTRL,
	AVX2_CTOK_CTRL | AVX2_CTOK_BLANK | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	AVX2_CTOK_CTRL | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	AVX2_CTOK_CTRL | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	AVX2_CTOK_CTRL | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	AVX2_CTOK_CTRL | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	/* 0x10 - 0x1F */
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL, AVX2_CTOK_CTRL,
	/* 0x20 */
	AVX2_CTOK_BLANK | AVX2_CTOK_SPACE | AVX2_CTOK_KB_WS,
	/* 0x21 - 0x2F */
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x30 - 0x31 */
	AVX2_CTOK_BIN | AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_BIN | AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x32 - 0x37 */
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_OCT | AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x38 - 0x39 */
	AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_NUM | AVX2_CTOK_HEX | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x3A - 0x40 */


	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x41 - 0x46 */
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x47 - 0x5A */
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_UPPER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x5B - 0x60 */
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x61 - 0x66 */
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_HEX | AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x67 - 0x7A */
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_LOWER | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x7B - 0x7E */
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	AVX2_CTOK_SYMBOL | AVX2_CTOK_KB_NOWS | AVX2_CTOK_KB_WS,
	/* 0x7F */
	AVX2_CTOK_CTRL
};

static const u8 avx2_ctok_debruijn32[32] = {
	 0,  1, 28,  2, 29, 14, 24,  3,
	30, 22, 20, 15, 25, 17,  4,  8,
	31, 27, 13, 23, 21, 19, 16,  7,
	26, 12, 18,  6, 11,  5, 10,  9
};

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*****************************\
* [AVX2] Character Validation *
\*****************************/
static LIBMEM_AVX2_FN int
avx2_cis_bin(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_oct(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_num(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_hex(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_alpha(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_alphanum(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_kbchr(c8 ch, int include_whitespace);

static LIBMEM_AVX2_FN int
avx2_cis_lower(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_upper(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_blank(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_ctrl(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_symbol(c8 ch);

static LIBMEM_AVX2_FN int
avx2_cis_space(c8 ch);

static LIBMEM_AVX2_FN c8  
avx2_cto_lower(c8 ch);

static LIBMEM_AVX2_FN c8  
avx2_cto_upper(c8 ch);

/*****************************************\
* [AVX2] Character Validation (In String) *
\*****************************************/
static LIBMEM_AVX2_FN int
avx2_sis_bin(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_oct(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_int(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_hex(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_fp(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_num(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_alpha(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_alphanum(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_kbchr(cstr str, int include_whitespace);

static LIBMEM_AVX2_FN int
avx2_sis_lower(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_upper(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_blank(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_ctrl(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_symbol(cstr str);

static LIBMEM_AVX2_FN int
avx2_sis_space(cstr str);

static LIBMEM_AVX2_FN c8 *
avx2_sto_lower(c8 *str);

static LIBMEM_AVX2_FN c8 *
avx2_sto_upper(c8 *str);

/*************************************************\
* [AVX2] Character Validation (In Counted String) *
\*************************************************/
static LIBMEM_AVX2_FN int
avx2_snis_bin(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_oct(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_int(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_hex(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_fp(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_num(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_alpha(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_alphanum(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_kbchr(cstr str, usz max_len, int include_whitespace);

static LIBMEM_AVX2_FN int
avx2_snis_lower(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_upper(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_blank(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_ctrl(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_symbol(cstr str, usz max_len);

static LIBMEM_AVX2_FN int
avx2_snis_space(cstr str, usz max_len);

static LIBMEM_AVX2_FN c8 *
avx2_snto_lower(c8 *str, usz max_len);

static LIBMEM_AVX2_FN c8 *
avx2_snto_upper(c8 *str, usz max_len);

/***************************************************\
* [AVX2] Character Validation (In String, Cursored) *
\***************************************************/
static LIBMEM_AVX2_FN int
avx2_sis_binc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_octc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_intc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_hexc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_fpc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_numc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_alphac(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_alphanumc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_kbchrc(cstr str, usz cursor, usz cursor_len, int include_whitespace);

static LIBMEM_AVX2_FN int
avx2_sis_lowerc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_upperc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_blankc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_ctrlc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_symbolc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_sis_spacec(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN c8 *
avx2_sto_lowerc(c8 *str, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN c8 *
avx2_sto_upperc(c8 *str, usz cursor, usz cursor_len);

/***********************************************************\
* [AVX2] Character Validation (In Counted String, Cursored) *
\***********************************************************/
static LIBMEM_AVX2_FN int
avx2_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len, int include_whitespace);

static LIBMEM_AVX2_FN int
avx2_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN int
avx2_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN c8 *
avx2_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX2_FN c8 *
avx2_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX2_HELPER u32
avx2_ctok_ctz32(u32 x)
{
	u32 prod;

	prod = (x & (0U - x)) * 0x077CB531U;
	return (u32)avx2_ctok_debruijn32[(prod >> 27) & 31U];
}

static LIBMEM_AVX2_HELPER usz
avx2_ctok_snlen(const c8 *str, usz max_len)
{
	const u8 *s;
	const u8 *p;
	usz       rem;
	__m256i   v_zero;

	s = (const u8 *)str;
	p = s;
	rem = max_len;

	while (((usz)p & 31U) != 0 && rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	v_zero = _mm256_setzero_si256();
	while (rem >= 32) {
		__m256i v;
		u32     m;

		v = _mm256_load_si256((const __m256i *)p);
		m = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero));
		if (m != 0) {
			return (usz)(p - s) + (usz)avx2_ctok_ctz32(m);
		}
		p += 32;
		rem -= 32;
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

static LIBMEM_AVX2_HELPER u32
avx2_ctok_match_vec(__m256i v, u16 mask)
{
	__m256i bias;
	__m256i vb;
	__m256i match;

	bias = _mm256_set1_epi8((char)0x80);
	vb   = _mm256_xor_si256(v, bias);

	switch (mask) {
	case AVX2_CTOK_NUM:
		match = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('0' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('9' ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_LOWER:
		match = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('a' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('z' ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_UPPER:
		match = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('A' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('Z' ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_ALPHA: {
		__m256i vl;
		vl = _mm256_xor_si256(_mm256_or_si256(v, _mm256_set1_epi8(0x20)), bias);
		match = _mm256_and_si256(
			_mm256_cmpgt_epi8(vl, _mm256_set1_epi8((char)('a' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('z' ^ 0x80) + 1), vl));
		return (u32)_mm256_movemask_epi8(match);
	}

	case AVX2_CTOK_ALPHANUM: {
		__m256i vl;
		__m256i is_a;
		__m256i is_d;
		vl = _mm256_xor_si256(_mm256_or_si256(v, _mm256_set1_epi8(0x20)), bias);
		is_a = _mm256_and_si256(
			_mm256_cmpgt_epi8(vl, _mm256_set1_epi8((char)('a' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('z' ^ 0x80) + 1), vl));
		is_d = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('0' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('9' ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(_mm256_or_si256(is_a, is_d));
	}

	case AVX2_CTOK_HEX: {
		__m256i vl;
		__m256i is_af;
		__m256i is_d;
		vl = _mm256_xor_si256(_mm256_or_si256(v, _mm256_set1_epi8(0x20)), bias);
		is_af = _mm256_and_si256(
			_mm256_cmpgt_epi8(vl, _mm256_set1_epi8((char)('a' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('f' ^ 0x80) + 1), vl));
		is_d = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('0' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('9' ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(_mm256_or_si256(is_af, is_d));
	}

	case AVX2_CTOK_SPACE:
		match = _mm256_or_si256(
			_mm256_cmpeq_epi8(v, _mm256_set1_epi8(0x20)),
			_mm256_and_si256(_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)(0x09 ^ 0x80) - 1)),
			                 _mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x0D ^ 0x80) + 1), vb)));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_BLANK:
		match = _mm256_or_si256(
			_mm256_cmpeq_epi8(v, _mm256_set1_epi8(0x20)),
			_mm256_cmpeq_epi8(v, _mm256_set1_epi8(0x09)));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_CTRL:
		match = _mm256_or_si256(
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x20 ^ 0x80)), vb),
			_mm256_cmpeq_epi8(v, _mm256_set1_epi8(0x7F)));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_KB_NOWS:
		match = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)(0x21 ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x7E ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(match);

	case AVX2_CTOK_KB_WS: {
		__m256i is_pr;
		__m256i is_ws;
		is_pr = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)(0x20 ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x7E ^ 0x80) + 1), vb));
		is_ws = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)(0x09 ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x0D ^ 0x80) + 1), vb));
		return (u32)_mm256_movemask_epi8(_mm256_or_si256(is_pr, is_ws));
	}

	case AVX2_CTOK_SYMBOL: {
		__m256i is_pr;
		__m256i vl;
		__m256i is_a;
		__m256i is_d;
		is_pr = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)(0x21 ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)(0x7E ^ 0x80) + 1), vb));
		vl = _mm256_xor_si256(_mm256_or_si256(v, _mm256_set1_epi8(0x20)), bias);
		is_a = _mm256_and_si256(
			_mm256_cmpgt_epi8(vl, _mm256_set1_epi8((char)('a' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('z' ^ 0x80) + 1), vl));
		is_d = _mm256_and_si256(
			_mm256_cmpgt_epi8(vb, _mm256_set1_epi8((char)('0' ^ 0x80) - 1)),
			_mm256_cmpgt_epi8(_mm256_set1_epi8((char)('9' ^ 0x80) + 1), vb));
		match = _mm256_andnot_si256(_mm256_or_si256(is_a, is_d), is_pr);
		return (u32)_mm256_movemask_epi8(match);
	}

	default:
		return 0;
	}
}

static LIBMEM_AVX2_HELPER int
avx2_ctok_sis_mask(cstr str, u16 mask, int empty_res)
{
	const u8 *p;
	__m256i   v_zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	while (((usz)p & 31U) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx2_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
	}

	v_zero = _mm256_setzero_si256();
	for (;;) {
		__m256i v;
		u32     zmask;
		u32     mmask;

		v = _mm256_load_si256((const __m256i *)p);
		zmask = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero));
		mmask = avx2_ctok_match_vec(v, mask);

		if (zmask != 0) {
			u32 first_z;
			u32 valid_bits;

			first_z = avx2_ctok_ctz32(zmask);
			valid_bits = (1U << first_z) - 1U;
			return ((mmask & valid_bits) == valid_bits) ? 1 : 0;
		}

		if (mmask != 0xFFFFFFFFU) {
			return 0;
		}
		p += 32;
	}
}

static LIBMEM_AVX2_HELPER int
avx2_ctok_snis_mask(cstr str, usz max_len, u16 mask, int empty_res)
{
	const u8 *p;
	usz       rem;
	__m256i   v_zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	rem = max_len;
	v_zero = _mm256_setzero_si256();

	while (rem >= 32) {
		__m256i v;
		u32     zmask;
		u32     mmask;

		v = _mm256_loadu_si256((const __m256i *)p);
		zmask = (u32)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero));
		mmask = avx2_ctok_match_vec(v, mask);

		if (zmask != 0) {
			u32 first_z;
			u32 valid_bits;

			first_z = avx2_ctok_ctz32(zmask);
			valid_bits = (1U << first_z) - 1U;
			return ((mmask & valid_bits) == valid_bits) ? 1 : 0;
		}

		if (mmask != 0xFFFFFFFFU) {
			return 0;
		}
		p += 32;
		rem -= 32;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx2_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	return 1;
}

static LIBMEM_AVX2_HELPER int
avx2_ctok_parse_int_suffix(const u8 *p, usz rem)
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

static LIBMEM_AVX2_HELPER int
avx2_ctok_snis_radix_int(cstr str, usz max_len, u16 digit_mask, u8 pfx_char)
{
	const u8 *p;
	usz       rem;
	usz       digits;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	rem = avx2_ctok_snlen(str, max_len);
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
	if (digit_mask == AVX2_CTOK_NUM || digit_mask == AVX2_CTOK_HEX) {
		while (rem >= 32) {
			__m256i v;
			u32     mmask;

			v = _mm256_loadu_si256((const __m256i *)p);
			mmask = avx2_ctok_match_vec(v, digit_mask);
			if (mmask != 0xFFFFFFFFU) {
				u32 run;

				run = avx2_ctok_ctz32(mmask ^ 0xFFFFFFFFU);
				p += run;
				rem -= run;
				digits += run;
				goto radix_tail;
			}
			p += 32;
			rem -= 32;
			digits += 32;
		}
	}

radix_tail:
	while (rem > 0 && (avx2_ctok_lut[*p] & digit_mask) != 0) {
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

	return avx2_ctok_parse_int_suffix(p, rem);
}

static LIBMEM_AVX2_HELPER int
avx2_ctok_snis_fp_impl(cstr str, usz max_len)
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
	rem = avx2_ctok_snlen(str, max_len);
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
	while (rem >= 32) {
		__m256i v;
		u32     mmask;

		v = _mm256_loadu_si256((const __m256i *)p);
		mmask = avx2_ctok_match_vec(v, AVX2_CTOK_NUM);
		if (mmask != 0xFFFFFFFFU) {
			u32 run;

			run = avx2_ctok_ctz32(mmask ^ 0xFFFFFFFFU);
			p += run;
			rem -= run;
			int_digits += run;
			goto fp_int_tail;
		}
		p += 32;
		rem -= 32;
		int_digits += 32;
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
		while (rem >= 32) {
			__m256i v;
			u32     mmask;

			v = _mm256_loadu_si256((const __m256i *)p);
			mmask = avx2_ctok_match_vec(v, AVX2_CTOK_NUM);
			if (mmask != 0xFFFFFFFFU) {
				u32 run;

				run = avx2_ctok_ctz32(mmask ^ 0xFFFFFFFFU);
				p += run;
				rem -= run;
				frac_digits += run;
				goto fp_frac_tail;
			}
			p += 32;
			rem -= 32;
			frac_digits += 32;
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

/*****************************\
* [AVX2] Character Validation *
\*****************************/
static LIBMEM_AVX2_FN int
avx2_cis_bin(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 2U;
}

static LIBMEM_AVX2_FN int
avx2_cis_oct(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 8U;
}

static LIBMEM_AVX2_FN int
avx2_cis_num(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 10U;
}

static LIBMEM_AVX2_FN int
avx2_cis_hex(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_HEX) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_alpha(c8 ch)
{
	return (u8)(((u8)ch | 0x20U) - (u8)'a') < 26U;
}

static LIBMEM_AVX2_FN int
avx2_cis_alphanum(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_ALPHANUM) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_kbchr(c8 ch, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX2_CTOK_KB_WS : (u16)AVX2_CTOK_KB_NOWS;
	return (avx2_ctok_lut[(u8)ch] & m) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_lower(c8 ch)
{
	return (u8)((u8)ch - (u8)'a') < 26U;
}

static LIBMEM_AVX2_FN int
avx2_cis_upper(c8 ch)
{
	return (u8)((u8)ch - (u8)'A') < 26U;
}

static LIBMEM_AVX2_FN int
avx2_cis_blank(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_BLANK) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_ctrl(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_CTRL) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_symbol(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_SYMBOL) != 0;
}

static LIBMEM_AVX2_FN int
avx2_cis_space(c8 ch)
{
	return (avx2_ctok_lut[(u8)ch] & AVX2_CTOK_SPACE) != 0;
}

static LIBMEM_AVX2_FN c8
avx2_cto_lower(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'A') < 26U) {
		return (c8)(u | 0x20U);
	}
	return ch;
}

static LIBMEM_AVX2_FN c8
avx2_cto_upper(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'a') < 26U) {
		return (c8)(u & ~0x20U);
	}
	return ch;
}

/*****************************************\
* [AVX2] Character Validation (In String) *
\*****************************************/
static LIBMEM_AVX2_FN int
avx2_sis_bin(cstr str)
{
	return avx2_ctok_snis_radix_int(str, (usz)-1, (u16)AVX2_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX2_FN int
avx2_sis_oct(cstr str)
{
	return avx2_ctok_snis_radix_int(str, (usz)-1, (u16)AVX2_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX2_FN int
avx2_sis_int(cstr str)
{
	return avx2_ctok_snis_radix_int(str, (usz)-1, (u16)AVX2_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX2_FN int
avx2_sis_hex(cstr str)
{
	return avx2_ctok_snis_radix_int(str, (usz)-1, (u16)AVX2_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX2_FN int
avx2_sis_fp(cstr str)
{
	return avx2_ctok_snis_fp_impl(str, (usz)-1);
}

static LIBMEM_AVX2_FN int
avx2_sis_num(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_NUM, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_alpha(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_ALPHA, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_alphanum(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_kbchr(cstr str, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX2_CTOK_KB_WS : (u16)AVX2_CTOK_KB_NOWS;
	return avx2_ctok_sis_mask(str, m, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_lower(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_LOWER, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_upper(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_UPPER, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_blank(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_BLANK, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_ctrl(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_CTRL, 1);
}

static LIBMEM_AVX2_FN int
avx2_sis_symbol(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX2_FN int
avx2_sis_space(cstr str)
{
	return avx2_ctok_sis_mask(str, (u16)AVX2_CTOK_SPACE, 0);
}

static LIBMEM_AVX2_FN c8 *
avx2_sto_lower(c8 *str)
{
	u8      *p;
	__m256i  v_zero;
	__m256i  bias;
	__m256i  lo_b;
	__m256i  hi_b;
	__m256i  bit20;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 31U) != 0) {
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

	v_zero = _mm256_setzero_si256();
	bias   = _mm256_set1_epi8((char)0x80);
	lo_b   = _mm256_set1_epi8((char)('A' ^ 0x80) - 1);
	hi_b   = _mm256_set1_epi8((char)('Z' ^ 0x80) + 1);
	bit20  = _mm256_set1_epi8(0x20);

	for (;;) {
		__m256i v;
		__m256i vb;
		__m256i is_up;

		v = _mm256_load_si256((const __m256i *)p);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		vb = _mm256_xor_si256(v, bias);
		is_up = _mm256_and_si256(_mm256_cmpgt_epi8(vb, lo_b), _mm256_cmpgt_epi8(hi_b, vb));
		v = _mm256_or_si256(v, _mm256_and_si256(is_up, bit20));
		_mm256_store_si256((__m256i *)p, v);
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

static LIBMEM_AVX2_FN c8 *
avx2_sto_upper(c8 *str)
{
	u8      *p;
	__m256i  v_zero;
	__m256i  bias;
	__m256i  lo_b;
	__m256i  hi_b;
	__m256i  bit20;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 31U) != 0) {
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

	v_zero = _mm256_setzero_si256();
	bias   = _mm256_set1_epi8((char)0x80);
	lo_b   = _mm256_set1_epi8((char)('a' ^ 0x80) - 1);
	hi_b   = _mm256_set1_epi8((char)('z' ^ 0x80) + 1);
	bit20  = _mm256_set1_epi8(0x20);

	for (;;) {
		__m256i v;
		__m256i vb;
		__m256i is_lo;

		v = _mm256_load_si256((const __m256i *)p);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		vb = _mm256_xor_si256(v, bias);
		is_lo = _mm256_and_si256(_mm256_cmpgt_epi8(vb, lo_b), _mm256_cmpgt_epi8(hi_b, vb));
		v = _mm256_andnot_si256(_mm256_and_si256(is_lo, bit20), v);
		_mm256_store_si256((__m256i *)p, v);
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

/*************************************************\
* [AVX2] Character Validation (In Counted String) *
\*************************************************/
static LIBMEM_AVX2_FN int
avx2_snis_bin(cstr str, usz max_len)
{
	return avx2_ctok_snis_radix_int(str, max_len, (u16)AVX2_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX2_FN int
avx2_snis_oct(cstr str, usz max_len)
{
	return avx2_ctok_snis_radix_int(str, max_len, (u16)AVX2_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX2_FN int
avx2_snis_int(cstr str, usz max_len)
{
	return avx2_ctok_snis_radix_int(str, max_len, (u16)AVX2_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX2_FN int
avx2_snis_hex(cstr str, usz max_len)
{
	return avx2_ctok_snis_radix_int(str, max_len, (u16)AVX2_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX2_FN int
avx2_snis_fp(cstr str, usz max_len)
{
	return avx2_ctok_snis_fp_impl(str, max_len);
}

static LIBMEM_AVX2_FN int
avx2_snis_num(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_NUM, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_alpha(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_ALPHA, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_alphanum(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_kbchr(cstr str, usz max_len, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX2_CTOK_KB_WS : (u16)AVX2_CTOK_KB_NOWS;
	return avx2_ctok_snis_mask(str, max_len, m, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_lower(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_LOWER, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_upper(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_UPPER, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_blank(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_BLANK, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_ctrl(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_CTRL, 1);
}

static LIBMEM_AVX2_FN int
avx2_snis_symbol(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX2_FN int
avx2_snis_space(cstr str, usz max_len)
{
	return avx2_ctok_snis_mask(str, max_len, (u16)AVX2_CTOK_SPACE, 0);
}

static LIBMEM_AVX2_FN c8 *
avx2_snto_lower(c8 *str, usz max_len)
{
	u8      *p;
	usz      rem;
	__m256i  v_zero;
	__m256i  bias;
	__m256i  lo_b;
	__m256i  hi_b;
	__m256i  bit20;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero = _mm256_setzero_si256();
	bias   = _mm256_set1_epi8((char)0x80);
	lo_b   = _mm256_set1_epi8((char)('A' ^ 0x80) - 1);
	hi_b   = _mm256_set1_epi8((char)('Z' ^ 0x80) + 1);
	bit20  = _mm256_set1_epi8(0x20);

	while (rem >= 32) {
		__m256i v;
		__m256i vb;
		__m256i is_up;

		v = _mm256_loadu_si256((const __m256i *)p);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		vb = _mm256_xor_si256(v, bias);
		is_up = _mm256_and_si256(_mm256_cmpgt_epi8(vb, lo_b), _mm256_cmpgt_epi8(hi_b, vb));
		v = _mm256_or_si256(v, _mm256_and_si256(is_up, bit20));
		_mm256_storeu_si256((__m256i *)p, v);
		p += 32;
		rem -= 32;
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

static LIBMEM_AVX2_FN c8 *
avx2_snto_upper(c8 *str, usz max_len)
{
	u8      *p;
	usz      rem;
	__m256i  v_zero;
	__m256i  bias;
	__m256i  lo_b;
	__m256i  hi_b;
	__m256i  bit20;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero = _mm256_setzero_si256();
	bias   = _mm256_set1_epi8((char)0x80);
	lo_b   = _mm256_set1_epi8((char)('a' ^ 0x80) - 1);
	hi_b   = _mm256_set1_epi8((char)('z' ^ 0x80) + 1);
	bit20  = _mm256_set1_epi8(0x20);

	while (rem >= 32) {
		__m256i v;
		__m256i vb;
		__m256i is_lo;

		v = _mm256_loadu_si256((const __m256i *)p);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, v_zero)) != 0) {
			break;
		}
		vb = _mm256_xor_si256(v, bias);
		is_lo = _mm256_and_si256(_mm256_cmpgt_epi8(vb, lo_b), _mm256_cmpgt_epi8(hi_b, vb));
		v = _mm256_andnot_si256(_mm256_and_si256(is_lo, bit20), v);
		_mm256_storeu_si256((__m256i *)p, v);
		p += 32;
		rem -= 32;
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

/***************************************************\
* [AVX2] Character Validation (In String, Cursored) *
\***************************************************/
static LIBMEM_AVX2_FN int
avx2_sis_binc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_bin(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_octc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_oct(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_intc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_int(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_hexc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_hex(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_fpc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_fp(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_numc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_num(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_alphac(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_alpha(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_alphanumc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_alphanum(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_kbchrc(cstr str, usz cursor, usz cursor_len,
                int include_whitespace)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_kbchr(str + cursor, cursor_len, include_whitespace);
}

static LIBMEM_AVX2_FN int
avx2_sis_lowerc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_upperc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_upper(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_blankc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_blank(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_ctrlc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_ctrl(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_symbolc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_symbol(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN int
avx2_sis_spacec(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx2_snis_space(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN c8 *
avx2_sto_lowerc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx2_snto_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX2_FN c8 *
avx2_sto_upperc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx2_snto_upper(str + cursor, cursor_len);
}

/***********************************************************\
* [AVX2] Character Validation (In Counted String, Cursored) *
\***********************************************************/
static LIBMEM_AVX2_FN int
avx2_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_bin(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_oct(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_int(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_hex(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_fp(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_num(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_alpha(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_alphanum(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                 int include_whitespace)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_kbchr(str + cursor,
	                       (cursor_len < rem) ? cursor_len : rem,
	                       include_whitespace);
}

static LIBMEM_AVX2_FN int
avx2_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_blank(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_ctrl(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_symbol(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN int
avx2_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx2_snis_space(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN c8 *
avx2_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx2_snto_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX2_FN c8 *
avx2_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx2_snto_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CTOK_SSE42_CTOK_H */

