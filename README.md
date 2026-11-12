# PR-DC Modbus RTU Protocol implemented in Arduino library

Modbus RTU Protocol for communication over RS485 implemented in Arduino library.
This library makes it possible to read and write device registers through a
serial communication stream. Its structure and serial interface follow
[PRDC_FreePort](https://github.com/PR-DC/PRDC_FreePort).

Supported functions are read holding registers (03) and write single register
(06), with CRC-16 validation, matched responses and protocol exception reporting.
This is a client library; server mode, Modbus TCP and other function codes are
not implemented. Device register maps and control policies belong in the device
driver, such as `PRDC_VFD_ENC_EN600`.

## Requirements
[Arduino](https://www.arduino.cc/)<br>

The Arduino interface accepts any `Stream`, including HardwareSerial,
SoftwareSerial and compatible RS485 libraries. It does not include or require
SoftwareSerial unless the application uses it.

The supplied STM32 RS485 example requires
[PRDC_RS485HD_STM32](https://github.com/PR-DC/PRDC_RS485HD_STM32).
The packet codec can also be used with C++11 without Arduino.

## Installation
Clone the repository to the Arduino libraries folder.

For example, on the Windows OS path is:
```
C:\Users\{User}\Documents\Arduino\libraries
```

For more information please visit: https://www.arduino.cc/en/guide/libraries#toc5

## Usage

For usage please check the provided `test_ModbusRTU` example. It follows the
FreePort example's UART/RS485 setup and reads an EN600's status and alarm.
Change the pins, baud rate, address and registers to match your hardware.

```cpp
#include <PRDC_ModbusRTU.h>

PRDC_ModbusRTU device;

void setup() {
  Serial1.begin(57600, SERIAL_8E1);
  device.attach(Serial1);
  device.sendData(1, PRDC_ModbusRTU_READ_HOLDING_REGISTERS, 0x0100, 2);
}

void loop() {
  if(device.readData()) {
    if(device.isException()) {
      uint8_t error = device.exceptionCode();
      // Handle the device's exception code.
      (void)error;
    } else if(device.hasData()) {
      uint16_t first = device.registerValue(0);
      uint16_t second = device.registerValue(1);
      // Use the received register values.
      (void)first;
      (void)second;
    }
  }
}
```

For RS485, attach the RS485 `Stream` instead of a raw UART so it controls the
transceiver's DE and /RE signals. `sendData()` emits one complete eight-byte
request through the stream's buffer-write operation.

| Method | Purpose |
| --- | --- |
| `attach(Stream&)` | Attach or replace the communication stream; cancel old reception. |
| `sendData(address, function, reg, data)` | Send a request; `data` is register count for 03 or register value for 06. Returns false for invalid arguments, no stream or a short write. |
| `readData()` | Poll buffered bytes; return true for one complete, matched, CRC-valid reply, including exceptions. |
| `availableData()` | Return the number of buffered input bytes. |
| `flushInput()` | Discard buffered bytes and cancel the pending response. |
| `resetFrame()` | Discard an incomplete frame after a detected gap, keeping the pending request. |
| `hasData()` | Check whether the last successful `readData()` returned register data. |
| `isException()` / `exceptionCode()` | Check a protocol exception and read its code. |
| `registerCount()` / `registerValue(index)` | Read the reply's register count and values. |
| `validFrames()` / `invalidFrames()` / `unrelatedBytes()` | Read accepted-frame, CRC/length-reject and unrelated-input counters. |

Consume response values before the next `readData()`, `sendData()`,
`resetFrame()`, `flushInput()` or `attach()` call. `hasData()` becomes false when
`readData()` returns false. A protocol exception makes `readData()` return true,
`isException()` true and `hasData()` false.

Addresses are 1..247; broadcasts are not supported. Register addresses are raw,
zero-based wire addresses. Only one transaction may be outstanding. Finish or
expire/drain a read before starting another: RTU read replies do not echo their
register address. The library does not resend writes automatically.

The application/transport owns baud rate, parity, transmit-enable control,
transmit completion, inter-frame silence, inter-character gap detection,
timeouts and retries. After a receive gap, call `resetFrame()`; after a timeout,
drain/cancel with `flushInput()` before a new request. The supplied example uses
a one-second polling interval and a 400 ms response timeout.

### Receive buffer

`ModbusRTU_MAX_REGISTERS` defaults to 125, the supported maximum per read. To
reduce memory, define it globally for the sketch **and library** compiler flags,
for example `-DModbusRTU_MAX_REGISTERS=2`. A sketch-only `#define` is insufficient
because the `.cpp` file must use the same class layout. The SB build sets this
flag in `build_opt.h`. There is no dynamic allocation.

### Portable codec

`src/PRDC_ModbusRTUCodec.h` contains the UART-independent packet parser. Include
it directly and use `PRDC_ModbusRTUCodec<2>` for a two-register buffer, or another
capacity from 1 to 125. `encode()` builds an eight-byte request, `feed()` accepts
one received byte, and `registerValue()` reads a completed response. `cancel()`
abandons the pending request; `resetFrame()` discards only a partial frame.
The same timing and transaction rules apply as with the Arduino interface.

## Tests

Run `powershell -File tests/run.ps1` with a C++11 compiler. The suite checks
captured response/CRC fixtures, request limits, partial frames, exceptions,
write echoes, maximum read size, Stream I/O, short writes and cancellation.
The EN600 repository separately tests FreePort and Modbus driver integration.
Real-device evidence for the original RTU implementation is separate from native
tests of this Stream-interface refactor.

Protocol references: [Modbus Organization specifications](https://www.modbus.org/modbus-specifications).

## License
Copyright (C) 2026 PR-DC <info@pr-dc.com>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as
published by the Free Software Foundation, either version 3 of the
License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
