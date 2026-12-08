CC ?= cc
PKG_CONFIG ?= pkg-config
CFLAGS ?= -Os -g0
FLAGS = -std=c11 -Wall -Wextra -Werror -Wno-deprecated-declarations -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2
LINK = -pie -Wl,-z,relro,-z,now
OUT ?= build/probe
GTK = gtk+-3.0 webkit2gtk-4.1
.PHONY: gtk
gtk: $(OUT)/probe-gtk
$(OUT)/probe-gtk: experiments/engine-probe.c
	mkdir -p $(OUT)
	$(CC) $(FLAGS) $(CFLAGS) $(shell $(PKG_CONFIG) --cflags $(GTK)) $< -o $@ $(LINK) $(shell $(PKG_CONFIG) --libs $(GTK))
