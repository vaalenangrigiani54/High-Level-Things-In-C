# Same flags as the Dockerfile (without -no-pie, which is only for the workspace programs)
CC      := gcc
# -ffunction-sections/-fdata-sections: programs linked with -Wl,--gc-sections only keep the functions they use
CFLAGS  := -std=c99 -Wall -Wconversion -Wtype-limits -Werror -pedantic -g -O2 -ffunction-sections -fdata-sections -Iinclude
LDFLAGS := -Wl,--gc-sections
LDLIBS  := -lm
VFLAGS  := -q --leak-check=full --track-origins=yes --show-reachable=yes --show-leak-kinds=all --error-exitcode=2

SRC_DIR    := src
TEST_DIR   := tests
BUILD_ROOT ?= build
BUILD_DIR  := $(BUILD_ROOT)

# 'make SANITIZE=1 ...' builds with AddressSanitizer + UBSan in a separate folder
ifeq ($(SANITIZE),1)
    CFLAGS    += -fsanitize=address,undefined -fno-omit-frame-pointer
    BUILD_DIR := $(BUILD_ROOT)/sanitize
endif

SRCS      := $(wildcard $(SRC_DIR)/*.c)
TESTS     := $(wildcard $(TEST_DIR)/*_test.c)
OBJS      := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/obj/%.o)
TEST_BINS := $(TESTS:$(TEST_DIR)/%.c=$(BUILD_DIR)/tests/%)
LIB       := $(BUILD_DIR)/libcfeatures.a

.PHONY: all test valgrind sanitize check clean


all: $(LIB)

test: $(TEST_BINS)
	@failed=0; \
	for t in $(TEST_BINS); do \
		echo "== $$(basename $$t)"; \
		./$$t || failed=1; \
	done; \
	exit $$failed

valgrind: $(TEST_BINS)
	@failed=0; \
	for t in $(TEST_BINS); do \
		echo "== $$(basename $$t) (valgrind)"; \
		valgrind $(VFLAGS) ./$$t || failed=1; \
	done; \
	exit $$failed

sanitize:
	@$(MAKE) --no-print-directory test SANITIZE=1

# Everything: normal tests, valgrind and sanitizers
check: test valgrind sanitize

clean:
	rm -rf $(BUILD_ROOT)


$(LIB): $(OBJS)
	ar rcs $@ $^

$(BUILD_DIR)/obj/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/obj
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/tests/%: $(TEST_DIR)/%.c $(TEST_DIR)/test.h $(LIB) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(LDFLAGS) $< $(LIB) $(LDLIBS) -o $@

$(BUILD_DIR)/obj $(BUILD_DIR)/tests:
	mkdir -p $@

# Rebuilds objects when a header changes
-include $(OBJS:.o=.d)
