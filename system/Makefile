CC := x86_64-w64-mingw32-gcc
ifeq ($(strip $(CXX)),)
CXX := clang-cl
endif
ifeq ($(origin CXX),default)
CXX := clang-cl
endif
MINGW_CXX := x86_64-w64-mingw32-g++
LINK := lld-link
MINGW_SYSROOT := $(shell x86_64-w64-mingw32-gcc -print-sysroot)/mingw
MINGW_LIBDIR := $(dir $(shell x86_64-w64-mingw32-gcc -print-file-name=libkernel32.a))
CFLAGS := -O2 -Wall -Wextra -std=gnu11
CXXFLAGS := /O2 /W3 /std:c++17 /EHs-c- /GR- /D_WIN32_WINNT=0x0A00 /imsvc $(MINGW_SYSROOT)/include
LDFLAGS := -shared -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup -Wl,--no-insert-timestamp

OUT := out

C_DLLS := xapu chad AcpHal XCRDAPI GameInput xg_xs amd_fidelityfx_loader_xbox
CXX_DLLS := XboxBvhBuilder
ALL_DLLS := $(C_DLLS) $(CXX_DLLS)

C_OBJS := $(OUT)/xapu.o $(OUT)/chad.o $(OUT)/XCRDAPI.o $(OUT)/GameInput.o $(OUT)/xg_xs.o $(OUT)/ffx.o
CXX_OBJS := $(addprefix $(OUT)/,$(addsuffix .o,$(CXX_DLLS)))
APU_OBJS := $(OUT)/apu.o
FFX_OBJ := $(OUT)/ffx.o

TARGETS := $(addprefix $(OUT)/,$(addsuffix .dll,$(ALL_DLLS)))

.PHONY: all clean verify layout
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
