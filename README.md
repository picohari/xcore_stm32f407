# XCore407i Firmware (STM32F407 + FreeRTOS + LwIP + µGFX)

Embedded firmware ecosystem for the WaveShare XCORE407I CPU board on the EVK407I motherboard.
The codebase combines STM32 HAL/CMSIS with FreeRTOS, LwIP networking and a µGFX-based UI stack.

This repository is a cleaned and refactored version of (this STM32 Project)[https://github.com/picohari/freertos_stm32f4].
It is intended to be a reference project without all work-in-progress overhead.

By time, I will port this structure to the other two controller boards, a STM32F107 and STM32F746-DISCO (Discovery board).

## Remote LinuxCNC jog controller

For my personal purpose, the project will be used to create a remote jog control unit for my (LinuxCNC)[https://linuxcnc.org/] machine controller. In the `src/app` folder, you will find the LinuxCNC configuration files `jogudp.comp` as well as `hal_cmd`. Please refer to LinuxCNC on how to set up the hardware of your machine controller.

Currently, a rotary encoder and some initial GUI screens have been implemented to test the setup. More description will follow. All communication is done over UDP - still work in progress...

## Embedded networking and graphic UI

Otherwise build your own! The FreeRTOS and LwIP substructure is ideal for networked applications, create complex graphic user interfaces with minimal effort provided by the µGFX library.
Great logging and debugging functionality through serial terminal, interactive CLI.

## Hardware Target

- CPU board: [WaveShare XCORE407I](https://www.waveshare.com/xcore407i.htm)
- Base board: [WaveShare EVK407I](https://www.waveshare.com/product/EVK407I.htm)
- MCU family: STM32F407IGHx
- ETH PHY: DP83848
- USB PHY: USB3300
- LCD controller: ILI9325-compatible (ILI93xx driver)
- Touch controller: TSC2046 (SPI)

## Project Highlights

- Full STM32F4 HAL + CMSIS integration with custom BSP glue code.
- FreeRTOS-based firmware architecture with CMSIS-RTOS2 API.
- LwIP 2.2.2 integration with HTTP server, SSI and CGI handlers.
- Custom WebSocket extension in the HTTP server path:
	- URI-based session handling (for example, /stream)
	- periodic JSON telemetry push (uptime, heap, temperature)
	- callback-based receive path with JSON command parsing and echo
- uGFX integration for EVK407I display/touch hardware via dedicated board definitions in the uGFX fork.
- Optional Vue/Vite tooling under tools/http_fs to build and test web assets and WebSocket UI pages.
- Debugging and testing tools written in Python for UDP and Websocket communication.

## Hardware setup

On my STM32F407 core board, the `TX` jumpers to the ETH-PHY had to be corrected. [TODO: Insert image]

## Where The Custom Work Is

### 1) LwIP HTTPD + WebSocket

The firmware-side HTTPD integration and WebSocket task/callback logic is in:

- src/srv/httpd/httpd_server.c
- config/lwipopts.h

Important options currently enabled:

- LWIP_HTTPD = 1
- LWIP_HTTPD_SUPPORT_WEBSOCKET = 1
- LWIP_HTTPD_CGI = 1
- LWIP_HTTPD_SSI = 1

### 2) uGFX board support for EVK407I

The project Make integration expects the custom board package via:

- lib/UGFX.mk -> include ./lib/ugfx-2.9/boards/base/STM32F407i-EVK/board.mk

This board package is maintained in my uGFX fork (submodule URL below).

## Repository Layout (short)

```text
config/      -> HAL/FreeRTOS/LwIP configuration files
drv/         -> STM32 HAL, CMSIS and board support packages
lib/         -> third-party libraries (FreeRTOS, LwIP, uGFX, ...)
src/         -> application, services, hardware drivers, RTOS tasks
src/srv/httpd/ -> HTTP server, CGI/SSI, WebSocket handling
tools/http_fs/ -> web tooling (Vue/Vite) for HTTP/UI assets
ld/          -> linker script
```

## Forks And Submodules

This repository is set up to use my forked upstream components:

- LwIP fork submodule: https://github.com/picohari/lwip.git
- uGFX fork submodule: https://github.com/picohari/ugfx.git

Initialize/update submodules after clone:

```bash
git submodule update --init --recursive
```

Note:
If lib/ugfx-2.9 appears empty, submodules were not initialized yet.

## Build

Toolchain requirements:

- arm-none-eabi-gcc toolchain
- GNU Make

Build firmware:

```bash
make
```

Artifacts are generated under:

- build/stm32f4-firmware.elf
- build/stm32f4-firmware.hex
- build/stm32f4-firmware.bin

## Flashing and debugging

One great way to program and debug the STM32 MCU is [OpenOCD](https://openocd.org/). I've included the `tools/vscode/launch.json` into the git repo, copy that file to your local `.vscode` folder. This will enable the gdb debugging features of VS Code via OpenOCD.

## Networking Defaults

Current default static IP is configured in config/config.h:

- IP: 192.168.0.164
- Netmask: 255.255.255.0
- Gateway: 192.168.0.1

The WebSocket stream endpoint is handled at:

- /stream

## Web UI Tooling (optional)

The tooling project in tools/http_fs can be used for WebSocket UI testing and asset workflows.

```bash
cd tools/http_fs
npm install
npm run dev
```

## License And Third-Party Code

This repository contains and integrates third-party code (ST HAL/CMSIS, FreeRTOS, LwIP, uGFX, FatFs).
Please refer to each component's original license files in the corresponding folders.
