# ARMv8 Assembly DSAV - Data Structures & Algorithms Visualizer
# Build System using m4 preprocessor and gcc

# An ARM machine builds and runs this as it is. Anything else needs the cross
# compiler and qemu.
ifeq ($(shell uname -m),aarch64)
CC = gcc
RUN =
else
CC = aarch64-linux-gnu-gcc
RUN = qemu-aarch64 -L /usr/aarch64-linux-gnu
endif
M4 = m4
CFLAGS = -g -no-pie
SOURCES = main.asm theme.asm ui.asm ansi.asm display.asm array_viz.asm stack_viz.asm \
          queue_viz.asm linkedlist_viz.asm bst_viz.asm rbt_viz.asm heap_viz.asm \
          hash_viz.asm graph_viz.asm sort_viz.asm search_viz.asm recursion_viz.asm utils.asm
PREPROCESSED = $(SOURCES:.asm=.s)
OBJECTS = $(SOURCES:.asm=.o)
TARGET = dsav

.PHONY: all clean run test both

all: $(TARGET)

# Preprocess .asm files with m4 to expand macros
%.s: %.asm
	$(M4) $< > $@

# Assemble .s files to object files
%.o: %.s
	$(CC) $(CFLAGS) -c $< -o $@

# Link all object files to create executable
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)
	@echo "Run with: make run"

# Clean build artifacts
clean:
	rm -f *.s *.o $(TARGET)
	@echo "Clean complete"

run: $(TARGET)
	$(RUN) ./$(TARGET)

# Clean, build, run, then clean again
both:
	@$(MAKE) clean
	@$(MAKE) $(TARGET)
	@$(RUN) ./$(TARGET); $(MAKE) clean
