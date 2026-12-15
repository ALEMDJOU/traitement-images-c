# =============================================================================
#  traitement-images-c -- Makefile
#
#  make            compile la bibliotheque, les exemples et les tests
#  make test       lance les tests unitaires
#  make demo       genere les images de demonstration dans resultats/demo
#  make photos     applique le cours aux photos de images/ (resultats/photos)
#  make asan       recompile avec AddressSanitizer/UBSan et lance les tests
#  make clean      supprime les fichiers generes
# =============================================================================

CC       ?= gcc
CSTD     := -std=c99
WARN     := -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes
CPPFLAGS := -Iinclude -Ithird_party/stb -D_DEFAULT_SOURCE -D_USE_MATH_DEFINES
CFLAGS   ?= -O2
CFLAGS   += $(CSTD) $(WARN)
LDLIBS   := -lm

BUILD    := build
SRC      := $(wildcard src/*.c)
OBJ      := $(SRC:src/%.c=$(BUILD)/%.o)
DEP      := $(OBJ:.o=.d)
LIB      := $(BUILD)/libtraitement_images.a
BINS     := $(BUILD)/demo $(BUILD)/traitement $(BUILD)/premiers_pas $(BUILD)/photos $(BUILD)/tests

.PHONY: all test demo photos asan clean help

all: $(BINS)

# --- bibliotheque statique ----------------------------------------------------
$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

# --- executables -------------------------------------------------------------
# chaque fichier exemples/X.c donne l'executable build/X
$(BUILD)/%: exemples/%.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDLIBS) -o $@

$(BUILD)/tests: tests/tests.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDLIBS) -o $@

$(BUILD):
	mkdir -p $@

# --- cibles utilitaires ------------------------------------------------------
test: $(BUILD)/tests
	./$(BUILD)/tests

demo: $(BUILD)/demo
	./$(BUILD)/demo

photos: $(BUILD)/photos
	./$(BUILD)/photos

# Compilation separee dans build-asan/ pour detecter fuites et acces invalides
asan:
	$(MAKE) BUILD=build-asan CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" \
	        LDLIBS="-lm -fsanitize=address,undefined" build-asan/tests build-asan/demo
	./build-asan/tests
	mkdir -p build-asan/resultats && ./build-asan/demo build-asan/resultats > /dev/null

clean:
	rm -rf $(BUILD) build-asan resultats

help:
	@sed -n '2,9p' Makefile

-include $(DEP)
