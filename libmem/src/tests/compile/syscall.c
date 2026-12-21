#ifndef SYSCALL_C
#define SYSCALL_C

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


#if defined(__x86_64__)
	#define SYS_WRITE       1
	#define SYS_EXIT_GROUP  231
#elif defined(__i386__)
	#define SYS_WRITE       4
	#define SYS_EXIT_GROUP  252
#elif defined(__aarch64__)
	#define SYS_WRITE       64
	#define SYS_EXIT_GROUP  94
#elif defined(__arm__)
	#define SYS_WRITE       4
	#define SYS_EXIT_GROUP  248
#else
	#error "Unsupported architecture"
#endif

static isz
sys_call1(isz num,
          isz a1)
{
	isz ret;

#if defined(__x86_64__)
	__asm__ __volatile__ (
		"syscall"
		: "=a" (ret)
		: "a" (num), "D" (a1)
		: "rcx", "r11", "memory"
	);
#elif defined(__i386__)
	__asm__ __volatile__ (
		"int $0x80"
		: "=a" (ret)
		: "a" (num), "b" (a1)
		: "memory"
	);
#elif defined(__aarch64__)
	register isz x8 __asm__("x8") = num;
	register isz x0 __asm__("x0") = a1;

	__asm__ __volatile__ (
		"svc #0"
		: "+r" (x0)
		: "r" (x8)
		: "memory"
	);
	ret = x0;
#elif defined(__arm__)
	register isz r7 __asm__("r7") = num;
	register isz r0 __asm__("r0") = a1;

	__asm__ __volatile__ (
		"svc #0"
		: "+r" (r0)
		: "r" (r7)
		: "memory"
	);
	ret = r0;
#endif

	return ret;
}

static isz
sys_call3(isz num,
          isz a1,
          isz a2,
          isz a3)
{
	isz ret;

#if defined(__x86_64__)
	__asm__ __volatile__ (
		"syscall"
		: "=a" (ret)
		: "a" (num), "D" (a1), "S" (a2), "d" (a3)
		: "rcx", "r11", "memory"
	);
#elif defined(__i386__)
	__asm__ __volatile__ (
		"int $0x80"
		: "=a" (ret)
		: "a" (num), "b" (a1), "c" (a2), "d" (a3)
		: "memory"
	);
#elif defined(__aarch64__)
	register isz x8 __asm__("x8") = num;
	register isz x0 __asm__("x0") = a1;
	register isz x1 __asm__("x1") = a2;
	register isz x2 __asm__("x2") = a3;

	__asm__ __volatile__ (
		"svc #0"
		: "+r" (x0)
		: "r" (x8), "r" (x1), "r" (x2)
		: "memory"
	);
	ret = x0;
#elif defined(__arm__)
	register isz r7 __asm__("r7") = num;
	register isz r0 __asm__("r0") = a1;
	register isz r1 __asm__("r1") = a2;
	register isz r2 __asm__("r2") = a3;

	__asm__ __volatile__ (
		"svc #0"
		: "+r" (r0)
		: "r" (r7), "r" (r1), "r" (r2)
		: "memory"
	);
	ret = r0;
#endif

	return ret;
}

static isz
sys_write(int        fd,
          const void *buf,
          usz        len)
{
	return sys_call3(SYS_WRITE, (isz)fd, (isz)buf, (isz)len);
}

static void
sys_exit(int code)
{
	sys_call1(SYS_EXIT_GROUP, (isz)code);
	for (;;) {
	}
}

int
main(int  argc,
     cstr *argv,
     cstr *envp);

void
_start_c(usz *sp)
{
	int  argc;
	cstr *argv;
	cstr *envp;
	int  code;

	argc = (int)sp[0];
	argv = (cstr *)(sp + 1);
	envp = argv + argc + 1;

	code = main(argc, argv, envp);
	sys_exit(code);
}

#if defined(__x86_64__)
__asm__ (
	".text\n"
	".global _start\n"
	"_start:\n"
	"    xor %rbp, %rbp\n"
	"    mov %rsp, %rdi\n"
	"    and $-16, %rsp\n"
	"    call _start_c\n"
);
#elif defined(__i386__)
__asm__ (
	".text\n"
	".global _start\n"
	"_start:\n"
	"    xor %ebp, %ebp\n"
	"    mov %esp, %eax\n"
	"    and $-16, %esp\n"
	"    sub $12, %esp\n"
	"    push %eax\n"
	"    call _start_c\n"
);
#elif defined(__aarch64__)
__asm__ (
	".text\n"
	".global _start\n"
	"_start:\n"
	"    mov x29, #0\n"
	"    mov x30, #0\n"
	"    mov x0, sp\n"
	"    bl _start_c\n"
);
#elif defined(__arm__)
__asm__ (
	".text\n"
	".global _start\n"
	"_start:\n"
	"    mov fp, #0\n"
	"    mov lr, #0\n"
	"    mov r0, sp\n"
	"    bic sp, sp, #7\n"
	"    bl _start_c\n"
);
#endif

#endif

