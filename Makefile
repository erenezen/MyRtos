CC       = gcc
CFLAGS   = -Wall -Wextra -Wpedantic -g -O0 -Iinclude

SRC_DIR  = src
DEMO_DIR = demo
INC_DIR  = include
BUILD_DIR = build

KERN_SRCS = $(SRC_DIR)/task.c      \
            $(SRC_DIR)/context.c   \
            $(SRC_DIR)/scheduler.c \
            $(SRC_DIR)/timer.c     \
            $(SRC_DIR)/sync.c      \
            $(SRC_DIR)/myrtos.c

KERN_OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(KERN_SRCS))

DEMO_SRC  = $(DEMO_DIR)/main.c
DEMO_OBJ  = $(BUILD_DIR)/demo_main.o
DEMO_BIN  = $(BUILD_DIR)/myrtos_demo

.PHONY: all demo clean run

all: $(DEMO_BIN)

$(DEMO_BIN): $(KERN_OBJS) $(DEMO_OBJ)
	@echo "  LINK  $@"
	@$(CC) $(CFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	@echo "  CC    $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(DEMO_OBJ): $(DEMO_SRC) | $(BUILD_DIR)
	@echo "  CC    $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

demo: $(DEMO_BIN)
	@./$(DEMO_BIN)

run: demo

clean:
	@rm -rf $(BUILD_DIR)
