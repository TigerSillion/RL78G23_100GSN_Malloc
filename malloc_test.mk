# Makefile fragment for RL78G23 Malloc Test with CCRL compiler
# This file provides additional build configurations for malloc testing

# CCRL Compiler specific flags for malloc testing
CCRL_MALLOC_FLAGS = -Xmemory_model=far \
                   -Xno_warning_for_void_star \
                   -Xoptimize=2 \
                   -Xdebug \
                   -Xheap_size=6144

# Additional include paths for malloc test
MALLOC_TEST_INCLUDES = -I./src \
                      -I./src/smc_gen/general \
                      -I./src/smc_gen/r_bsp \
                      -I./src/smc_gen/r_config

# Source files for malloc testing
MALLOC_TEST_SOURCES = src/RL78G23_100GSN_Malloc.c \
                     src/smc_gen/general/r_cg_systeminit.c \
                     src/smc_gen/r_bsp/board/generic_rl78_g23/hdwinit.c \
                     src/smc_gen/r_bsp/board/generic_rl78_g23/r_bsp_init.c \
                     src/smc_gen/r_bsp/mcu/all/r_bsp_common.c \
                     src/smc_gen/r_bsp/mcu/rl78_g23/mcu_clocks.c

# Object files
MALLOC_TEST_OBJECTS = $(MALLOC_TEST_SOURCES:.c=.obj)

# Linker flags for malloc testing
CCRL_MALLOC_LDFLAGS = -memory_model=far \
                     -map \
                     -no_optimized_debug_info \
                     -heap_size=6144 \
                     -stack_size=512

# Library paths and libraries
MALLOC_TEST_LIBS = -library=clib_s_fh

# Target specific rules for malloc testing
malloc_test: $(MALLOC_TEST_OBJECTS)
	$(CCRL_LD) $(CCRL_MALLOC_LDFLAGS) -output=$@ $^ $(MALLOC_TEST_LIBS)

# Compile rules with malloc-specific flags
%.obj: %.c
	$(CCRL_CC) $(CCRL_MALLOC_FLAGS) $(MALLOC_TEST_INCLUDES) -output=$@ $<

# Debug build with additional debug information
malloc_test_debug: CCRL_MALLOC_FLAGS += -Xdebug_info=full -Xno_optimize
malloc_test_debug: malloc_test

# Release build with optimization
malloc_test_release: CCRL_MALLOC_FLAGS += -Xoptimize=speed -Xno_debug_info
malloc_test_release: malloc_test

# Memory map generation
malloc_test.map: malloc_test
	$(CCRL_LD) -map=$@ $(MALLOC_TEST_OBJECTS) $(MALLOC_TEST_LIBS)

# Clean targets
clean_malloc_test:
	@echo "Cleaning malloc test objects..."
	@rm -f $(MALLOC_TEST_OBJECTS)
	@rm -f malloc_test
	@rm -f malloc_test.map
	@rm -f malloc_test.abs

# Analysis targets
malloc_test_size: malloc_test
	@echo "=== Memory Usage Analysis ==="
	@$(CCRL_SIZE) malloc_test

malloc_test_symbols: malloc_test
	@echo "=== Symbol Table ==="
	@$(CCRL_NM) malloc_test | grep -E "(malloc|free|calloc|realloc)"

# Help target
help_malloc_test:
	@echo "Available malloc test targets:"
	@echo "  malloc_test        - Build malloc test (default)"
	@echo "  malloc_test_debug  - Build with full debug info"
	@echo "  malloc_test_release- Build optimized release"
	@echo "  malloc_test_size   - Show memory usage"
	@echo "  malloc_test_symbols- Show malloc-related symbols"
	@echo "  clean_malloc_test  - Clean build artifacts"

.PHONY: malloc_test malloc_test_debug malloc_test_release clean_malloc_test
.PHONY: malloc_test_size malloc_test_symbols help_malloc_test