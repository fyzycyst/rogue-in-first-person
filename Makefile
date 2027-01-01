# Rogue in First Person.   make        build into build/
#                          make app    (macOS) build "Rogue in First Person.app"
B ?= build
CC ?= cc
OS := $(shell uname -s)
include Makefile.core

RL = third_party/raylib/src
RLOBJ = $(patsubst %,$(B)/rl/%.o,rcore rshapes rtextures rtext rmodels raudio rglfw)
RLFLAGS = -std=gnu99 -O2 -w $(ARCH) -DPLATFORM_DESKTOP_GLFW -DGRAPHICS_API_OPENGL_33 -I$(RL) -I$(RL)/external/glfw/include $(XINC)
FEFLAGS = -std=gnu99 -O2 -g -Wall -Wno-missing-field-initializers -Wno-format-truncation $(ARCH) -I$(RL) -Isrc
FEOBJ = $(patsubst src/%.c,$(B)/fe/%.o,$(wildcard src/*.c))
ifeq ($(OS),Darwin)
  ARCH ?= -mmacosx-version-min=11.0
  LIBS = -framework Cocoa -framework OpenGL -framework IOKit -framework CoreVideo -framework CoreAudio -framework AudioToolbox
  GLFWX = -x objective-c
else
  RLFLAGS += -D_GLFW_X11 -D_GNU_SOURCE
  FEFLAGS += -D_GNU_SOURCE
  LIBS = -lX11 -lm -ldl -lpthread
endif

all: $(B)/rogue3d $(B)/rogue-core $(B)/assets
.DEFAULT_GOAL := all

$(B)/rogue3d: $(FEOBJ) $(RLOBJ)
	$(CC) $(ARCH) -o $@ $^ $(LIBS)
$(B)/fe/%.o: src/%.c src/game.h src/shaders.h src/glyphs.h core/proto.h | $(B)/fe
	$(CC) $(FEFLAGS) -c $< -o $@
$(B)/rl/rglfw.o: $(RL)/rglfw.c | $(B)/rl
	$(CC) $(GLFWX) $(RLFLAGS) -U_GNU_SOURCE -c $< -o $@
$(B)/rl/%.o: $(RL)/%.c | $(B)/rl
	$(CC) $(RLFLAGS) -c $< -o $@
$(B)/fe $(B)/rl:
	mkdir -p $@
$(B)/assets: assets/fonts $(wildcard assets/models.bin)
	rm -rf $@ && cp -R assets $@

clean:
	rm -rf $(B)
.PHONY: all clean app release

# macOS: a double-clickable app, built with nothing but Apple's Command Line Tools.
APP = $(B)/Rogue in First Person.app
app: $(B)/rogue3d $(B)/rogue-core
	sh packaging/bundle.sh "$(APP)" $(B)/rogue3d $(B)/rogue-core
	codesign --force -s - "$(APP)/Contents/MacOS/rogue-core"
	codesign --force -s - "$(APP)"
	@echo "Built: $(APP)"

# A copy to give to others: signed with a Developer ID and the hardened runtime, ready to notarize.
# The signing name is passed in and never committed:   make release SIGN_ID="Developer ID Application: ..."
release:
	@test -n "$(SIGN_ID)" || { echo 'usage: make release SIGN_ID="Developer ID Application: ..."' >&2; exit 2; }
	$(MAKE) app
	codesign --force --options runtime --timestamp -s "$(SIGN_ID)" "$(APP)/Contents/MacOS/rogue-core"
	codesign --force --options runtime --timestamp -s "$(SIGN_ID)" "$(APP)"
	codesign --verify --deep --strict --verbose=2 "$(APP)"
