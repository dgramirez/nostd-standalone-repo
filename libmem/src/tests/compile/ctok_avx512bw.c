#include "ctok/avx512bw/ctok.h"
#include "syscall.c"

int
main(int  argc,
     cstr *argv,
     cstr *envp)
{
	const c8 msg[] = "Hello, -nostdlib!\n";

	(void)argc;
	(void)argv;
	(void)envp;

	sys_write(1, msg, sizeof(msg) - 1);
	return 0;
}

