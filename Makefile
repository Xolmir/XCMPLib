# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Xolmir

# Makefile
#   Build the XCMPLib shared library and CLI and run the test suites.
#
# Maintained by: Xolmir (İsmail Efe Telli) <xolmir@proton.me>

CC ?= gcc
CXX ?= g++
CFLAGS ?= -O3 -std=c11 -Wall -Wextra
CXXFLAGS ?= -O3 -std=c++17 -Wall -Wextra
# Elle yazılmış intrinsic'ler dışında otomatik döngü ve SLP vektörleştirme yok.
NOVEC := -fno-tree-vectorize -fno-tree-slp-vectorize
ifeq ($(PORTABLE),1)
NOVEC += -DCOMPACT_PORTABLE
endif
CORE := $(patsubst %.c,%.o,$(wildcard src/*.c))
OBJ := $(CORE) src/stream.o src/stream_cli.o src/compact.o src/image_cli.o src/image_formats.o src/pixels.o src/xpxl.o
PREFIX ?= /usr/local
LIBDIR ?= $(PREFIX)/lib
all: xcmp libxcmplib.so libxcmplib.a
compact: xcmp
	ln -sf xcmp $@
libfilters.so: libxcmplib.so
	ln -sf libxcmplib.so $@
src/pixels.o src/xpxl.o: src/parallel.hpp
src/pixels.o: include/xcmplib.h src/r16_tables.hpp src/r16_bands.hpp
src/compact.o src/image_cli.o: src/cli_io.hpp src/a16.hpp include/xcmplib.h
src/image_cli.o src/image_formats.o: src/image_formats.hpp
src/image_formats.o: third_party/qoi/qoi.h
PKG_CONFIG ?= pkg-config
define optional_codec
ifneq ($(shell $(PKG_CONFIG) --exists '$(2)' 2>/dev/null && echo yes),)
FORMAT_FLAGS += -DHAVE_$(1) $(shell $(PKG_CONFIG) --cflags '$(2)')
FORMAT_LIBS += $(shell $(PKG_CONFIG) --libs '$(2)')
endif
endef
ifeq ($(MINIMAL),)
$(eval $(call optional_codec,JPEG,libturbojpeg >= 2))
$(eval $(call optional_codec,WEBP,libwebp >= 1))
$(eval $(call optional_codec,TIFF,libtiff-4))
$(eval $(call optional_codec,JXL,libjxl >= 0.7))
endif
src/image_formats.o: override CXXFLAGS += $(FORMAT_FLAGS)
xcmp: $(OBJ)
	$(CXX) -pthread $(LDFLAGS) $^ $(FORMAT_LIBS) -lpng -lz -o $@
src/core.o: src/compact.cpp src/manual.h src/a16.hpp
	$(CXX) -pthread $(CXXFLAGS) $(NOVEC) -DXCMP_LIBRARY -fPIC -c $< -o $@
src/stream.o src/stream_cli.o: include/xcmplib.h
src/xpxl.o: include/xcmplib.h src/a16.hpp
LIBOBJ := src/stream.o src/xpxl.o src/pixels.o src/core.o $(CORE)
libxcmplib.a: $(LIBOBJ)
	$(AR) rcs $@ $^
libxcmplib.so: $(LIBOBJ)
	$(CXX) -pthread -shared $(LDFLAGS) $^ -lz -o $@
src/%.o: src/%.c src/manual.h
	$(CC) $(CFLAGS) $(NOVEC) -fPIC -c $< -o $@
src/%.o: src/%.cpp src/manual.h
	$(CXX) -pthread $(CXXFLAGS) $(NOVEC) -fPIC -c $< -o $@
check-native: all
	$(CC) $(CFLAGS) -Iinclude -c tests/api.c -o src/test_api.o
	$(CXX) $(LDFLAGS) src/test_api.o -L. -lxcmplib -o tests/api
	LD_LIBRARY_PATH=. ./tests/api
	$(CC) $(CFLAGS) -Iinclude -c tests/stream.c -o src/test_stream.o
	$(CXX) $(LDFLAGS) src/test_stream.o -L. -lxcmplib -o tests/stream
	LD_LIBRARY_PATH=. ./tests/stream
check: export PYTHONDONTWRITEBYTECODE := 1
check: check-native
	@$(BENCH_ENV) $(PYTHON) benchmarks/graphics.py --native
	$(CXX) $(CXXFLAGS) -Iinclude tests/cpp_api.cpp libxcmplib.a -pthread -lz -o tests/cpp_api
	./tests/cpp_api
	XCMPLIB_LIBRARY="$(CURDIR)/libxcmplib.so" python3 bindings/python/test_codec.py
	python3 tests/formats.py
	python3 tests/simd.py
	python3 tests/image.py
	python3 tests/native.py
	PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$(CURDIR)/libxcmplib.so" python3 tests/wide.py
	PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$(CURDIR)/libxcmplib.so" python3 tests/animation.py
	python3 tests/stream.py
	python3 tests/cpi.py
	python3 tests/xpxl_simd.py
# Use a separate build so instrumented objects cannot enter a release.
SAN_FLAGS := -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all
check-sanitize:
	@set -eu; dir=$$(mktemp -d); trap 'rm -rf -- "$$dir"' EXIT; \
	mkdir "$$dir/src" "$$dir/tests"; \
	cp Makefile "$$dir"; cp -R third_party include "$$dir"; \
	cp src/*.c src/*.cpp src/*.h src/*.hpp "$$dir/src"; \
	cp tests/api.c tests/stream.c tests/formats.py "$$dir/tests"; \
	$(MAKE) -C "$$dir" CC=clang CXX=clang++ \
	    CFLAGS="-std=c11 $(SAN_FLAGS)" CXXFLAGS="-std=c++17 $(SAN_FLAGS)" \
	    LDFLAGS="-fsanitize=address,undefined" check-native; \
	python3 "$$dir/tests/formats.py"
clean:
	rm -f src/*.o compact libfilters.so xcmp libxcmplib.so libxcmplib.a tests/api tests/stream tests/cpp_api
install: all
	install -Dm755 xcmp "$(DESTDIR)$(PREFIX)/bin/xcmp"
	install -Dm644 include/xcmplib.h "$(DESTDIR)$(PREFIX)/include/xcmplib.h"
	install -Dm644 include/xcmplib.hpp "$(DESTDIR)$(PREFIX)/include/xcmplib.hpp"
	install -Dm644 libxcmplib.a "$(DESTDIR)$(LIBDIR)/libxcmplib.a"
	install -Dm755 libxcmplib.so "$(DESTDIR)$(LIBDIR)/libxcmplib.so"
	install -d "$(DESTDIR)$(LIBDIR)/pkgconfig"
	sed -e 's|@CXX_RUNTIME@|stdc++|g' -e 's|@PREFIX@|$(PREFIX)|g' -e 's|@LIBDIR@|$(LIBDIR)|g' xcmplib.pc.in > "$(DESTDIR)$(LIBDIR)/pkgconfig/xcmplib.pc"
uninstall:
	rm -f "$(DESTDIR)$(PREFIX)/include/xcmplib.hpp"
	rm -f "$(DESTDIR)$(PREFIX)/bin/xcmp" "$(DESTDIR)$(PREFIX)/include/xcmplib.h" \
	      "$(DESTDIR)$(LIBDIR)"/libxcmplib.so "$(DESTDIR)$(LIBDIR)"/libxcmplib.a \
	      "$(DESTDIR)$(LIBDIR)/pkgconfig/xcmplib.pc"
.PHONY: install uninstall all check check-native check-sanitize clean

PYTHON ?= python3
BENCH_ENV = PYTHONPATH=bindings/python XCMPLIB_LIBRARY="$(CURDIR)/libxcmplib.so"
SUITES := benchmark-real benchmark-synthetic benchmark-threads benchmark-metadata benchmark-full
.PHONY: benchmark benchmark-analysis $(SUITES)
benchmark: libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/run.py $(BENCH_ARGS)
$(SUITES): libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/run.py $(@:benchmark-%=%) $(BENCH_ARGS)
benchmark-analysis: libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/analyze.py

.PHONY: benchmark-100
benchmark-100: libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/collection.py $(BENCH_ARGS)

.PHONY: benchmark-originals
benchmark-originals: libxcmplib.so
	@$(PYTHON) benchmarks/fetch_originals.py
	@$(BENCH_ENV) $(PYTHON) benchmarks/collection.py --originals results/cma100 --output results/originals.json $(BENCH_ARGS)

.PHONY: benchmark-webp
benchmark-webp: libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/webp_gallery.py

.PHONY: benchmark-graphics
benchmark-graphics: libxcmplib.so
	@$(BENCH_ENV) $(PYTHON) benchmarks/graphics.py --google

.PHONY: demo
demo:
	cd demo && npm ci --no-audit --no-fund --ignore-scripts && node build.js
	$(MAKE) -C bindings/wasm all
	mkdir -p build/site/dist
	cp demo/index.html demo/style.css demo/demo.mjs demo/worker.mjs bindings/wasm/index.mjs benchmarks/corpus/coffee.png build/site/
	cp bindings/wasm/dist/codec.mjs bindings/wasm/dist/codec.wasm build/site/dist/
