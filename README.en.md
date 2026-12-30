# RL78/G23 memory detective: five malloc calls and a 336-byte heap

[简体中文](README.md) · [Application source](src/RL78G23_100GSN_Malloc.c) · [Historical MAP](HardwareDebug/RL78G23_100GSN_Malloc.map)

Imagine a microcontroller with 48 KiB of RAM returning NULL from `malloc(100)`. It is tempting to say that the chip has run out of memory. But chip RAM capacity, the heap reserved for a C allocator, and the allocator's usable blocks are three different things.

This project reduces the question to **336 bytes**. Allocate 5, 15, 30, 50 and 100 bytes, put a different byte pattern in each allocation, then inspect the actual memory with the debugger. There is no RTOS, serial protocol or complicated application. It is a useful first experiment for understanding the CC-RL heap, reading a MAP file and seeing why replacing a pointer does not release its old object.

> This guide uses the checked-in application source and a historical linker MAP dated 2025-10-06 16:07:44. No fresh compilation, target download or measurement of the five returned addresses is claimed. The request order in the figures is taken from the source; the actual block layout, metadata length and addresses require measurement. The earlier documents remain as historical plans, not proof that their proposed features are implemented.

## 1. Separate chip RAM, the heap array and payload

![Heap area and variable locations from the historical MAP](docs/heap-map.svg)

The configured target is R7F100GSNxFB (128-pin RL78/G23). Renesas' [datasheet](https://www.renesas.com/en/document/dst/rl78g23-datasheet-rev140#page=3) specifies 768 KiB code flash, 8 KiB data flash and 48 KiB RAM for GSN. The C library does not automatically get 48 KiB for dynamic allocation.

Two symbols provide its storage in [application lines 38–42](src/RL78G23_100GSN_Malloc.c#L38-L42):

```c
#define SIZEOF_HEAP 0x150
char _REL_sysheap[SIZEOF_HEAP];
size_t _REL_sizeof_sysheap = SIZEOF_HEAP;
```

0x150 = 1×256 + 5×16 = 336 bytes. The adjacent old comment about 0x100 (256 bytes) is not the effective macro. The CC-RL [malloc reference](https://tool-support.renesas.com/autoupdate/support/onlinehelp/csp/V6.00.00/CS%2B.chm/Compiler-CCRL.chm/Output/cd_Lib_func102.html) describes the default 0x100-byte heap, how these application symbols override it, and the even-address placement requirement. The allocator manages this reserved region, not any apparently unused RAM on the chip.

### Prove it with the linker MAP

The historical [section table](HardwareDebug/RL78G23_100GSN_Malloc.map#L41-L83) shows:

| Section / symbol | Inclusive address range | Size | Meaning |
|---|---|---:|---|
| .bss / __REL_sysheap | 0xF3F00–0xF404F | 0x150 = 336 B | Storage managed by the allocator |
| .dataR | 0xF4050–0xF4083 | 0x34 = 52 B | Initialized application and library data |
| __REL_sizeof_sysheap | 0xF4050–0xF4051 | 2 B | Runtime heap-size variable |
| g_addr1 … g_addr5 | 0xF405C–0xF4065 | 10 B | Five uint16_t observation values |
| g_done_sig | 0xF4076–0xF4079 | 4 B | End-of-flow marker |
| _REL_mdata | 0xF407A–0xF4083 | 10 B | Library-global management data, not a per-block header size |

MAP RAMDATA = 0x184 = 388 bytes, exactly 336 + 52. This is neither the chip's entire RAM consumption nor a measurement of maximum stack depth. The precise symbols are in [MAP lines 233–295](HardwareDebug/RL78G23_100GSN_Malloc.map#L233-L295). The assembly/linker spelling adds a leading underscore to the C symbol; it is not another heap.

Look also at the [BSS clearing and ROM-to-RAM data copy branch in cstart.asm](src/smc_gen/r_bsp/mcu/all/cstart.asm#L198-L250). Static uninitialized storage resides in BSS and initialized data is copied into RAM. Although the heap backing array may be cleared at startup, this does not imply that each malloc result is cleared. The malloc interface allocates uninitialized storage.

## 2. Follow the five requests

![Request sequence, payload and pointer lifetime](docs/allocation-flow.svg)

Read the [main function](src/RL78G23_100GSN_Malloc.c#L68-L118) and its [parameter definitions](src/RL78G23_100GSN_Malloc.c#L44-L65). The default sequence is five different sizes:

| Request | Payload bytes | Byte pattern | Cumulative requested bytes | Failure code if NULL |
|---:|---:|---|---:|---:|
| 1 | 5 | 0x01 | 5 | 101 |
| 2 | 15 | 0x02 | 20 | 201 |
| 3 | 30 | 0x03 | 50 | 301 |
| 4 | 50 | 0x04 | 100 | 401 |
| 5 | 100 | 0x05 | 200 | 501 |

If all succeed, 200 bytes of payload have been requested, leaving 136 bytes as a simple heap-minus-payload arithmetic result. It is **not** a prediction that one more 136-byte allocation will succeed. Block bookkeeping, alignment and unusable tail space can consume memory. Without the allocator's internal implementation or real observations, do not invent exact overhead or the actual addresses.

The program follows malloc → null check → save a pointer observation value → memset → NOP. Both `free(p)` calls after the first and second requests are commented out, and no later free is executed. Assigning a new return value to p leaves its old allocation live. This is a one-shot observation experiment that deliberately leaves objects allocated, not a reusable dynamic-memory-management module.

**Three groups of variables are easy to misread:**

- `g_done_sig == 0x00A55A23` means execution reached END. Failure branches also set it.
- `g_write_ok`, `g_mis_cnt`, `g_sum_w`, `g_sum_r` are defined but there is no read-back comparison or result assignment in the active main. Their initial values are not PASS.
- `g_reused` is not computed. The active program does not perform free followed by an equal-size allocation, so it cannot prove reuse.

A minimal success check for all five requests is reaching END, `g_fail_code == 0`, five non-null return values and independent Memory-window verification of all five byte patterns. This is still not a long-duration reliability test.

### Why does a 16-bit RL78 pointer not display 0xF3F00?

The CC-RL malloc prototype returns a near data pointer; the historical MAP links `malloc_n.lib`. RL78 near data access uses the uppermost 64 KiB address window (the ordinary [CC-RL near section range](https://tool-support.renesas.com/autoupdate/support/onlinehelp/csp/V4.01.00/CS%2B.chm/Compiler-CCRL.chm/Output/cd_FUNCTION3.html) is 0xF0000–0xFFE1F; the rest of the window includes SADDR and reserved areas, not all usable RAM; see also [CC-RL programming techniques, memory model](https://www.renesas.com/en/document/apn/rl78-family-c-compiler-cc-rl-programming-techniques-rev110#page=13)). For example, a hypothetical 16-bit observation value 0x3F10 corresponds to physical near-RAM address 0xF3F10. These are explanatory values, not an observed return address from this project.

Inspect the typed p in the debugger and cross-check the actual heap bounds. Do not apply the uint16_t cast to arbitrary far pointers or treat its low word as an absolute physical address. Recheck pointer types and link layout when changing the memory model or library.

## 3. Reproduce the workspace without relying on the old template

| Item | Evidence actually checked in |
|---|---|
| IDE / project | e² studio CDT managed build; HardwareDebug and Debug configurations; historical MAP build path contains 202307 (does not establish the current IDE release) |
| MCU | R7F100GSNxFB, RL78-S3, 128-pin G23; no actual PCB or power-rail specification recorded |
| CC-RL | .cproject v1.12.01 in both configurations; C99; historical linker V3.05.00 |
| Clock | Smart Configurator HOCO → fMAIN → fCLK = 32 MHz, subclock disabled |
| Heap | 0x150 B from the actual application macro; historical HardwareDebug MAP includes malloc_n.lib |
| HardwareDebug | Historical .abs, .x and .map; stored launch is RL78 serial debug with port COM21 (machine-specific) |
| Debug | Stored launch is the RL78 simulator; requires suitable simulator/toolchain installation, not run for this guide |

See [.cproject](.cproject#L14-L71), [linker settings](.cproject#L108-L127), [clock configuration](RL78G23_100GSN_Malloc.scfg#L96-L138), [hardware launch](RL78G23_100GSN_Malloc%20HardwareDebug.launch), [simulator launch](RL78G23_100GSN_Malloc%20Debug.launch) and the [historical linker library list](HardwareDebug/RL78G23_100GSN_Malloc.map#L25-L40).

1. Install a compatible e² studio and CC-RL. Import Existing Projects into Workspace. Choose the target, compiler and HardwareDebug or Debug configuration. Check the device file and library paths for your installation.
2. Preserve the original project; clean/build it first using the original configuration. Do not regenerate Smart Configurator destructively or count a historical executable as a fresh build.
3. For hardware debugging, use the actual board's compatible connection and rails and choose the real port or supported debugger. The simulator does not need physical target hardware. COM21 is simply a saved selection.
4. Stop at the entry to main. Add the request sizes, addresses, failure code and end marker to Watch. Use the source NOPs as observation points. Do not arbitrarily edit allocator metadata.
5. After each successful malloc and memset, record p, g_addrN and the corresponding physical address. Display exactly n bytes in Memory. Live allocations must not overlap and must remain within this build's MAP heap range. Stop at the final loop after END and inspect all patterns.

The older [E2S_Debug_Setup.md](E2S_Debug_Setup.md), [malloc_test.h](src/malloc_test.h), [malloc_test_config.h](src/malloc_test_config.h) and [malloc_test.mk](malloc_test.mk) preserve useful early plans: 8 KiB RAM / 128 KiB flash, 20 MHz, an approximately 6 KiB heap, nine tests and optional UART output. The actual entry does not include either test header, the historical MAP has no nine-test implementation, and the heap is not the 6144-byte value from the example makefile fragment. Treat the historical files as extension ideas; their proposed features need implementations and validation. The current source, .cproject and MAP take precedence when reproducing the experiment.

The [trash](trash) directory contains four generated-code snapshots from 2025-10-06. Of 120 files, 119 have the same blob as their active counterpart. Only the earliest BSP configuration header differs in the delay API and subclock options. These are not four different malloc implementations; leave the generation history intact.

## 4. Turn the demo into your own observable experiment

For the first run, do not change the program. Fill this table using actual debugger readings. No invented addresses are filled in.

| Request | Size | Actual p | Physical byte range | Pattern matches? | Notes |
|---|---:|---|---|---|---|
| 1 | 5 | Record | Record | Check | |
| 2 | 15 | Record | Record | Check | |
| 3 | 30 | Record | Record | Check | |
| 4 | 50 | Record | Record | Check | |
| 5 | 100 | Record | Record | Check | |
| END | - | - | - | Check | g_fail_code / g_done_sig |

Then, in a disposable copy:

- **Exhaustion:** before main, change one request to more than 336 bytes (e.g., 337), or rebuild using a different macro. Observe which request first returns NULL and verify its code against the table. END still sets the marker. Never access a null pointer.
- **Reuse:** request two equal 30-byte blocks sequentially. Keep the first pointer, fill and verify, release it, then allocate 30 bytes again. Compare the new pointer with the recorded previous address only; do not read or write a freed object. A different address is not evidence that free failed, as the library can choose another block.
- **Fragmentation:** hold A, B and C, then release B in a separate test. Total free bytes do not necessarily equal the largest available contiguous span. For a quantified result, inspect returned bounds, maximum successful request, alignment and live-object state. The current source does not calculate fragmentation or allocation timings.
- **Reliability:** explicitly fill and verify each byte, record the result code, request, MAP, tool version and bounds. Long-running or interrupt-context allocation requires separate evidence of reentrancy, allocator behavior, failure recovery, whether static allocation is preferable, and worst-case execution time.

### Common failure scenarios

| Symptom | First thing to check |
|---|---|
| First malloc returns NULL | Actual _REL_sizeof_sysheap value, selected library, alignment, and whether size is zero |
| MAP heap is not 336 bytes | Macro, active configuration, and whether debugger executable and MAP match |
| Difference between two addresses exceeds payload size | Alignment and metadata can increase spacing. The extra bytes are not yours to write. |
| Addresses keep decreasing/increasing | Record actual return values and library version; direction alone cannot establish algorithm |
| All address values remain unchanged | Check breakpoint placement, stale symbols, and actual source execution |
| End marker valid but data wrong | Failure code, actual memory contents, range and length; no read-back self-test has passed |
| Old bytes remain after free | Release returns ownership to the allocator; it does not promise erasure or permit continued access |

The lesson is straightforward: **the configuration determines where the heap is, the library determines what blocks are available, C code determines ownership, and the debugger lets you observe what actually happened.** Keeping those boundaries separate makes more complicated tests far easier to interpret.

---

Source baseline: `bd7b26596d47f2e6336dac899232d71a112ebdc1`, the historical MAP, and the linked Renesas primary documentation. Existing project files, historical documents and copyright notices remain intact. This revision adds only documentation and original SVG illustrations, not new firmware, libraries or licensing terms.
