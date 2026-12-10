# GNU make Makefile for building sha256sum with i686 MinGW-w64.
#
# Produces a 32 bit sha256sum.exe that runs on Windows NT 4.0 and later, either
# cross compiled from Linux or built natively on Windows.
#
#     make                      Release build of sha256sum.exe
#     make BUILDTYPE=Debug      Debug build
#     make NO_BCRYPT=1          never use the OS's bcrypt.dll, always hash with
#                               the built-in SHA-256; goes to its own out dir
#     make test                 build and run the unit tests
#     make clean
#
# The file is named GNUmakefile so GNU make picks it over the NMAKE Makefile
# (the MSVC build) that sits next to it.

# Toolchain prefix. Use `make CROSS=` for a MinGW whose tools have no prefix.
CROSS     ?= i686-w64-mingw32-

CC        := $(CROSS)gcc
CXX       := $(CROSS)g++
RC        := $(CROSS)windres

# Build type: Release (default) or Debug
BUILDTYPE ?= Release

ifeq ($(filter $(BUILDTYPE),Release Debug),)
$(error BUILDTYPE must be Release or Debug, not '$(BUILDTYPE)')
endif

# Directories
SRC_DIR   := src
TEST_DIR  := tests
OUT_DIR   := out/mingw/$(BUILDTYPE)$(if $(NO_BCRYPT),-nobcrypt)
OBJ_DIR   := $(OUT_DIR)/obj
# The tests read their data files from the directory of the test executable
TEST_OUT  := $(OUT_DIR)/tests

# Targets
TARGET    := $(OUT_DIR)/sha256sum.exe
TEST_EXE  := $(TEST_OUT)/sha256sum_test.exe

# Sources. Everything except sha256sum.c (which has wmain) is shared with the tests.
MAIN_SRC  := $(SRC_DIR)/sha256sum.c
LIB_SRC   := $(filter-out $(MAIN_SRC),$(wildcard $(SRC_DIR)/*.c))
RC_SRC    := $(SRC_DIR)/sha256sum.rc
RC_DEPS   := $(SRC_DIR)/version.h $(SRC_DIR)/sha256.ico $(SRC_DIR)/sha256sum.manifest
TEST_SRC  := $(wildcard $(TEST_DIR)/*.cc) $(TEST_DIR)/gn/test_main.cc
TEST_DATA := $(wildcard $(TEST_DIR)/*.txt)

# Objects
MAIN_OBJ  := $(MAIN_SRC:%.c=$(OBJ_DIR)/%.o)
LIB_OBJ   := $(LIB_SRC:%.c=$(OBJ_DIR)/%.o)
RC_OBJ    := $(RC_SRC:%.rc=$(OBJ_DIR)/%.res.o)
TEST_OBJ  := $(TEST_SRC:%.cc=$(OBJ_DIR)/%.o)
TEST_COPY := $(TEST_DATA:$(TEST_DIR)/%=$(TEST_OUT)/%)

# Target Windows NT 4.0
DEFINES   := -DUNICODE -D_UNICODE -D_CONSOLE -DWINVER=0x0400 -D_WIN32_WINNT=0x0400 -D_WIN32_IE=0x0400

# bcrypt.dll is looked for at runtime unless NO_BCRYPT is set (see src/sha256_core.h)
ifneq ($(NO_BCRYPT),)
DEFINES   += -DSHA256_NO_BCRYPT
endif

ifeq ($(BUILDTYPE),Debug)
DEFINES   += -DDEBUG -D_DEBUG
OPTFLAGS  := -Og -g
else
DEFINES   += -DNDEBUG
OPTFLAGS  := -O2 -g0
LDFLAGS   += -s
endif

# -march=i686 keeps the binary runnable on any Pentium Pro class or newer CPU
ARCHFLAGS := -m32 -march=i686
CPPFLAGS  := $(DEFINES) -I$(SRC_DIR) -MMD -MP
CFLAGS    := -std=c99 -Wall $(OPTFLAGS) $(ARCHFLAGS)
# The tests assign wide string literals to LPWSTR and leave some locals unused,
# which MSVC accepts.
CXXFLAGS  := -std=gnu++17 -Wall -Wno-write-strings -Wno-unused-variable $(OPTFLAGS) $(ARCHFLAGS)
RCFLAGS   := $(DEFINES) -I$(SRC_DIR) --target=pe-i386

# -municode selects the wmain entry point; 4.00 is Windows NT 4.0
LDFLAGS   += $(ARCHFLAGS) -static -municode -Wl,--subsystem,console:4.00
LIBS      := -lshlwapi

# How to run the tests: directly on Windows, through Wine elsewhere
ifeq ($(OS),Windows_NT)
RUNNER    ?=
else
RUNNER    ?= wine
endif

# Build Commands #

.PHONY: all sha256sum tests test clean

all: $(TARGET)

sha256sum: $(TARGET)

$(TARGET): $(MAIN_OBJ) $(LIB_OBJ) $(RC_OBJ)
	@mkdir -p $(@D)
	$(CC) $^ -o $@ $(LDFLAGS) $(LIBS)

# Unit tests, built against the CppUnitTest.h stand-in in tests/gn
tests: $(TEST_EXE) $(TEST_COPY)

$(TEST_EXE): $(TEST_OBJ) $(LIB_OBJ)
	@mkdir -p $(@D)
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)

$(TEST_OUT)/%: $(TEST_DIR)/%
	@mkdir -p $(@D)
	cp -f $< $@

# The exit code of the test program is the number of failed tests
test: tests
	$(RUNNER) $(TEST_EXE)

# Compilation Rules #

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/$(TEST_DIR)/%.o: $(TEST_DIR)/%.cc
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) -I$(TEST_DIR)/gn $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/%.res.o: %.rc $(RC_DEPS)
	@mkdir -p $(@D)
	$(RC) $(RCFLAGS) -i $< -o $@

clean:
	rm -rf out/mingw

# Generated header dependencies
-include $(MAIN_OBJ:.o=.d) $(LIB_OBJ:.o=.d) $(TEST_OBJ:.o=.d)
