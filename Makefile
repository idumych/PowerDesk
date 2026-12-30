# PowerDesk: Renku OS's Deskbar with its own look. Builds on Renku OS with
# gcc, make and haiku_devel installed, or on Linux for arm64 with
# `make HAIKU_CROSS=1` after sourcing the cross toolchain's env.sh
# (packaging/build-hpkg-arm64.sh), or for VitruvianOS 0.7 with vos-dev
# (pkg-config vos) or tools/vos-sdk's env.sh (packaging/build-deb.sh).

APP := PowerDesk
TRACKER_HEADERS := headers/tracker
RDEFS := src/Deskbar.rdef src/icons.rdef
LIBS := -lbe -llocalestub -ltracker -lshared
ifdef HAIKU_CROSS
DEV := $(HAIKU_ARM64_SYSROOT)/develop/headers/private
override CXXFLAGS += $(HAIKU_CROSS_CFLAGS)
override LDFLAGS += $(HAIKU_CROSS_LDFLAGS)
MIMESET := true
else ifeq ($(shell uname -s),Haiku)
DEV := /boot/system/develop/headers/private
MIMESET := mimeset -f
else ifeq ($(shell pkg-config --exists vos 2>/dev/null && echo yes),yes)
# VitruvianOS: its own Deskbar changes (APP_VOS), Tracker headers and logo.
VOS_PRIVATE ?= /system/develop/headers/private
DEV := $(VOS_PRIVATE)
TRACKER_HEADERS := headers/vos-tracker
RDEFS += src/vos/logo.rdef
override CXXFLAGS += $(shell pkg-config --cflags vos) -fPIC -DAPP_VOS \
	-I$(DEV)/kernel -I$(DEV)/storage
LIBS += $(shell pkg-config --libs vos)
MIMESET := true
else ifneq ($(filter-out clean,$(or $(MAKECMDGOALS),all)),)
# (make clean works anywhere: build-hpkg.sh runs it before a cross build)
$(error Build on Renku OS, with HAIKU_CROSS=1, or for VitruvianOS (pkg-config vos))
endif

SRCS := $(wildcard src/*.cpp)
OBJS := $(SRCS:src/%.cpp=build/%.o)

override CXXFLAGS += -O2 -Wall -Wno-multichar \
	-DDB_ADDONS -D_INCLUDES_CLASS_DEVICE_MAP=1 -D_SUPPORTS_RESOURCES=1 \
	-D_SUPPORTS_FEATURE_SCRIPTING=1 -D_SHOW_CALENDAR_MENU_WINDOW=1 \
	-DMOUNT_MENU_IN_DESKBAR=1 \
	-I$(TRACKER_HEADERS) -I$(DEV) -I$(DEV)/app -I$(DEV)/interface \
	-I$(DEV)/locale -I$(DEV)/shared -I$(DEV)/tracker

all: build/$(APP)

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build/$(APP): $(OBJS) build/$(APP).rsrc
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)
	xres -o $@ build/$(APP).rsrc
	$(MIMESET) $@

build/$(APP).rsrc: $(RDEFS) | build
	rc -I src -o $@ $(RDEFS)

build:
	mkdir -p build

# Puts PowerDesk in place of the Deskbar from the next login: a user launch
# file changes what the Deskbar's launch_daemon job starts.
APPS := $(shell finddir B_USER_NONPACKAGED_DIRECTORY 2>/dev/null)/apps
LAUNCH := $(shell finddir B_USER_SETTINGS_DIRECTORY 2>/dev/null)/launch/powerdesk

install: build/$(APP)
	mkdir -p $(APPS) $(dir $(LAUNCH))
	# a new file, not an overwrite: the running PowerDesk keeps its own
	cp build/$(APP) $(APPS)/$(APP).new && mv -f $(APPS)/$(APP).new $(APPS)/$(APP)
	# the system Deskbar if PowerDesk is gone but this file stayed
	printf 'target desktop {\n\tservice x-vnd.Be-TSKB {\n\t\tlaunch /bin/sh -c "[ -x %s ] && exec %s || exec /system/Deskbar"\n\t}\n}\n' \
		"$(APPS)/$(APP)" "$(APPS)/$(APP)" > $(LAUNCH)

uninstall:
	rm -f $(APPS)/$(APP) $(LAUNCH)

clean:
	rm -rf build

.PHONY: all clean install uninstall
