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
*  File Name    : malloc_test.h
*  Description  : Header file for malloc functionality verification
*  Creation Date: 2025-10-06
***********************************************************************************************************************/

#ifndef MALLOC_TEST_H
#define MALLOC_TEST_H

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
/* Test configuration macros */
#define MALLOC_TEST_VERSION         "1.0.0"
#define MALLOC_TEST_MAX_HEAP_SIZE   (2048U)     /* Expected heap size for RL78G23 */
#define MALLOC_TEST_MIN_BLOCK_SIZE  (8U)        /* Minimum allocation block size */

/* Test status macros */
#define MALLOC_TEST_STATUS_PASS     (0x01U)
#define MALLOC_TEST_STATUS_FAIL     (0x00U)
#define MALLOC_TEST_STATUS_PENDING  (0xFFU)

/* Test pattern macros */
#define MALLOC_TEST_PATTERN_A       (0xA5U)
#define MALLOC_TEST_PATTERN_B       (0x5AU)
#define MALLOC_TEST_PATTERN_C       (0x33U)
#define MALLOC_TEST_PATTERN_D       (0xCCU)

/* Memory alignment macros for RL78 */
#define MALLOC_ALIGN_SIZE           (2U)        /* RL78 typically uses 2-byte alignment */
#define MALLOC_IS_ALIGNED(ptr)      (((unsigned long)(ptr) % MALLOC_ALIGN_SIZE) == 0)

/* Test ID definitions */
#define MALLOC_TEST_BASIC           (0U)
#define MALLOC_TEST_ZERO_SIZE       (1U)
#define MALLOC_TEST_LARGE_SIZE      (2U)
#define MALLOC_TEST_MULTIPLE        (3U)
#define MALLOC_TEST_FRAGMENTATION   (4U)
#define MALLOC_TEST_CALLOC          (5U)
#define MALLOC_TEST_REALLOC         (6U)
#define MALLOC_TEST_FREE_PATTERN    (7U)
#define MALLOC_TEST_BOUNDARY        (8U)
#define MALLOC_TEST_COUNT           (9U)

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/
/* Test result structure */
typedef struct {
    unsigned char test_id;
    unsigned char result;
    unsigned short allocated_size;
    void *allocated_ptr;
} malloc_test_result_t;

/* Test statistics structure */
typedef struct {
    unsigned char total_tests;
    unsigned char passed_tests;
    unsigned char failed_tests;
    unsigned short total_allocated;
    unsigned short peak_allocated;
} malloc_test_stats_t;

/***********************************************************************************************************************
Global variables
***********************************************************************************************************************/
extern malloc_test_stats_t g_malloc_test_stats;

/***********************************************************************************************************************
Function prototypes
***********************************************************************************************************************/
/* Test execution functions */
void malloc_test_init(void);
void malloc_test_run_all(void);
unsigned char malloc_test_get_results(malloc_test_result_t *results, unsigned char max_results);

/* Individual test functions */
unsigned char malloc_test_basic_allocation(void);
unsigned char malloc_test_zero_size_allocation(void);
unsigned char malloc_test_large_allocation(void);
unsigned char malloc_test_multiple_allocations(void);
unsigned char malloc_test_fragmentation(void);
unsigned char malloc_test_calloc_functionality(void);
unsigned char malloc_test_realloc_functionality(void);
unsigned char malloc_test_free_patterns(void);
unsigned char malloc_test_boundary_conditions(void);

/* Utility functions */
unsigned char malloc_test_verify_pattern(void *ptr, unsigned char pattern, unsigned short size);
unsigned char malloc_test_check_alignment(void *ptr);
void malloc_test_fill_pattern(void *ptr, unsigned char pattern, unsigned short size);

/* Statistics and reporting functions */
void malloc_test_update_stats(unsigned char test_id, unsigned char result, unsigned short size);
void malloc_test_print_summary(void);
void malloc_test_reset_stats(void);

/* Memory monitoring functions */
unsigned short malloc_test_get_heap_usage(void);
unsigned char malloc_test_detect_leaks(void);

/***********************************************************************************************************************
Debug macros for E2S Studio
***********************************************************************************************************************/
#ifdef DEBUG
    #define MALLOC_TEST_DEBUG_BREAK()   __asm("brk")
    #define MALLOC_TEST_TRACE(msg)      /* Placeholder for trace output */
#else
    #define MALLOC_TEST_DEBUG_BREAK()   NOP()
    #define MALLOC_TEST_TRACE(msg)      /* No operation in release */
#endif

/***********************************************************************************************************************
CCRL compiler specific optimizations
***********************************************************************************************************************/
#ifdef __CCRL__
    /* CCRL compiler specific pragmas for malloc testing */
    #pragma inline_asm malloc_test_check_alignment
    #pragma optimize malloc_test_verify_pattern
#endif

#endif /* MALLOC_TEST_H */