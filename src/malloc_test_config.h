/***********************************************************************************************************************
* DISCLAIMER
* This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products.
* No other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
* applicable laws, including copyright laws. 
* THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING THIS SOFTWARE, WHETHER EXPRESS, IMPLIED
* OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
* NON-INFRINGEMENT.  ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED.TO THE MAXIMUM EXTENT PERMITTED NOT PROHIBITED BY
* LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES SHALL BE LIABLE FOR ANY DIRECT,
* INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS SOFTWARE, EVEN IF RENESAS OR
* ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability 
* of this software. By using this software, you agree to the additional terms and conditions found by accessing the 
* following link:
* http://www.renesas.com/disclaimer
*
* Copyright (C) 2025 Renesas Electronics Corporation. All rights reserved.
***********************************************************************************************************************/

/***********************************************************************************************************************
*  File Name    : malloc_test_config.h
*  Description  : Configuration file for malloc testing on RL78G23 with E2S Studio and CCRL
*  Creation Date: 2025-10-06
***********************************************************************************************************************/

#ifndef MALLOC_TEST_CONFIG_H
#define MALLOC_TEST_CONFIG_H

/***********************************************************************************************************************
Platform and compiler specific configurations
***********************************************************************************************************************/

/* RL78G23 specific memory configuration */
#define RL78G23_RAM_START_ADDR      (0xFEF00U)     /* Typical RAM start for RL78G23 */
#define RL78G23_RAM_SIZE            (8192U)        /* 8KB RAM for RL78G23-100GSN */
#define RL78G23_STACK_SIZE          (512U)         /* Reserved stack space */
#define RL78G23_HEAP_SIZE           (RL78G23_RAM_SIZE - RL78G23_STACK_SIZE - 1024U)  /* Available heap */

/* CCRL compiler specific settings */
#ifdef __CCRL__
    #define MALLOC_TEST_COMPILER        "CCRL"
    #define MALLOC_TEST_OPTIMIZE        _Pragma("optimize 2")
    #define MALLOC_TEST_NO_OPTIMIZE     _Pragma("optimize 0")
    #define MALLOC_TEST_INLINE          __inline
    #define MALLOC_TEST_INTERRUPT       __interrupt
#else
    #define MALLOC_TEST_COMPILER        "Unknown"
    #define MALLOC_TEST_OPTIMIZE        
    #define MALLOC_TEST_NO_OPTIMIZE     
    #define MALLOC_TEST_INLINE          inline
    #define MALLOC_TEST_INTERRUPT       
#endif

/* E2S Studio debugging configuration */
#define E2S_DEBUG_ENABLED           (1U)
#define E2S_WATCH_VARIABLES         (1U)
#define E2S_BREAKPOINT_SUPPORT      (1U)

/* Test execution configuration */
#define MALLOC_TEST_ENABLE_ALL      (1U)           /* Enable all tests */
#define MALLOC_TEST_ENABLE_BASIC    (1U)           /* Basic malloc/free test */
#define MALLOC_TEST_ENABLE_ZERO     (1U)           /* Zero size allocation test */
#define MALLOC_TEST_ENABLE_LARGE    (1U)           /* Large allocation test */
#define MALLOC_TEST_ENABLE_MULTI    (1U)           /* Multiple allocation test */
#define MALLOC_TEST_ENABLE_FRAG     (1U)           /* Fragmentation test */
#define MALLOC_TEST_ENABLE_CALLOC   (1U)           /* calloc test */
#define MALLOC_TEST_ENABLE_REALLOC  (1U)           /* realloc test */
#define MALLOC_TEST_ENABLE_PATTERN  (1U)           /* Free pattern test */
#define MALLOC_TEST_ENABLE_BOUNDARY (1U)           /* Boundary test */

/* Memory allocation limits for testing */
#define MALLOC_TEST_MIN_ALLOC       (1U)           /* Minimum allocation size */
#define MALLOC_TEST_MAX_ALLOC       (1024U)        /* Maximum allocation size for test */
#define MALLOC_TEST_MAX_POINTERS    (16U)          /* Maximum number of concurrent allocations */

/* Test patterns for memory verification */
#define TEST_PATTERN_FILL           (0xA5A5U)      /* 16-bit fill pattern */
#define TEST_PATTERN_CHECK          (0x5A5AU)      /* 16-bit check pattern */
#define TEST_PATTERN_DEAD           (0xDEADU)      /* Dead memory pattern */
#define TEST_PATTERN_BEEF           (0xBEEFU)      /* Beef memory pattern */

/* Timing and performance configuration */
#define MALLOC_TEST_TIMEOUT_MS      (1000U)        /* Test timeout in milliseconds */
#define MALLOC_TEST_DELAY_MS        (10U)          /* Delay between tests */

/* Error handling configuration */
#define MALLOC_TEST_CONTINUE_ON_FAIL    (1U)       /* Continue testing after failure */
#define MALLOC_TEST_STOP_ON_FIRST_FAIL  (0U)       /* Stop on first failure */

/* Debug output configuration */
#define MALLOC_TEST_VERBOSE         (1U)           /* Verbose output */
#define MALLOC_TEST_QUIET           (0U)           /* Quiet mode */

/* Memory safety checks */
#define MALLOC_TEST_CHECK_ALIGNMENT (1U)           /* Check pointer alignment */
#define MALLOC_TEST_CHECK_BOUNDS    (1U)           /* Check buffer bounds */
#define MALLOC_TEST_CHECK_LEAKS     (1U)           /* Check memory leaks */

/* Test result storage */
#define MALLOC_TEST_RESULT_BUFFER_SIZE  (128U)     /* Size of result buffer */
#define MALLOC_TEST_LOG_BUFFER_SIZE     (256U)     /* Size of log buffer */

/***********************************************************************************************************************
E2S Studio specific watch variables
These variables can be added to the watch window for real-time monitoring
***********************************************************************************************************************/
#if E2S_WATCH_VARIABLES
    /* Global variables for E2S watch window */
    extern unsigned char g_malloc_test_status;          /* Current test status */
    extern unsigned char g_malloc_test_current;         /* Current test number */
    extern unsigned char g_malloc_test_pass_count;      /* Number of passed tests */
    extern unsigned char g_malloc_test_fail_count;      /* Number of failed tests */
    extern unsigned short g_malloc_heap_usage;          /* Current heap usage */
    extern unsigned short g_malloc_peak_usage;          /* Peak heap usage */
    extern void* g_malloc_last_ptr;                     /* Last allocated pointer */
    extern unsigned short g_malloc_last_size;           /* Last allocation size */
#endif

/***********************************************************************************************************************
CCRL specific memory model configuration
***********************************************************************************************************************/
#ifdef __CCRL__
    /* Memory model settings for CCRL */
    #pragma memmodel FAR                   /* Use FAR memory model for larger memory access */
    #pragma section data "DSEC"            /* Data section configuration */
    #pragma section bss "BSEC"             /* BSS section configuration */
    #pragma section const "CSEC"           /* Const section configuration */
#endif

/***********************************************************************************************************************
RL78G23 specific hardware configuration
***********************************************************************************************************************/
/* Clock configuration for timing tests */
#define RL78G23_MAIN_CLK_FREQ       (20000000UL)   /* 20MHz main clock */
#define RL78G23_SUB_CLK_FREQ        (32768UL)      /* 32.768kHz sub clock */

/* Peripheral configuration for debug output (if available) */
#define RL78G23_UART_CHANNEL        (0U)           /* UART channel for debug output */
#define RL78G23_UART_BAUDRATE       (9600UL)       /* UART baud rate */

/* Interrupt configuration */
#define MALLOC_TEST_USE_TIMER       (0U)           /* Use timer for timeout */
#define MALLOC_TEST_TIMER_CHANNEL   (0U)           /* Timer channel */

/***********************************************************************************************************************
Validation macros
***********************************************************************************************************************/
/* Compile-time validation */
#if (MALLOC_TEST_MAX_ALLOC > RL78G23_HEAP_SIZE)
    #error "Maximum allocation size exceeds available heap size"
#endif

#if (MALLOC_TEST_MAX_POINTERS * MALLOC_TEST_MAX_ALLOC > RL78G23_HEAP_SIZE)
    #warning "Total possible allocation exceeds heap size - tests may fail"
#endif

#endif /* MALLOC_TEST_CONFIG_H */