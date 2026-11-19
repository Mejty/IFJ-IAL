CC ?= gcc
AR ?= ar
STD ?= -std=c23
CFLAGS ?= $(STD) -Wall -Wextra -pedantic -g -Iinclude
LDFLAGS ?=
ARFLAGS ?= rcs

BUILD_DIR := build
TARGET := ifj
LIB_ARCHIVE := $(BUILD_DIR)/libifj.a

# Vsechny .c soubory v src/ krome main.c
ALL_SRC := $(wildcard src/*.c)
MAIN_SRC := src/main.c
LIB_SOURCES := $(filter-out $(MAIN_SRC),$(ALL_SRC))

TEST_SRCS := $(wildcard tests/*_test.c)

LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/lib/%.o,$(LIB_SOURCES))
MAIN_OBJ := $(BUILD_DIR)/main.o
TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))

FORMAT_FILES := $(wildcard src/*.[ch] include/*.[ch] tests/*.[ch])
TIDY_FILES := $(wildcard src/*.[ch] include/*.[ch])

CRITERION_CFLAGS := $(shell pkg-config --cflags criterion 2>/dev/null)
CRITERION_LIBS := $(shell pkg-config --libs criterion 2>/dev/null || echo "-lcriterion")

.PHONY: build check build-check test clean

# Vychozi cil: vytvori prave jeden spustitelny soubor ($(TARGET))
build: $(TARGET)

$(BUILD_DIR)/lib/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIB_ARCHIVE): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(AR) $(ARFLAGS) $@ $^

$(MAIN_OBJ): $(MAIN_SRC)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(MAIN_OBJ) $(LIB_ARCHIVE)
	$(CC) $(CFLAGS) $(MAIN_OBJ) $(LIB_ARCHIVE) -o $@ $(LDFLAGS)

# Kontrola stylu a staticka analyza (bezpecna i kdyz nastroje chybi)
check:
	@if command -v clang-format >/dev/null 2>&1; then \
		echo "Kontrola formatovani (clang-format --dry-run --Werror)..."; \
		clang-format --dry-run --Werror $(FORMAT_FILES); \
	else \
		echo "clang-format neni dostupny, preskakuji."; \
	fi
	@if command -v clang-tidy >/dev/null 2>&1; then \
		echo "Staticka analyza (clang-tidy)..."; \
		clang-tidy --quiet $(TIDY_FILES) -- $(CFLAGS); \
	else \
		echo "clang-tidy neni dostupny, preskakuji."; \
	fi

build-check: check build

# Testy linkovane proti stejne staticke knihovne
$(BUILD_DIR)/tests/%: tests/%.c $(LIB_ARCHIVE)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) $< $(LIB_ARCHIVE) -o $@ $(CRITERION_LIBS) $(LDFLAGS)

test: $(TEST_BINS)
	@for bin in $(TEST_BINS); do \
		echo "=== Spoustim $$bin ==="; \
		"$$bin" --verbose || exit 1; \
	done

clean:
	rm -rf $(BUILD_DIR) $(TARGET)