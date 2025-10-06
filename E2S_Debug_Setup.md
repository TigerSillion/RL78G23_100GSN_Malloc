# E2S Studio Debug Configuration for RL78G23 Malloc Testing
# Instructions for setting up debug environment

## Debug Configuration Steps

### 1. Launch Configuration
```
Right-click project → Debug As → Debug Configurations
→ Create new "Renesas GDB Hardware Debugging" configuration
```

### 2. Main Tab Settings
```
Project: RL78G23_100GSN_Malloc
C/C++ Application: HardwareDebug/RL78G23_100GSN_Malloc.x
Build before launching: Enable
```

### 3. Debugger Tab Settings
```
Debugger: E2 Lite (RL78)
Connection: E2 Lite
Target Device: R7F100GSNxFB
Clock: 20MHz (or as configured)
```

### 4. Memory Settings
```
RAM: 0xFEF00 - 0xFF6FF (8KB)
Flash: 0x00000 - 0x1FFFF (128KB)
Heap Start: 0xFEF00 + stack_size + static_vars
Heap Size: ~6KB (configurable)
```

## Watch Window Variables

### Essential Variables to Monitor
```
Variable Name           Type        Description
g_test_results         uint8[9]    Individual test results (1=pass, 0=fail)
g_current_test         uint8       Current test being executed (0-8)
total_tests            uint8       Total number of tests
passed_tests           uint8       Number of passed tests
```

### Memory Monitoring Variables
```
Variable Name           Expression                  Description
heap_start             (void*)0xFEF00             Heap starting address
current_heap          &__heapstart               Current heap pointer
stack_pointer         $sp                        Current stack pointer
free_ram              0xFF700 - $sp              Approximate free RAM
```

### Advanced Monitoring
```
Variable Name           Expression                  Description
malloc_count          malloc_call_count          Number of malloc calls
free_count            free_call_count            Number of free calls
peak_usage            heap_peak_usage            Peak heap usage
fragmentation         heap_fragmentation_ratio   Fragmentation ratio
```

## Breakpoint Configuration

### Essential Breakpoints
```
File: RL78G23_100GSN_Malloc.c
Line: print_test_results() function, at NOP() statement
Condition: (none)
Action: Stop execution for result examination
```

### Test-specific Breakpoints
```
Function                        Condition                    Purpose
malloc_basic_test()            (none)                       Step through basic test
malloc_fragmentation_test()    ptr == NULL                  Catch allocation failures
record_test_result()           result == TEST_FAIL          Stop on test failures
```

### Memory Breakpoints
```
Type                Address         Condition           Purpose
Memory Access       0xFEF00         Write               Monitor heap writes
Memory Access       heap_end        Read/Write          Detect heap overflow
```

## Memory Window Configuration

### Primary Memory Windows
```
Window 1: RAM Overview
Address: 0xFEF00
Size: 8192 bytes
Format: 16-bit Hex
Auto-refresh: Enabled

Window 2: Heap Area
Address: heap_start
Size: 6144 bytes
Format: 8-bit Hex with ASCII
Auto-refresh: Enabled

Window 3: Stack Area
Address: 0xFF500
Size: 512 bytes
Format: 16-bit Hex
Auto-refresh: Enabled
```

## Register Window Settings

### Key Registers to Monitor
```
Register    Description
SP          Stack Pointer
HL          General purpose (often used for malloc)
DE          General purpose
BC          General purpose
PSW         Processor Status Word
```

## Call Stack Configuration

### Settings
```
Show function names: Enabled
Show line numbers: Enabled  
Show source locations: Enabled
Frame limit: 20
```

## Console Output Configuration

### If UART is available
```
Console Type: Serial
Baud Rate: 9600
Data Bits: 8
Stop Bits: 1
Parity: None
Flow Control: None
```

## Trace Configuration (if supported)

### Event Trace Settings
```
Events to trace:
- Function entry/exit for malloc/free
- Memory allocations > 100 bytes
- Test function boundaries
- Error conditions
```

## Debug Session Workflow

### 1. Start Session
```
1. Set breakpoint at print_test_results()
2. Launch debug configuration
3. Wait for connection to target
4. Reset target and run
```

### 2. Monitor Execution
```
1. Watch test progress via g_current_test
2. Monitor memory usage via watch variables
3. Check for allocation failures
4. Verify test patterns in memory windows
```

### 3. Analyze Results
```
1. When stopped at final breakpoint:
   - Check g_test_results[] array
   - Count passed/failed tests
   - Examine memory usage statistics
   - Look for memory leaks
```

### 4. Detailed Analysis
```
For failed tests:
1. Restart debug session
2. Set breakpoints in specific test functions
3. Step through allocation/deallocation
4. Examine memory patterns
5. Check pointer alignment
```

## Common Debug Scenarios

### Scenario 1: Allocation Failure
```
Symptoms: malloc returns NULL
Debug steps:
1. Check available heap space
2. Examine heap fragmentation
3. Verify allocation size is reasonable
4. Check for memory leaks
```

### Scenario 2: Memory Corruption
```
Symptoms: Wrong data patterns
Debug steps:
1. Set memory breakpoints around allocation
2. Check buffer overruns
3. Verify pointer arithmetic
4. Examine stack overflow
```

### Scenario 3: Poor Performance
```
Symptoms: Slow allocation/deallocation
Debug steps:
1. Time critical sections
2. Examine heap fragmentation
3. Check allocation patterns
4. Consider different strategies
```

## E2S Studio Tips

### Performance Optimization
```
1. Disable unnecessary windows during execution
2. Use conditional breakpoints sparingly
3. Limit auto-refresh rate for memory windows
4. Close unused views
```

### Memory Analysis
```
1. Use memory compare feature for pattern verification
2. Export memory dumps for external analysis
3. Use memory fill feature for testing
4. Monitor memory usage trends
```

### Troubleshooting
```
1. If debugger connection fails:
   - Check E2 Lite connection
   - Verify target power
   - Reset debugger interface

2. If symbols not loaded:
   - Check debug information in build
   - Verify .x file is current
   - Reload debug session

3. If breakpoints not hit:
   - Check optimization settings
   - Verify code is executed
   - Check breakpoint conditions
```

## Configuration Files

### .cproject modifications (if needed)
```xml
<option id="ccrl.compiler.debug.level" value="ccrl.compiler.debug.full"/>
<option id="ccrl.compiler.optimize" value="ccrl.compiler.optimize.none"/>
<option id="ccrl.linker.map" value="true"/>
```

### launch file template
```xml
<?xml version="1.0" encoding="UTF-8"?>
<launchConfiguration type="com.renesas.hardwaredebug.e2.rl78.configuration">
    <stringAttribute key="com.renesas.hardwaredebug.e2.rl78.CONNECTION" value="E2Lite"/>
    <stringAttribute key="com.renesas.hardwaredebug.e2.rl78.DEVICE" value="R7F100GSNxFB"/>
    <stringAttribute key="com.renesas.hardwaredebug.e2.rl78.FREQUENCY" value="20000000"/>
</launchConfiguration>
```