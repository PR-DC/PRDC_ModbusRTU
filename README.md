# PRDC_ModbusRTU

Small, header-only C++11 Modbus RTU client codec. It has no Arduino, STM32,
UART or EN600 dependency and uses no dynamic allocation. Supported operations
are function 03 (read holding registers) and 06 (write a single register).
This is a framing library, not a server implementation or a complete Modbus stack.

```cpp
#include <PRDC_ModbusRTU.h>

PRDC_ModbusRTU<2> modbus; // Up to two registers per read; capacity 1..125.
uint8_t request[8];
size_t size = modbus.encode(request, 1, 3, 0x0100, 2);
// Send request[0..size) through the application's RS485 transport.
// Feed each received byte:
if (modbus.feed(receivedByte)) {
  if (modbus.rejected) {
    // Handle modbus.exceptionCode.
  } else {
    uint16_t first = modbus.registerValue(0);
    uint16_t second = modbus.registerValue(1);
  }
}
```

`encode()` returns eight bytes, or zero for an invalid unit, unsupported function,
null output, excessive read size or a read extending beyond register 65535.
The caller must supply an eight-byte output buffer. Unit addresses are 1..247;
broadcast requests are intentionally unsupported because this codec expects replies.
Only one transaction can be outstanding per instance. Register addresses are raw
zero-based wire addresses; device manuals determine their meaning.

`feed()` returns true only for a complete reply with the expected unit/function,
expected read byte count or exact write echo, and a valid CRC. Exceptions are
returned explicitly. `valid`, `bad` and `unrelated` count accepted replies,
CRC/length rejects and unrelated input respectively. Consume register values
before feeding more bytes; the receive buffer is reused.

The caller owns UART settings, transmit-enable control, transmit completion,
inter-frame silence, inter-character gap detection, transaction deadlines and
retry policy. Call `resetFrame()` to discard an incomplete response after a gap
or timeout. A new `encode()` also clears partial reception and response metadata.
This design allows polling, interrupts or DMA without binding the codec to one MCU.
An RTU read reply does not echo its register address: the caller must finish or
expire/drain the current transaction before starting another read.

Device-specific register maps, motor safety checks and fault interpretation belong
in the device driver. EN600 integration lives in `PRDC_VFD_ENC_EN600`.

Run `powershell -File tests/run.ps1` for native regression tests.
Protocol references: [Modbus Organization specifications](https://www.modbus.org/modbus-specifications).

Licensed under LGPL-3.0-or-later; see `LICENSE`.
