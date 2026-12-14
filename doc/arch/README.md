# Adapting the example to an ESP8266

These files show how to replace the desktop simulator with board functions for an ESP8266 running FreeRTOS and lwIP. Start with the [host example](../../README.md#build-on-linux) so you can try the controls before you connect any hardware.

## Follow an LED from the browser to a pin

When you click a switch, `manageSetLED` in [MinnowRefPlatMain.c](../../example/src/MinnowRefPlatMain.c) calls `setLed`. In [LedHwIntf.c](LedHwIntf.c), `ledInfo` associates each LED with the name, color and number the browser displays. `_setLed` translates that number into a pin change.

| LED ID | Board label | Pin | Level that turns it on |
| --- | --- | --- | --- |
| 1 | D0, built-in LED | GPIO 16 | Low |
| 2 | D6 | GPIO 12 | High |
| 3 | D7 | GPIO 13 | High |
| 4 | D8 | GPIO 15 | High |

Check the pin names and wiring for your board. Update `initLED`, `ledInfo` and `_setLed` together. If your board has buttons, implement `setLedFromDevice` to report their changes to the browser.

## What to bring into your board project

- [EspMain.c](EspMain.c) illustrates startup, Wi-Fi setup and the call to `mainTask`. A TLS port also needs a suitable source of randomness before it starts the server. See [SharkSSL's porting instructions](https://github.com/RealTimeLogic/SharkSSL/tree/main/skills/port-sharkssl-examples).
- [MinnowHwIntf.c](MinnowHwIntf.c) simulates the temperature. It uses fixed demo credentials and leaves credential changes and firmware storage unimplemented.
- The [Makefile](Makefile) and [ms.sh](ms.sh) target the ESP8266 SharkSSL development environment. The Makefile refers to `example/src/main.c`. The current entry point is [example/src/MinnowRefPlatMain.c](../../example/src/MinnowRefPlatMain.c). Adapt the file list and board dependencies before building. The [host Makefile](../../example/make/Makefile) shows the current source files.
- The [bundled page](../../example/src/index.c) is ready to compile. See [how to package a changed interface](../../README.md#change-the-web-interface) after you edit it.

Use the board's network address to reach the server. When you enable TLS, use a hostname that resolves to the board and matches a [trusted certificate](../HTTPS.md#use-your-own-certificate-in-a-browser). The virtual machine running the development tools has its own address.

The [ESP8266 video](https://youtu.be/mAY2CpjYRLU) and [walkthrough](https://www.embedded.com/?p=4461577) illustrate the hardware setup. For ESP32, see [the ESP32 development environment](https://realtimelogic.com/downloads/sharkssl/ESP32/) and [the Lua version of the interface](https://realtimelogic.com/articles/Your-First-Embedded-Single-Page-Application).
