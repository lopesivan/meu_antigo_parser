CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -g
TARGET  := parser
OBJS    := main.o exptree.o gen_decnumber.o

GREEN  := \033[0;32m
YELLOW := \033[0;33m
RESET  := \033[0m

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "$(GREEN)[LINK]$(RESET) $@"
	@$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c exptree.h gen_decnumber.h
	@echo "$(YELLOW)[CC]$(RESET) $<"
	@$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	./$(TARGET) "(1+(3*4+x)*y)+1" x=5 y=2

clean:
	@echo "$(GREEN)[CLEAN]$(RESET)"
	@rm -f $(TARGET) $(OBJS)
