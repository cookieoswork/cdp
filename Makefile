.DEFAULT_GOAL := all

include defaults.mk
-include config.mk

BUILD := build
OBJ := $(BUILD)/obj

CDPD_SRC := $(shell find src/cdpd src/core src/display src/renderer src/input src/ipc -type f -name '*.c' 2>/dev/null)
SOCK_SRC := $(shell find src/sock -type f -name '*.c' 2>/dev/null)
LIBDB_SRC := $(shell find src/libdb -type f -name '*.c' 2>/dev/null)

CDPD_OBJ := $(patsubst src/%.c,$(OBJ)/%.o,$(CDPD_SRC))
SOCK_OBJ := $(patsubst src/%.c,$(OBJ)/%.o,$(SOCK_SRC))
LIBDB_OBJ := $(patsubst src/%.c,$(OBJ)/%.o,$(LIBDB_SRC))

DEPS := $(CDPD_OBJ:.o=.d) $(SOCK_OBJ:.o=.d) $(LIBDB_OBJ:.o=.d)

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

ifeq ($(CONFIG_CDP_STATIC),y)
LDFLAGS += -static
LIBDB_TARGET := $(BUILD)/libdb.a
CDPD_DB_LIB := $(BUILD)/libdb.a
else
LIBDB_TARGET := $(BUILD)/libdb.so
CDPD_DB_LIB := -L$(BUILD) -ldb -Wl,-rpath,'$$ORIGIN'
endif

.PHONY: all cdpd sock libdb clean install_sock install_cdpd install_libdb info help

all: libdb cdpd sock

cdpd: $(BUILD)/cdpd

sock: $(BUILD)/sock

libdb: $(LIBDB_TARGET)

$(BUILD)/libdb.so: $(LIBDB_OBJ)
	@mkdir -p $(@D)
	@echo "  LD      $@"
	@$(CC) -shared $(LDFLAGS) -o $@ $^ $(LIBDB_LIBS)

$(BUILD)/libdb.a: $(LIBDB_OBJ)
	@mkdir -p $(@D)
	@echo "  AR      $@"
	@$(AR) rcs $@ $^

$(BUILD)/cdpd: $(CDPD_OBJ) $(LIBDB_TARGET)
	@mkdir -p $(@D)
	@echo "  LD      $@"
	@$(CC) $(LDFLAGS) -o $@ $(CDPD_OBJ) $(CDPD_DB_LIB) $(CDPD_LIBS)

$(BUILD)/sock: $(SOCK_OBJ)
	@mkdir -p $(@D)
	@echo "  LD      $@"
	@$(CC) $(LDFLAGS) -o $@ $^ $(SOCK_LIBS)

$(OBJ)/libdb/%.o: src/libdb/%.c
	@mkdir -p $(@D)
	@echo "  CC      $@"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -c $< -o $@

$(OBJ)/%.o: src/%.c
	@mkdir -p $(@D)
	@echo "  CC      $@"
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

info:
	@echo "CDP $(VERSION)"
	@echo "Executables: cdpd sock"
	@echo "Library: $(LIBDB_TARGET)"
	@echo "Static: $(CONFIG_CDP_STATIC)"
	@echo "DRM: $(CONFIG_CDP_DRM)"
	@echo "Framebuffer: $(CONFIG_CDP_FB)"

install_sock: sock
	install -D -m 0755 $(BUILD)/sock $(DESTDIR)/sbin/sock

install_cdpd: cdpd
	install -D -m 0755 $(BUILD)/cdpd $(DESTDIR)/sbin/cdpd

install_libdb: libdb
ifeq ($(CONFIG_CDP_STATIC),y)
	install -D -m 0644 $(BUILD)/libdb.a $(DESTDIR)/usr/lib/libdb.a
else
	install -D -m 0755 $(BUILD)/libdb.so $(DESTDIR)/usr/lib/libdb.so
endif

help:
	@echo "CDP - CookieOS Display Server"
	@echo
	@echo "Usage: make [target]"
	@echo
	@echo "Targets:"
	@echo "  all           Build everything"
	@echo "  cdpd          Build display server"
	@echo "  sock          Build socket manager"
	@echo "  libdb         Build display backend library"
	@echo "  install_sock  Install socket manager"
	@echo "  install_cdpd  Install display server"
	@echo "  install_libdb Install display backend library"
	@echo "  clean         Remove build directory"
	@echo "  info          Show build information"
	@echo "  help          Show this help"

clean:
	rm -rf $(BUILD)

-include $(DEPS)