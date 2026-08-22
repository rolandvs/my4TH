#
# Makefile for my4th swiss-knife tool
#


SRC = my4th_microcode.c mynor_microcode.c my4th-xs_microcode.c \
			vcd.c cpu.c ioports.c eeprom.c input.c uart.c timing.c \
			forthfmt.c opsystem.c xfer-uart.c transfer.c main.c


# variable output directory
OUTPUTDIR ?= build
override OUTPUTDIR := $(patsubst %/,%,$(OUTPUTDIR))/
OUTDIR := $(patsubst %/,%,$(OUTPUTDIR))


TARGET = $(OUTPUTDIR)my4th
OBJ    = $(addprefix $(OUTPUTDIR),$(SRC:.c=.o))
DEP    = $(OBJ:.o=.d)


CC = gcc

ifeq ($(DEBUG),y)
	DEBFLAGS = -O -g -D_DEBUG -DDEBUG
else
	DEBFLAGS = -O2
endif

# add OSX too
ifeq '$(strip $(basename $(notdir $(SHELL))))' 'cmd'
	HOST:= WINDOWS
else ifeq '$(suffix $(SHELL))' '.exe'
	HOST:= WINDOWS
else ifeq '$(shell uname -s)' 'Darwin'
	HOST := OSX
else
	HOST := LINUX
endif


ifeq ($(HOST),WINDOWS)
	CFLAGS = -D_WINDOWS
else ifeq ($(HOST),OSX)
	CFLAGS = -pthread -D_LINUX -D_NO_POSIX_SEM
else
	CFLAGS = -pthread -D_LINUX
endif

DEPFLAGS = -MMD -MP
CFLAGS += -Wall $(DEBFLAGS)


all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

$(OUTPUTDIR)%.o: %.c | $(OUTDIR)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c -o $@ $<

$(OUTDIR):
	mkdir -p $(OUTDIR)

clean:
	rm -rf $(OUTDIR)
	rm -f *~ core *.bak


depend dep:
	@echo "dependencies are generated automatically (-MMD)"

-include $(DEP)

.PHONY: all clean depend dep

