/* Copyright 2026 teamprof.net@gmail.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this
 * software and associated documentation files (the "Software"), to deal in the Software
 * without restriction, including without limitation the rights to use, copy, modify,
 * merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
#include "pico/stdlib.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "semphr.h"

#ifdef __cplusplus
extern "C"
{
#endif

/////////////////////////////////////////////////////////////////////////////
void vApplicationTickHook(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    static uint32_t ulCount = 0;

    /* 
    The RTOS tick hook function is enabled by setting configUSE_TICK_HOOK to 1 in FreeRTOSConfig.h.
    "Give" the semaphore on every 500th tick interrupt. 
    */
    ulCount++;
    if (ulCount >= 50UL)
    {
        /* 
        This function is called from an interrupt context (the RTOS tick interrupt),    
        so only ISR safe API functions can be used (those that end in "FromISR()".

        xHigherPriorityTaskWoken was initialised to pdFALSE, and will be set to
        pdTRUE by xSemaphoreGiveFromISR() if giving the semaphore unblocked a
        task that has equal or higher priority than the interrupted task.
        NOTE: A semaphore is used for example purposes.  In a real application it
        might be preferable to use a direct to task notification,
        which will be faster and use less RAM. 
        */
        // gpio_xor_mask(1u << PICO_DEFAULT_LED_PIN);
        // xSemaphoreGiveFromISR(xEventSemaphore, &xHigherPriorityTaskWoken);
        ulCount = 0UL;
    }

    /* 
    If xHigherPriorityTaskWoken is pdTRUE then a context switch should
    normally be performed before leaving the interrupt (because during the
    execution of the interrupt a task of equal or higher priority than the
    running task was unblocked).  The syntax required to context switch from
    an interrupt is port dependent, so check the documentation of the port you
    are using.

    In this case, the function is running in the context of the tick interrupt,
    which will automatically check for the higher priority task to run anyway,
    so no further action is required. 
    */
}

void vApplicationMallocFailedHook(void)
{
    /* 
    The malloc failed hook is enabled by setting configUSE_MALLOC_FAILED_HOOK to 1 in FreeRTOSConfig.h.
    Called if a call to pvPortMalloc() fails because there is insufficient
    free memory available in the FreeRTOS heap.  pvPortMalloc() is called
    internally by FreeRTOS API functions that create tasks, queues, software
    timers, and semaphores.  The size of the FreeRTOS heap is set by the
    configTOTAL_HEAP_SIZE configuration constant in FreeRTOSConfig.h. 
    */
    panic("malloc failed");
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)pcTaskName;
    (void)xTask;

    /* 
    Run time stack overflow checking is performed if configconfigCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  
    This hook function is called if a stack overflow is detected.  pxCurrentTCB can be
    inspected in the debugger if the task name passed into this function is corrupt. 
    */
    for (;;)
        ;
}

void vApplicationIdleHook(void)
{
    volatile size_t xFreeStackSpace;

    /* 
    The idle task hook is enabled by setting configUSE_IDLE_HOOK to 1 in FreeRTOSConfig.h.
    This function is called on each cycle of the idle task.  
    In this case it does nothing useful, other than report the amount of FreeRTOS heap that
    remains unallocated. 
    */
    xFreeStackSpace = xPortGetFreeHeapSize();

    if (xFreeStackSpace > 100)
    {
        /* 
        By now, the kernel has allocated everything it is going to, so
        if there is a lot of heap remaining unallocated then
        the value of configTOTAL_HEAP_SIZE in FreeRTOSConfig.h can be
        reduced accordingly. 
        */
    }
}

#if configNUMBER_OF_CORES > 1
void vApplicationPassiveIdleHook(void) 
{
    // Routine executed on secondary core(s) when idle
    // NOTE: Must NEVER call any blocking FreeRTOS API functions
}
#endif

// void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
//                                    StackType_t **ppxIdleTaskStackBuffer,
//                                    uint32_t *pulIdleTaskStackSize) {
//     static StaticTask_t xIdleTaskTCB[configNUMBER_OF_CORES];
//     static StackType_t uxIdleTaskStack[configNUMBER_OF_CORES][configMINIMAL_STACK_SIZE];

//     *ppxIdleTaskTCBBuffer = &xIdleTaskTCB[0];
//     *ppxIdleTaskStackBuffer = &uxIdleTaskStack[0][0];
//     *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
// }



unsigned long ulGetRunTimeCounterValue(void)
{
    return (unsigned long)time_us_32(); 
} 

/////////////////////////////////////////////////////////////////////////////

#ifdef __cplusplus
}
#endif