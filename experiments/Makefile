CC ?= cc
PKG_CONFIG ?= pkg-config
CFLAGS ?= -Os -g0
FLAGS = -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2
LINK = -pie -Wl,-z,relro,-z,now
OUT ?= build/probe
GTK = gtk+-3.0 webkit2gtk-4.1
WPE = wpe-webkit-2.0 wpe-platform-2.0
LEGACY = wpe-webkit-2.0 wpe-1.0 wpebackend-fdo-1.0 wayland-server
.PHONY: gtk wpe legacy
gtk: $(OUT)/probe-gtk
wpe: $(OUT)/probe-wpe
legacy: $(OUT)/probe-wpe-legacy
$(OUT)/probe-gtk: experiments/engine-probe.c
	mkdir -p $(OUT)
	$(CC) $(FLAGS) $(CFLAGS) -DPROBE_GTK $(shell $(PKG_CONFIG) --cflags $(GTK)) $< -o $@ $(LINK) $(shell $(PKG_CONFIG) --libs $(GTK))
$(OUT)/probe-wpe: experiments/engine-probe.c
	mkdir -p $(OUT)
	$(PKG_CONFIG) --atleast-version=2.54 wpe-webkit-2.0
	$(CC) $(FLAGS) $(CFLAGS) $(shell $(PKG_CONFIG) --cflags $(WPE)) $< -o $@ $(LINK) $(shell $(PKG_CONFIG) --libs $(WPE))
$(OUT)/probe-wpe-legacy: experiments/engine-probe.c
	mkdir -p $(OUT)
	$(CC) $(FLAGS) $(CFLAGS) -DPROBE_LEGACY $(shell $(PKG_CONFIG) --cflags $(LEGACY)) $< -o $@ $(LINK) $(shell $(PKG_CONFIG) --libs $(LEGACY))

.PHONY: wpe-x11
wpe-x11: $(OUT)/probe-wpe-x11
$(OUT)/probe-wpe-x11: experiments/engine-probe.c experiments/wpe-x11.inc
	mkdir -p $(OUT)
	$(PKG_CONFIG) --atleast-version=2.54 wpe-webkit-2.0
	$(CC) $(FLAGS) $(CFLAGS) -DPROBE_WPE_X11 $(shell $(PKG_CONFIG) --cflags $(WPE) gtk+-3.0) $< -o $@ $(LINK) $(shell $(PKG_CONFIG) --libs $(WPE) gtk+-3.0)
