.DEFAULT_GOAL := all

include defaults.mk
-include config.mk

BUILD := build
OBJ := $(BUILD)/obj

CDPD_SRC := $(shell find src/cdpd src/core src/display src/renderer src/input src/ipc -type f -name '*.c' 2>/dev/null)
SOCK_SRC := $(shell find src/sock -type f -name '*.c' 2>/dev/null)

CDPD_OBJ := $(patsubst src/%.c,$(OBJ)/%.o,$(CDPD_SRC))
SOCK_OBJ := $(patsubst src/%.c,$(OBJ)/%.o,$(SOCK_SRC))

DEPS := $(CDPD_OBJ:.o=.d) $(SOCK_OBJ:.o=.d)

CPPFLAGS += -Iinclude
CFLAGS += -std=gnu11 -O2 -Wall -Wextra -MMD -MP

ifeq ($(CONFIG_CDP_DEBUG),y)
CFLAGS += -g -O0 -DCDP_DEBUG
endif

ifeq ($(CONFIG_CDP_DRM),y)
CPPFLAGS += -DCDP_ENABLE_DRM
endif

ifeq ($(CONFIG_CDP_FB),y)
CPPFLAGS += -DCDP_ENABLE_FB
endif

.PHONY: all cdpd sock clean install_sock install_cdpd info help

all: cdpd sock

cdpd: $(BUILD)/cdpd

sock: $(BUILD)/sock

$(BUILD)/cdpd: $(CDPD_OBJ)
	@mkdir -p $(@D)
	@echo "  LD      $@"
	$(LD) $(LDFLAGS) -o $@ $^ $(CDPD_LIBS)

$(BUILD)/sock: $(SOCK_OBJ)
	@mkdir -p $(@D)
	@echo "  LD      $@"
	$(LD) $(LDFLAGS) -o $@ $^ $(SOCK_LIBS)

$(OBJ)/%.o: src/%.c
	@mkdir -p $(@D)
	@echo "  CC      $<"
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

info:
	@echo "CDP $(VERSION)"
	@echo "Executables: cdpd sock"
	@echo "DRM: $(CONFIG_CDP_DRM)"
	@echo "Framebuffer: $(CONFIG_CDP_FB)"

install_sock: sock
	install -D -m 0755 $(BUILD)/sock $(DESTDIR)/sbin/sock

install_cdpd: cdpd
	install -D -m 0755 $(BUILD)/cdpd $(DESTDIR)/sbin/cdpd

help:
	@echo "CDP - CookieOS Display Server"
	@echo
	@echo "Usage: make [target]"
	@echo
	@echo "Targets:"
	@echo "  all           Build everything"
	@echo "  cdpd          Build display server"
	@echo "  sock          Build socket manager"
	@echo "  install_sock  Install socket manager"
	@echo "  install_cdpd  Install display server"
	@echo "  clean         Remove build directory"
	@echo "  info          Show build information"
	@echo "  help          Show this help"

clean:
	rm -rf $(BUILD)

-include $(DEPS)