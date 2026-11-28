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
#pragma once
#include <map>

#include "../ArduProfApp.h"
#include "../AppEvent.h"
#include "../peripheral/LedBuildin.h"

#undef CLASSNAME
#define CLASSNAME ThreadGui

namespace pico_ssd1306 {
    class SSD1306;
}

////////////////////////////////////////////////////////////////////////////////////////////
class CLASSNAME : public NAMESPACE::ThreadBase
{
private:
    CLASSNAME();

public:
    CLASSNAME(const CLASSNAME&) = delete;
    CLASSNAME& operator=(const CLASSNAME&) = delete;
    static CLASSNAME& getInstance();

    virtual void start(void *);
    virtual void onMessage(const Message &msg);

protected:
    typedef void (CLASSNAME::*handlerFunc)(const Message &);
    std::map<int16_t, handlerFunc> _handlerMap;

private:
    NAMESPACE::PeriodicTimer _timer1Hz;

    pico_ssd1306::SSD1306 *_oled;

    virtual void setup(void);
    void handlerSoftwareTimer(TimerHandle_t xTimer);

    void handlerCpuLoad(const Message &msg);

    bool initOled(void);
    void updateCpuLoad(int16_t cpu, int32_t load);
    void displayAppVersion(void);
    void updateProgressBar(uint16_t percentage);

    ///////////////////////////////////////////////////////////////////////
    // declare event handler
    ///////////////////////////////////////////////////////////////////////
    __EVENT_FUNC_DECLARATION(EventApp)
    __EVENT_FUNC_DECLARATION(EventSystem)
    __EVENT_FUNC_DECLARATION(EventNull) // void handlerEventNull(const Message &msg);
};
