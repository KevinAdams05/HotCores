# HotCores
#
#   make            build the application (RenkuOS or Haiku)
#   make test       build and run the unit tests (also on Linux)
#   make package    build the .hpkg
#   make clean

VERSION := 0.1.0
UNAME := $(shell uname)
BUILD := build/$(UNAME)-$(shell $(CXX) -dumpmachine)

CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=c++17 -Wall -Wextra -Wno-multichar -Isrc/core -MMD -MP

CORE_OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(wildcard src/core/*.cpp))
APP_OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(wildcard src/app/*.cpp))
TEST_OBJECTS := $(BUILD)/tests/UnitTests.o
APP := $(BUILD)/HotCores
TESTS := $(BUILD)/unit-tests

ifeq ($(UNAME),Haiku)
all: $(APP)
else
all: $(TESTS)
endif

# Deskbar loads the application as an add-on for its Deskbar item, which
# needs the _APP_ soname.
$(APP): $(CORE_OBJECTS) $(APP_OBJECTS) $(BUILD)/HotCores.rsrc
	$(CXX) -o $@ $(CORE_OBJECTS) $(APP_OBJECTS) -Xlinker -soname=_APP_ \
		-lbe -ltracker
	xres -o $@ $(BUILD)/HotCores.rsrc
	mimeset -f $@

$(BUILD)/HotCores.rsrc: src/app/HotCores.rdef src/app/Icon.rdef
	@mkdir -p $(dir $@)
	rc -I src/app -o $@ $<

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(TESTS): $(CORE_OBJECTS) $(TEST_OBJECTS)
	$(CXX) -o $@ $^

test: $(TESTS)
	$(TESTS)

# On the 32-bit hybrid, "setarch x86 make package" builds hotcores_x86.
ifneq ($(findstring x86_64,$(BUILD)),)
ARCH := x86_64
SUFFIX :=
else
ARCH := x86_gcc2
SUFFIX := _x86
endif
STAGE := $(BUILD)/package
HPKG := $(BUILD)/hotcores$(SUFFIX)-$(VERSION)-1-$(ARCH).hpkg

package: $(APP)
	rm -rf $(STAGE) $(HPKG)
	mkdir -p $(STAGE)/apps $(STAGE)/data/deskbar/menu/Applications
	cp $(APP) $(STAGE)/apps/HotCores
	strip --strip-debug $(STAGE)/apps/HotCores
	xres -o $(STAGE)/apps/HotCores $(BUILD)/HotCores.rsrc
	mimeset -f $(STAGE)/apps/HotCores
	ln -s ../../../../apps/HotCores \
		$(STAGE)/data/deskbar/menu/Applications/HotCores
	sed -e 's/@VERSION@/$(VERSION)/' -e 's/@ARCH@/$(ARCH)/' \
		-e 's/@SUFFIX@/$(SUFFIX)/' packaging/PackageInfo.in \
		> $(STAGE)/.PackageInfo
	package create -C $(STAGE) $(HPKG)
	package list $(HPKG)

clean:
	rm -rf build

.PHONY: all test package clean

-include $(CORE_OBJECTS:.o=.d) $(APP_OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d)
