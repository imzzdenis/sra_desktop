# sra_desktop/src/Makefile — Cross-platform build for Linux & Windows (MSYS2/MinGW-w64)

CC      ?= gcc
CXX     ?= g++
CFLAGS   = -Wall -Wextra -O2 -std=gnu99 -MMD -MP -I.
CXXFLAGS = -Wall -Wextra -O2 -std=c++11 -MMD -MP -I. $(shell fltk-config --cxxflags)

LIBDIR = libsracore
LIB    = $(LIBDIR)/libsracore.a
OUTDIR = ../build

FLTK_LDFLAGS := $(shell fltk-config --ldflags)

ifeq ($(OS),Windows_NT)
    ifeq ($(BITS),32)
        TARGET = $(OUTDIR)/sra_desktop32.exe
    else
        TARGET = $(OUTDIR)/sra_desktop64.exe
    endif
    LDFLAGS  = -mwindows -static-libgcc -static-libstdc++
    LIBS     = -L$(LIBDIR) -lsracore $(FLTK_LDFLAGS) -lfluidsynth -lwinmm
    C_SRCS   = midi_msg.c sra_config.c synth_engine.c sra_engine_desktop.c midi_device_win.c
else
    TARGET   = $(OUTDIR)/sra_desktop
    LDFLAGS  =
    LIBS     = -L$(LIBDIR) -lsracore $(FLTK_LDFLAGS) -lfluidsynth -lasound -lpthread
    C_SRCS   = midi_msg.c sra_config.c synth_engine.c sra_engine_desktop.c midi_device_linux.c
endif

CXX_SRCS = sra_ui_fltk.cpp main.cpp
OBJS     = $(C_SRCS:.c=.o) $(CXX_SRCS:.cpp=.o)
DEPS     = $(OBJS:.o=.d)

.PHONY: all libsracore clean run

all: libsracore $(TARGET)

libsracore:
	$(MAKE) -C $(LIBDIR) all CC="$(CC)"

$(LIB): libsracore

$(TARGET): $(OBJS) $(LIB) | $(OUTDIR)
	@echo "  LD  $@"
	$(CXX) $(OBJS) $(LDFLAGS) $(LIBS) -o $@

%.o: %.c
	@echo "  CC  $<"
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.cpp
	@echo "  CXX $<"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUTDIR):
	mkdir -p $(OUTDIR)

run: all
	cd $(OUTDIR) && ./$(notdir $(TARGET))

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)
	$(MAKE) -C $(LIBDIR) clean

-include $(DEPS)
