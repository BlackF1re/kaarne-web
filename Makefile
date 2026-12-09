CC ?= cc
PKG_CONFIG ?= pkg-config
PREFIX ?= /usr/local
PROFILE ?= generic
VERSION := $(shell cat VERSION)
CPPFLAGS += -DKAARNE_VERSION='"$(VERSION)"'
BUILD = build/$(PROFILE)
PKGS = gtk+-3.0 webkit2gtk-4.1
ifneq ($(shell $(PKG_CONFIG) --exists libsecret-1 && echo yes),)
PKGS += libsecret-1
SECRET = -DKAARNE_SECRET
endif
CFLAGS ?= -Os
COMMON = -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2
LINK = -pie -Wl,-z,relro,-z,now
ifeq ($(PROFILE),cortex-a8)
TUNE = -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard -mthumb -flto -DKAARNE_DEFAULT_EINK=1
else ifeq ($(PROFILE),generic)
TUNE =
else
$(error Unknown PROFILE: $(PROFILE))
endif
.PHONY: all test install clean
all: $(BUILD)/kaarne-web
$(BUILD)/kaarne-web: src/main.c src/chrome.inc src/features.inc src/content.inc src/engine.inc src/credentials.inc src/memory.inc Makefile VERSION
	mkdir -p $(BUILD)
	$(CC) $(CPPFLAGS) $(COMMON) $(CFLAGS) $(TUNE) $(SECRET) $(shell $(PKG_CONFIG) --cflags $(PKGS)) $< -o $@ $(LDFLAGS) $(LINK) $(shell $(PKG_CONFIG) --libs gtk+-3.0) -ldl
test: all
	! readelf -d $(BUILD)/kaarne-web | grep -E 'NEEDED.*(libwebkit|libjavascriptcore)'
	$(BUILD)/kaarne-web --self-test
	$(BUILD)/kaarne-web --version
install: all
	install -Dm755 $(BUILD)/kaarne-web $(DESTDIR)$(PREFIX)/bin/kaarne-web
	install -Dm644 data/kaarne-web.desktop $(DESTDIR)$(PREFIX)/share/applications/kaarne-web.desktop
	install -Dm644 data/kaarne-web.svg $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/apps/kaarne-web.svg
clean:
	rm -rf build
