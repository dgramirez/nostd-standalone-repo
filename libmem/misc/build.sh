#!/bin/bash
set -e

#Setup Root & Root's Directories
ROOT="$(dirname $(dirname $(realpath $0))..)"
SRC="${ROOT}/src"
INC="${ROOT}/include"
OUT="${ROOT}/out"
DEP="${ROOT}/deps"

# Helper Function: Check if directory exists
validate_directory() {
    if [ ! -d "${1}" ]; then
        mkdir "${1}"
    fi
}

# Helper Function: Compile
compile_test() {
	NAME=${1}
	CONFIG=${2}

	DIR="${OUT}/${CONFIG}"
    validate_directory "${DIR}"
 
    cd "${SRC}/compile"
    PFLAGS="${3}"
    ${CC} -o ${DIR}/${NAME}-compile -std=c89 ${CFLAGS} ${PFLAGS}\
	      -I ${INC} -nostdlib -ffreestanding -fno-builtin       \
		  -fno-stack-protector -fno-asynchronous-unwind-tables  \
		  -fno-strict-aliasing                                  \
		  -pedantic -Wall -Wextra -Wno-unused-function          \
	       ${NAME}.c
}

compile_validation_test() {
	NAME=${1}
	CONFIG=${2}

	DIR="${OUT}/${CONFIG}"
    validate_directory "${DIR}"
 
    cd "${SRC}"
    PFLAGS="${3}"
    ${CC} -std=c89 -o ${DIR}/${NAME}.bin ${CFLAGS} ${PFLAGS}    \
	      -I ${INC}                                             \
		  -pedantic -fno-strict-aliasing -fno-builtin           \
		  -Wall -Wextra                                         \
	       ${NAME}.c
}

# Helper Function: Build All Configurations
compile_config() {
	${1} "${2}" "debug" "-O0 -g -D_DEBUG"
	${1} "${2}" "release" "-O2 -D_RELEASE"
	${1} "${2}" "debug_release" "-Og -g -D_DEBUG_RELEASE"
}

compile() {
	# Do a Compile Test
	compile_config compile_test "${1}"

	# Do a Compile Validation Test
	compile_config compile_validation_test "${1}"
}

# Check if CC is not set, or if it is that it is not empty.
# Set the default to clang, or gcc if $CC is not set or is empty.
if [ -z "${CC:-}" ]; then
    if command -v clang >/dev/null 2>&1; then
        CC="clang"
    elif command -v gcc >/dev/null 2>&1; then
        CC="gcc"
    else
        echo "Error: Neither clang nor gcc found, and CC is not set." >&2
        exit 1
    fi
fi

# Safety: Make sure ${OUT} exists as directory.
validate_directory "${OUT}"

#compile "s8"
#compile "s8_extra"
#compile "sv8"
#compile "sv8_extra"
#
#compile "BAlloc"
#compile "FAlloc"
#compile "LAlloc"
#compile "PAlloc"
#compile "SAlloc"
#compile "VAlloc"
#
#compile "alloc"
#compile "alloc_s8"

#compile "mem_scalar"
#compile "str_scalar"
#compile "conv_scalar"
#compile "ctok_scalar"

#compile "mem_sse2"
#compile "mem_sse42"
#compile "mem_avx"
#compile "mem_avx2"
#compile "mem_avx512f"
#compile "mem_avx512bw"

#compile "str_sse2"
#compile "str_sse42"
#compile "str_avx"
#compile "str_avx2"
#compile "str_avx512f"
#compile "str_avx512bw"

#compile "conv_sse2"
#compile "conv_sse42"
#compile "conv_avx"
#compile "conv_avx2"
#compile "conv_avx512f"
#compile "conv_avx512bw"

#compile "ctok_sse2"
#compile "ctok_sse42"
#compile "ctok_avx"
#compile "ctok_avx2"
#compile "ctok_avx512f"
compile "ctok_avx512bw"

