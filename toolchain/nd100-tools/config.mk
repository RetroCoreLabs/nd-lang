# config.mk - Shared toolchain configuration for nd100-tools
#
# All variables use ?= so they can be overridden from the environment
# or on the make command line.

# Repository root (auto-detected)
REPO_ROOT ?= $(dir $(lastword $(MAKEFILE_LIST)))

# --- External ND-100 cross-compilation toolchain ---

# PCC mode: "installed" uses /usr/local/libexec (stable, from make install)
#           "source"    uses ~/repos/nd100-pcc build tree (latest, for testing)
#
# Usage:
#   make                           # default: installed PCC
#   make ND100_PCC_MODE=source     # use source-built PCC
#   export ND100_PCC_MODE=source   # use source for whole session
ND100_PCC_MODE ?= installed

ifeq ($(ND100_PCC_MODE),source)
  ND100_CPP ?= $(HOME)/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp
  ND100_CC  ?= $(HOME)/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom
else
  ND100_CPP ?= /usr/local/libexec/nd100-nd-bsd-cpp
  ND100_CC  ?= /usr/local/libexec/nd100-nd-bsd-ccom
endif

# ND-100 assembler
ND100_AS  ?= $(HOME)/repos/norsk_data/nd100-as/nd100-as

# ND-100 emulator
ND100_EMU ?= $(HOME)/repos/nd100x/build/bin/nd100x

# --- Tools built within this repository ---

# ND-100 linker (built from nd100-ld/)
ND100_LD  ?= $(REPO_ROOT)/nd100-ld/nd100-ld

# a.out16 object file inspector (built from nd100-dump/)
ND100_DUMP ?= $(REPO_ROOT)/nd100-dump/nd100-dump

# ND-100 disassembler (built from nd100-dis/)
ND100_DIS ?= $(REPO_ROOT)/nd100-dis/nd100-dis

# --- Host compiler (for building host-side tools) ---

HOST_CC     ?= gcc
HOST_CFLAGS ?= -Wall -Wextra -Wno-unused-parameter -O2 -g
