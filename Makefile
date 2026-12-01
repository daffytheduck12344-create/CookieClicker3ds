.RECIPEPREFIX := >

CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
TOOL    := $(DEVKITPRO)/tools/bin/3dsxtool

ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH) -I$(DEVKITPRO)/libctru/include -D__3DS__
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -L$(DEVKITPRO)/libctru/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

all: cookie_clicker_3ds.3dsx

cookie_clicker_3ds.elf: source/main.c
> $(CC) $(CFLAGS) $(LDFLAGS) source/main.c $(LIBS) -o $@

cookie_clicker_3ds.3dsx: cookie_clicker_3ds.elf
> $(TOOL) $< $@

clean:
> rm -f cookie_clicker_3ds.elf cookie_clicker_3ds.3dsx
