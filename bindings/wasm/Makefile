# SPDX-License-Identifier: MIT
SRC := ../../src
OUT := dist
CFLAGS := -O3 -DCOMPACT_PORTABLE -DXCMP_LIBRARY -fwasm-exceptions --use-port=zlib
OBJ := $(patsubst $(SRC)/%.c,$(OUT)/%.o,$(wildcard $(SRC)/*.c)) \
       $(addprefix $(OUT)/,compact.o xpxl.o pixels.o)
.PHONY: all test clean
all: $(OUT)/codec.mjs $(OUT)/codec.wasm
$(OUT):
	mkdir -p $@
$(OUT)/%.o: $(SRC)/%.c | $(OUT)
	emcc -std=c11 $(CFLAGS) -MMD -c $< -o $@
$(OUT)/%.o: $(SRC)/%.cpp | $(OUT)
	em++ -std=c++17 $(CFLAGS) -MMD -c $< -o $@
$(OUT)/codec.mjs $(OUT)/codec.wasm &: $(OBJ)
	em++ $(CFLAGS) $^ -sMODULARIZE -sEXPORT_ES6 -sALLOW_MEMORY_GROWTH -sFILESYSTEM=0 \
	  -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU32 \
	  -sEXPORTED_FUNCTIONS=_malloc,_free,_xcmp_file,_xcmp_xpxl_bound,_xcmp_xpxl_encode,_xcmp_xpxl_info,_xcmp_xpxl_decode \
	  -o $(OUT)/codec.mjs
test: all
	$(if $(EMSDK_NODE),"$(EMSDK_NODE)",node) test.mjs
clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(OUT)/codec.mjs $(OUT)/codec.wasm
-include $(OBJ:.o=.d)
