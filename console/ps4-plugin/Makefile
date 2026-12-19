SDK := $(OO_PS4_TOOLCHAIN)
GOLDHEN_CRT ?= $(GOLDHEN_SDK)/crt/crtprx.c
CC := clang-18
LD := ld.lld-18
CFLAGS := --target=x86_64-pc-freebsd12-elf -isysroot "$(SDK)" -isystem "$(SDK)/include" -fPIC -funwind-tables -std=c11 -O2 -Wall -Wextra -Werror
PRX := build/arcadia_compat.prx
NET_PRX := build/arcadia_network.prx
CLIENT := ../ps4/src
.PHONY: all check clean
all: $(PRX) $(PRX).sha256 $(NET_PRX) $(NET_PRX).sha256

build:
	mkdir -p $@

build/%.o: src/%.c src/compat.h src/firmware_targets.inc | build
	$(CC) $(CFLAGS) -c $< -o $@

build/plugin_net.o: src/plugin.c src/compat.h | build
	$(CC) $(CFLAGS) -DARCADIA_NETWORK_BUILD -c $< -o $@

build/network.o: src/network.c src/network.h $(CLIENT)/arcadia.h | build
	$(CC) $(CFLAGS) -fvisibility=hidden -I$(CLIENT) -c $< -o $@

build/client.o: $(CLIENT)/arcadia.c $(CLIENT)/arcadia.h | build
	$(CC) $(CFLAGS) -fvisibility=hidden -DARCADIA_PS4 -I$(CLIENT) -c $< -o $@

build/crtprx.o: $(GOLDHEN_CRT) | build
	$(CC) --target=x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC -isysroot "$(SDK)" -isystem "$(SDK)/include" -c $< -o $@

build/arcadia_compat.elf: build/compat.o build/plugin.o build/crtprx.o
	$(LD) -m elf_x86_64 -pie --script "$(SDK)/link.x" -e _init --eh-frame-hdr -L"$(SDK)/lib" $^ -lSceLibcInternal -lkernel -o $@

build/arcadia_network.elf: build/compat.o build/plugin_net.o build/network.o build/client.o build/crtprx.o
	$(LD) -m elf_x86_64 -pie --export-dynamic --script "$(SDK)/link.x" -e _init --eh-frame-hdr -L"$(SDK)/lib" $^ -lSceLibcInternal -lkernel -lSceNet -lSceSysmodule -o $@

$(NET_PRX): build/arcadia_network.elf
	"$(SDK)/bin/linux/create-fself" -in=$< -out=build/arcadia_network.oelf --lib=$@ --paid 0x3800000000000011
	test -s $@

$(NET_PRX).sha256: $(NET_PRX)
	cd build && sha256sum arcadia_network.prx > arcadia_network.prx.sha256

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
