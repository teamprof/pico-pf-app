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
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>
#include <timers.h>

#include "TaskProfiler.h"
#include "../ArduProfApp.h"
#include "../AppContext.h"
#include "../AppEvent.h"

#ifdef RUN_PROFILER

#if defined ARDUPROF_PICO_C
// #undef LOG_LOCAL_LEVEL
// #define LOG_LOCAL_LEVEL APP_LOG_NONE    // disable text base logging for this task
#include "../AppLog.h"
static const char *TAG = STR(CLASSNAME);
#endif

typedef struct {
    TaskHandle_t xHandle;
    char pcTaskName[configMAX_TASK_NAME_LEN];
    uint32_t ulLastRunTimeCounter;
} TaskLastStats_t;

/////////////////////////////////////////////////////////////////////////////
#define PROFILER_REPORT_INTERVAL 5000   // report every ms

#define MAX_TASK_NUMBER 32  // max number of tasks, including buffer for dynamic create tasks

/////////////////////////////////////////////////////////////////////////////
#if defined ARDUINO_ARCH_RP2040 || defined ARDUPROF_PICO_C
////////////////////////////////////////////////////////////////////////////////////////////
// Thread for Pi Pico/Pico2 (RP2040/RP2350) FreeRTOS
////////////////////////////////////////////////////////////////////////////////////////////
static constexpr UBaseType_t uxCoreAffinityMask = ((1 << 0)); // task only run on core 0
// static constexpr UBaseType_t uxCoreAffinityMask = ((1 << 1)); // task only run on core 1
// static constexpr uxCoreAffinityMask = ( ( 1 << 0 ) | ( 1 << 2 ) );  // e.g. task can only run on core 0 and core 2

#endif

/////////////////////////////////////////////////////////////////////////////
#define TASK_NAME STR(CLASSNAME)
#define TASK_STACK_SIZE (4096 / sizeof(StackType_t))    // Task stack size
#define TASK_PRIORITY (tskIDLE_PRIORITY + 1)            // Priority, (configMAX_PRIORITIES - 1) being the highest, and 0 being the lowest.


/////////////////////////////////////////////////////////////////////////////
static void affinityIdleTasks(void)
{
#if (configNUMBER_OF_CORES > 1) && (configUSE_CORE_AFFINITY == 1)
    TaskHandle_t xIdle0 = xTaskGetHandle("IDLE0");
    TaskHandle_t xIdle1 = xTaskGetHandle("IDLE1");
    if (xIdle0 != NULL) {
        vTaskCoreAffinitySet(xIdle0, (1 << 0)); // Pin IDLE0 to Core 0
    } else {
        APP_LOGD(TAG, "xIdle0 is NULL");
    }
    if (xIdle1 != NULL) {
        vTaskCoreAffinitySet(xIdle1, (1 << 1)); // Pin IDLE1 to Core 1
    } else {
        APP_LOGD(TAG, "xIdle1 is NULL");
    }
#endif
}

static void postCpuLoad(int cpu, int percentage)
{
    if(percentage <= 0)
    {
        return;
    }

    auto &ctx = getAppContext();
    if (ctx.threadApp)
    {
        ctx.threadApp->postEvent(EventSystem, SysCpuLoad, cpu, 100-percentage);
    }
}

void CLASSNAME::run(void *pvParameters)
{
    (void)pvParameters;
    bool isDone = false;

    TaskStatus_t pxTaskStatusArray[MAX_TASK_NUMBER];
    TaskLastStats_t pxLastStatsArray[MAX_TASK_NUMBER];
    UBaseType_t uxArraySize = 0;
    UBaseType_t uxLastArraySize = 0;
    uint32_t ulTotalRunTime = 0;
    uint32_t ulLastTotalRunTime = 0;

    affinityIdleTasks();

    // Initialize and capture the first baseline snapshot
    uxLastArraySize = uxTaskGetSystemState(pxTaskStatusArray, MAX_TASK_NUMBER, &ulLastTotalRunTime);
    if(uxLastArraySize >= MAX_TASK_NUMBER)
    {
        APP_LOGE(TAG, "Adjust MAX_TASK_NUMBER to bigger than %d", uxLastArraySize);
        isDone = true;
    }
    else
    {
        for (UBaseType_t i = 0; i < uxLastArraySize; i++) {
            pxLastStatsArray[i].xHandle = pxTaskStatusArray[i].xHandle;
            strncpy(pxLastStatsArray[i].pcTaskName, pxTaskStatusArray[i].pcTaskName, configMAX_TASK_NAME_LEN - 1);
            pxLastStatsArray[i].pcTaskName[configMAX_TASK_NAME_LEN - 1] = '\0';
            pxLastStatsArray[i].ulLastRunTimeCounter = pxTaskStatusArray[i].ulRunTimeCounter;
        }   
    }

    // auto &ctx = getAppContext();

    while(!isDone)
    {
        vTaskDelay(pdMS_TO_TICKS(PROFILER_REPORT_INTERVAL));

        uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, MAX_TASK_NUMBER, &ulTotalRunTime);
        if (uxArraySize == 0) {
#if defined ARDUINO
            LOG_TRACE("uxTaskGetSystemState returned 0; increase MAX_TASK_NUMBER");
#else
            APP_LOGW(TAG, "uxTaskGetSystemState returned 0; increase MAX_TASK_NUMBER");
#endif
            continue;
        }
        uint32_t ulDeltaTotalTime = ulTotalRunTime - ulLastTotalRunTime;
     
        if (ulDeltaTotalTime > 0) {
            int32_t idle0_percentage = -1;
            int32_t idle1_percentage = -1;

#if defined ARDUINO
            LOG_TRACE("=========================================================");
            LOG_TRACE("FreeRTOS ", tskKERNEL_VERSION_NUMBER, " CPU Usage Monitor:", configNUMBER_OF_CORES);
            LOG_TRACE("=========================================================");
            LOG_TRACE("Task Name       CPU Share (%)");
            LOG_TRACE("---------------------------------------------------------");
#else
            APP_LOGI(TAG, "=========================================================");
            APP_LOGI(TAG, "FreeRTOS %s CPU Usage Monitor: %d core(s)", tskKERNEL_VERSION_NUMBER, configNUMBER_OF_CORES);
            APP_LOGI(TAG, "=========================================================");
            APP_LOGI(TAG, "Task Name       CPU Share (%%)");
            APP_LOGI(TAG, "---------------------------------------------------------");
#endif

            for (UBaseType_t x = 0; x < uxArraySize; x++) {
                uint32_t ulDeltaTaskTime = 0;
                bool found = false;

                // Match current task handle with its last recorded metric
                for (UBaseType_t y = 0; y < uxLastArraySize; y++) {
                    if (pxTaskStatusArray[x].xHandle == pxLastStatsArray[y].xHandle) {
                        ulDeltaTaskTime = pxTaskStatusArray[x].ulRunTimeCounter - pxLastStatsArray[y].ulLastRunTimeCounter;
                        found = true;
                        break;
                    }
                }

                // Only use total runtime if this is a newly created task not in the previous snapshot
                if (!found) {
                    ulDeltaTaskTime = pxTaskStatusArray[x].ulRunTimeCounter;
                }

                uint32_t ulStatsAsPercentage = (uint32_t)(((uint64_t)ulDeltaTaskTime * 100ULL) / ulDeltaTotalTime);
#if defined ARDUINO
                char sBuf[128];
                snprintf(sBuf, sizeof(sBuf), "%-20s %-15lu", pxTaskStatusArray[x].pcTaskName, ulStatsAsPercentage);
                LOG_TRACE(sBuf);
                // LOG_TRACE(pxTaskStatusArray[x].pcTaskName, "\t", ulStatsAsPercentage);
#else
                APP_LOGI(TAG, "%-20s %-15lu", pxTaskStatusArray[x].pcTaskName, ulStatsAsPercentage);
#endif

#if SOC_CPU_CORES_NUM > 1 || configNUMBER_OF_CORES > 1
                if (strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE0") == 0) {
                    idle0_percentage = (int32_t)ulStatsAsPercentage;
                } else if (strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE1") == 0) {
                    idle1_percentage = (int32_t)ulStatsAsPercentage;
                } else if (strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE") == 0) {
                    // Newer FreeRTOS SMP ports name both idle tasks "IDLE"
                    if (idle0_percentage < 0) {
                        idle0_percentage = (int32_t)ulStatsAsPercentage;
                    } else if (idle1_percentage < 0) {
                        idle1_percentage = (int32_t)ulStatsAsPercentage;
                    }
                }
#else
                if (strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE") == 0 ||
                    strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE0") == 0) {
                    idle0_percentage = (int32_t)ulStatsAsPercentage;
                }
#endif
            }

#if defined ARDUINO
            LOG_TRACE("=========================================================");
#else
            APP_LOGI(TAG, "=========================================================");
#endif

            postCpuLoad(0, idle0_percentage);

#if SOC_CPU_CORES_NUM > 1 || configNUMBER_OF_CORES > 1
            postCpuLoad(1, idle1_percentage);
#endif

            // Update snapshots for the next computation window
            ulLastTotalRunTime = ulTotalRunTime;
            uxLastArraySize = uxArraySize;
            for (UBaseType_t i = 0; i < uxArraySize; i++) {
                pxLastStatsArray[i].xHandle = pxTaskStatusArray[i].xHandle;
                strncpy(pxLastStatsArray[i].pcTaskName, pxTaskStatusArray[i].pcTaskName, configMAX_TASK_NAME_LEN);
                pxLastStatsArray[i].ulLastRunTimeCounter = pxTaskStatusArray[i].ulRunTimeCounter;
            }
        }
    }

    vTaskDelete(NULL);
}

// #define STATS_BUF_SIZE 1024
// void CLASSNAME::run(void *pvParameters)
// {
//     static char statsBuffer[STATS_BUF_SIZE];  

//     while(true)
//     {
//         vTaskDelay(pdMS_TO_TICKS(PROFILER_REPORT_INTERVAL)); 
//         vTaskGetRunTimeStats(statsBuffer);
        
//         APP_LOGI(TAG, 
//             "\n========================================================="
//             "\nFreeRTOS %s CPU Usage Monitor: %d core(s)"
//             "\n========================================================="
//             "\nTask Name       Abs Time (us)   CPU Share (%%)"
//             "\n---------------------------------------------------------"
//             "\n%s"
//             "=========================================================",
//             tskKERNEL_VERSION_NUMBER, configNUMBER_OF_CORES, statsBuffer
//         );

//     } 
// } 

void CLASSNAME::start(void)
{
    TaskHandle_t taskHandle = nullptr;
    xTaskCreate(run,  
                TASK_NAME,  
                TASK_STACK_SIZE,  
                NULL,  
                TASK_PRIORITY,  
                &taskHandle);
#if (configNUMBER_OF_CORES > 1) 
    if(taskHandle != nullptr)
    {
        vTaskCoreAffinitySet(taskHandle, uxCoreAffinityMask); // Set the core affinity mask for the task, i.e. set task on running core
    }
#endif

}
#endif