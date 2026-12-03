CC := clang
CXX := clang++
HOST := $(patsubst %/,%,$(dir $(realpath $(lastword $(MAKEFILE_LIST)))))
KIT := $(HOST)/..
OUT := $(HOST)/out

SAN := -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g -O1
WARN := -Wall -Wextra -Wno-unused-parameter -Wno-unknown-pragmas
COMMON := -fshort-wchar -I$(HOST)/shim -I$(KIT)
CFLAGS := -std=gnu11 $(SAN) $(WARN) $(COMMON)
CXXFLAGS := -std=c++17 $(SAN) $(WARN) $(COMMON)
NO_DECLSPEC := -D__declspec\(x\)=

SHIM := $(OUT)/shim.o
ZLIB := $(OUT)/zlib.o
XCRDAPI := $(OUT)/xcrdapi.o
XMEM := $(OUT)/xmem.o
XGAMERUNTIME := $(OUT)/xgameruntime.o
SYSTEM := $(OUT)/system.o

ALL_TESTS := $(OUT)/xmem_host_test $(OUT)/system_host_test $(OUT)/xgameruntime_host_test \
             $(OUT)/dstorage_host_test $(OUT)/graphics_host_test $(OUT)/gameinput_host_test \
             $(OUT)/dxil_race_host $(OUT)/survey_host_test $(OUT)/arena_map_store_host

.PHONY: all check clean xmem system xgameruntime dstorage graphics gameinput fuzz-pso

all: $(ALL_TESTS)

xmem: $(OUT)/xmem_host_test
system: $(OUT)/system_host_test
xgameruntime: $(OUT)/xgameruntime_host_test
dstorage: $(OUT)/dstorage_host_test
graphics: $(OUT)/graphics_host_test
gameinput: $(OUT)/gameinput_host_test
survey: $(OUT)/survey_host_test

$(OUT):
	mkdir -p $(OUT)

$(SHIM): $(HOST)/shim/shim.c $(HOST)/shim/shim_process.inc $(HOST)/shim/shim_memory.inc $(HOST)/shim/shim_io.inc $(HOST)/shim/windows.h $(HOST)/shim/shim.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

SURVEY := $(OUT)/survey.o
$(SURVEY): $(KIT)/survey/survey.c $(KIT)/survey/survey.h | $(OUT)
	$(CC) $(CFLAGS) -DSK_SURVEY_OWNER='"host"' -c $< -o $@

$(OUT)/survey_main.o: $(HOST)/survey_main.c $(KIT)/survey/survey.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/survey_host_test: $(SURVEY) $(OUT)/survey_main.o $(SHIM)
	$(CC) $(SAN) -o $@ $^ -lpthread

XMEM_SRCS := $(KIT)/xmem/xmem_arena.c $(KIT)/xmem/xmem_pages.c $(KIT)/xmem/xmem_alias.c $(KIT)/xmem/xmem_adopt.c $(KIT)/xmem/xmem_exports.c

$(XMEM): $(XMEM_SRCS) $(KIT)/xmem/xmem_internal.h | $(OUT)
	@for f in xmem_arena xmem_pages xmem_alias xmem_adopt xmem_exports; do \
		$(CC) $(CFLAGS) $(NO_DECLSPEC) -c $(KIT)/xmem/$$f.c -o $(OUT)/$$f.o || exit 1; \
	done
	ld -r -o $@ $(OUT)/xmem_arena.o $(OUT)/xmem_pages.o $(OUT)/xmem_alias.o $(OUT)/xmem_adopt.o $(OUT)/xmem_exports.o

$(XGAMERUNTIME): $(KIT)/xgameruntime/xgameruntime.c | $(OUT)
	$(CC) $(CFLAGS) $(NO_DECLSPEC) -c $< -o $@

$(XCRDAPI): $(KIT)/dstorage/XCRDAPI.c $(KIT)/dstorage/xcrdapi_queue.inc $(KIT)/dstorage/xcrdapi_factory.inc $(KIT)/dstorage/storage_dstorage_types.h $(KIT)/dstorage/storage_dstorage_errors.h | $(OUT)
	$(CC) $(CFLAGS) $(NO_DECLSPEC) -I$(KIT)/dstorage -c $< -o $@

$(ZLIB): $(KIT)/dstorage/zlib/inflate.c | $(OUT)
	@for f in adler32 crc32 inffast inflate inftrees zutil; do \
		$(CC) $(SAN) -std=gnu11 -w -DZ_SOLO -I$(KIT)/dstorage/zlib -c $(KIT)/dstorage/zlib/$$f.c -o $(OUT)/zlib_$$f.o || exit 1; \
	done
	ld -r -o $@ $(OUT)/zlib_adler32.o $(OUT)/zlib_crc32.o $(OUT)/zlib_inffast.o $(OUT)/zlib_inflate.o $(OUT)/zlib_inftrees.o $(OUT)/zlib_zutil.o

$(SYSTEM): $(KIT)/system/apu.c $(KIT)/system/acphal.c $(KIT)/system/xapu.c $(KIT)/system/chad.c \
           $(KIT)/system/XCRDAPI.c $(KIT)/system/GameInput.c $(KIT)/system/ffx.c | $(OUT)
	@for f in apu acphal xapu chad XCRDAPI GameInput ffx; do \
		$(CC) $(CFLAGS) $(NO_DECLSPEC) -I$(KIT)/system -c $(KIT)/system/$$f.c -o $(OUT)/system_$$f.o || exit 1; \
	done
	ld -r -o $@ $(OUT)/system_apu.o $(OUT)/system_acphal.o $(OUT)/system_xapu.o $(OUT)/system_chad.o $(OUT)/system_XCRDAPI.o $(OUT)/system_GameInput.o $(OUT)/system_ffx.o

$(OUT)/xmem_main.o: $(HOST)/xmem_main.c | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/system_main.o: $(HOST)/system_main.c | $(OUT)
	$(CC) $(CFLAGS) -I$(KIT)/system -c $< -o $@

$(OUT)/xgameruntime_main.o: $(HOST)/xgameruntime_main.c | $(OUT)
	$(CC) $(CFLAGS) $(NO_DECLSPEC) -c $< -o $@

$(OUT)/dstorage_main.o: $(HOST)/dstorage_main.c | $(OUT)
	$(CC) $(CFLAGS) -I$(KIT)/dstorage -c $< -o $@

$(OUT)/graphics_main.o: $(HOST)/graphics_main.cpp $(KIT)/graphics/pc_side/sk_dxil.h $(KIT)/graphics/neutral/sk_topology.h $(KIT)/graphics/neutral/sk_frame_clock.h | $(OUT)
	$(CXX) $(CXXFLAGS) -I$(KIT)/graphics -I$(KIT)/graphics/neutral -I$(KIT)/graphics/pc_side -c $< -o $@

$(OUT)/gameinput_main.o: $(HOST)/gameinput_main.cpp | $(OUT)
	$(CXX) $(CXXFLAGS) -I$(KIT)/gameinput -c $< -o $@

$(OUT)/xmem_host_test: $(XMEM) $(OUT)/xmem_main.o $(SHIM)
	$(CC) $(SAN) -o $@ $^ -lpthread

$(OUT)/system_host_test: $(SYSTEM) $(OUT)/system_main.o $(SHIM) $(SURVEY)
	$(CC) $(SAN) -o $@ $^ -lpthread

$(OUT)/xgameruntime_host_test: $(XGAMERUNTIME) $(OUT)/xgameruntime_main.o $(SHIM)
	$(CC) $(SAN) -o $@ $^ -lpthread

$(OUT)/dstorage_host_test: $(XCRDAPI) $(ZLIB) $(OUT)/dstorage_main.o $(SHIM)
	$(CC) $(SAN) -o $@ $^ -lpthread

$(OUT)/sk_dxil.o: $(KIT)/graphics/pc_side/sk_dxil.cpp $(KIT)/graphics/pc_side/sk_dxil.h | $(OUT)
	$(CXX) $(CXXFLAGS) -I$(KIT)/graphics/pc_side -c $< -o $@

$(OUT)/graphics_host_test: $(OUT)/graphics_main.o $(OUT)/sk_dxil.o $(SHIM)
	$(CXX) $(SAN) -o $@ $^ -lpthread

$(OUT)/arena_map_store_main.o: $(HOST)/arena_map_store_main.cpp $(KIT)/graphics/xbox_side/arena_map_store.h | $(OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT)/arena_map_store_host: $(OUT)/arena_map_store_main.o $(SHIM)
	$(CXX) $(SAN) -o $@ $^ -lpthread

$(OUT)/dxil_race_main.o: $(HOST)/dxil_race_main.cpp $(KIT)/graphics/pc_side/sk_dxil.h | $(OUT)
	$(CXX) $(CXXFLAGS) -I$(KIT)/graphics/pc_side -c $< -o $@

$(OUT)/dxil_race_host: $(OUT)/dxil_race_main.o $(OUT)/sk_dxil.o $(SHIM)
	$(CXX) $(SAN) -o $@ $^ -lpthread

$(OUT)/gameinput_host_test: $(OUT)/gameinput_main.o $(SHIM)
	$(CXX) $(SAN) -o $@ $^ -lpthread

fuzz-pso: $(OUT)/pso_walk_fuzz

$(OUT)/pso_walk_fuzz: $(KIT)/fuzz/pso_walk_fuzz.cpp $(KIT)/graphics/neutral/sk_pso_stream.h | $(OUT)
	$(CXX) -std=c++17 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g -O1 -I$(KIT)/graphics/neutral -o $@ $(KIT)/fuzz/pso_walk_fuzz.cpp

check: all
	@cp -f $(KIT)/dstorage/test/data/zlib_record0_xbch.z $(KIT)/dstorage/test/data/zlib_record0_xbch.bin $(OUT)/
	$(OUT)/xmem_host_test
	$(OUT)/system_host_test
	$(OUT)/xgameruntime_host_test
	cd $(OUT) && ./dstorage_host_test
	$(OUT)/graphics_host_test
	$(OUT)/arena_map_store_host
	@d=$$(mktemp -d); $(OUT)/dxil_race_host "$$d" 64 8; rc=$$?; rm -rf "$$d"; exit $$rc
	python3 $(KIT)/graphics/tools/test_dxil_cache.py
	python3 $(KIT)/graphics/tools/test_rect_gs.py
	$(OUT)/survey_host_test
	$(OUT)/gameinput_host_test

clean:
	rm -rf $(OUT)
