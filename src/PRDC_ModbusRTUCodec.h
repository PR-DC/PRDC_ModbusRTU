/**
 * PRDC_ModbusRTUCodec.h - Modbus RTU packet encoding and decoding
 * Portable C++11 Modbus RTU client codec
 * Author: Milos Petrasinovic <mpetrasinovic@pr-dc.com>
 * PR-DC, Republic of Serbia
 * info@pr-dc.com
 *
 * --------------------
 * Copyright (C) 2026 PR-DC <info@pr-dc.com>
 *
 * This file is part of PRDC_ModbusRTU.
 *
 * PRDC_ModbusRTU is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * PRDC_ModbusRTU is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PRDC_ModbusRTU. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef _PRDC_ModbusRTUCodec_H_
#define _PRDC_ModbusRTUCodec_H_

#include <stddef.h>
#include <stdint.h>

// Size the receive buffer for the largest read the application needs.
template <uint16_t MaxRegisters = 2>
class PRDC_ModbusRTUCodec {
  static_assert(MaxRegisters >= 1 && MaxRegisters <= 125,
                "Modbus register capacity must be between 1 and 125");
public:
  uint32_t valid = 0, bad = 0, unrelated = 0;
  bool rejected = false;
  uint8_t exceptionCode = 0;

  static uint16_t crc(const uint8_t* bytes, size_t size) {
    uint16_t result = 0xffff;
    while (size--) {
      result ^= *bytes++;
      for (uint8_t bit = 0; bit < 8; ++bit)
        result = result & 1 ? (result >> 1) ^ 0xa001 : result >> 1;
    }
    return result;
  }

  // Discard a partial frame after a caller-detected receive gap or timeout.
  void resetFrame() { length = 0; wanted = 0; }

  void cancel() {
    resetFrame();
    active = false;
    receivedWords = 0;
    rejected = false;
    exceptionCode = 0;
  }

  // Emit an eight-byte request and select its expected response.
  // Supports 03 (read holding registers) and 06 (write single register).
  // Invalid arguments return zero without changing the current transaction.
  size_t encode(uint8_t* out, uint8_t unit, uint8_t function,
                uint16_t reg, uint16_t countOrValue) {
    if (!out || unit < 1 || unit > 247 || (function != 3 && function != 6))
      return 0;
    if (function == 3 && (countOrValue < 1 || countOrValue > MaxRegisters ||
        uint32_t(reg) + countOrValue > 65536UL)) return 0;
    address = unit;
    expectedFunction = function;
    expectedRegister = reg;
    expectedData = countOrValue;
    resetFrame();
    rejected = false;
    exceptionCode = 0;
    receivedWords = 0;
    active = true;
    out[0] = unit;
    out[1] = function;
    out[2] = reg >> 8;
    out[3] = reg;
    out[4] = countOrValue >> 8;
    out[5] = countOrValue;
    const uint16_t checksum = crc(out, 6);
    out[6] = checksum;
    out[7] = checksum >> 8;
    return 8;
  }

  // True only for a complete, matched, CRC-valid reply, including exceptions.
  bool feed(uint8_t byte) {
    if (!active) return false;
    if (!length && byte != address) { ++unrelated; return false; }
    data[length++] = byte;
    if (length == 2) {
      if (byte != expectedFunction && byte != (expectedFunction | 0x80)) {
        ++unrelated;
        resetFrame();
        if (byte == address) data[length++] = byte;
        return false;
      }
      wanted = byte & 0x80 ? 5 : expectedFunction == 6 ? 8 : 0;
    }
    if (length == 3 && data[1] == 3) {
      if (byte != 2 * expectedData) { ++bad; resetFrame(); return false; }
      wanted = 5 + byte;
    }
    if (!wanted || length < wanted) return false;
    length = 0;
    const uint16_t checksum = uint16_t(data[wanted - 2]) |
                              (uint16_t(data[wanted - 1]) << 8);
    if (crc(data, wanted - 2) != checksum) { ++bad; return false; }
    if (!(data[1] & 0x80) && expectedFunction == 6 &&
        (readWord(2) != expectedRegister || readWord(4) != expectedData)) {
      ++unrelated;
      return false;
    }
    rejected = (data[1] & 0x80) != 0;
    exceptionCode = rejected ? data[2] : 0;
    receivedWords = rejected ? 0 : expectedFunction == 3 ? expectedData : 1;
    ++valid;
    return true;
  }

  uint16_t registerCount() const { return receivedWords; }
  // Values remain valid until the next encode() or feed() call.
  uint16_t registerValue(uint16_t index = 0) const {
    if (index >= receivedWords) return 0;
    return expectedFunction == 3 ? readWord(3 + 2 * index) : expectedData;
  }

private:
  uint16_t readWord(uint16_t offset) const {
    return (uint16_t(data[offset]) << 8) | data[offset + 1];
  }
  // A write response is eight bytes even when the read capacity is one word.
  uint8_t data[(5 + 2 * MaxRegisters > 8) ? 5 + 2 * MaxRegisters : 8] = {};
  uint16_t length = 0, wanted = 0, receivedWords = 0;
  uint16_t expectedRegister = 0, expectedData = 0;
  uint8_t address = 1, expectedFunction = 3;
  bool active = false;
};

#endif // _PRDC_ModbusRTUCodec_H_
