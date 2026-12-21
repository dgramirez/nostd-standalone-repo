#ifndef LIBMEM_STANDALONE_INCLUDE_STR_SSE42_STR_H
#define LIBMEM_STANDALONE_INCLUDE_STR_SSE42_STR_H

/************************************************************************\
* For The Data Structures:     N/A
* For The Function Prototypes: Goto Line 185
*
* str (String Functions) is a set of functions that can replace the
* C Standard Library Version of mem* (strcpy, strcat, etc.) This is the
* SSE42 Version, So it is faster than the Scalar ans SSE2 version but
* slower than AVX and up.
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

/****************************\
* [SSE2] CPU Feature Defines *
\****************************/
#ifndef LIBMEM_SSE42_GCC_VERSION
	#if defined(__GNUC__) && !defined(__clang__)
		#define LIBMEM_SSE42_GCC_VERSION \
			(__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
	#else
		#define LIBMEM_SSE42_GCC_VERSION 0
	#endif
#endif

#ifndef LIBMEM_SSE42_FN
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_SSE42_FN __attribute__((target("sse4.2")))
	#else
		#define LIBMEM_SSE42_FN
	#endif
#endif

#ifndef LIBMEM_SSE42_HELPER
	#if defined(__GNUC__) || defined(__clang__)
		#define LIBMEM_SSE42_HELPER __attribute__((target("sse4.2"), unused))
	#else
		#define LIBMEM_SSE42_HELPER
	#endif
#endif

#if LIBMEM_SSE42_GCC_VERSION > 0 && LIBMEM_SSE42_GCC_VERSION < 40900
	#pragma GCC push_options
	#pragma GCC target("sse4.2")
	#include <nmmintrin.h>
	#pragma GCC pop_options
#else
	#include <nmmintrin.h>
#endif

#ifdef LIBMEM_SSE42_DISPATCH
	extern usz sse42_nt_thresh;
#else
	static usz sse42_nt_thresh = (usz)262144U;
#endif

/********************\
* [SSE2] Static Data *
\********************/
static const u8 sse42_str_debruijn16[16] = {
	0, 1, 2, 5, 3, 9, 6, 11,
	15, 4, 8, 10, 14, 7, 13, 12
};

/*************************************\
* [SSE4.2] String Prototypes (Normal) *
\*************************************/
static LIBMEM_SSE42_FN usz
sse42_slen(cstr str);

static LIBMEM_SSE42_FN c8 *
sse42_scpy(c8 *dst, cstr src);

static LIBMEM_SSE42_FN c8 *
sse42_scat(c8 *dst, cstr src);

static LIBMEM_SSE42_FN int
sse42_scmp(cstr s1, cstr s2);

static LIBMEM_SSE42_FN int
sse42_seq(cstr s1, cstr s2);

static LIBMEM_SSE42_FN usz
sse42_scspn(cstr str, cstr reject);

static LIBMEM_SSE42_FN c8 *
sse42_spbrk(cstr str, cstr accept);

static LIBMEM_SSE42_FN c8 *
sse42_sstr(cstr haystack, cstr needle);

static LIBMEM_SSE42_FN c8 *
sse42_schr(cstr str, int ch);

static LIBMEM_SSE42_FN c8 *
sse42_srchr(cstr str, int ch);

/**************************************\
* [SSE4.2] String Prototypes (Counted) *
\**************************************/
static LIBMEM_SSE42_FN usz
sse42_snlen(cstr str, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_sncpy(c8 *dst, cstr src, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_sncat(c8 *dst, cstr src, usz max_len);

static LIBMEM_SSE42_FN int
sse42_sncmp(cstr s1, cstr s2, usz max_len);

static LIBMEM_SSE42_FN int
sse42_sneq(cstr s1, cstr s2, usz max_len);

static LIBMEM_SSE42_FN usz
sse42_sncspn(cstr str, cstr reject, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_snpbrk(cstr str, cstr accept, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_snstr(cstr haystack, cstr needle, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_snchr(cstr str, int ch, usz max_len);

static LIBMEM_SSE42_FN c8 *
sse42_snrchr(cstr str, int ch, usz max_len);

/*************************************\
* [SSE4.2] String Prototypes (Secure) *
\*************************************/
static LIBMEM_SSE42_FN c8 *
sse42_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_SSE42_FN c8 *
sse42_sscat(c8 *dst, usz dst_len, cstr src, usz src_len);

static LIBMEM_SSE42_FN int
sse42_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_SSE42_FN int
sse42_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len);

static LIBMEM_SSE42_FN usz
sse42_sscspn(cstr str, usz str_len, cstr reject, usz reject_len);

static LIBMEM_SSE42_FN c8 *
sse42_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len);

static LIBMEM_SSE42_FN c8 *
sse42_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len);

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

static LIBMEM_SSE42_HELPER u32
sse42_str_ctz16(u32 x)
{
	x &= 0xFFFFU;
	return (u32)sse42_str_debruijn16[(((x & (0U - x)) * 0x09AFU) >> 12) & 0x0FU];
}

static LIBMEM_SSE42_HELPER u32
sse42_str_bsr16(u32 x)
{
	x &= 0xFFFFU;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x ^= x >> 1;
	return (u32)sse42_str_debruijn16[((x * 0x09AFU) >> 12) & 0x0FU];
}

static LIBMEM_SSE42_HELPER void
sse42_str_copy_bytes(u8 *dst, const u8 *src, usz len)
{
	u8       *d;
	const u8 *s;
	usz       rem;

	if (dst == src || len == 0) {
		return;
	}

	d = dst;
	s = src;
	rem = len;

	if (rem >= 16) {
		if (rem >= sse42_nt_thresh && rem >= 128 &&
		    ((usz)d + len <= (usz)s || (usz)s + len <= (usz)d)) {
			usz mis;

			mis = (usz)d & 15U;
			if (mis != 0) {
				usz lead;

				lead = 16U - mis;
				_mm_storeu_si128((__m128i *)d,
				                 _mm_loadu_si128((const __m128i *)s));
				d += lead;
				s += lead;
				rem -= lead;
			}

			while (rem >= 64) {
				__m128i v0;
				__m128i v1;
				__m128i v2;
				__m128i v3;

				v0 = _mm_loadu_si128((const __m128i *)(s + 0));
				v1 = _mm_loadu_si128((const __m128i *)(s + 16));
				v2 = _mm_loadu_si128((const __m128i *)(s + 32));
				v3 = _mm_loadu_si128((const __m128i *)(s + 48));

				_mm_stream_si128((__m128i *)(d + 0), v0);
				_mm_stream_si128((__m128i *)(d + 16), v1);
				_mm_stream_si128((__m128i *)(d + 32), v2);
				_mm_stream_si128((__m128i *)(d + 48), v3);

				d += 64;
				s += 64;
				rem -= 64;
			}
			_mm_sfence();
		} else {
			while (rem >= 64) {
				__m128i v0;
				__m128i v1;
				__m128i v2;
				__m128i v3;

				v0 = _mm_loadu_si128((const __m128i *)(s + 0));
				v1 = _mm_loadu_si128((const __m128i *)(s + 16));
				v2 = _mm_loadu_si128((const __m128i *)(s + 32));
				v3 = _mm_loadu_si128((const __m128i *)(s + 48));

				_mm_storeu_si128((__m128i *)(d + 0), v0);
				_mm_storeu_si128((__m128i *)(d + 16), v1);
				_mm_storeu_si128((__m128i *)(d + 32), v2);
				_mm_storeu_si128((__m128i *)(d + 48), v3);

				d += 64;
				s += 64;
				rem -= 64;
			}
		}

		while (rem >= 16) {
			_mm_storeu_si128((__m128i *)d,
			                 _mm_loadu_si128((const __m128i *)s));
			d += 16;
			s += 16;
			rem -= 16;
		}
	}

	while (rem > 0) {
		*d++ = *s++;
		rem--;
	}
}

static LIBMEM_SSE42_HELPER int
sse42_str_eq_bytes(const u8 *p1, const u8 *p2, usz len)
{
	usz rem;

	rem = len;
	while (rem >= 16) {
		__m128i c0;

		c0 = _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p1),
		                    _mm_loadu_si128((const __m128i *)p2));
		if ((unsigned int)_mm_movemask_epi8(c0) != 0xFFFFU) {
			return 0;
		}
		p1 += 16;
		p2 += 16;
		rem -= 16;
	}

	while (rem > 0) {
		if (*p1 != *p2) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	return 1;
}

static LIBMEM_SSE42_HELPER void *
sse42_str_memmem(const u8 *h, usz hlen, const u8 *n, usz nlen)
{
	usz rem;
	usz last;
	u8  first_c;
	u8  last_c;

	if (nlen == 0) {
		return (void *)h;
	}
	if (hlen < nlen) {
		return (void *)0;
	}

	if (nlen == 1) {
		u8      target;
		__m128i vt;

		target = n[0];
		rem = hlen;
		if (rem >= 16) {
			vt = _mm_set1_epi8((char)target);
			while (rem >= 16) {
				unsigned int m;

				m = (unsigned int)_mm_movemask_epi8(
					_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)h), vt));
				if (m != 0) {
					return (void *)(h + sse42_str_ctz16(m));
				}
				h += 16;
				rem -= 16;
			}
		}
		while (rem > 0) {
			if (*h == target) {
				return (void *)h;
			}
			h++;
			rem--;
		}
		return (void *)0;
	}

	if (hlen >= 16) {
		__m128i vn;
		u8      nbuf[16];
		int     n_imm;

		if (nlen <= 16) {
			usz i;

			for (i = 0; i < nlen; i++) {
				nbuf[i] = n[i];
			}
			for (; i < 16; i++) {
				nbuf[i] = 0;
			}
			vn = _mm_loadu_si128((const __m128i *)nbuf);
			n_imm = (int)nlen;
		} else {
			vn = _mm_loadu_si128((const __m128i *)n);
			n_imm = 16;
		}

		rem = hlen;
		while (rem >= 16 && rem >= nlen) {
			__m128i vh;
			int     idx;

			vh = _mm_loadu_si128((const __m128i *)h);
			idx = _mm_cmpestri(
				vn, n_imm,
				vh, 16,
				_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ORDERED | _SIDD_LEAST_SIGNIFICANT);

			if (idx < 16) {
				if ((usz)idx + nlen <= rem) {
					if ((usz)idx + (usz)n_imm <= 16U) {
						if (nlen <= 16 || sse42_str_eq_bytes(h + idx + 16, n + 16, nlen - 16)) {
							return (void *)(h + idx);
						}
					} else {
						if (sse42_str_eq_bytes(h + idx, n, nlen)) {
							return (void *)(h + idx);
						}
					}
				}
				h += (usz)idx + 1U;
				rem -= (usz)idx + 1U;
			} else {
				h += 16;
				rem -= 16;
			}
		}

		if (rem >= nlen) {
			usz scan_len;

			last = nlen - 1;
			first_c = n[0];
			last_c = n[last];
			scan_len = rem - last;

			while (scan_len > 0) {
				if (h[0] == first_c && h[last] == last_c) {
					if (nlen == 2 || sse42_str_eq_bytes(h + 1, n + 1, nlen - 2)) {
						return (void *)h;
					}
				}
				h++;
				scan_len--;
			}
		}

		return (void *)0;
	}

	last = nlen - 1;
	first_c = n[0];
	last_c = n[last];
	rem = hlen - last;

	while (rem > 0) {
		if (h[0] == first_c && h[last] == last_c) {
			if (nlen == 2 || sse42_str_eq_bytes(h + 1, n + 1, nlen - 2)) {
				return (void *)h;
			}
		}
		h++;
		rem--;
	}

	return (void *)0;
}

static LIBMEM_SSE42_HELPER usz
sse42_str_cspn_bounded(const u8 *str, usz max_len, const u8 *rej, usz rej_len)
{
	u32       lut[8];
	const u8 *p;
	const u8 *end;
	usz       i;

	if (max_len == 0 || *str == 0) {
		return 0;
	}

	/* Hardware PCMPESTRI fast path when reject set fits in <= 16 bytes */
	if (rej_len <= 16) {
		u8      rbuf[16];
		__m128i vr;
		usz     rem;

		for (i = 0; i < rej_len; i++) {
			rbuf[i] = rej[i];
		}
		for (; i < 16; i++) {
			rbuf[i] = 0;
		}
		vr = _mm_loadu_si128((const __m128i *)rbuf);

		p = str;
		rem = max_len;

		/* Peel to 16-byte alignment so aligned loads never cross a page boundary */
		while (rem > 0 && ((usz)p & 15U) != 0) {
			usz k;

			if (*p == 0) {
				return (usz)(p - str);
			}
			for (k = 0; k < rej_len; k++) {
				if (*p == rej[k]) {
					return (usz)(p - str);
				}
			}
			p++;
			rem--;
		}

		while (rem >= 16) {
			__m128i vp;
			int     idx;

			vp = _mm_load_si128((const __m128i *)p);
			idx = _mm_cmpistri(
				vr, vp,
				_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ANY | _SIDD_LEAST_SIGNIFICANT);

			/* PCMPISTRI stops at the first NUL byte in vp OR first char matching vr */
			if (idx < 16) {
				return (usz)(p - str) + (usz)idx;
			}
			/* Check if vp contained a NUL terminator even with no reject match */
			if (_mm_cmpistrz(vr, vp, _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_ANY)) {
				u32 zidx;

				zidx = sse42_str_ctz16((u32)_mm_movemask_epi8(
					_mm_cmpeq_epi8(vp, _mm_setzero_si128())));
				return (usz)(p - str) + (usz)zidx;
			}

			p += 16;
			rem -= 16;
		}

		while (rem > 0) {
			usz k;

			if (*p == 0) {
				return (usz)(p - str);
			}
			for (k = 0; k < rej_len; k++) {
				if (*p == rej[k]) {
					return (usz)(p - str);
				}
			}
			p++;
			rem--;
		}

		return max_len;
	}

	/* 256-bit stack bitset fallback for reject sets > 16 bytes */
	for (i = 0; i < 8; i++) {
		lut[i] = 0;
	}
	lut[0] = 1U;

	for (i = 0; i < rej_len; i++) {
		u8 c;

		c = rej[i];
		lut[c >> 5] |= (1U << (c & 31U));
	}

	p = str;
	end = str + max_len;
	while (p < end && (lut[*p >> 5] & (1U << (*p & 31U))) == 0) {
		p++;
	}

	return (usz)(p - str);
}

/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/
/**********************************************/

/*****************************************\
* [SSE4.2] String Implementation (Normal) *
\*****************************************/
static LIBMEM_SSE42_FN usz
sse42_slen(cstr str)
{
	const u8 *p;
	__m128i   zero;

	if (str == (cstr)0) {
		return 0;
	}

	p = (const u8 *)str;
	while (((usz)p & 15U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	zero = _mm_setzero_si128();
	for (;;) {
		__m128i v0;
		int     idx;

		v0 = _mm_load_si128((const __m128i *)p);
		idx = _mm_cmpestri(
			zero, 16,
			v0, 16,
			_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH | _SIDD_LEAST_SIGNIFICANT);
		if (idx < 16) {
			return (usz)(p - (const u8 *)str) + (usz)idx;
		}
		p += 16;
	}
}

static LIBMEM_SSE42_FN c8 *
sse42_scpy(c8 *dst, cstr src)
{
	usz len;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	len = sse42_slen(src);
	sse42_str_copy_bytes((u8 *)dst, (const u8 *)src, len + 1);
	return dst;
}

static LIBMEM_SSE42_FN c8 *
sse42_scat(c8 *dst, cstr src)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = sse42_slen(dst);
	slen = sse42_slen(src);
	sse42_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen + 1);
	return dst;
}

static LIBMEM_SSE42_FN int
sse42_scmp(cstr s1, cstr s2)
{
	const u8 *p1;
	const u8 *p2;

	if (s1 == s2) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;

	while (((usz)p1 & 15U) != 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
	}

	for (;;) {
		__m128i v1;
		__m128i v2;
		int     idx;

		v1 = _mm_load_si128((const __m128i *)p1);
		v2 = _mm_loadu_si128((const __m128i *)p2);
		idx = _mm_cmpistri(
			v1, v2,
			_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH |
			_SIDD_NEGATIVE_POLARITY | _SIDD_LEAST_SIGNIFICANT);

		if (idx < 16) {
			return (int)p1[idx] - (int)p2[idx];
		}
		if (_mm_cmpistrz(v1, v2, _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH)) {
			return 0;
		}

		p1 += 16;
		p2 += 16;
	}
}

static LIBMEM_SSE42_FN int
sse42_seq(cstr s1, cstr s2)
{
	return (sse42_scmp(s1, s2) == 0) ? 1 : 0;
}

static LIBMEM_SSE42_FN usz
sse42_scspn(cstr str, cstr reject)
{
	usz slen;
	usz rlen;

	if (str == (cstr)0) {
		return 0;
	}
	slen = sse42_slen(str);
	if (reject == (cstr)0 || *reject == '\0') {
		return slen;
	}
	rlen = sse42_slen(reject);
	return sse42_str_cspn_bounded((const u8 *)str, slen,
	                              (const u8 *)reject, rlen);
}

static LIBMEM_SSE42_FN c8 *
sse42_spbrk(cstr str, cstr accept)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0') {
		return (c8 *)0;
	}

	idx = sse42_scspn(str, accept);
	if (str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_SSE42_FN c8 *
sse42_sstr(cstr haystack, cstr needle)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (*needle == '\0') {
		return (c8 *)haystack;
	}

	nlen = sse42_slen(needle);
	hlen = sse42_slen(haystack);
	return (c8 *)sse42_str_memmem((const u8 *)haystack, hlen,
	                              (const u8 *)needle, nlen);
}

static LIBMEM_SSE42_FN c8 *
sse42_schr(cstr str, int ch)
{
	const u8 *p;
	u8        target;
	__m128i   vt;
	__m128i   zero;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	target = (u8)ch;

	while (((usz)p & 15U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	vt = _mm_set1_epi8((char)target);
	zero = _mm_setzero_si128();

	for (;;) {
		__m128i      v0;
		unsigned int m_hit;
		unsigned int m_z;

		v0 = _mm_load_si128((const __m128i *)p);
		m_hit = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, vt));
		m_z   = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, zero));

		if ((m_hit | m_z) != 0) {
			u32 idx;

			idx = sse42_str_ctz16(m_hit | m_z);
			if (p[idx] == target) {
				return (c8 *)(p + idx);
			}
			return (c8 *)0;
		}

		p += 16;
	}
}

static LIBMEM_SSE42_FN c8 *
sse42_srchr(cstr str, int ch)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m128i   vt;

	if (str == (cstr)0) {
		return (c8 *)0;
	}

	len = sse42_slen(str);
	target = (u8)ch;
	if (target == 0) {
		return (c8 *)(str + len);
	}

	p = (const u8 *)str + len;
	rem = len;

	if (rem >= 16) {
		vt = _mm_set1_epi8((char)target);
		while (rem >= 16) {
			unsigned int m;

			p -= 16;
			rem -= 16;
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt));
			if (m != 0) {
				return (c8 *)(p + sse42_str_bsr16(m));
			}
		}
	}

	while (rem > 0) {
		p--;
		rem--;
		if (*p == target) {
			return (c8 *)p;
		}
	}

	return (c8 *)0;
}

/******************************************\
* [SSE4.2] String Implementation (Counted) *
\******************************************/
static LIBMEM_SSE42_FN usz
sse42_snlen(cstr str, usz max_len)
{
	const u8 *p;
	const u8 *end;
	__m128i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}

	p = (const u8 *)str;
	end = p + max_len;

	while (p < end && ((usz)p & 15U) != 0) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	if ((usz)(end - p) >= 16) {
		zero = _mm_setzero_si128();
		while ((usz)(end - p) >= 16) {
			__m128i v0;
			int     idx;

			v0 = _mm_load_si128((const __m128i *)p);
			idx = _mm_cmpestri(
				zero, 16,
				v0, 16,
				_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH | _SIDD_LEAST_SIGNIFICANT);
			if (idx < 16) {
				return (usz)(p - (const u8 *)str) + (usz)idx;
			}
			p += 16;
		}
	}

	while (p < end) {
		if (*p == 0) {
			return (usz)(p - (const u8 *)str);
		}
		p++;
	}

	return max_len;
}

static LIBMEM_SSE42_FN c8 *
sse42_sncpy(c8 *dst, cstr src, usz max_len)
{
	usz slen;
	usz zrem;
	u8 *d;

	if (dst == (c8 *)0 || src == (cstr)0 || max_len == 0) {
		return dst;
	}

	slen = sse42_snlen(src, max_len);
	sse42_str_copy_bytes((u8 *)dst, (const u8 *)src, slen);

	if (slen < max_len) {
		d = (u8 *)dst + slen;
		zrem = max_len - slen;
		if (zrem >= 16) {
			__m128i zero;

			zero = _mm_setzero_si128();
			while (zrem >= 16) {
				_mm_storeu_si128((__m128i *)d, zero);
				d += 16;
				zrem -= 16;
			}
		}
		while (zrem > 0) {
			*d++ = 0;
			zrem--;
		}
	}

	return dst;
}

static LIBMEM_SSE42_FN c8 *
sse42_sncat(c8 *dst, cstr src, usz max_len)
{
	usz dlen;
	usz slen;

	if (dst == (c8 *)0 || src == (cstr)0) {
		return dst;
	}

	dlen = sse42_slen(dst);
	slen = sse42_snlen(src, max_len);
	sse42_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, slen);
	dst[dlen + slen] = '\0';
	return dst;
}

static LIBMEM_SSE42_FN int
sse42_sncmp(cstr s1, cstr s2, usz max_len)
{
	const u8 *p1;
	const u8 *p2;
	usz       rem;

	if (max_len == 0 || s1 == s2) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}

	p1 = (const u8 *)s1;
	p2 = (const u8 *)s2;
	rem = max_len;

	while (rem > 0 && ((usz)p1 & 15U) != 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	while (rem >= 16) {
		__m128i v1;
		__m128i v2;
		int     idx;

		v1 = _mm_load_si128((const __m128i *)p1);
		v2 = _mm_loadu_si128((const __m128i *)p2);
		idx = _mm_cmpistri(
			v1, v2,
			_SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH |
			_SIDD_NEGATIVE_POLARITY | _SIDD_LEAST_SIGNIFICANT);

		if (idx < 16) {
			return (int)p1[idx] - (int)p2[idx];
		}
		if (_mm_cmpistrz(v1, v2, _SIDD_UBYTE_OPS | _SIDD_CMP_EQUAL_EACH)) {
			return 0;
		}

		p1 += 16;
		p2 += 16;
		rem -= 16;
	}

	while (rem > 0) {
		if (*p1 != *p2) {
			return (int)*p1 - (int)*p2;
		}
		if (*p1 == 0) {
			return 0;
		}
		p1++;
		p2++;
		rem--;
	}

	return 0;
}

static LIBMEM_SSE42_FN int
sse42_sneq(cstr s1, cstr s2, usz max_len)
{
	return (sse42_sncmp(s1, s2, max_len) == 0) ? 1 : 0;
}

static LIBMEM_SSE42_FN usz
sse42_sncspn(cstr str, cstr reject, usz max_len)
{
	usz slen;
	usz rlen;

	if (str == (cstr)0 || max_len == 0) {
		return 0;
	}
	slen = sse42_snlen(str, max_len);
	if (reject == (cstr)0 || *reject == '\0') {
		return slen;
	}
	rlen = sse42_slen(reject);
	return sse42_str_cspn_bounded((const u8 *)str, slen,
	                              (const u8 *)reject, rlen);
}

static LIBMEM_SSE42_FN c8 *
sse42_snpbrk(cstr str, cstr accept, usz max_len)
{
	usz idx;

	if (str == (cstr)0 || accept == (cstr)0 || *accept == '\0' || max_len == 0) {
		return (c8 *)0;
	}

	idx = sse42_sncspn(str, accept, max_len);
	if (idx >= max_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_SSE42_FN c8 *
sse42_snstr(cstr haystack, cstr needle, usz max_len)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}
	if (*needle == '\0') {
		return (c8 *)haystack;
	}
	if (max_len == 0) {
		return (c8 *)0;
	}

	nlen = sse42_slen(needle);
	if (nlen > max_len) {
		return (c8 *)0;
	}
	hlen = sse42_snlen(haystack, max_len);
	return (c8 *)sse42_str_memmem((const u8 *)haystack, hlen,
	                              (const u8 *)needle, nlen);
}

static LIBMEM_SSE42_FN c8 *
sse42_snchr(cstr str, int ch, usz max_len)
{
	const u8 *p;
	const u8 *end;
	u8        target;
	__m128i   vt;
	__m128i   zero;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	p = (const u8 *)str;
	end = p + max_len;
	target = (u8)ch;

	while (p < end && ((usz)p & 15U) != 0) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	if ((usz)(end - p) >= 16) {
		vt = _mm_set1_epi8((char)target);
		zero = _mm_setzero_si128();

		while ((usz)(end - p) >= 16) {
			__m128i      v0;
			unsigned int m_hit;
			unsigned int m_z;

			v0 = _mm_load_si128((const __m128i *)p);
			m_hit = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, vt));
			m_z   = (unsigned int)_mm_movemask_epi8(_mm_cmpeq_epi8(v0, zero));

			if ((m_hit | m_z) != 0) {
				u32 idx;

				idx = sse42_str_ctz16(m_hit | m_z);
				if (p[idx] == target) {
					return (c8 *)(p + idx);
				}
				return (c8 *)0;
			}
			p += 16;
		}
	}

	while (p < end) {
		if (*p == target) {
			return (c8 *)p;
		}
		if (*p == 0) {
			return (c8 *)0;
		}
		p++;
	}

	return (c8 *)0;
}

static LIBMEM_SSE42_FN c8 *
sse42_snrchr(cstr str, int ch, usz max_len)
{
	usz       len;
	const u8 *p;
	usz       rem;
	u8        target;
	__m128i   vt;

	if (str == (cstr)0 || max_len == 0) {
		return (c8 *)0;
	}

	len = sse42_snlen(str, max_len);
	target = (u8)ch;
	if (target == 0) {
		if (len < max_len) {
			return (c8 *)(str + len);
		}
		return (c8 *)0;
	}

	p = (const u8 *)str + len;
	rem = len;

	if (rem >= 16) {
		vt = _mm_set1_epi8((char)target);
		while (rem >= 16) {
			unsigned int m;

			p -= 16;
			rem -= 16;
			m = (unsigned int)_mm_movemask_epi8(
				_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i *)p), vt));
			if (m != 0) {
				return (c8 *)(p + sse42_str_bsr16(m));
			}
		}
	}

	while (rem > 0) {
		p--;
		rem--;
		if (*p == target) {
			return (c8 *)p;
		}
	}

	return (c8 *)0;
}

/*****************************************\
* [SSE4.2] String Implementation (Secure) *
\*****************************************/
static LIBMEM_SSE42_FN c8 *
sse42_sscpy(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz slen;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0) {
		return dst;
	}
	if (src == (cstr)0) {
		dst[0] = '\0';
		return dst;
	}

	slen = sse42_snlen(src, src_len);
	n = (slen < dst_len - 1) ? slen : (dst_len - 1);
	sse42_str_copy_bytes((u8 *)dst, (const u8 *)src, n);
	dst[n] = '\0';
	return dst;
}

static LIBMEM_SSE42_FN c8 *
sse42_sscat(c8 *dst, usz dst_len, cstr src, usz src_len)
{
	usz dlen;
	usz slen;
	usz rem;
	usz n;

	if (dst == (c8 *)0 || dst_len == 0 || src == (cstr)0) {
		return dst;
	}

	dlen = sse42_snlen(dst, dst_len);
	if (dlen >= dst_len - 1) {
		return dst;
	}

	rem = (dst_len - 1) - dlen;
	slen = sse42_snlen(src, src_len);
	n = (slen < rem) ? slen : rem;
	sse42_str_copy_bytes((u8 *)dst + dlen, (const u8 *)src, n);
	dst[dlen + n] = '\0';
	return dst;
}

static LIBMEM_SSE42_FN int
sse42_sscmp(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;
	usz min_len;
	int cmp;

	if (s1 == (cstr)0 && s2 == (cstr)0) {
		return 0;
	}
	if (s1 == (cstr)0) {
		return -1;
	}
	if (s2 == (cstr)0) {
		return 1;
	}

	len1 = sse42_snlen(s1, s1_len);
	len2 = sse42_snlen(s2, s2_len);
	min_len = (len1 < len2) ? len1 : len2;
	cmp = sse42_sncmp(s1, s2, min_len);
	if (cmp != 0) {
		return cmp;
	}

	if (len1 < len2) {
		return -1;
	}
	if (len1 > len2) {
		return 1;
	}
	return 0;
}

static LIBMEM_SSE42_FN int
sse42_sseq(cstr s1, usz s1_len, cstr s2, usz s2_len)
{
	usz len1;
	usz len2;

	if (s1 == (cstr)0 || s2 == (cstr)0) {
		return 0;
	}

	len1 = sse42_snlen(s1, s1_len);
	len2 = sse42_snlen(s2, s2_len);
	if (len1 != len2) {
		return 0;
	}

	return sse42_str_eq_bytes((const u8 *)s1, (const u8 *)s2, len1);
}

static LIBMEM_SSE42_FN usz
sse42_sscspn(cstr str, usz str_len, cstr reject, usz reject_len)
{
	usz slen;
	usz rlen;

	if (str == (cstr)0 || str_len == 0) {
		return 0;
	}
	slen = sse42_snlen(str, str_len);
	if (reject == (cstr)0 || reject_len == 0) {
		return slen;
	}
	rlen = sse42_snlen(reject, reject_len);
	if (rlen == 0) {
		return slen;
	}
	return sse42_str_cspn_bounded((const u8 *)str, slen,
	                              (const u8 *)reject, rlen);
}

static LIBMEM_SSE42_FN c8 *
sse42_sspbrk(cstr str, usz str_len, cstr accept, usz accept_len)
{
	usz idx;

	if (str == (cstr)0 || str_len == 0 || accept == (cstr)0 || accept_len == 0) {
		return (c8 *)0;
	}

	idx = sse42_sscspn(str, str_len, accept, accept_len);
	if (idx >= str_len || str[idx] == '\0') {
		return (c8 *)0;
	}
	return (c8 *)(str + idx);
}

static LIBMEM_SSE42_FN c8 *
sse42_ssstr(cstr haystack, usz haystack_len, cstr needle, usz needle_len)
{
	usz hlen;
	usz nlen;

	if (haystack == (cstr)0 || needle == (cstr)0) {
		return (c8 *)0;
	}

	nlen = sse42_snlen(needle, needle_len);
	if (nlen == 0) {
		return (c8 *)haystack;
	}

	hlen = sse42_snlen(haystack, haystack_len);
	return (c8 *)sse42_str_memmem((const u8 *)haystack, hlen,
	                              (const u8 *)needle, nlen);
}

#endif /* LIBMEM_STANDALONE_INCLUDE_STR_SSE42_STR_H */

