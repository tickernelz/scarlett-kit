CC := x86_64-w64-mingw32-gcc
OBJDUMP := x86_64-w64-mingw32-objdump
CFLAGS := -O2 -Wall -Wextra -std=gnu11
ZLIB_FLAGS := -O2 -w -DZ_SOLO
LDFLAGS := -shared -static-libgcc -Wl,--kill-at -Wl,--enable-stdcall-fixup -Wl,--no-insert-timestamp
OUT := out
TARGET := $(OUT)/XCRDAPI.dll
ZLIB_SRC := adler32 crc32 inffast inflate inftrees zutil
ZLIB_OBJ := $(addprefix $(OUT)/z_,$(addsuffix .o,$(ZLIB_SRC)))

.PHONY: all clean verify test reproducible
all: $(TARGET)

reproducible: $(TARGET)
	@cp -f $(TARGET) $(OUT)/XCRDAPI.first.dll
	@rm -f $(TARGET) $(OUT)/XCRDAPI.o
	@$(MAKE) --no-print-directory $(TARGET)
	@sha256sum $(OUT)/XCRDAPI.first.dll $(TARGET)
	@cmp $(OUT)/XCRDAPI.first.dll $(TARGET) && echo "reproducible: identical" || { echo "reproducible: DIFFERENT"; exit 1; }
	@rm -f $(OUT)/XCRDAPI.first.dll

$(OUT):
	mkdir -p $(OUT)

$(OUT)/XCRDAPI.o: XCRDAPI.c xcrdapi_queue.inc xcrdapi_factory.inc storage_dstorage_types.h storage_dstorage_errors.h zlib/zlib.h zlib/zconf.h | $(OUT)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/z_%.o: zlib/%.c zlib/zlib.h zlib/zconf.h zlib/zutil.h | $(OUT)
	$(CC) $(ZLIB_FLAGS) -c $< -o $@

$(TARGET): $(OUT)/XCRDAPI.o $(ZLIB_OBJ) XCRDAPI.def | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $(OUT)/XCRDAPI.o $(ZLIB_OBJ) XCRDAPI.def -lole32

verify: $(TARGET)
	$(OBJDUMP) -p $(TARGET) | awk '/^\[Ordinal\/Name Pointer\] Table/{f=1; next} f && /^[[:space:]]*\[ *[0-9]+\] /{print "  export " $$NF; next} f && /^[^[:space:]]/{f=0}'

test: $(TARGET)
	$(MAKE) -C test run

clean:
	rm -rf $(OUT)
