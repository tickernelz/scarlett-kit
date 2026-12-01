CC := x86_64-w64-mingw32-gcc
CXX ?= clang-cl
MINGW_CXX := x86_64-w64-mingw32-g++
LINK := lld-link
MINGW_SYSROOT := $(shell x86_64-w64-mingw32-gcc -print-sysroot)/mingw
MINGW_LIBDIR := $(dir $(shell x86_64-w64-mingw32-gcc -print-file-name=libkernel32.a))
CFLAGS := -O2 -Wall -Wextra -std=gnu11
CXXFLAGS := /O2 /W3 /std:c++17 /EHs-c- /GR- /D_WIN32_WINNT=0x0A00 /imsvc $(MINGW_SYSROOT)/include
LDFLAGS := -shared -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup -Wl,--no-insert-timestamp

OUT := out

C_DLLS := xapu chad AcpHal XCRDAPI GameInput amd_fidelityfx_loader_xbox
CXX_DLLS := XboxBvhBuilder
RUST_DLLS := xg_xs
ALL_DLLS := $(C_DLLS) $(CXX_DLLS) $(RUST_DLLS)

CARGO ?= cargo
RUST_TOOLCHAIN ?= 1.98.1
RUST_TARGET := x86_64-pc-windows-gnu
CARGO_HOME_DIR := $(or $(CARGO_HOME),$(HOME)/.cargo)
TUXBOX := $(abspath ../vendor/tuxbox)
TUXBOX_TARGET_DIR := $(abspath $(OUT))/cargo
TUXBOX_XG_LIB := $(TUXBOX_TARGET_DIR)/$(RUST_TARGET)/release/libtuxbox_xg.a
RUST_REMAP := --remap-path-prefix=$(TUXBOX)=tuxbox --remap-path-prefix=$(CARGO_HOME_DIR)=cargo
RUST_STD_LIBS := -lntdll -luserenv -lws2_32 -lbcrypt

C_OBJS := $(OUT)/xapu.o $(OUT)/chad.o $(OUT)/XCRDAPI.o $(OUT)/GameInput.o $(OUT)/ffx.o
CXX_OBJS := $(addprefix $(OUT)/,$(addsuffix .o,$(CXX_DLLS)))
APU_OBJS := $(OUT)/apu.o
FFX_OBJ := $(OUT)/ffx.o

TARGETS := $(addprefix $(OUT)/,$(addsuffix .dll,$(ALL_DLLS)))

.PHONY: all clean verify layout FORCE
all: $(TARGETS)

$(OUT):
	mkdir -p $(OUT)

$(OUT)/%.o: %.c | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/%.o: %.cpp | $(OUT)
	$(CXX) $(CXXFLAGS) -c $< -Fo$@

$(OUT)/AcpHal.dll: $(OUT)/acphal.o $(APU_OBJS) AcpHal.def | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $^ -lole32

$(OUT)/XCRDAPI.dll: $(OUT)/XCRDAPI.o XCRDAPI.def | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $^ -lole32

$(OUT)/amd_fidelityfx_loader_xbox.dll: $(FFX_OBJ) amd_fidelityfx_loader_xbox.def | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $^

$(OUT)/XboxBvhBuilder.dll: $(OUT)/XboxBvhBuilder.o XboxBvhBuilder.def | $(OUT)
	$(LINK) /dll /noentry /nodefaultlib /timestamp:0 /out:$@ /def:XboxBvhBuilder.def $(OUT)/XboxBvhBuilder.o /libpath:$(MINGW_LIBDIR) libkernel32.a

$(OUT)/xg_xs.dll: xg_xs.def FORCE | $(OUT)
	RUSTFLAGS="$(RUST_REMAP)" $(CARGO) +$(RUST_TOOLCHAIN) build --manifest-path $(TUXBOX)/Cargo.toml -p tuxbox-xg --target $(RUST_TARGET) --release --locked --target-dir $(TUXBOX_TARGET_DIR)
	$(CC) $(LDFLAGS) -s -o $@ xg_xs.def $(TUXBOX_XG_LIB) $(RUST_STD_LIBS)

$(OUT)/%.dll: $(OUT)/%.o %.def | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $^

verify: all
	python3 tools/verify_exports.py --out $(OUT) --imports ../../evidence/imports_by_dll.txt

clean:
	rm -rf $(OUT)

LAYOUT_TESTS := $(addprefix $(OUT)/,$(addsuffix .exe,$(basename $(notdir $(wildcard tools/layout_*_ref.cpp)))))

$(OUT)/%.exe: tools/%.cpp | $(OUT)
	$(MINGW_CXX) -O2 -std=gnu++17 -I. -o $@ $<

layout: $(LAYOUT_TESTS)

ADDRLIB ?= $(error set ADDRLIB to the src/amd/addrlib directory of a Mesa checkout)
ADDRLIB_SRCS = $(ADDRLIB)/src/addrinterface.cpp $(wildcard $(ADDRLIB)/src/core/*.cpp) $(wildcard $(ADDRLIB)/src/gfx9/*.cpp) \
	$(wildcard $(ADDRLIB)/src/gfx10/*.cpp) $(wildcard $(ADDRLIB)/src/gfx11/*.cpp) $(wildcard $(ADDRLIB)/src/gfx12/*.cpp) $(wildcard $(ADDRLIB)/src/r800/*.cpp)
ADDRLIB_FLAGS = -DADDR_FASTCALL= -DLITTLEENDIAN_CPU -DDEBUG=0 -mbmi -mlzcnt -mpopcnt -w -I$(ADDRLIB)/inc -I$(ADDRLIB)/src -I$(ADDRLIB)/src/core \
	-I$(ADDRLIB)/src/chip/gfx9 -I$(ADDRLIB)/src/chip/gfx10 -I$(ADDRLIB)/src/chip/gfx11 -I$(ADDRLIB)/src/chip/gfx12 -I$(ADDRLIB)/src/chip/r800

.PHONY: xg-diff xg-gpu
xg-diff: $(OUT)/xg_addrlib_diff.exe

$(OUT)/xg_addrlib_diff.exe: tools/xg_addrlib_diff.cpp | $(OUT)
	$(MINGW_CXX) -O2 -std=gnu++17 -static $(ADDRLIB_FLAGS) -o $@ $< $(ADDRLIB_SRCS)

xg-gpu: $(OUT)/xg_gpu_readback

$(OUT)/xg_gpu_readback: tools/xg_gpu_readback.c | $(OUT)
	gcc -O2 -std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -o $@ $< -lvulkan
