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
#include "hardware/i2c.h"

#include "./ThreadGui.h"
#include "../AppDef.h"
#include "../AppContext.h"
#include "../AppVersion.h"
#include "../pins.h"
#include "../util/os.h"
// #include "../util/chip_info.h"


// Core library and optional renderer modules
#include "src/lib/pico-ssd1306/ssd1306.h"
#include "src/lib/pico-ssd1306/textRenderer/TextRenderer.h"
#include "src/lib/pico-ssd1306/shapeRenderer/ShapeRenderer.h"

// Define I2C settings 
#define I2C_PORT i2c1
#define I2C_SPEED (400 * 1000) // I2C at 400kHz (or 1000000 for 1MHz)
#define I2C_SDA PIN_I2C1_SDA
#define I2C_SCL PIN_I2C1_SCL
#define OLED_ADDR 0x3C // Change to 0x3D if your screen uses 0x3D



#if defined ARDUINO 
// #if defined ARDUINO_ARCH_ESP32
// #include "esp_log.h"

#elif defined ARDUPROF_PICO_C
#include "../AppLog.h"
static const char *TAG = STR(CLASSNAME);

#elif defined ESP_PLATFORM
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "../AppLog.h"
static const char *TAG = STR(CLASSNAME);

#endif


////////////////////////////////////////////////////////////////////////////////////////////
#define TEXT_APP_VER_X 0
#define TEXT_APP_VER_Y 0

#define TEXT_CPU0_LOAD_X 0
#define TEXT_CPU0_LOAD_Y 10
#define TEXT_CPU1_LOAD_X 64
#define TEXT_CPU1_LOAD_Y 10

#define PROGRESS_BAR_X 0
#define PROGRESS_BAR_Y 22
#define PROGRESS_BAR_W 128
#define PROGRESS_BAR_H 10

////////////////////////////////////////////////////////////////////////////////////////////

#if defined ARDUPROF_FREERTOS

#if defined ARDUINO_ARCH_RP2040 || defined ARDUPROF_PICO_C
////////////////////////////////////////////////////////////////////////////////////////////
// Thread for Pi Pico/Pico2 (RP2040/RP2350) FreeRTOS
////////////////////////////////////////////////////////////////////////////////////////////
// static constexpr UBaseType_t uxCoreAffinityMask = ((1 << 0)); // task only run on core 0
static constexpr UBaseType_t uxCoreAffinityMask = ((1 << 1)); // task only run on core 1
// static constexpr uxCoreAffinityMask = ( ( 1 << 0 ) | ( 1 << 2 ) );  // e.g. task can only run on core 0 and core 2

#elif defined ARDUINO_ARCH_ESP32
////////////////////////////////////////////////////////////////////////////////////////////
// Thread for Arduino ESP32
////////////////////////////////////////////////////////////////////////////////////////////
#define RUNNING_CORE ARDUINO_RUNNING_CORE

#elif defined ESP_PLATFORM
////////////////////////////////////////////////////////////////////////////////////////////
// Thread for ESP-IDF ESP32
////////////////////////////////////////////////////////////////////////////////////////////
// #define RUNNING_CORE 0 // dedicate core 0 for Thread
#define RUNNING_CORE 1 // dedicate core 1 for Thread

#endif

#define TASK_NAME STR(CLASSNAME)
#define TASK_STACK_SIZE (4096 / sizeof(StackType_t))
#define TASK_PRIORITY 6    // Priority, (configMAX_PRIORITIES - 1) being the highest, and 0 being the lowest.
#define TASK_QUEUE_SIZE 16 // message queue size for app task
static_assert(TASK_PRIORITY <= configMAX_PRIORITIES, "TASK_PRIORITY exceeds configMAX_PRIORITIES");

#define TASK_INIT_NAME "taskDelayInit"
#define TASK_INIT_STACK_SIZE (4096 / sizeof(StackType_t))
#define TASK_INIT_PRIORITY 0
static_assert(TASK_INIT_PRIORITY <= configMAX_PRIORITIES, "TASK_INIT_PRIORITY exceeds configMAX_PRIORITIES");

static uint8_t ucQueueStorageArea[TASK_QUEUE_SIZE * sizeof(Message)] __ALIGNED(portBYTE_ALIGNMENT);
static StaticQueue_t xStaticQueue;

static StackType_t xStack[TASK_STACK_SIZE] __ALIGNED(portBYTE_ALIGNMENT);
static StaticTask_t xTaskBuffer;

///////////////////////////////////////////////////////////////////////
void CLASSNAME::start(void *ctx)
{
    auto core = os::getRunningCore();
    auto freeHeapSize = os::getFreeHeapSize();
#if defined ARDUINO
    LOG_TRACE("core", core, ", priority=", prio, ", free heap size=", freeHeapSize);
#elif defined ESP_PLATFORM    
    APP_LOGD(TAG, "%s: core %d, priority=%d, free heap size=%lu", __func__, core, prio, freeHeapSize);
#elif defined(ARDUPROF_PICO_C)
    // note: priority is invalid before starting schedular
    APP_LOGD(TAG, "%s: core %d, free heap size=%lu", __func__, core, freeHeapSize);
#endif 

    ThreadBase::start(ctx);

#if defined ARDUINO_ARCH_RP2040 || defined ARDUPROF_PICO_C
    _taskHandle = xTaskCreateStatic(
        [](void *instance)
        { static_cast<ThreadBase *>(instance)->run(); },
        TASK_NAME,
        TASK_STACK_SIZE,    // This stack size can be checked & adjusted by reading the Stack Highwater
        this,
        TASK_PRIORITY,      // Priority, (configMAX_PRIORITIES - 1) being the highest, and 0 being the lowest.
        xStack,
        &xTaskBuffer);
    configASSERT(_taskHandle);
    vTaskCoreAffinitySet(_taskHandle, uxCoreAffinityMask); // Set the core affinity mask for the task, i.e. set task on running core

#elif defined ESP_PLATFORM
    _taskHandle = xTaskCreateStaticPinnedToCore(
        [](void *instance) { static_cast<ThreadBase *>(instance)->run(); },
        TASK_NAME,
        TASK_STACK_SIZE,    // This stack size can be checked & adjusted by reading the Stack Highwater
        this,
        TASK_PRIORITY,      // Priority, with 3 (configMAX_PRIORITIES - 1) being the highest, and 0 being the lowest.
        xStack, &xTaskBuffer, RUNNING_CORE);
#endif
}

#elif defined ARDUPROF_MBED && defined ARDUINO_ARCH_MBED_RP2040
////////////////////////////////////////////////////////////////////////////////////////////
// Thread for Pi Pico (RP2040) Mbed OS
////////////////////////////////////////////////////////////////////////////////////////////
#define THREAD_QUEUE_SIZE (64 * EVENTS_EVENT_SIZE) // message queue size for app thread
#include "../util/util.h"
/////////////////////////////////////////////////////////////////////////////
// use static threadQueue instead of heap
static events::EventQueue threadQueue(THREAD_QUEUE_SIZE);

// /////////////////////////////////////////////////////////////////////////////
void CLASSNAME::start(void *ctx)
{
    LOG_TRACE("core", get_core_num(), ", ctx=(hex)", DebugLogBase::HEX, (uint32_t)ctx);
    ThreadBase::start(ctx);
}

#endif

/////////////////////////////////////////////////////////////////////////////
CLASSNAME& CLASSNAME::getInstance()
{
    static CLASSNAME instance; // Guaranteed thread-safe initialization in C++ 11+
    return instance;
}

CLASSNAME::CLASSNAME() : 
#if defined ARDUPROF_FREERTOS
                        ardufreertos::ThreadBase(TASK_QUEUE_SIZE, ucQueueStorageArea, &xStaticQueue),
                        _handlerMap(),
                        _timer1Hz("Timer 1Hz", pdMS_TO_TICKS(1000),
                            [](TimerHandle_t xTimer) {
                                getInstance().postEvent(EventSystem, SysSoftwareTimer, 0, (uint32_t)xTimer);
                            }),
#elif defined ARDUPROF_MBED && defined ARDUINO_ARCH_MBED_RP2040
                         ardumbedos::ThreadBase(&threadQueue),
                        //  ardumbedos::ThreadBase(THREAD_QUEUE_SIZE),  // threadQueue is dynamically allocate from heap
                        _handlerMap(),
                        _timer1Hz(queue(), 1000ms, [](int id)
                                   {
                                        getInstance().postEvent(EventSystem, SysSoftwareTimer, 0, (uint32_t)xTimer);
                                   }),
#endif
                        _oled(nullptr)
{
    _handlerMap = {
        __EVENT_MAP(CLASSNAME, EventApp),
        __EVENT_MAP(CLASSNAME, EventSystem),
        __EVENT_MAP(CLASSNAME, EventNull), // {EventNull, &CLASSNAME::handlerEventNull},
    };
}

void CLASSNAME::setup(void)
{
    auto core = os::getRunningCore();
    auto prio = os::getPriority();
    auto freeHeapSize = os::getFreeHeapSize();
#if defined ARDUINO
    LOG_TRACE("core", core, ", priority=", prio, ", free heap size=", freeHeapSize);
#else
    APP_LOGD(TAG, "%s: core %d, priority=%d, free heap size=%lu", __func__, core, prio, freeHeapSize);
#endif  

    ThreadBase::setup();

    if(!initOled())
    {
        _isDone = true;
        return;
    }

    displayAppVersion();
    updateCpuLoad(0, -1);
    updateCpuLoad(1, -1);

    _timer1Hz.start();
    // _timer1Hz.stop();

    // vTaskDelay(pdMS_TO_TICKS(1000));
}

/////////////////////////////////////////////////////////////////////////////
void CLASSNAME::onMessage(const Message &msg)
{
    // LOG_TRACE("event=", msg.event, ", iParam=", msg.iParam, ", uParam=", msg.uParam, ", lParam=", msg.lParam);
    auto func = _handlerMap[msg.event];
    if (func)
    {
        (this->*func)(msg);
    }
    else
    {
        APP_LOGW(TAG, "%s: Unsupported event=%d, iParam=%d, uParam=%d, lParam=%lu",  __func__, msg.event, msg.iParam, msg.uParam, msg.lParam);
    }
}

/////////////////////////////////////////////////////////////////////////////
__EVENT_FUNC_DEFINITION(CLASSNAME, EventApp, msg) // void CLASSNAME::handlerEventApp(const Message &msg)
{
    auto src = static_cast<AppTriggerSource>(msg.iParam);
    switch (src)
    {
    // case AppButton:
    //     handlerButton(msg);
    //     break;
    default:
        APP_LOGW(TAG, "%s: Unsupported src=%d, uParam=%u, lParam=%lu", __func__, src, msg.uParam, msg.lParam);
        break;
    }
}

__EVENT_FUNC_DEFINITION(CLASSNAME, EventSystem, msg) // void CLASSNAME::handlerEventSystem(const Message &msg)
{
    // LOG_TRACE("EventSystem(", msg.event, "), iParam = ", msg.iParam, ", uParam = ", msg.uParam, ", lParam = ", msg.lParam);
    enum SystemTriggerSource src = static_cast<SystemTriggerSource>(msg.iParam);
    switch (src)
    {
    case SysSoftwareTimer:
        handlerSoftwareTimer((TimerHandle_t)(msg.lParam));
        break;
    case SysCpuLoad:
    {
        handlerCpuLoad(msg);
        break;
    }
    default:
        APP_LOGW(TAG, "%s: unsupported SystemTriggerSource=%d", __func__, src);
        break;
    }
}

// define EventNull handler
__EVENT_FUNC_DEFINITION(CLASSNAME, EventNull, msg) // void CLASSNAME::handlerEventNull(const Message &msg)
{
    APP_LOGV(TAG, "%s: EventNull(%d), iParam=%d, uParam=%u, lParam=%lu", __func__, msg.event, msg.iParam, msg.uParam, msg.lParam);
}
/////////////////////////////////////////////////////////////////////////////
void CLASSNAME::handlerSoftwareTimer(TimerHandle_t xTimer)
{
    if (xTimer == _timer1Hz.timer())
    {
        APP_LOGV(TAG, "%s: _timer1Hz", __func__);

        static uint16_t percentage = 0;
        updateProgressBar(percentage++);
        percentage = percentage >= 100? 0 : percentage+9;

        // auto ctx = reinterpret_cast<AppContext *>(context());
        // postEvent(ctx->queueMain, EventNull);
    }
    else
    {
        APP_LOGW(TAG, "%s: unsupported timer handle=%p", __func__, xTimer);
    }
}

void CLASSNAME::handlerCpuLoad(const Message &msg)
{
    int16_t cpu = msg.uParam;
    int32_t load = (int32_t)(msg.lParam);
    updateCpuLoad(cpu, load);
}

/////////////////////////////////////////////////////////////////////////////
bool CLASSNAME::initOled(void)
{
    i2c_init(I2C_PORT, I2C_SPEED);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    // Short delay to allow OLED power-up
    vTaskDelay(pdMS_TO_TICKS(100));

    _oled = new pico_ssd1306::SSD1306(I2C_PORT, OLED_ADDR, pico_ssd1306::Size::W128xH32);
    if(!_oled)
    {
        return false;
    }

    // Optional: fix upside-down screen orientation
    _oled->setOrientation(0);
    
    return true;
}


void CLASSNAME::updateCpuLoad(int16_t cpu, int32_t load)
{
    char sBuf[32];
    if(load >= 0)
    {
        snprintf(sBuf, sizeof(sBuf), "CPU%1d:%3lu%%", cpu, load);
    }
    else
    {
        snprintf(sBuf, sizeof(sBuf), "CPU%1d:---%%", cpu);
    }
    // LOG_TRACE(sBuf);
    APP_LOGD(TAG, "%s: %s", __func__, sBuf);

    auto x = cpu==0? TEXT_CPU0_LOAD_X : TEXT_CPU1_LOAD_X;
    auto y = cpu==0? TEXT_CPU0_LOAD_Y : TEXT_CPU1_LOAD_Y;
    pico_ssd1306::drawText(_oled, font_5x8, sBuf, x, y, pico_ssd1306::WriteMode::SET);
    _oled->sendBuffer();
}

void CLASSNAME::displayAppVersion(void)
{
    char sBuf[32];
    snprintf(sBuf, sizeof(sBuf), "App ver %s", AppVersion::getFirmwareVersionString());
    // APP_LOGD(TAG, "%s: %s", __func__, sBuf);

    pico_ssd1306::drawText(_oled, font_8x8, sBuf, TEXT_APP_VER_X, TEXT_APP_VER_Y);
    _oled->sendBuffer();
}

void CLASSNAME::updateProgressBar(uint16_t percentage)
{
    APP_LOGD(TAG, "%s: percentage=%d%%", __func__, percentage);

    int x = PROGRESS_BAR_X, y = PROGRESS_BAR_Y;
    int width = PROGRESS_BAR_W, height = PROGRESS_BAR_H;

    // Clamp percentage to 0 - 100
    if (percentage > 100) percentage = 100;

    // Draw outer border
    drawRect (_oled , x, y, x+width-1, y+height-1, pico_ssd1306::WriteMode::ADD);;

    // Calculate inner dimensions (leaving a 1px border + 1px padding)
    int innerX = x + 2;
    int innerY = y + 2;
    int maxInnerWidth = width - 4;
    int innerHeight = height - 4;

    // Calculate filled width
    int filledWidth = (maxInnerWidth * percentage) / 100;

    // Clear the entire inner area first so shrinking bars erase cleanly
    fillRect(_oled , innerX, innerY, innerX+maxInnerWidth-1, innerY+innerHeight-1, pico_ssd1306::WriteMode::SUBTRACT);

    // Draw the filled progress bar
    if (filledWidth > 0)
    {
        fillRect(_oled, innerX, innerY, innerX+filledWidth-1, innerY+innerHeight-1, pico_ssd1306::WriteMode::ADD);
    }

    _oled->sendBuffer();
}
