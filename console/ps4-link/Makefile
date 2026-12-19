# Original ARCADIA Homebrew build using OpenOrbis public SDK.
SDK := $(OO_PS4_TOOLCHAIN)
CC := clang-18
LD := ld.lld-18
BIN := $(SDK)/bin/linux
PKGTOOL := $(BIN)/PkgTool.Core
TITLE := ARCADIA Shell Link
TITLE_ID := ARCA00002
CONTENT_ID := IV0000-ARCA00002_00-ARCADIASHELLLINK
VER := 00.20
OUT := ARCADIA-Shell-Link-PS4-v0.2.0.pkg
CFLAGS := --target=x86_64-pc-freebsd12-elf --sysroot=$(SDK) -isystem $(SDK)/include -DARCADIA_PS4 -Ibuild -fPIC -funwind-tables -std=c11 -O2 -Wall
LDLIBS := -lSDL2 -lSceNet -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lc++ -lc -lkernel
OBJECTS := build/main.o build/link.o build/link_ps4.o build/firmware_ps4.o build/compat.o
.PHONY: all clean prepare
all: $(OUT)

prepare:
	test -f "$(SDK)/link.x"
	test -f "$(SDK)/lib/libSDL2.a"
	/usr/bin/python3 ../ps4/tools/generate_assets.py
	mkdir -p build sce_sys/about sce_module
	cp "$(SDK)/samples/hello_world/sce_sys/about/right.sprx" sce_sys/about/right.sprx
	cp "$(SDK)/samples/hello_world/sce_module/libSceFios2.prx" sce_module/libSceFios2.prx
	cp "$(SDK)/samples/hello_world/sce_module/libc.prx" sce_module/libc.prx
	mkdir -p assets
	cp ../ps4/build/font_metrics.h build/
	cp ../ps4/assets/font.bmp ../ps4/assets/hero.bmp ../ps4/assets/font-license.txt assets/
	/usr/bin/python3 tools/icon.py

build/compat.o: ../ps4-plugin/src/compat.c ../ps4-plugin/src/compat.h ../ps4-plugin/src/firmware_targets.inc | prepare
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.c src/link.h ../ps4-plugin/src/compat.h | prepare
	$(CC) $(CFLAGS) -c $< -o $@

eboot.bin: $(OBJECTS)
	$(LD) -m elf_x86_64 -pie --script "$(SDK)/link.x" --eh-frame-hdr -L"$(SDK)/lib" $(OBJECTS) $(LDLIBS) "$(SDK)/lib/crt1.o" -o build/arcadia.elf
	$(BIN)/create-fself -in=build/arcadia.elf -out=build/arcadia.oelf --eboot eboot.bin --paid 0x3800000000000011

sce_sys/param.sfo: Makefile | prepare
	rm -f $@
	$(PKGTOOL) sfo_new $@
	$(PKGTOOL) sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKGTOOL) sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value "$(VER)"
	$(PKGTOOL) sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value gd
	$(PKGTOOL) sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
	$(PKGTOOL) sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKGTOOL) sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value "$(TITLE)"
	$(PKGTOOL) sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
	$(PKGTOOL) sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value "$(VER)"
pkg.gp4: eboot.bin sce_sys/param.sfo | prepare
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libSceFios2.prx sce_module/libc.prx assets/hero.bmp assets/font.bmp assets/font-license.txt"

$(OUT): pkg.gp4
	$(PKGTOOL) pkg_build $< .
	mv "$(CONTENT_ID).pkg" "$@"
	python3 -c 'from pathlib import Path; p=Path("$@"); assert p.stat().st_size>1048576; assert p.open("rb").read(4)==b"\x7fCNT"'
	sha256sum "$@" > "$@.sha256"

clean:
	rm -rf build assets sce_sys sce_module eboot.bin pkg.gp4 *.pkg *.pkg.sha256
