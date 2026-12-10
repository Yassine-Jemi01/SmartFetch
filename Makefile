CC = gcc
MINGW_CC ?= x86_64-w64-mingw32-gcc
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra
CPPFLAGS += -I./H_code -D_GNU_SOURCE
LDLIBS += -lcurl

GIT_HASH := $(shell git rev-parse --short HEAD 2>/dev/null || printf unknown)
CPPFLAGS += -DSF_GIT_HASH=\\"$(GIT_HASH)\\"

SRC = C_code/main.c C_code/ui.c C_code/collect.c
OBJ = $(SRC:.c=.o)
TARGET = sfetch

PREFIX ?= /usr/local
DATA_DIR = /usr/share/smartfetch
MAN_DIR = $(PREFIX)/share/man/man1

all: check-deps $(TARGET)

check-deps:
	@echo '#include <curl/curl.h>' | $(CC) $(CPPFLAGS) -E - >/dev/null 2>&1 || { \
		echo "Error: libcurl development headers not found (curl/curl.h missing)."; \
		echo ""; \
		echo "Install them first:"; \
		echo "  Debian/Ubuntu : sudo apt install libcurl4-openssl-dev"; \
		echo "  Fedora        : sudo dnf install libcurl-devel"; \
		echo "  Arch          : sudo pacman -S curl"; \
		exit 1; \
	}

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

windows:
	$(MINGW_CC) -std=c11 -Wall -Wextra -O2 -I./H_code \
		-DSF_GIT_HASH=\\"$(GIT_HASH)\\" \
		C_code/main.c C_code/ui.c C_code/collect_windows.c \
		-o sfetch.exe -lcurl -ladvapi32

install: $(TARGET)
	install -d $(DESTDIR)$(DATA_DIR)/Ascii_art
	install -m 0644 Ascii_art/*.txt $(DESTDIR)$(DATA_DIR)/Ascii_art/
	install -m 0644 config.example $(DESTDIR)$(DATA_DIR)/config.example
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 0755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(TARGET)
	install -d $(DESTDIR)$(MAN_DIR)
	install -m 0644 sfetch.1 $(DESTDIR)$(MAN_DIR)/sfetch.1
	@if [ -z "$(DESTDIR)" ] && command -v setcap >/dev/null 2>&1; then \
		setcap cap_dac_read_search+ep $(PREFIX)/bin/$(TARGET) && \
		echo "==> granted cap_dac_read_search to $(PREFIX)/bin/$(TARGET)"; \
	else \
		echo "==> setcap skipped (not available or staging package files)"; \
	fi

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/$(TARGET)
	rm -f $(DESTDIR)$(MAN_DIR)/sfetch.1
	rm -rf $(DESTDIR)$(DATA_DIR)

clean:
	rm -f C_code/*.o $(TARGET) sfetch.exe

.PHONY: all check-deps windows install uninstall clean
