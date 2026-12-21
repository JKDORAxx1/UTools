ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO no esta definido")
endif
export WUT_ROOT := $(DEVKITPRO)/wut
include $(DEVKITPRO)/wut/share/wut_rules

TARGET   := UTools
SRC      := source/main.c source/vfs.c source/nettest.c source/ftp.c source/lang.c source/fatfs/ff.c source/fatfs/ffunicode.c
OFILES   := $(SRC:.c=.o)
PW       := $(DEVKITPRO)/portlibs/wiiu
PP       := $(DEVKITPRO)/portlibs/ppc

INCLUDE  := -Isource -Isource/fatfs -I$(WUT_ROOT)/include -I$(WUT_ROOT)/usr/include -I$(PW)/include -I$(PP)/include -I$(PW)/include/SDL2 -I$(PP)/include/SDL2
DEPSDIR  := .
CFLAGS   := -g -Wall -Wno-misleading-indentation -Wno-format-truncation -Wno-deprecated-declarations -O2 -ffunction-sections $(MACHDEP) $(INCLUDE) -D__WIIU__ -D__WUT__
LDFLAGS  := -g $(ARCH) $(RPXSPECS)
LIBPATHS := -L$(WUT_ROOT)/lib -L$(WUT_ROOT)/usr/lib -L$(PW)/lib -L$(PP)/lib

# Librerias extra que SDL2_ttf / SDL2_image / freetype necesitan (solo se anaden las que existen)
EXTRA    := $(foreach l,harfbuzz webp sharpyuv brotlidec brotlicommon,$(if $(or $(wildcard $(PP)/lib/lib$(l).a),$(wildcard $(PW)/lib/lib$(l).a)),-l$(l)))
LIBS     := -Wl,--start-group -lSDL2_ttf -lSDL2_image -lSDL2 -lfreetype $(EXTRA) -lpng -ljpeg -lz -lbz2 -lm -lmocha -Wl,--end-group -lwut

ICON     := $(if $(wildcard meta/icon.png),--icon=meta/icon.png)

.PHONY: all clean
all: $(TARGET).wuhb

$(TARGET).elf: $(OFILES)
	$(CXX) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@

$(TARGET).wuhb: $(TARGET).rpx
	wuhbtool $< $@ --name="UTools" --short-name="UTools" --author="UTools" $(ICON)

clean:
	rm -f $(OFILES) *.elf *.rpx *.wuhb
