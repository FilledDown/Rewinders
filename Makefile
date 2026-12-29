# linux build of rewinders. needs: g++, sdl2, mesa/gl, libcurl, openssl, gtk3, binutils.
CXX ?= g++
CC ?= gcc
OUT ?= Rewinders
BUILD := build
EMBED := $(BUILD)/embed

PKG_CFLAGS := $(shell pkg-config --cflags sdl2 libcurl openssl gtk+-3.0)
PKG_LIBS := $(shell pkg-config --libs sdl2 libcurl openssl gtk+-3.0)

CXXFLAGS ?= -std=c++20 -O2 -g -fno-omit-frame-pointer -Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-function -Wno-sign-compare -Wno-missing-field-initializers -Wno-deprecated-declarations -Wno-write-strings -Wno-format-truncation -Wno-stringop-truncation -Wno-class-memaccess -Wno-restrict
CFLAGS ?= -O2 -g -w

# asset blobs + fonts + icon become linkable objects (_binary_<name>_start/_end)
BLOBS := $(EMBED)/art.bin $(EMBED)/photos.bin $(EMBED)/sounds.bin $(EMBED)/icon.png $(EMBED)/font_big.ttf $(EMBED)/font_small.ttf
EMBED_OBJ := $(BUILD)/embed.o
PRE := .deps
MAIN_DEPS := $(wildcard code/*.h) code/main.cpp

all: $(OUT)

$(EMBED)/art.bin: art/art.bin | $(EMBED)
	cp $< $@
$(EMBED)/photos.bin: art/photos.bin | $(EMBED)
	cp $< $@
$(EMBED)/sounds.bin: art/sounds.bin | $(EMBED)
	cp $< $@
$(EMBED)/icon.png: linux/icon.png | $(EMBED)
	cp $< $@
$(EMBED)/font_big.ttf: linux/fonts/BarlowCondensed-Bold.ttf | $(EMBED)
	cp $< $@
$(EMBED)/font_small.ttf: linux/fonts/Barlow-Bold.ttf | $(EMBED)
	cp $< $@

$(EMBED):
	mkdir -p $(EMBED)

$(EMBED_OBJ): $(BLOBS)
	cd $(EMBED) && ld -r -b binary -o ../embed.o art.bin photos.bin sounds.bin icon.png font_big.ttf font_small.ttf

$(BUILD)/stb_vorbis.o: code/stb_vorbis.c code/stb_vorbis.c | $(BUILD)
	$(CC) $(CFLAGS) -DSTB_VORBIS_NO_STDIO -c code/stb_vorbis.c -o $@
$(BUILD)/dr_mp3.o: code/dr_mp3.c code/dr_mp3.h | $(BUILD)
	$(CC) $(CFLAGS) -c code/dr_mp3.c -o $@
$(BUILD)/stb_image.o: code/stb_image.c code/stb_image.h | $(BUILD)
	$(CC) $(CFLAGS) -c code/stb_image.c -o $@

$(BUILD)/main.o: code/main.cpp $(MAIN_DEPS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(PKG_CFLAGS) -c code/main.cpp -o $@

$(BUILD)/dialog.o: linux/dialog.cpp | $(BUILD)
	$(CXX) -O2 -g $(PKG_CFLAGS) -c linux/dialog.cpp -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(OUT): $(BUILD)/main.o $(BUILD)/stb_vorbis.o $(BUILD)/dr_mp3.o $(BUILD)/stb_image.o $(BUILD)/dialog.o $(EMBED_OBJ)
	$(CXX) -o $@ $^ $(PKG_LIBS) -lGL -lpthread -ldl -lm

clean:
	rm -rf $(BUILD) $(OUT)

.PHONY: all clean
