SDK := $(OO_PS4_TOOLCHAIN)
GOLDHEN_CRT ?= $(GOLDHEN_SDK)/crt/crtprx.c
CC := clang-18
LD := ld.lld-18
CFLAGS := --target=x86_64-pc-freebsd12-elf -isysroot "$(SDK)" -isystem "$(SDK)/include" -fPIC -funwind-tables -std=c11 -O2 -Wall -Wextra -Werror
PRX := build/arcadia_compat.prx
.PHONY: all check clean
all: $(PRX) $(PRX).sha256

build:
	mkdir -p $@

build/%.o: src/%.c src/compat.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/crtprx.o: $(GOLDHEN_CRT) | build
	$(CC) --target=x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC -isysroot "$(SDK)" -isystem "$(SDK)/include" -c $< -o $@

build/arcadia_compat.elf: build/compat.o build/plugin.o build/crtprx.o
	$(LD) -m elf_x86_64 -pie --script "$(SDK)/link.x" -e _init --eh-frame-hdr -L"$(SDK)/lib" $^ -lSceLibcInternal -lkernel -o $@

$(PRX): build/arcadia_compat.elf
	"$(SDK)/bin/linux/create-fself" -in=$< -out=build/arcadia_compat.oelf --lib=$@ --paid 0x3800000000000011
	test -s $@

$(PRX).sha256: $(PRX)
	cd build && sha256sum arcadia_compat.prx > arcadia_compat.prx.sha256

check: | build
	cc -std=c11 -Wall -Wextra -Werror -DARCADIA_HOST_TEST -Isrc src/compat.c src/plugin.c tests/compat_test.c -o build/compat_test
	build/compat_test

clean:
	rm -rf build
