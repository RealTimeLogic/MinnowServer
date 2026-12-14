# Minnow Server

[Minnow Server](https://realtimelogic.com/products/sharkssl/minnow-server/) is a small web and WebSocket server written in C for microcontrollers with limited RAM and flash. Try it on your computer first. Click an LED in the browser and watch the C program switch it on. Press a key in the terminal and watch the browser respond.

**Without SharkSSL, the page and the WebSocket messages travel unencrypted.** Build the same example with [SharkSSL](https://github.com/RealTimeLogic/SharkSSL) to protect both connections with Transport Layer Security (TLS).

| Choose a build | Page | WebSocket | Repositories to put alongside `MinnowServer` |
| --- | --- | --- | --- |
| [Plain HTTP demo](#run-the-local-demo) | `http://` | `ws://` | `JSON` and `SMQ` |
| [With SharkSSL](#build-with-sharkssl) | `https://` | `wss://` | `JSON` and `SharkSSL` |

A WebSocket keeps the connection open so either side can send a message whenever something changes. The browser downloads the controls once, then JavaScript updates them in place. We call this a single-page application (SPA).

Minnow can send the [bundled page](example/src/index.c) straight from flash. The page alone, including its scripts, styles and images, takes about 41 KiB compressed. The browser expands it to about 106 KiB.

## Build on Linux

Install Git, GCC and GNU Make. Start in an empty directory. If you already have one of the repositories, use its parent directory and skip that clone command.

```sh
# Both builds use the same example and the JSON library for messages.
git clone https://github.com/RealTimeLogic/MinnowServer.git
git clone https://github.com/RealTimeLogic/JSON.git
```

Pick a build below and run its commands in the same parent directory. Both examples use `SELIB_BIND_LOOPBACK=1` so only clients on this computer can connect. If you built the example before, run `make -C MinnowServer/example/make clean` first so the compiler uses the new setting.

Use `AUTO_PACKWWW=0` to build with the bundled page in `example/src/index.c`. Otherwise, a newer file in `www/` can trigger an upload to the online packaging service.

### Run the local demo

```sh
# We use SMQ's socket code. The browser connects directly to Minnow.
git clone https://github.com/RealTimeLogic/SMQ.git
make -C MinnowServer/example/make minnow AUTO_PACKWWW=0 USE_SHARKSSL=0 XCFLAGS=-DSELIB_BIND_LOOPBACK=1
./MinnowServer/example/make/minnow
```

Open [http://localhost/](http://localhost/) if the terminal shows port 80. For any other port, include the number in the address, for example `http://localhost:8080/`. [Try the controls](#try-the-controls) once the page loads.

### Build with SharkSSL

SharkSSL includes the Minnow library. This repository supplies the browser interface and the C program that runs it. [Get MinnowServer and JSON](#build-on-linux), then put SharkSSL alongside them. Run the commands below from their parent directory. Minnow's Makefile reads the files directly from all three repositories.

If you already build your own firmware, see [how to add the example to a SharkSSL project](doc/HTTPS.md#use-an-existing-sharkssl-project).

```sh
# Skip the clone if SharkSSL is already alongside MinnowServer and JSON.
git clone https://github.com/RealTimeLogic/SharkSSL.git
make -C MinnowServer/example/make minnow AUTO_PACKWWW=0 USE_SHARKSSL=1 XCFLAGS=-DSELIB_BIND_LOOPBACK=1
./MinnowServer/example/make/minnow
```

The [Makefile](example/make/Makefile) selects SharkSSL's TLS socket library automatically if it finds `SharkSSL/src/SharkSSL.c`. With `USE_SHARKSSL=1`, a fresh build fails if SharkSSL is missing. Use `0` to select plain HTTP even if you have both libraries. Stop the example before you switch builds.

The bundled certificate names the server `device`. [Test HTTPS with curl](doc/HTTPS.md#test-the-bundled-page-with-curl) without any changes to your computer's trust settings. For browser access, [use a certificate your browser trusts](doc/HTTPS.md#use-your-own-certificate-in-a-browser).

For a local test with the name `device`, add `127.0.0.1 device` to your hosts file. Open `https://device/` for port 443 or `https://device:9443/` if the server prints 9443.

**The hosts file tells the browser where to connect. It does not make the certificate trusted.** Stop if you see a certificate warning. Anyone can download the demo private key, so never use it in a product.

## Build on Windows

The [Visual Studio solution](example/VcMake/minnow.sln) builds the HTTP example. Put `JSON` and `SMQ` alongside `MinnowServer`. For the SharkSSL build on Windows, use the [Linux instructions](#build-on-linux) in Windows Subsystem for Linux (WSL).

1. Install the Visual Studio desktop development tools for C++.
2. Open the solution and select **Release | Win32**.
3. In the project properties, add `SELIB_BIND_LOOPBACK=1` under **C/C++ > Preprocessor > Preprocessor Definitions**.
4. Run the project and open `http://localhost/`. If the terminal reports a port other than 80, include it in the address.

## Try the controls

Use the demo account `root` with the password `password` on a fresh run. Keep real passwords out of the demo. Changing a password sends both the current and new values over the connection.

1. Open **LEDs** and switch LED 1 on. The terminal should print `Set LED 1 on`.
2. In the terminal, press `b`. The browser should show LED 1 as off. The keys `B` through `E` switch the four LEDs on, and lowercase letters switch them off.
3. Open **Realtime Data** and use the up and down arrow keys in the terminal to change the simulated temperature.

![The LED controls and the server console](https://realtimelogic.com/blogmedia/MinnowServer-SPA/figure13.png)

[Follow the companion article](https://realtimelogic.com/articles/Creating-SinglePage-Apps-with-the-Minnow-Server#refex) to see how the controls work. For the exact messages exchanged by the C and JavaScript code, see the [protocol reference](doc/README.md).

## Change the web interface

You can change the page while the C program runs. When you open a file from disk, the browser needs to know where to find Minnow.

1. In [connection.js](www/js/connection.js), change `devurl` from `ws://device` to the WebSocket address of your server. Examples include `ws://localhost:8080/` and `wss://device:9443/`.
2. Open [www/index.html](www/index.html) from disk.
3. Edit the files in [www/](www/) and refresh the tab to see your changes.

When Minnow serves the page, the script uses the page's host and port and selects `ws://` for HTTP or `wss://` for HTTPS. You can use the same page for both builds.

Ready to put the page in firmware? [Package the page and rebuild Minnow](https://realtimelogic.com/articles/Creating-SinglePage-Apps-with-the-Minnow-Server#deploy). The online tool receives a copy of your web files.

## Adapt the example

- [MinnowRefPlatMain.c](example/src/MinnowRefPlatMain.c) runs the server and handles the controls. Start at `manageSetLED` to follow a click. [interactions.js](www/js/interactions.js) handles the browser side. [LED.js](www/js/LED.js) creates the switches.
- [JsonStaticAlloc.c](example/src/JsonStaticAlloc.c) shows how to parse messages using fixed buffers.
- [MSLib.h](src/MSLib.h) declares the [server API](https://realtimelogic.com/ba/doc/en/C/shark/group__MSLib.html). If you copy [MSLib.c](src/MSLib.c), keep [WsHandshake.ch](WsHandshake.ch) one directory above it.
- If the browser cannot reach the device directly, [try the optional IoT bridge](IoT/README.md). It forwards messages between the browser and device.

### Move to a board

A socket port adapts Minnow's network calls to your operating system and network stack. Choose one from [SMQ](https://github.com/RealTimeLogic/SMQ/tree/master/C/src/arch) or [SharkSSL](https://github.com/RealTimeLogic/SharkSSL/tree/main/src/arch). The ports include FreeRTOS+TCP, Harmony, INTEGRITY, lwIP, MDK, MQX, NetX, POSIX, Windows and Zephyr. The lwIP raw port uses events and can run without an operating system.

Replace the host simulator with your board's functions. The [ESP8266 notes](doc/arch/README.md) show how LED numbers map to pins.

Minnow uses `U32 baGetUnixTime(void)` to time out HTTP header reads. If your port lacks this function, implement it with a clock that advances in seconds. Certificate date checks need the current UTC time in Unix seconds. For TLS, follow [SharkSSL's board setup](https://github.com/RealTimeLogic/SharkSSL/tree/main/skills/port-sharkssl-examples), including the device's source of randomness.

### Other ways to build a device interface

Do other clients need HTTP endpoints too? See the [Barracuda Embedded Web Server WebSocket example](https://github.com/RealTimeLogic/BAS/tree/main/examples/C-WebSockets). To write server logic in Lua, try [this interface on ESP32 with Barracuda App Server](https://realtimelogic.com/articles/Your-First-Embedded-Single-Page-Application).

See the [license options](LICENSE) and [certificate management guide](https://realtimelogic.com/articles/Certificate-Management-for-Embedded-Systems) before shipping a product.
