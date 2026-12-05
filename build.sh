#!/bin/sh
set -xe
CC=${CC:-clang}
CFLAGS="-march=native -mtune=native -ggdb
        -std=c99 -pedantic -Wall -Wextra
        -Wunused -Wunused-macros -Wunused-local-typedefs
        -Wconversion -Wdouble-promotion -Wsign-conversion
        -Wvla -Wmissing-field-initializers -Wuninitialized -Winit-self
        -fno-builtin -ffreestanding -nostdlib
        -fno-asynchronous-unwind-tables
        -fno-math-errno -fno-trapping-math
        -fno-stack-protector"
CFLAGSLIBC="-DCD_RUNTIME_STDLIB -march=native -mtune=native -ggdb
        -std=c99 -pedantic -Wall -Wextra
        -Wunused -Wunused-macros -Wunused-local-typedefs
        -Wconversion -Wdouble-promotion -Wsign-conversion
        -Wvla -Wmissing-field-initializers -Wuninitialized -Winit-self"
# Using console subsystem for now
WINFLAGS="--target=x86_64-w64-windows-gnu -mconsole -lkernel32 -luser32 -Wl,-e,mainCRTStartup"
SRCS="main.c"
TEST_SRCS="tests/test_main.c"
TARGET="${1:-main}"

case "$TARGET" in
main)
    $CC $CFLAGS $SRCS -o $TARGET
    ;;
main_win32)
    $CC $CFLAGSLIBC $WINFLAGS $SRCS -o $TARGET
    ;;
main_stdlib)
    $CC $CFLAGSLIBC -lc $SRCS -o $TARGET
    ;;
test)
    $CC $CFLAGS $TEST_SRCS -o $TARGET
    ;;
*)
    echo "Unknown target: $TARGET"
    exit 1
    ;;
esac

