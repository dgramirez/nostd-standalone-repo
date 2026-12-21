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
* and defines] for more information. This is the AVX512F Version, so its
* faster than the scalar version, SSE and AVX versions but not faster than
* the later cpu features.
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
#ifndef LIBMEM_AVX512BW_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_AVX512BW_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_AVX512BW_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_AVX512BW_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512BW_FN __attribute__((target("avx512bw")))
	#else
		#define LIBMEM_AVX512BW_FN
	#endif
#endif

#ifndef LIBMEM_AVX512BW_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_AVX512BW_HELPER __attribute__((target("avx512bw"), unused))
	#else
		#define LIBMEM_AVX512BW_HELPER
	#endif
#endif

#if LIBMEM_AVX512BW_GCC_VERSION > 0 && LIBMEM_AVX512BW_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("avx512bw")
	#include <immintrin.h>
	#pragma GCC pop_options
#else
	#include <immintrin.h>
#endif

/*****************************\
* [SSE2] Character Validation *
\*****************************/
enum {
	AVX512BW_CTOK_BIN      = 1U << 0,
	AVX512BW_CTOK_OCT      = 1U << 1,
	AVX512BW_CTOK_NUM      = 1U << 2,
	AVX512BW_CTOK_HEX      = 1U << 3,
	AVX512BW_CTOK_LOWER    = 1U << 4,
	AVX512BW_CTOK_UPPER    = 1U << 5,
	AVX512BW_CTOK_BLANK    = 1U << 6,
	AVX512BW_CTOK_CTRL     = 1U << 7,
	AVX512BW_CTOK_SYMBOL   = 1U << 8,
	AVX512BW_CTOK_SPACE    = 1U << 9,
	AVX512BW_CTOK_KB_NOWS  = 1U << 10,
	AVX512BW_CTOK_KB_WS    = 1U << 11
};

#define AVX512BW_CTOK_ALPHA    (AVX512BW_CTOK_LOWER | AVX512BW_CTOK_UPPER)
#define AVX512BW_CTOK_ALPHANUM (AVX512BW_CTOK_ALPHA | AVX512BW_CTOK_NUM)
#define AVX512BW_U64(hi, lo) (((u64)(hi) << 32) | (u64)(lo))

static const u16 avx512bw_ctok_lut[256] = {
	/* 0x00 - 0x07 */
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	/* 0x08 - 0x0F */
	AVX512BW_CTOK_CTRL,
	AVX512BW_CTOK_CTRL | AVX512BW_CTOK_BLANK | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_CTRL | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_CTRL | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_CTRL | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_CTRL | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	/* 0x10 - 0x1F */
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL, AVX512BW_CTOK_CTRL,
	/* 0x20 */
	AVX512BW_CTOK_BLANK | AVX512BW_CTOK_SPACE | AVX512BW_CTOK_KB_WS,
	/* 0x21 - 0x2F */
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x30 - 0x31 */
	AVX512BW_CTOK_BIN | AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_BIN | AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x32 - 0x37 */
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_OCT | AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x38 - 0x39 */
	AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_NUM | AVX512BW_CTOK_HEX | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x3A - 0x40 */
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x41 - 0x46 */
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x47 - 0x5A */
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_UPPER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x5B - 0x60 */
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x61 - 0x66 */
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_HEX | AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x67 - 0x7A */
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_LOWER | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/* 0x7B - 0x7E */
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	AVX512BW_CTOK_SYMBOL | AVX512BW_CTOK_KB_NOWS | AVX512BW_CTOK_KB_WS,
	/*0x7F*/
	AVX512BW_CTOK_CTRL
};

static const u8 avx512bw_ctok_debruijn64[64] = {
	 0,  1, 48,  2, 57, 49, 28,  3,
	61, 58, 50, 42, 38, 29, 17,  4,
	62, 55, 59, 36, 53, 51, 43, 22,
	45, 39, 33, 30, 24, 18, 12,  5,
	63, 47, 56, 27, 60, 41, 37, 16,
	54, 35, 52, 21, 44, 32, 23, 11,
	46, 26, 40, 15, 34, 20, 31, 10,
	25, 14, 19,  9, 13,  8,  7,  6
};

/**********************************\
* [AVX-512BW] Character Validation *
\**********************************/
static LIBMEM_AVX512BW_FN int
avx512bw_cis_bin(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_oct(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_num(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_hex(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_alpha(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_alphanum(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_kbchr(c8 ch, int include_whitespace);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_lower(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_upper(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_blank(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_ctrl(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_symbol(c8 ch);

static LIBMEM_AVX512BW_FN int
avx512bw_cis_space(c8 ch);

static LIBMEM_AVX512BW_FN c8  
avx512bw_cto_lower(c8 ch);

static LIBMEM_AVX512BW_FN c8  
avx512bw_cto_upper(c8 ch);

/**********************************************\
* [AVX-512BW] Character Validation (In String) *
\**********************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_sis_bin(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_oct(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_int(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_hex(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_fp(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_num(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alpha(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphanum(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_kbchr(cstr str, int include_whitespace);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_lower(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_upper(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_blank(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_ctrl(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_symbol(cstr str);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_space(cstr str);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_lower(c8 *str);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_upper(c8 *str);

/******************************************************\
* [AVX-512BW] Character Validation (In Counted String) *
\******************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_snis_bin(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_oct(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_int(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_hex(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_fp(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_num(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alpha(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphanum(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_kbchr(cstr str, usz max_len, int include_whitespace);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_lower(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_upper(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_blank(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_ctrl(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_symbol(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_space(cstr str, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_lower(c8 *str, usz max_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_upper(c8 *str, usz max_len);

/********************************************************\
* [AVX-512BW] Character Validation (In String, Cursored) *
\********************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_sis_binc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_octc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_intc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_hexc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_fpc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_numc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphac(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphanumc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_kbchrc(cstr str, usz cursor, usz cursor_len, int include_whitespace);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_lowerc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_upperc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_blankc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_ctrlc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_symbolc(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_sis_spacec(cstr str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_lowerc(c8 *str, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_upperc(c8 *str, usz cursor, usz cursor_len);

/****************************************************************\
* [AVX-512BW] Character Validation (In Counted String, Cursored) *
\****************************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                     int include_whitespace);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN int
avx512bw_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len);

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_AVX512BW_HELPER u32
avx512bw_ctok_ctz64(u64 x)
{
	u64 magic;
	u64 prod;

	magic = AVX512BW_U64(0x03F79D71UL, 0xB4CB0A89UL);
	prod = (x & ((u64)0 - x)) * magic;
	return (u32)avx512bw_ctok_debruijn64[(prod >> 58) & 63U];
}

static LIBMEM_AVX512BW_HELPER usz
avx512bw_ctok_snlen(const c8 *str, usz max_len)
{
	const u8 *s;
	const u8 *p;
	usz       rem;
	__m512i   v_zero;

	s = (const u8 *)str;
	p = s;
	rem = max_len;

	while (((usz)p & 63U) != 0 && rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	v_zero = _mm512_setzero_si512();
	while (rem >= 64) {
		__m512i    v;
		__mmask64  m;

		v = _mm512_load_si512((const void *)p);
		m = _mm512_cmpeq_epi8_mask(v, v_zero);
		if (m != 0) {
			return (usz)(p - s) + (usz)avx512bw_ctok_ctz64((u64)m);
		}
		p += 64;
		rem -= 64;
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

static LIBMEM_AVX512BW_HELPER __mmask64
avx512bw_ctok_match_mask64(__m512i v, u16 mask)
{
	switch (mask) {
	case AVX512BW_CTOK_NUM:
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('0' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('9' + 1), v));

	case AVX512BW_CTOK_LOWER:
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('a' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('z' + 1), v));

	case AVX512BW_CTOK_UPPER:
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('A' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('Z' + 1), v));

	case AVX512BW_CTOK_ALPHA: {
		__m512i vl;
		vl = _mm512_or_si512(v, _mm512_set1_epi8(0x20));
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(vl, _mm512_set1_epi8('a' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('z' + 1), vl));
	}

	case AVX512BW_CTOK_ALPHANUM: {
		__m512i   vl;
		__mmask64 is_a;
		__mmask64 is_d;
		vl = _mm512_or_si512(v, _mm512_set1_epi8(0x20));
		is_a = (__mmask64)(
			_mm512_cmpgt_epu8_mask(vl, _mm512_set1_epi8('a' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('z' + 1), vl));
		is_d = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('0' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('9' + 1), v));
		return (__mmask64)(is_a | is_d);
	}

	case AVX512BW_CTOK_HEX: {
		__m512i   vl;
		__mmask64 is_af;
		__mmask64 is_d;
		vl = _mm512_or_si512(v, _mm512_set1_epi8(0x20));
		is_af = (__mmask64)(
			_mm512_cmpgt_epu8_mask(vl, _mm512_set1_epi8('a' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('f' + 1), vl));
		is_d = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('0' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('9' + 1), v));
		return (__mmask64)(is_af | is_d);
	}

	case AVX512BW_CTOK_SPACE:
		return (__mmask64)(
			_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(0x20)) |
			(_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8(0x09 - 1)) &
			 _mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x0D + 1), v)));

	case AVX512BW_CTOK_BLANK:
		return (__mmask64)(
			_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(0x20)) |
			_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(0x09)));

	case AVX512BW_CTOK_CTRL:
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x20), v) |
			_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(0x7F)));

	case AVX512BW_CTOK_KB_NOWS:
		return (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8(0x21 - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x7E + 1), v));

	case AVX512BW_CTOK_KB_WS: {
		__mmask64 is_pr;
		__mmask64 is_ws;
		is_pr = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8(0x20 - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x7E + 1), v));
		is_ws = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8(0x09 - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x0D + 1), v));
		return (__mmask64)(is_pr | is_ws);
	}

	case AVX512BW_CTOK_SYMBOL: {
		__mmask64 is_pr;
		__m512i   vl;
		__mmask64 is_a;
		__mmask64 is_d;
		is_pr = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8(0x21 - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8(0x7E + 1), v));
		vl = _mm512_or_si512(v, _mm512_set1_epi8(0x20));
		is_a = (__mmask64)(
			_mm512_cmpgt_epu8_mask(vl, _mm512_set1_epi8('a' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('z' + 1), vl));
		is_d = (__mmask64)(
			_mm512_cmpgt_epu8_mask(v, _mm512_set1_epi8('0' - 1)) &
			_mm512_cmpgt_epu8_mask(_mm512_set1_epi8('9' + 1), v));
		return (__mmask64)(is_pr & ~(is_a | is_d));
	}

	default:
		return (__mmask64)0;
	}
}

static LIBMEM_AVX512BW_HELPER int
avx512bw_ctok_sis_mask(cstr str, u16 mask, int empty_res)
{
	const u8 *p;
	__m512i   v_zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	while (((usz)p & 63U) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx512bw_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
	}

	v_zero = _mm512_setzero_si512();
	for (;;) {
		__m512i v;
		u64     zmask;
		u64     mmask;

		v = _mm512_load_si512((const void *)p);
		zmask = (u64)_mm512_cmpeq_epi8_mask(v, v_zero);
		mmask = (u64)avx512bw_ctok_match_mask64(v, mask);

		if (zmask != 0) {
			u32 first_z;
			u64 valid_bits;

			first_z = avx512bw_ctok_ctz64(zmask);
			valid_bits = ((u64)1 << first_z) - (u64)1;
			return ((mmask & valid_bits) == valid_bits) ? 1 : 0;
		}

		if (mmask != ~(u64)0) {
			return 0;
		}
		p += 64;
	}
}

static LIBMEM_AVX512BW_HELPER int
avx512bw_ctok_snis_mask(cstr str, usz max_len, u16 mask, int empty_res)
{
	const u8 *p;
	usz       rem;
	__m512i   v_zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	rem = max_len;
	v_zero = _mm512_setzero_si512();

	while (rem >= 64) {
		__m512i v;
		u64     zmask;
		u64     mmask;

		v = _mm512_loadu_si512((const void *)p);
		zmask = (u64)_mm512_cmpeq_epi8_mask(v, v_zero);
		mmask = (u64)avx512bw_ctok_match_mask64(v, mask);

		if (zmask != 0) {
			u32 first_z;
			u64 valid_bits;

			first_z = avx512bw_ctok_ctz64(zmask);
			valid_bits = ((u64)1 << first_z) - (u64)1;
			return ((mmask & valid_bits) == valid_bits) ? 1 : 0;
		}

		if (mmask != ~(u64)0) {
			return 0;
		}
		p += 64;
		rem -= 64;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((avx512bw_ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	return 1;
}

static LIBMEM_AVX512BW_HELPER int
avx512bw_ctok_parse_int_suffix(const u8 *p, usz rem)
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

static LIBMEM_AVX512BW_HELPER int
avx512bw_ctok_snis_radix_int(cstr str, usz max_len, u16 digit_mask, u8 pfx_char)
{
	const u8 *p;
	usz       rem;
	usz       digits;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	rem = avx512bw_ctok_snlen(str, max_len);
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
	if (digit_mask == AVX512BW_CTOK_NUM || digit_mask == AVX512BW_CTOK_HEX) {
		while (rem >= 64) {
			__m512i v;
			u64     mmask;

			v = _mm512_loadu_si512((const void *)p);
			mmask = (u64)avx512bw_ctok_match_mask64(v, digit_mask);
			if (mmask != ~(u64)0) {
				u32 run;

				run = avx512bw_ctok_ctz64(mmask ^ ~(u64)0);
				p += run;
				rem -= run;
				digits += run;
				goto radix_tail;
			}
			p += 64;
			rem -= 64;
			digits += 64;
		}
	}

radix_tail:
	while (rem > 0 && (avx512bw_ctok_lut[*p] & digit_mask) != 0) {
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

	return avx512bw_ctok_parse_int_suffix(p, rem);
}

static LIBMEM_AVX512BW_HELPER int
avx512bw_ctok_snis_fp_impl(cstr str, usz max_len)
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
	rem = avx512bw_ctok_snlen(str, max_len);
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
	while (rem >= 64) {
		__m512i v;
		u64     mmask;

		v = _mm512_loadu_si512((const void *)p);
		mmask = (u64)avx512bw_ctok_match_mask64(v, AVX512BW_CTOK_NUM);
		if (mmask != ~(u64)0) {
			u32 run;

			run = avx512bw_ctok_ctz64(mmask ^ ~(u64)0);
			p += run;
			rem -= run;
			int_digits += run;
			goto fp_int_tail;
		}
		p += 64;
		rem -= 64;
		int_digits += 64;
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
		while (rem >= 64) {
			__m512i v;
			u64     mmask;

			v = _mm512_loadu_si512((const void *)p);
			mmask = (u64)avx512bw_ctok_match_mask64(v, AVX512BW_CTOK_NUM);
			if (mmask != ~(u64)0) {
				u32 run;

				run = avx512bw_ctok_ctz64(mmask ^ ~(u64)0);
				p += run;
				rem -= run;
				frac_digits += run;
				goto fp_frac_tail;
			}
			p += 64;
			rem -= 64;
			frac_digits += 64;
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

/**********************************\
* [AVX-512BW] Character Validation *
\**********************************/
static LIBMEM_AVX512BW_FN int
avx512bw_cis_bin(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 2U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_oct(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 8U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_num(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 10U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_hex(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_HEX) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_alpha(c8 ch)
{
	return (u8)(((u8)ch | 0x20U) - (u8)'a') < 26U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_alphanum(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_ALPHANUM) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_kbchr(c8 ch, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX512BW_CTOK_KB_WS : (u16)AVX512BW_CTOK_KB_NOWS;
	return (avx512bw_ctok_lut[(u8)ch] & m) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_lower(c8 ch)
{
	return (u8)((u8)ch - (u8)'a') < 26U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_upper(c8 ch)
{
	return (u8)((u8)ch - (u8)'A') < 26U;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_blank(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_BLANK) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_ctrl(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_CTRL) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_symbol(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_SYMBOL) != 0;
}

static LIBMEM_AVX512BW_FN int
avx512bw_cis_space(c8 ch)
{
	return (avx512bw_ctok_lut[(u8)ch] & AVX512BW_CTOK_SPACE) != 0;
}

static LIBMEM_AVX512BW_FN c8
avx512bw_cto_lower(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'A') < 26U) {
		return (c8)(u | 0x20U);
	}
	return ch;
}

static LIBMEM_AVX512BW_FN c8
avx512bw_cto_upper(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'a') < 26U) {
		return (c8)(u & ~0x20U);
	}
	return ch;
}

/**********************************************\
* [AVX-512BW] Character Validation (In String) *
\**********************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_sis_bin(cstr str)
{
	return avx512bw_ctok_snis_radix_int(str, (usz)-1, (u16)AVX512BW_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_oct(cstr str)
{
	return avx512bw_ctok_snis_radix_int(str, (usz)-1, (u16)AVX512BW_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_int(cstr str)
{
	return avx512bw_ctok_snis_radix_int(str, (usz)-1, (u16)AVX512BW_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_hex(cstr str)
{
	return avx512bw_ctok_snis_radix_int(str, (usz)-1, (u16)AVX512BW_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_fp(cstr str)
{
	return avx512bw_ctok_snis_fp_impl(str, (usz)-1);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_num(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_NUM, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alpha(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_ALPHA, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphanum(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_kbchr(cstr str, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX512BW_CTOK_KB_WS : (u16)AVX512BW_CTOK_KB_NOWS;
	return avx512bw_ctok_sis_mask(str, m, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_lower(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_LOWER, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_upper(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_UPPER, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_blank(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_BLANK, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_ctrl(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_CTRL, 1);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_symbol(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_space(cstr str)
{
	return avx512bw_ctok_sis_mask(str, (u16)AVX512BW_CTOK_SPACE, 0);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_lower(c8 *str)
{
	u8      *p;
	__m512i  v_zero;
	__m512i  lo_b;
	__m512i  hi_b;
	__m512i  bit20;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 63U) != 0) {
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

	v_zero = _mm512_setzero_si512();
	lo_b   = _mm512_set1_epi8('A' - 1);
	hi_b   = _mm512_set1_epi8('Z' + 1);
	bit20  = _mm512_set1_epi8(0x20);

	for (;;) {
		__m512i   v;
		__mmask64 is_up;

		v = _mm512_load_si512((const void *)p);
		if (_mm512_cmpeq_epi8_mask(v, v_zero) != 0) {
			break;
		}
		is_up = (__mmask64)(_mm512_cmpgt_epu8_mask(v, lo_b) &
		                    _mm512_cmpgt_epu8_mask(hi_b, v));
		v = _mm512_mask_mov_epi8(v, is_up, _mm512_or_si512(v, bit20));
		_mm512_store_si512((void *)p, v);
		p += 64;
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

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_upper(c8 *str)
{
	u8      *p;
	__m512i  v_zero;
	__m512i  lo_b;
	__m512i  hi_b;
	__m512i  mask_df;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & 63U) != 0) {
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

	v_zero  = _mm512_setzero_si512();
	lo_b    = _mm512_set1_epi8('a' - 1);
	hi_b    = _mm512_set1_epi8('z' + 1);
	mask_df = _mm512_set1_epi8((char)0xDF);

	for (;;) {
		__m512i   v;
		__mmask64 is_lo;

		v = _mm512_load_si512((const void *)p);
		if (_mm512_cmpeq_epi8_mask(v, v_zero) != 0) {
			break;
		}
		is_lo = (__mmask64)(_mm512_cmpgt_epu8_mask(v, lo_b) &
		                    _mm512_cmpgt_epu8_mask(hi_b, v));
		v = _mm512_mask_mov_epi8(v, is_lo, _mm512_and_si512(v, mask_df));
		_mm512_store_si512((void *)p, v);
		p += 64;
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

/******************************************************\
* [AVX-512BW] Character Validation (In Counted String) *
\******************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_snis_bin(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_radix_int(str, max_len, (u16)AVX512BW_CTOK_BIN, (u8)'b');
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_oct(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_radix_int(str, max_len, (u16)AVX512BW_CTOK_OCT, (u8)'o');
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_int(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_radix_int(str, max_len, (u16)AVX512BW_CTOK_NUM, (u8)'d');
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_hex(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_radix_int(str, max_len, (u16)AVX512BW_CTOK_HEX, (u8)'x');
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_fp(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_fp_impl(str, max_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_num(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_NUM, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alpha(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_ALPHA, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphanum(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_ALPHANUM, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_kbchr(cstr str, usz max_len, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)AVX512BW_CTOK_KB_WS : (u16)AVX512BW_CTOK_KB_NOWS;
	return avx512bw_ctok_snis_mask(str, max_len, m, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_lower(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_LOWER, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_upper(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_UPPER, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_blank(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_BLANK, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_ctrl(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_CTRL, 1);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_symbol(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_SYMBOL, 0);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_space(cstr str, usz max_len)
{
	return avx512bw_ctok_snis_mask(str, max_len, (u16)AVX512BW_CTOK_SPACE, 0);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_lower(c8 *str, usz max_len)
{
	u8      *p;
	usz      rem;
	__m512i  v_zero;
	__m512i  lo_b;
	__m512i  hi_b;
	__m512i  bit20;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero = _mm512_setzero_si512();
	lo_b   = _mm512_set1_epi8('A' - 1);
	hi_b   = _mm512_set1_epi8('Z' + 1);
	bit20  = _mm512_set1_epi8(0x20);

	while (rem >= 64) {
		__m512i   v;
		__mmask64 is_up;

		v = _mm512_loadu_si512((const void *)p);
		if (_mm512_cmpeq_epi8_mask(v, v_zero) != 0) {
			break;
		}
		is_up = (__mmask64)(_mm512_cmpgt_epu8_mask(v, lo_b) &
		                    _mm512_cmpgt_epu8_mask(hi_b, v));
		v = _mm512_mask_mov_epi8(v, is_up, _mm512_or_si512(v, bit20));
		_mm512_storeu_si512((void *)p, v);
		p += 64;
		rem -= 64;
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

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_upper(c8 *str, usz max_len)
{
	u8      *p;
	

usz      rem;
	__m512i  v_zero;
	__m512i  lo_b;
	__m512i  hi_b;
	__m512i  mask_df;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	v_zero  = _mm512_setzero_si512();
	lo_b    = _mm512_set1_epi8('a' - 1);
	hi_b    = _mm512_set1_epi8('z' + 1);
	mask_df = _mm512_set1_epi8((char)0xDF);

	while (rem >= 64) {
		__m512i   v;
		__mmask64 is_lo;

		v = _mm512_loadu_si512((const void *)p);
		if (_mm512_cmpeq_epi8_mask(v, v_zero) != 0) {
			break;
		}
		is_lo = (__mmask64)(_mm512_cmpgt_epu8_mask(v, lo_b) &
		                    _mm512_cmpgt_epu8_mask(hi_b, v));
		v = _mm512_mask_mov_epi8(v, is_lo, _mm512_and_si512(v, mask_df));
		_mm512_storeu_si512((void *)p, v);
		p += 64;
		rem -= 64;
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

/********************************************************\
* [AVX-512BW] Character Validation (In String, Cursored) *
\********************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_sis_binc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_bin(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_octc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_oct(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_intc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_int(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_hexc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_hex(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_fpc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_fp(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_numc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_num(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphac(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_alpha(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_alphanumc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_alphanum(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_kbchrc(cstr str, usz cursor, usz cursor_len,
                    int include_whitespace)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_kbchr(str + cursor, cursor_len, include_whitespace);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_lowerc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_upperc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_upper(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_blankc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_blank(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_ctrlc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_ctrl(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_symbolc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_symbol(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN int
avx512bw_sis_spacec(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return avx512bw_snis_space(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_lowerc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx512bw_snto_lower(str + cursor, cursor_len);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_sto_upperc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return avx512bw_snto_upper(str + cursor, cursor_len);
}

/****************************************************************\
* [AVX-512BW] Character Validation (In Counted String, Cursored) *
\****************************************************************/
static LIBMEM_AVX512BW_FN int
avx512bw_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_bin(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_oct(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_int(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_hex(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_fp(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_num(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_alpha(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_alphanum(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                     int include_whitespace)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_kbchr(str + cursor,
	                           (cursor_len < rem) ? cursor_len : rem,
	                           include_whitespace);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_blank(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_ctrl(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_symbol(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN int
avx512bw_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return avx512bw_snis_space(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx512bw_snto_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static LIBMEM_AVX512BW_FN c8 *
avx512bw_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return avx512bw_snto_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CTOK_SSE42_CTOK_H */

