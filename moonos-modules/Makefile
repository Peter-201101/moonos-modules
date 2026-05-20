BUILD   ?= build
CC       = gcc
AR       = ar

CFLAGS  = -m32 -std=c99 -ffreestanding -fno-stack-protector  \
          -fno-pie -fno-pic -fno-builtin                      \
          -O2 -Wall -Wextra -nostdinc                         \
          -I./include                                          \
          -I../moonos-kernel/include                           \
          -I../moonos-kernel/lib                               \
          -I../moonos-kernel                                   \
          -I.

C_SRCS  = display/display.c   \
          display/vga.c       \
          serial/serial.c     \
          keyboard/ps2.c      \
          storage/ata.c

C_OBJS  = $(patsubst %.c, $(BUILD)/%.o, $(C_SRCS))
OUTPUT  = $(BUILD)/moonos-modules.a

.PHONY: all clean

all: $(OUTPUT)

$(OUTPUT): $(C_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^
	@echo "[OK] Modules lib: $@"

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "[CC] $<"

clean:
	rm -rf $(BUILD)