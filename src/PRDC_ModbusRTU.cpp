/**
 * PRDC_ModbusRTU.cpp - Modbus RTU communication protocol
 * Modbus RTU client implemented in Arduino library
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

#include "PRDC_ModbusRTU.h"

// attach() function
// Attach the serial communication stream
// --------------------
void PRDC_ModbusRTU::attach(Stream& stream) {
  _serial = &stream;
  _codec.cancel();
  _received = false;
}

// sendData() function
// Send one register read or write request
// --------------------
bool PRDC_ModbusRTU::sendData(uint8_t address, uint8_t function,
    uint16_t reg, uint16_t data) {
  if(!_serial) {
    return false;
  }
  uint8_t packet[8];
  size_t size = _codec.encode(packet, address, function, reg, data);
  if(!size) {
    return false;
  }
  _received = false;
  if(_serial->write(packet, size) != size) {
    _codec.cancel();
    return false;
  }
  return true;
}

// availableData() function
// Get number of available bytes
// --------------------
uint32_t PRDC_ModbusRTU::availableData() {
  if(!_serial) {
    return 0;
  }
  int available = _serial->available();
  return available > 0 ? available : 0;
}

// readData() function
// Read one matched response, including protocol exceptions
// --------------------
bool PRDC_ModbusRTU::readData() {
  _received = false;
  uint32_t available = availableData();
  while(available--) {
    int byte = _serial->read();
    if(byte < 0) {
      break;
    }
    if(_codec.feed(static_cast<uint8_t>(byte))) {
      _received = true;
      return true;
    }
  }
  return false;
}

// flushInput() function
// Discard buffered input and cancel the pending response
// --------------------
void PRDC_ModbusRTU::flushInput() {
  uint32_t available = availableData();
  while(available--) {
    if(_serial->read() < 0) {
      break;
    }
  }
  _codec.cancel();
  _received = false;
}

// resetFrame() function
// Discard an incomplete frame after a transport-detected receive gap
// --------------------
void PRDC_ModbusRTU::resetFrame() {
  _codec.resetFrame();
  _received = false;
}

// Response data and diagnostic counters
// --------------------
bool PRDC_ModbusRTU::hasData() const {
  return _received && !_codec.rejected && _codec.registerCount() > 0;
}

bool PRDC_ModbusRTU::isException() const {
  return _received && _codec.rejected;
}

uint8_t PRDC_ModbusRTU::exceptionCode() const {
  return isException() ? _codec.exceptionCode : 0;
}

uint16_t PRDC_ModbusRTU::registerCount() const {
  return hasData() ? _codec.registerCount() : 0;
}

uint16_t PRDC_ModbusRTU::registerValue(uint16_t index) const {
  return hasData() ? _codec.registerValue(index) : 0;
}

uint32_t PRDC_ModbusRTU::validFrames() const {
  return _codec.valid;
}

uint32_t PRDC_ModbusRTU::invalidFrames() const {
  return _codec.bad;
}

uint32_t PRDC_ModbusRTU::unrelatedBytes() const {
  return _codec.unrelated;
}
