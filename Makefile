# HotCores
#
#   make                      build for this system (RenkuOS), or only the tests (Linux)
#   make ARCH=x86_64          cross-build on Linux; also ARCH=x86 (32-bit) and ARCH=arm64
#   make package [ARCH=...]   build the .hpkg
#   make packages             all three packages, cross-built
#   make test                 build and run the unit tests on this system
#   make clean
#
# Cross-building needs a folder with the RenkuOS headers, libraries, and host tools.
# RENKU_SDK names it, and <arch>/sdk.mk in it sets the compiler and flags.

APP := HotCores
PKG := hotcores
VERSION := 0.2.0
REVISION := 1
# Deskbar loads the application as an add-on for its Deskbar item, which
# needs the _APP_ soname.
LIBS := -Xlinker -soname=_APP_ -lbe -ltracker

HOST := $(shell uname)
HOSTCXX := $(CXX)
RENKU_SDK ?= /var/tmp/renkuos-build/app-sdk

ifneq ($(ARCH),)
include $(RENKU_SDK)/$(ARCH)/sdk.mk
export PATH := $(SDK_TOOLS):$(PATH)
else ifeq ($(HOST),Haiku)
# "setarch x86 make" selects the 32-bit compiler on the hybrid.
MACHINE := $(shell $(CXX) -dumpmachine)
ARCH := $(patsubst i%86,x86,$(patsubst aarch64,arm64,$(firstword $(subst -, ,$(MACHINE)))))
NATIVE := 1
endif
STRIP ?= strip

BUILD := build/$(or $(ARCH),none)
CXXFLAGS ?= -O2 -g
FLAGS := -std=c++17 -Wall -Wextra -Wno-multichar -Wno-deprecated-copy -Isrc/core -MMD -MP \
	-DAPP_VERSION='"$(VERSION)"'

VERSION_PARTS := $(subst ., ,$(VERSION))
RDEF_FLAGS := -DVERSION_MAJOR=$(word 1,$(VERSION_PARTS)) \
	-DVERSION_MIDDLE=$(word 2,$(VERSION_PARTS)) \
	-DVERSION_MINOR=$(word 3,$(VERSION_PARTS))

OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(wildcard src/core/*.cpp src/app/*.cpp))
BINARY := $(BUILD)/$(APP)
RSRC := $(BUILD)/$(APP).rsrc
TESTS := build/host/unit-tests

ifneq ($(ARCH),)
all: $(BINARY)
else
all: $(TESTS)
endif

$(BUILD)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) $(SDK_CXXFLAGS) $(CXXFLAGS) -c -o $@ $<

$(RSRC): src/app/HotCores.rdef src/app/Icon.rdef Makefile
	@mkdir -p $(@D)
	$(CXX) -E -P -x c $(RDEF_FLAGS) -o $(BUILD)/$(APP).rdef $<
	rc -o $@ $(BUILD)/$(APP).rdef

# Writes the resources into the binary and copies them to its attributes. The host has
# no mimeset for other architectures, so a cross-build uses resattr and addattr.
ifeq ($(NATIVE),1)
finish = xres -o $(1) $(RSRC) && mimeset -f $(1)
else
finish = xres -o $(1) $(RSRC) && resattr -O -o $(1) $(RSRC) \
	&& addattr -t mime BEOS:TYPE application/x-vnd.Be-elfexecutable $(1)
endif

$(BINARY): $(OBJECTS) $(RSRC)
	$(CXX) $(SDK_LDFLAGS) $(LDFLAGS) -o $@ $(OBJECTS) $(LIBS)
	$(call finish,$@)

# The 32-bit package is for the x86_gcc2 hybrid, where modern packages end in _x86.
PKG_ARCH := $(if $(filter x86,$(ARCH)),x86_gcc2,$(ARCH))
SUFFIX := $(if $(filter x86,$(ARCH)),_x86,)
STAGE := $(BUILD)/package
HPKG := $(BUILD)/$(PKG)$(SUFFIX)-$(VERSION)-$(REVISION)-$(PKG_ARCH).hpkg

ifneq ($(ARCH),)
package: $(BINARY)
	rm -rf $(STAGE) $(BUILD)/*.hpkg
	mkdir -p $(STAGE)/apps $(STAGE)/data/deskbar/menu/Applications
	cp $(BINARY) $(STAGE)/apps/$(APP)
	$(STRIP) --strip-debug $(STAGE)/apps/$(APP)
	$(call finish,$(STAGE)/apps/$(APP))
	ln -s ../../../../apps/$(APP) $(STAGE)/data/deskbar/menu/Applications/$(APP)
	sed -e 's/@VERSION@/$(VERSION)-$(REVISION)/' -e 's/@PROVIDES@/$(VERSION)/' \
		-e 's/@ARCH@/$(PKG_ARCH)/' -e 's/@SUFFIX@/$(SUFFIX)/' \
		packaging/PackageInfo.in > $(STAGE)/.PackageInfo
	package create -C $(STAGE) $(HPKG)
else
package:
	@echo "Set ARCH to x86_64, x86, or arm64." >&2; false
endif

packages:
	+$(MAKE) ARCH=x86_64 package
	+$(MAKE) ARCH=x86 package
	+$(MAKE) ARCH=arm64 package

$(TESTS): $(wildcard src/core/* tests/*.cpp)
	@mkdir -p $(@D)
	$(HOSTCXX) -std=c++17 -Wall -Wextra -g -Isrc/core -o $@ \
		$(wildcard src/core/*.cpp tests/*.cpp)

test: $(TESTS)
	$(TESTS)

clean:
	rm -rf build

.PHONY: all package packages test clean

-include $(OBJECTS:.o=.d)
