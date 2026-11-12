/**
 * PRDC_ModbusRTU.h - Modbus RTU communication protocol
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

#ifndef _PRDC_ModbusRTU_H_
#define _PRDC_ModbusRTU_H_

#include "Arduino.h"
#include "PRDC_ModbusRTUCodec.h"

// Define globally in compiler flags to use a smaller receive buffer.
#ifndef ModbusRTU_MAX_REGISTERS
#define ModbusRTU_MAX_REGISTERS 125
#endif

#define PRDC_ModbusRTU_READ_HOLDING_REGISTERS 0x03
#define PRDC_ModbusRTU_WRITE_SINGLE_REGISTER 0x06

class PRDC_ModbusRTU {
  public:
    void attach(Stream& stream);
    bool sendData(uint8_t address, uint8_t function, uint16_t reg, uint16_t data);
    bool readData();
    uint32_t availableData();
    void flushInput();
    void resetFrame();
    bool hasData() const;
    bool isException() const;
    uint8_t exceptionCode() const;
    uint16_t registerCount() const;
    uint16_t registerValue(uint16_t index = 0) const;
    uint32_t validFrames() const;
    uint32_t invalidFrames() const;
    uint32_t unrelatedBytes() const;

  private:
    Stream* _serial = nullptr;
    PRDC_ModbusRTUCodec<ModbusRTU_MAX_REGISTERS> _codec;
    bool _received = false;
};
#endif // _PRDC_ModbusRTU_H_
