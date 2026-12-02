CC := x86_64-w64-mingw32-gcc
CFLAGS := -O2 -Wall -Wextra -std=gnu11
WINE ?= wine
WINEFLAGS ?= WINEDEBUG=-all WINEDLLOVERRIDES=winedbg.exe=d
UP := ..
TARGET := $(UP)/out/XCRDAPI.dll
TEST := out/factory_test.exe
PROBE := out/probe.exe
PROBE2 := out/probe2.exe
PROBE3 := out/probe3.exe
PROBE3_MODES := event mixed
PROBE_MODES := status close4 close40 tail submit

.PHONY: all run probe clean
all: $(TEST) $(PROBE) $(PROBE2) $(PROBE3)

out:
	mkdir -p out

out/factory_test.o: factory_test.c factory_test_helpers.inc ../storage_dstorage_types.h ../storage_dstorage_errors.h | out
	$(CC) $(CFLAGS) -I.. -c $< -o $@

$(TEST): out/factory_test.o | out
	$(CC) -static-libgcc -mconsole -o $@ $< -lole32

$(PROBE): probe.c ../storage_dstorage_types.h ../storage_dstorage_errors.h | out
	$(CC) $(CFLAGS) -I.. -static-libgcc -mconsole -o $@ $< -lole32

$(PROBE2): probe2.c ../storage_dstorage_types.h ../storage_dstorage_errors.h | out
	$(CC) $(CFLAGS) -I.. -static-libgcc -mconsole -o $@ $< -lole32

$(PROBE3): probe3.c ../storage_dstorage_types.h ../storage_dstorage_errors.h | out
	$(CC) $(CFLAGS) -I.. -static-libgcc -mconsole -o $@ $< -lole32

run: $(TEST) $(TARGET)
	mkdir -p out/bin
	cp -f $(TARGET) out/bin/XCRDAPI.dll
	cp -f $(TEST) out/bin/
	cp -f data/zlib_record0_xbch.z data/zlib_record0_xbch.bin out/bin/
	cd out/bin && rm -f kit_ds_pattern.bin kit_ds_appdata0.rpf kit_ds_pattern2.bin && $(WINEFLAGS) "$(WINE)" factory_test.exe
	$(MAKE) --no-print-directory probe

probe: $(PROBE) $(PROBE2) $(PROBE3) $(TARGET)
	mkdir -p out/probe
	cp -f $(TARGET) out/probe/XCRDAPI.dll
	cp -f $(PROBE) $(PROBE2) $(PROBE3) out/probe/
	cd out/probe && rm -f kit_probe_tail.bin && for m in $(PROBE_MODES); do echo "== probe $$m =="; $(WINEFLAGS) "$(WINE)" probe.exe $$m || exit 1; done
	cd out/probe && echo "== probe2 ==" && $(WINEFLAGS) "$(WINE)" probe2.exe
	cd out/probe && for m in $(PROBE3_MODES); do echo "== probe3 $$m =="; $(WINEFLAGS) "$(WINE)" probe3.exe $$m || exit 1; done

clean:
	rm -rf out
