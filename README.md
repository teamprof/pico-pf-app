## Pico/Pico2 profiler app running on FreeRTOS SMP

During Pi Pico/Pico2 SoC development, running your application alongside a profiler offers invaluable insights into code efficiency and execution bottlenecks on physical hardware. By pinpointing resource-heavy tasks and excessive processing loops early, you can optimize your code to eliminate CPU overloading and maintain smooth system performance.

To monitor these metrics in real time without relying on a serial console, you can pair your setup with an I2C SSD1306 OLED display. Rendering live CPU load percentages on the screen provides immediate visual feedback during hardware testing, making it easy to spot sudden processing spikes as you interact with the device.

[![License: GPL v3](https://img.shields.io/badge/License-GPL_v3-blue.svg)](https://github.com/teamprof/ArduProf/blob/main/LICENSE)

<a href="https://www.buymeacoffee.com/teamprof" target="_blank"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy Me A Coffee" style="height: 28px !important;width: 108px !important;" ></a>


---
## supported Hardware (Pi Pico/Pico2)
The following boards are supported by this project:
- [Raspberry Pi Pico](https://www.raspberrypi.com/documentation/microcontrollers/raspberry-pi-pico.html)
- [W5100S-EVB-Pico](https://www.wiznet.io/product-item/w5100s-evb-pico/)
- [WizFi360-EVB-Pico](https://www.wiznet.io/product-item/wizfi360-evb-pico/)
- [Raspberry Pi Pico2](https://www.raspberrypi.com/products/raspberry-pi-pico-2/)

- [0.91" I2C OLED](https://www.waveshare.com/wiki/0.91inch_OLED_Module)
- [(optional) USB-to-UART adapter](https://www.waveshare.com/product/accessories/adapters-cables-antennas/usb/usb-to-4-pin-wire.htm)


## Pin assignment

| Pi Pico/Pico2 pin | 0.91" OLED 128x32 | remarks     |
| ------------ | ---------- | ----------- |
| GND          | GND        |             |
| 3V3          | VCC        | 3.3V        |
| GPIO3        | SCL        | I2C1 SCL    |
| GPIO2        | SDA        | I2C1 SDA    |

---
## Software setup 
- Install [Pico C SDK](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html)

---
## Build Pico/Pico2 app by Pico C SDK
- Clone this repo  
```
git clone https://github.com/teamprof/pico-pf-app.git 
```

- Download submodule  
```
cd pico-pf-app
git submodule update --init --recursive

```

- Build the firmware by clicking "Compile" at the bottom bar  
If everything goes smoothly, you should see the following screen.  
[![build-pico-app](./assets/build-pico-app.png)](https://github.com/teamprof/pico-pf-app/blob/main/assets/build-pico-app.png)


### Flash firmware 
- Press and hold the BOOTSEL button on the Pi Pico/Pico2.
- Plug the USB cable into the Pico/Pico2 and your PC.
- Release the BOOTSEL button after it is plugged in.
- Launch a terminal and type the following command and press ENTER.
  ```
  cp build/app.uf2 /media/teamprof/RPI-RP2    # for Pi Pico RP2040
  # cp build/app.uf2 /media/teamprof/RP2350   # for Pi Pico2 RP2350
  ```

### (Optional) View debug log via Pi Pico/Pico2 UART0
- Unplug the USB cable into the Pico/Pico2 and your PC.
- Connect the Pico/Pico2 GPIO0 (TX) to USB UART RX
- Connect the Pico/Pico2 GPIO1 (RX) to USB UART TX
- Connect the Pico/Pico2 GND to USB UART GND
- Plug the USB cable into the Pico/Pico2 and your PC.
- Launch a serial terminal (e.g. minicom) and set to 115200bps, 8N1  
If everything goes smoothly, you should see the following screen.
[![run-pico-app](./assets/run-pico-app.png)](https://github.com/teamprof/pico-pf-app/blob/main/assets/run-pico-app.png)


## Video demo
[![video Pi Pico](./assets/run-oled.png)](https://youtube.com/shorts/9jue_4AJNbs)  
Pi Pico video demo is available on [video](https://youtube.com/shorts/9jue_4AJNbs)  

---
### License
- The project is licensed under GNU GENERAL PUBLIC LICENSE Version 3
---

### Copyright
- Copyright 2026 teamprof.net@gmail.com. All rights reserved.
---



