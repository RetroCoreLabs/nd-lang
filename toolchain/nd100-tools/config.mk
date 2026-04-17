# config.mk - Shared toolchain configuration for nd100-tools
#
# All variables use ?= so they can be overridden from the environment
# or on the make command line.

# Install prefix (override with PREFIX=/opt/nd100 etc.)
PREFIX ?= /usr/local

# Repository root (auto-detected)
REPO_ROOT ?= $(dir $(lastword $(MAKEFILE_LIST)))

# --- External ND-100 cross-compilation toolchain ---

# Toolchain mode: "installed" uses /usr/local/ (stable, from make install)
#                 "source"    uses repo build trees (latest, for testing)
#
# Usage:
#   make                             # default: installed toolchain
#   make ND100_TOOLCHAIN=source      # use source-built tools
#   export ND100_TOOLCHAIN=source    # source for whole session
ND100_TOOLCHAIN ?= installed

ifeq ($(ND100_TOOLCHAIN),source)
  # PCC compiler (from ~/repos/nd100-pcc build tree)
  ND100_CPP ?= $(HOME)/repos/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp
  ND100_CC  ?= $(HOME)/repos/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom
  # Assembler (from ~/repos/norsk_data/nd100-as build tree)
  ND100_AS  ?= $(HOME)/repos/norsk_data/nd100-as/nd100-as
  # Linker (from ~/repos/nd100-tools/nd100-ld build tree)
  ND100_LD  ?= $(REPO_ROOT)/nd100-ld/nd100-ld
else
  # Installed toolchain (from make install)
  ND100_CPP ?= /usr/local/libexec/nd100-nd-bsd-cpp
  ND100_CC  ?= /usr/local/libexec/nd100-nd-bsd-ccom
  ND100_AS  ?= /usr/local/bin/nd100-as
  ND100_LD  ?= /usr/local/bin/nd100-ld
endif

# ND-100 emulator
ND100_EMU ?= $(HOME)/repos/nd100x/build/bin/nd100x

# --- Tools (always from this repository) ---

# a.out16 object file inspector (built from nd100-dump/)
ND100_DUMP ?= $(REPO_ROOT)/nd100-dump/nd100-dump

# ND-100 disassembler (built from nd100-dis/)
ND100_DIS ?= $(REPO_ROOT)/nd100-dis/nd100-dis

# --- Host compiler (for building host-side tools) ---

HOST_CC     ?= gcc
HOST_CFLAGS ?= -Wall -Wextra -Wno-unused-parameter -O2 -g
