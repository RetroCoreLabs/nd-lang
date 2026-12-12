# Makefile - the front door to the nd-lang build. Every target runs CMake; this file holds
# no build rules of its own. CMake is set up (configured) once per build folder, the first
# time a target needs it; after that only the build step runs (CMake runs its own set-up
# again when a CMakeLists.txt changes). `make help` lists the targets and the options.
#
# Works with GNU make on Linux, macOS (make and cmake from Homebrew or Xcode) and Windows
# (the make of w64devkit or MSYS2 MINGW64, with MinGW gcc; build.bat does the same without
# make). The model is the root Makefile of the sibling repository sintranx.
#
# Options (on the command line, e.g. `make test BUILD_TYPE=Release JOBS=4`):
#   BUILD_DIR   build folder                        (default build; release: build-release)
#   BUILD_TYPE  Debug, Release, RelWithDebInfo ...  (default Debug)
#   GENERATOR   CMake generator                     (default Ninja when ninja is found,
#                                                    else Unix Makefiles / MinGW Makefiles)
#   JOBS        parallel build jobs                 (default: number of processors)
#   PREFIX      install folder for `make install`   (default /usr/local)
#   CC          C compiler, given to CMake as CMAKE_C_COMPILER (only when set by you)
#   STATIC      1 = link the programs statically    (-static; meant for MinGW on Windows,
#                                                    so a .exe runs with no DLL beside it)
#   CMAKE_ARGS  more arguments for the CMake set-up, passed as they are
#   UNIT_VMEM   memory cap in KiB for `make test-unit` (ulimit -v; default 8000000;
#               0 = no cap). Only where the shell has ulimit -v (Linux; not macOS/Windows).

# --- the host ------------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
HOST_OS := windows
else
HOST_OS := $(shell uname -s 2>/dev/null)
endif

# Under WSL the Windows folders in PATH (/mnt/...) are left out: CMake searches PATH, and
# each lookup there goes through WSL's slow Windows file access (sintranx measured 9 s
# set-up without them, cut off at 280 s with them). Nothing in this build comes from them.
ifneq ($(findstring icrosoft,$(shell cat /proc/version 2>/dev/null)),)
export PATH := $(shell printf '%s' "$$PATH" | tr ':' '\n' | grep -v '^/mnt/' | paste -sd: -)
endif

# Full paths, found by the shell: make stops at the first PATH entry with that name even
# when it is a folder (emsdk puts a folder "cmake" early in PATH); the shell's lookup skips
# folders.
CMAKE ?= $(shell command -v cmake)
CTEST ?= $(shell command -v ctest)
ifeq ($(CMAKE),)
$(error cmake not found on PATH - install CMake 3.16 or newer)
endif
NINJA := $(shell command -v ninja)

ifeq ($(HOST_OS),windows)
DEFAULT_GENERATOR := MinGW Makefiles
else
DEFAULT_GENERATOR := Unix Makefiles
endif
ifneq ($(NINJA),)
DEFAULT_GENERATOR := Ninja
endif
GENERATOR ?= $(DEFAULT_GENERATOR)

ifeq ($(HOST_OS),Darwin)
JOBS ?= $(shell sysctl -n hw.ncpu 2>/dev/null || echo 4)
else
JOBS ?= $(shell nproc 2>/dev/null || echo 4)
endif

BUILD_TYPE ?= Debug
BUILD_DIR  ?= build
PREFIX     ?= /usr/local
STATIC     ?=
CMAKE_ARGS ?=
UNIT_VMEM  ?= 8000000

# CC goes to CMake only when it was set by you (make's own default "cc" is not passed).
ifneq ($(filter environment command line,$(origin CC)),)
CC_ARG := -DCMAKE_C_COMPILER=$(CC)
endif
ifeq ($(STATIC),1)
STATIC_ARG := -DCMAKE_EXE_LINKER_FLAGS=-static
endif

CONFIGURE_ARGS = -S . -B $(BUILD_DIR) -G "$(GENERATOR)" -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
                 -DCMAKE_INSTALL_PREFIX=$(PREFIX) $(CC_ARG) $(STATIC_ARG) $(CMAKE_ARGS)

# ctest with standard input from /dev/null: an old nd500-as waits on standard input and the
# test domains_nd500 hangs without it (docs/setup-new-machine.md).
CTEST_FLAGS := --output-on-failure

# The unit test groups: programs that need nothing outside the repository.
UNIT_TESTS := unit|npl_unit|mac_unit|mac_brf|ndlink_unit|brf_unit|tools_unit|npl_lsp|planc_run_tests|sintran_browser

.PHONY: all debug release build configure reconfigure test test-unit install clean distclean \
        submodules help

all: build ## Build everything in BUILD_DIR as BUILD_TYPE (the default target)

debug: ## Debug build in BUILD_DIR (default build)
	@$(MAKE) --no-print-directory build BUILD_TYPE=Debug

release: ## Release build in build-release (BUILD_DIR= to choose another folder)
	@$(MAKE) --no-print-directory build BUILD_TYPE=Release \
		BUILD_DIR=$(if $(filter command line,$(origin BUILD_DIR)),$(BUILD_DIR),build-release)

# The set-up, only when the build folder has none yet.
$(BUILD_DIR)/CMakeCache.txt:
	$(CMAKE) $(CONFIGURE_ARGS)

configure: $(BUILD_DIR)/CMakeCache.txt ## Run the CMake set-up if BUILD_DIR has none; set it up again when BUILD_TYPE differs

# A build folder set up for another BUILD_TYPE is set up again for the one asked for:
# `cmake --build` alone would keep the old one without a word.
build: configure
	@cached=$$(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$(BUILD_DIR)/CMakeCache.txt"); \
	if [ "$$cached" != "$(BUILD_TYPE)" ]; then \
		echo "$(BUILD_DIR) was set up as '$$cached', now $(BUILD_TYPE): setting it up again"; \
		$(CMAKE) $(CONFIGURE_ARGS) || exit 1; \
	fi
	$(CMAKE) --build $(BUILD_DIR) -j $(JOBS)

reconfigure: ## Throw away BUILD_DIR's CMake set-up and run it again (built files are kept)
	rm -f $(BUILD_DIR)/CMakeCache.txt
	$(CMAKE) $(CONFIGURE_ARGS)

test: build ## Every ctest entry; tests needing emulators or ND files say Skipped / NOT RUN
	$(CTEST) --test-dir $(BUILD_DIR) $(CTEST_FLAGS) </dev/null

test-unit: build ## Only the unit test programs (need nothing outside the repository)
	@if [ "$(UNIT_VMEM)" != "0" ] && (ulimit -v $(UNIT_VMEM)) 2>/dev/null; then \
		echo "ulimit -v $(UNIT_VMEM)"; ulimit -v $(UNIT_VMEM); fi; \
	$(CTEST) --test-dir $(BUILD_DIR) $(CTEST_FLAGS) -R '^($(UNIT_TESTS))' </dev/null

install: build ## Install the programs and the PLANC runtime under PREFIX (default /usr/local)
	$(CMAKE) --install $(BUILD_DIR) --prefix $(PREFIX)

clean: ## Remove what was built in BUILD_DIR, keep its CMake set-up
	@if [ -f $(BUILD_DIR)/CMakeCache.txt ]; then $(CMAKE) --build $(BUILD_DIR) --target clean; fi

distclean: ## Remove BUILD_DIR and build-release completely
	rm -rf $(BUILD_DIR) build-release

submodules: ## Fetch the submodules the build needs (ndmonlib with cJSON)
	git submodule update --init --recursive external/ndmonlib

help: ## This list
	@echo "nd-lang - make targets (each one runs CMake; the set-up runs by itself the first time):"
	@grep -E '^[a-z-]+:.*## ' $(firstword $(MAKEFILE_LIST)) | \
		awk 'BEGIN {FS = ":.*## "} {printf "  %-12s %s\n", $$1, $$2}'
	@echo ""
	@echo "Options (now):"
	@echo "  BUILD_DIR=$(BUILD_DIR)  BUILD_TYPE=$(BUILD_TYPE)  GENERATOR=$(GENERATOR)  JOBS=$(JOBS)"
	@echo "  PREFIX=$(PREFIX)  CC=$(CC)  STATIC=$(STATIC)  UNIT_VMEM=$(UNIT_VMEM)  CMAKE_ARGS=$(CMAKE_ARGS)"
	@echo "Examples:"
	@echo "  make                         Debug build in build/"
	@echo "  make release                 Release build in build-release/"
	@echo "  make test BUILD_DIR=/tmp/b   build and run every test in another folder"
	@echo "  make install PREFIX=~/nd     Install the programs under ~/nd/bin"
	@echo "  make STATIC=1 release        Windows: .exe files that need no MinGW DLL"
