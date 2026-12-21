#ifndef LIBMEM_STANDALONE_INCLUDE_CTOK_SCALAR_CTOK_H
#define LIBMEM_STANDALONE_INCLUDE_CTOK_SCALAR_CTOK_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* ctok (C Tokens) is a set of functions that can replace the C Standard
* Library Version of the <ctype.h> for ascii, along with c string validation
* versions. There is a lot of magic that goes on here with tables and such.
* Please read the Data Structures Section [Which also contains Magical Data
* and defines] for more information.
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

/* Data Structures, Data & Defined */
enum {
	CTOK_BIN      = 1U << 0,
	CTOK_OCT      = 1U << 1,
	CTOK_NUM      = 1U << 2,
	CTOK_HEX      = 1U << 3,
	CTOK_LOWER    = 1U << 4,
	CTOK_UPPER    = 1U << 5,
	CTOK_BLANK    = 1U << 6,
	CTOK_CTRL     = 1U << 7,
	CTOK_SYMBOL   = 1U << 8,
	CTOK_SPACE    = 1U << 9,
	CTOK_KB_NOWS  = 1U << 10,
	CTOK_KB_WS    = 1U << 11
};

#define CTOK_ALPHA    (CTOK_LOWER | CTOK_UPPER)
#define CTOK_ALPHANUM (CTOK_ALPHA | CTOK_NUM)

static const u16 ctok_lut[256] = {
	/* 0x00 - 0x07 */
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	/* 0x08 - 0x0F (\b, \t, \n, \v, \f, \r) */
	CTOK_CTRL,
	CTOK_CTRL | CTOK_BLANK | CTOK_SPACE | CTOK_KB_WS,
	CTOK_CTRL | CTOK_SPACE | CTOK_KB_WS,
	CTOK_CTRL | CTOK_SPACE | CTOK_KB_WS,
	CTOK_CTRL | CTOK_SPACE | CTOK_KB_WS,
	CTOK_CTRL | CTOK_SPACE | CTOK_KB_WS,
	CTOK_CTRL, CTOK_CTRL,
	/* 0x10 - 0x1F */
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	CTOK_CTRL, CTOK_CTRL, CTOK_CTRL, CTOK_CTRL,
	/* 0x20 (' ') */
	CTOK_BLANK | CTOK_SPACE | CTOK_KB_WS,
	/* 0x21 - 0x2F (! " # $ % & ' ( ) * + , - . /) */
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x30 - 0x31 ('0' - '1') */
	CTOK_BIN | CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_BIN | CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x32 - 0x37 ('2' - '7') */
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_OCT | CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x38 - 0x39 ('8' - '9') */
	CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_NUM | CTOK_HEX | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x3A - 0x40 (: ; < = > ? @) */
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x41 - 0x46 ('A' - 'F') */
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x47 - 0x5A ('G' - 'Z') */
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_UPPER | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x5B - 0x60 ([ \ ] ^ _ `) */
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x61 - 0x66 ('a' - 'f') */
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_HEX | CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x67 - 0x7A ('g' - 'z') */
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_LOWER | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x7B - 0x7E ({ | } ~) */
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	CTOK_SYMBOL | CTOK_KB_NOWS | CTOK_KB_WS,
	/* 0x7F (DEL) */
	CTOK_CTRL
	/* 0x80 - 0xFF implicitly 0 */
};

/*******************************\
* [Scalar] Character Validation *
\*******************************/
static int
scalar_cis_bin(c8 ch);

static int
scalar_cis_oct(c8 ch);

static int
scalar_cis_num(c8 ch);

static int
scalar_cis_hex(c8 ch);

static int
scalar_cis_alpha(c8 ch);

static int
scalar_cis_alphanum(c8 ch);

static int
scalar_cis_kbchr(c8 ch, int include_whitespace);

static int
scalar_cis_lower(c8 ch);

static int
scalar_cis_upper(c8 ch);

static int
scalar_cis_blank(c8 ch);

static int
scalar_cis_ctrl(c8 ch);

static int
scalar_cis_symbol(c8 ch);

static int
scalar_cis_space(c8 ch);

static c8
scalar_cto_lower(c8 ch);

static c8
scalar_cto_upper(c8 ch);

/*******************************************\
* [Scalar] Character Validation (In String) *
\*******************************************/
static int
scalar_sis_bin(cstr str);

static int
scalar_sis_oct(cstr str);

static int
scalar_sis_int(cstr str);

static int
scalar_sis_hex(cstr str);

static int
scalar_sis_fp(cstr str);

static int
scalar_sis_num(cstr str);

static int
scalar_sis_alpha(cstr str);

static int
scalar_sis_alphanum(cstr str);

static int
scalar_sis_kbchr(cstr str, int include_whitespace);

static int
scalar_sis_lower(cstr str);

static int
scalar_sis_upper(cstr str);

static int
scalar_sis_blank(cstr str);

static int
scalar_sis_ctrl(cstr str);

static int
scalar_sis_symbol(cstr str);

static int
scalar_sis_space(cstr str);

static c8 *
scalar_sto_lower(c8 *str);

static c8 *
scalar_sto_upper(c8 *str);

/***************************************************\
* [Scalar] Character Validation (In Counted String) *
\***************************************************/
static int
scalar_snis_bin(cstr str, usz max_len);

static int
scalar_snis_oct(cstr str, usz max_len);

static int
scalar_snis_int(cstr str, usz max_len);

static int
scalar_snis_hex(cstr str, usz max_len);

static int
scalar_snis_fp(cstr str, usz max_len);

static int
scalar_snis_num(cstr str, usz max_len);

static int
scalar_snis_alpha(cstr str, usz max_len);

static int
scalar_snis_alphanum(cstr str, usz max_len);

static int
scalar_snis_kbchr(cstr str, usz max_len, int include_whitespace);

static int
scalar_snis_lower(cstr str, usz max_len);

static int
scalar_snis_upper(cstr str, usz max_len);

static int
scalar_snis_blank(cstr str, usz max_len);

static int
scalar_snis_ctrl(cstr str, usz max_len);

static int
scalar_snis_symbol(cstr str, usz max_len);

static int
scalar_snis_space(cstr str, usz max_len);

static c8 *
scalar_snto_lower(c8 *str, usz max_len);

static c8 *
scalar_snto_upper(c8 *str, usz max_len);

/*****************************************************\
* [Scalar] Character Validation (In String, Cursored) *
\*****************************************************/
static int
scalar_sis_binc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_octc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_intc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_hexc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_fpc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_numc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_alphac(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_alphanumc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_kbchrc(cstr str, usz cursor, usz cursor_len,
                  int include_whitespace);

static int
scalar_sis_lowerc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_upperc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_blankc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_ctrlc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_symbolc(cstr str, usz cursor, usz cursor_len);

static int
scalar_sis_spacec(cstr str, usz cursor, usz cursor_len);

static c8 *
scalar_sto_lowerc(c8 *str, usz cursor, usz cursor_len);

static c8 *
scalar_sto_upperc(c8 *str, usz cursor, usz cursor_len);

/*************************************************************\
* [Scalar] Character Validation (In Counted String, Cursored) *
\*************************************************************/
static int
scalar_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                   int include_whitespace);

static int
scalar_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len);

static int
scalar_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len);

static c8 *
scalar_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len);

static c8 *
scalar_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
#ifndef LIBMEM_STANDALONE_INCLUDE_STR_SCALAR_STR_H
static usz
scalar_snlen(const c8 *str, usz max_len)
{
	const u8  *s;
	const u8  *p;
	const usz *w;
	usz       rem;
	usz       ones;
	usz       highs;

	s = (const u8 *)str;
	p = s;
	rem = max_len;

	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
		if (*p == 0) {
			return (usz)(p - s);
		}
		p++;
		rem--;
	}

	if (rem >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w = (const usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;

			x = *w;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			w++;
			rem -= sizeof(usz);
		}
		p = (const u8 *)w;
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
#endif /* LIBMEM_STANDALONE_INCLUDE_STR_SCALAR_STR_H */

static int
ctok_sis_mask(cstr str, u16 mask, int empty_res)
{
	const u8  *p;
	const usz *w;
	usz        ones;
	usz        highs;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	while (((usz)p & (sizeof(usz) - 1)) != 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
	}

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	w = (const usz *)p;

	for (;;) {
		usz x;

		x = *w;
		if (((x - ones) & ~x & highs) != 0) {
			p = (const u8 *)w;
			while (*p != 0) {
				if ((ctok_lut[*p] & mask) == 0) {
					return 0;
				}
				p++;
			}
			return 1;
		}

		p = (const u8 *)w;
		if ((ctok_lut[p[0]] & mask) == 0 ||
		    (ctok_lut[p[1]] & mask) == 0 ||
		    (ctok_lut[p[2]] & mask) == 0 ||
		    (ctok_lut[p[3]] & mask) == 0) {
			return 0;
		}
		if (sizeof(usz) == 8) {
			if ((ctok_lut[p[4]] & mask) == 0 ||
			    (ctok_lut[p[5]] & mask) == 0 ||
			    (ctok_lut[p[6]] & mask) == 0 ||
			    (ctok_lut[p[7]] & mask) == 0) {
				return 0;
			}
		}
		w++;
	}
}

static int
ctok_snis_mask(cstr str, usz max_len, u16 mask, int empty_res)
{
	const u8  *p;
	const usz *w;
	usz        rem;
	usz        ones;
	usz        highs;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	if (*p == 0) {
		return empty_res;
	}

	rem = max_len;
	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	if (rem >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		w = (const usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;

			x = *w;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}

			p = (const u8 *)w;
			if ((ctok_lut[p[0]] & mask) == 0 ||
			    (ctok_lut[p[1]] & mask) == 0 ||
			    (ctok_lut[p[2]] & mask) == 0 ||
			    (ctok_lut[p[3]] & mask) == 0) {
				return 0;
			}
			if (sizeof(usz) == 8) {
				if ((ctok_lut[p[4]] & mask) == 0 ||
				    (ctok_lut[p[5]] & mask) == 0 ||
				    (ctok_lut[p[6]] & mask) == 0 ||
				    (ctok_lut[p[7]] & mask) == 0) {
					return 0;
				}
			}
			w++;
			rem -= sizeof(usz);
		}
		p = (const u8 *)w;
	}

	while (rem > 0) {
		u8 c;

		c = *p;
		if (c == 0) {
			return 1;
		}
		if ((ctok_lut[c] & mask) == 0) {
			return 0;
		}
		p++;
		rem--;
	}

	return 1;
}

static int
ctok_parse_int_suffix(const u8 *p, usz rem)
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

static int
ctok_snis_radix_int(cstr str, usz max_len, u16 digit_mask, u8 pfx_char)
{
	const u8 *p;
	usz       rem;
	usz       digits;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	rem = scalar_snlen(str, max_len);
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
	while (rem > 0 && (ctok_lut[*p] & digit_mask) != 0) {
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

	return ctok_parse_int_suffix(p, rem);
}

static int
ctok_snis_fp_impl(cstr str, usz max_len)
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
	rem = scalar_snlen(str, max_len);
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

	/* Check case-insensitive inf, infinity, nan */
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

	/* Reject integer base prefixes (0b, 0o, 0d, 0x) */
	if (rem >= 2 && p[0] == (u8)'0') {
		u8 pfx;

		pfx = (u8)(p[1] | 0x20U);
		if (pfx == (u8)'b' || pfx == (u8)'o' ||
		    pfx == (u8)'d' || pfx == (u8)'x') {
			return 0;
		}
	}

	int_digits = 0;
	while (rem > 0 && (u8)(*p - (u8)'0') < 10U) {
		p++;
		rem--;
		int_digits++;
	}

	/* Require at least one leading digit (rejects ".5", ".5f", ".") */
	if (int_digits == 0) {
		return 0;
	}

	has_dot = 0;
	frac_digits = 0;
	if (rem > 0 && *p == (u8)'.') {
		has_dot = 1;
		p++;
		rem--;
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

/*******************************\
* [Scalar] Character Validation *
\*******************************/
static int
scalar_cis_bin(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 2U;
}

static int
scalar_cis_oct(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 8U;
}

static int
scalar_cis_num(c8 ch)
{
	return (u8)((u8)ch - (u8)'0') < 10U;
}

static int
scalar_cis_hex(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_HEX) != 0;
}

static int
scalar_cis_alpha(c8 ch)
{
	return (u8)(((u8)ch | 0x20U) - (u8)'a') < 26U;
}

static int
scalar_cis_alphanum(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_ALPHANUM) != 0;
}

static int
scalar_cis_kbchr(c8 ch, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)CTOK_KB_WS : (u16)CTOK_KB_NOWS;
	return (ctok_lut[(u8)ch] & m) != 0;
}

static int
scalar_cis_lower(c8 ch)
{
	return (u8)((u8)ch - (u8)'a') < 26U;
}

static int
scalar_cis_upper(c8 ch)
{
	return (u8)((u8)ch - (u8)'A') < 26U;
}

static int
scalar_cis_blank(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_BLANK) != 0;
}

static int
scalar_cis_ctrl(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_CTRL) != 0;
}

static int
scalar_cis_symbol(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_SYMBOL) != 0;
}

static int
scalar_cis_space(c8 ch)
{
	return (ctok_lut[(u8)ch] & CTOK_SPACE) != 0;
}

static c8
scalar_cto_lower(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'A') < 26U) {
		return (c8)(u | 0x20U);
	}
	return ch;
}

static c8
scalar_cto_upper(c8 ch)
{
	u8 u;

	u = (u8)ch;
	if ((u8)(u - (u8)'a') < 26U) {
		return (c8)(u & ~0x20U);
	}
	return ch;
}

/*******************************************\
* [Scalar] Character Validation (In String) *
\*******************************************/
static int
scalar_sis_bin(cstr str)
{
	return ctok_snis_radix_int(str, (usz)-1, (u16)CTOK_BIN, (u8)'b');
}

static int
scalar_sis_oct(cstr str)
{
	return ctok_snis_radix_int(str, (usz)-1, (u16)CTOK_OCT, (u8)'o');
}

static int
scalar_sis_int(cstr str)
{
	return ctok_snis_radix_int(str, (usz)-1, (u16)CTOK_NUM, (u8)'d');
}

static int
scalar_sis_hex(cstr str)
{
	return ctok_snis_radix_int(str, (usz)-1, (u16)CTOK_HEX, (u8)'x');
}

static int
scalar_sis_fp(cstr str)
{
	return ctok_snis_fp_impl(str, (usz)-1);
}

static int
scalar_sis_num(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_NUM, 0);
}

static int
scalar_sis_alpha(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_ALPHA, 0);
}

static int
scalar_sis_alphanum(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_ALPHANUM, 0);
}

static int
scalar_sis_kbchr(cstr str, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)CTOK_KB_WS : (u16)CTOK_KB_NOWS;
	return ctok_sis_mask(str, m, 0);
}

static int
scalar_sis_lower(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_LOWER, 0);
}

static int
scalar_sis_upper(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_UPPER, 0);
}

static int
scalar_sis_blank(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_BLANK, 0);
}

static int
scalar_sis_ctrl(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_CTRL, 1);
}

static int
scalar_sis_symbol(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_SYMBOL, 0);
}

static int
scalar_sis_space(cstr str)
{
	return ctok_sis_mask(str, (u16)CTOK_SPACE, 0);
}

static c8 *
scalar_sto_lower(c8 *str)
{
	u8  *p;
	usz *w;
	usz  ones;
	usz  highs;
	usz  add_lo;
	usz  add_hi;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & (sizeof(usz) - 1)) != 0) {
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

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	add_lo = ones * (128U - (u8)'A');
	add_hi = ones * (127U - (u8)'Z');
	w = (usz *)p;

	for (;;) {
		usz x;
		usz lo_x;
		usz is_up;

		x = *w;
		if (((x - ones) & ~x & highs) != 0) {
			break;
		}
		lo_x = x & ~highs;
		is_up = ((lo_x + add_lo) ^ (lo_x + add_hi)) & ~x & highs;
		*w = x | (is_up >> 2);
		w++;
	}

	p = (u8 *)w;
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

static c8 *
scalar_sto_upper(c8 *str)
{
	u8  *p;
	usz *w;
	usz  ones;
	usz  highs;
	usz  add_lo;
	usz  add_hi;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}

	p = (u8 *)str;
	while (((usz)p & (sizeof(usz) - 1)) != 0) {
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

	ones = (usz)-1 / 255U;
	highs = ones << 7;
	add_lo = ones * (128U - (u8)'a');
	add_hi = ones * (127U - (u8)'z');
	w = (usz *)p;

	for (;;) {
		usz x;
		usz lo_x;
		usz is_lo;

		x = *w;
		if (((x - ones) & ~x & highs) != 0) {
			break;
		}
		lo_x = x & ~highs;
		is_lo = ((lo_x + add_lo) ^ (lo_x + add_hi)) & ~x & highs;
		*w = x & ~(is_lo >> 2);
		w++;
	}

	p = (u8 *)w;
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

/***************************************************\
* [Scalar] Character Validation (In Counted String) *
\***************************************************/

static int
scalar_snis_bin(cstr str, usz max_len)
{
	return ctok_snis_radix_int(str, max_len, (u16)CTOK_BIN, (u8)'b');
}

static int
scalar_snis_oct(cstr str, usz max_len)
{
	return ctok_snis_radix_int(str, max_len, (u16)CTOK_OCT, (u8)'o');
}

static int
scalar_snis_int(cstr str, usz max_len)
{
	return ctok_snis_radix_int(str, max_len, (u16)CTOK_NUM, (u8)'d');
}

static int
scalar_snis_hex(cstr str, usz max_len)
{
	return ctok_snis_radix_int(str, max_len, (u16)CTOK_HEX, (u8)'x');
}

static int
scalar_snis_fp(cstr str, usz max_len)
{
	return ctok_snis_fp_impl(str, max_len);
}

static int
scalar_snis_num(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_NUM, 0);
}

static int
scalar_snis_alpha(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_ALPHA, 0);
}

static int
scalar_snis_alphanum(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_ALPHANUM, 0);
}

static int
scalar_snis_kbchr(cstr str, usz max_len, int include_whitespace)
{
	u16 m;

	m = (include_whitespace != 0) ? (u16)CTOK_KB_WS : (u16)CTOK_KB_NOWS;
	return ctok_snis_mask(str, max_len, m, 0);
}

static int
scalar_snis_lower(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_LOWER, 0);
}

static int
scalar_snis_upper(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_UPPER, 0);
}

static int
scalar_snis_blank(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_BLANK, 0);
}

static int
scalar_snis_ctrl(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_CTRL, 1);
}

static int
scalar_snis_symbol(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_SYMBOL, 0);
}

static int
scalar_snis_space(cstr str, usz max_len)
{
	return ctok_snis_mask(str, max_len, (u16)CTOK_SPACE, 0);
}

static c8 *
scalar_snto_lower(c8 *str, usz max_len)
{
	u8  *p;
	usz *w;
	usz  rem;
	usz  ones;
	usz  highs;
	usz  add_lo;
	usz  add_hi;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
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

	if (rem >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		add_lo = ones * (128U - (u8)'A');
		add_hi = ones * (127U - (u8)'Z');
		w = (usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;
			usz lo_x;
			usz is_up;

			x = *w;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			lo_x = x & ~highs;
			is_up = ((lo_x + add_lo) ^ (lo_x + add_hi)) & ~x & highs;
			*w = x | (is_up >> 2);
			w++;
			rem -= sizeof(usz);
		}
		p = (u8 *)w;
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

static c8 *
scalar_snto_upper(c8 *str, usz max_len)
{
	u8  *p;
	usz *w;
	usz  rem;
	usz  ones;
	usz  highs;
	usz  add_lo;
	usz  add_hi;

	if (str == (c8 *)0 || max_len == 0) {
		return str;
	}

	p = (u8 *)str;
	rem = max_len;
	while (((usz)p & (sizeof(usz) - 1)) != 0 && rem > 0) {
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

	if (rem >= sizeof(usz)) {
		ones = (usz)-1 / 255U;
		highs = ones << 7;
		add_lo = ones * (128U - (u8)'a');
		add_hi = ones * (127U - (u8)'z');
		w = (usz *)p;

		while (rem >= sizeof(usz)) {
			usz x;
			usz lo_x;
			usz is_lo;

			x = *w;
			if (((x - ones) & ~x & highs) != 0) {
				break;
			}
			

			lo_x = x & ~highs;
			is_lo = ((lo_x + add_lo) ^ (lo_x + add_hi)) & ~x & highs;
			*w = x & ~(is_lo >> 2);
			w++;
			rem -= sizeof(usz);
		}
		p = (u8 *)w;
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

/*****************************************************\
* [Scalar] Character Validation (In String, Cursored) *
\*****************************************************/
static int
scalar_sis_binc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_bin(str + cursor, cursor_len);
}

static int
scalar_sis_octc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_oct(str + cursor, cursor_len);
}

static int
scalar_sis_intc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_int(str + cursor, cursor_len);
}

static int
scalar_sis_hexc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_hex(str + cursor, cursor_len);
}

static int
scalar_sis_fpc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_fp(str + cursor, cursor_len);
}

static int
scalar_sis_numc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_num(str + cursor, cursor_len);
}

static int
scalar_sis_alphac(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_alpha(str + cursor, cursor_len);
}

static int
scalar_sis_alphanumc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_alphanum(str + cursor, cursor_len);
}

static int
scalar_sis_kbchrc(cstr str, usz cursor, usz cursor_len,
                  int include_whitespace)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_kbchr(str + cursor, cursor_len, include_whitespace);
}

static int
scalar_sis_lowerc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_lower(str + cursor, cursor_len);
}

static int
scalar_sis_upperc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_upper(str + cursor, cursor_len);
}

static int
scalar_sis_blankc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_blank(str + cursor, cursor_len);
}

static int
scalar_sis_ctrlc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_ctrl(str + cursor, cursor_len);
}

static int
scalar_sis_symbolc(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_symbol(str + cursor, cursor_len);
}

static int
scalar_sis_spacec(cstr str, usz cursor, usz cursor_len)
{
	if (str == (cstr)0) {
		return 0;
	}
	return scalar_snis_space(str + cursor, cursor_len);
}

static c8 *
scalar_sto_lowerc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return scalar_snto_lower(str + cursor, cursor_len);
}

static c8 *
scalar_sto_upperc(c8 *str, usz cursor, usz cursor_len)
{
	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	return scalar_snto_upper(str + cursor, cursor_len);
}

/*************************************************************\
* [Scalar] Character Validation (In Counted String, Cursored) *
\*************************************************************/
static int
scalar_snis_binc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_bin(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_octc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_oct(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_intc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_int(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_hexc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_hex(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_fpc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_fp(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_numc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_num(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_alphac(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_alpha(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_alphanumc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_alphanum(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_kbchrc(cstr str, usz max_len, usz cursor, usz cursor_len,
                   int include_whitespace)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_kbchr(str + cursor,
	                         (cursor_len < rem) ? cursor_len : rem,
	                         include_whitespace);
}

static int
scalar_snis_lowerc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_upperc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_blankc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_blank(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_ctrlc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_ctrl(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_symbolc(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_symbol(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static int
scalar_snis_spacec(cstr str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (cstr)0 || cursor >= max_len) {
		return 0;
	}
	rem = max_len - cursor;
	return scalar_snis_space(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static c8 *
scalar_snto_lowerc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return scalar_snto_lower(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

static c8 *
scalar_snto_upperc(c8 *str, usz max_len, usz cursor, usz cursor_len)
{
	usz rem;

	if (str == (c8 *)0) {
		return (c8 *)0;
	}
	if (cursor >= max_len) {
		return str + cursor;
	}
	rem = max_len - cursor;
	return scalar_snto_upper(str + cursor, (cursor_len < rem) ? cursor_len : rem);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_CTOK_SCALAR_CTOK_H */

