# PowerDesk: Renku OS's Deskbar with its own look. Builds on Renku OS with
# gcc, make and haiku_devel installed, or on Linux for arm64 with
# `make HAIKU_CROSS=1` after sourcing the cross toolchain's env.sh
# (packaging/build-hpkg-arm64.sh).

APP := PowerDesk
ifdef HAIKU_CROSS
DEV := $(HAIKU_ARM64_SYSROOT)/develop/headers/private
override CXXFLAGS += $(HAIKU_CROSS_CFLAGS)
override LDFLAGS += $(HAIKU_CROSS_LDFLAGS)
MIMESET := true
else
DEV := /boot/system/develop/headers/private
MIMESET := mimeset -f
endif

SRCS := $(wildcard src/*.cpp)
OBJS := $(SRCS:src/%.cpp=build/%.o)

override CXXFLAGS += -O2 -Wall -Wno-multichar \
	-DDB_ADDONS -D_INCLUDES_CLASS_DEVICE_MAP=1 -D_SUPPORTS_RESOURCES=1 \
	-D_SUPPORTS_FEATURE_SCRIPTING=1 -D_SHOW_CALENDAR_MENU_WINDOW=1 \
	-DMOUNT_MENU_IN_DESKBAR=1 \
	-Iheaders/tracker -I$(DEV) -I$(DEV)/app -I$(DEV)/interface \
	-I$(DEV)/locale -I$(DEV)/shared -I$(DEV)/tracker
LIBS := -lbe -llocalestub -ltracker -lshared

all: build/$(APP)

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build/$(APP): $(OBJS) build/$(APP).rsrc
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)
	xres -o $@ build/$(APP).rsrc
	$(MIMESET) $@

build/$(APP).rsrc: src/Deskbar.rdef src/icons.rdef | build
	rc -o $@ src/Deskbar.rdef src/icons.rdef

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
	printf 'target desktop {\n\tservice x-vnd.Be-TSKB {\n\t\tlaunch "%s"\n\t}\n}\n' \
		"$(APPS)/$(APP)" > $(LAUNCH)

uninstall:
	rm -f $(APPS)/$(APP) $(LAUNCH)

clean:
	rm -rf build

.PHONY: all clean install uninstall
