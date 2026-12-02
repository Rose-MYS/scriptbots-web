CXX ?= g++
ifeq ($(origin CC), default)
CC = gcc
endif
CXXFLAGS ?= -O2
CFLAGS ?= -O2
FPFLAGS = -fno-fast-math -ffp-contract=off
CORE = World.cpp Agent.cpp DWRAONBrain.cpp AssemblyBrain.cpp MLPBrain.cpp vmath.cpp rng.cpp dmath.cpp
KERNELS = $(wildcard musl/*.c)
TARGET = $(shell $(CXX) -dumpmachine)
OBJ = build/$(TARGET)-
OBJECTS = $(CORE:%.cpp=$(OBJ)%.o) $(KERNELS:musl/%.c=$(OBJ)musl-%.o) $(OBJ)headless-main.o
EXE = build/headless$(if $(findstring mingw,$(TARGET)),.exe)

.PHONY: headless test
headless: $(EXE)

$(EXE): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(FPFLAGS) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

$(OBJ)%.o: %.cpp $(wildcard *.h) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FPFLAGS) -std=c++17 -I. -c $< -o $@

$(OBJ)musl-%.o: musl/%.c musl/libm.h Makefile | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(FPFLAGS) -std=c99 -c $< -o $@

$(OBJ)headless-main.o: tests/headless.cpp $(wildcard *.h) Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FPFLAGS) -std=c++17 -I. -c $< -o $@

build:
	mkdir build

test: headless
	bash tests/regress.sh "$(EXE)"

EMCC ?= emcc
EMXX ?= em++
WEB_OBJECTS = $(KERNELS:musl/%.c=build/wasm-musl-%.o)
.PHONY: web web-test
web: web/scriptbots.js web/scriptbots.wasm

build/wasm-musl-%.o: musl/%.c musl/libm.h Makefile | build
	$(EMCC) $(CPPFLAGS) $(CFLAGS) $(FPFLAGS) -std=c99 -c $< -o $@

web/scriptbots.js web/scriptbots.wasm &: $(CORE) WebView.cpp web_main.cpp $(wildcard *.h) $(WEB_OBJECTS) Makefile
	$(EMXX) $(CXXFLAGS) $(FPFLAGS) -std=c++17 $(CORE) WebView.cpp web_main.cpp $(WEB_OBJECTS) \
	    --no-entry -sMODULARIZE -sEXPORT_NAME=createScriptBots -sENVIRONMENT=web,node \
	    -sALLOW_MEMORY_GROWTH -sEXPORTED_RUNTIME_METHODS=UTF8ToString -o web/scriptbots.js

web-test: web headless
	node tests/web-test.cjs "$(EXE)"
