// Test Modbus RTU
// Author: Milos Petrasinovic <mpetrasinovic@pr-dc.com>
// PR-DC, Republic of Serbia
// info@pr-dc.com
// --------------------

// Libraries
// --------------------
#include <PRDC_RS485HD_STM32.h>
#include <PRDC_ModbusRTU.h>

// Define variables
// --------------------
// Change pins and UART to match your board and RS485 transceiver.
#define DE_PIN PB4
#define RE_PIN PB3
#define SERIAL_BAUDRATE 115200

PRDC_RS485HD_STM32 VFD_HS(USART1);
PRDC_ModbusRTU VFD;
bool waiting = false;
uint32_t t_request = 0;

// setup() function
// --------------------
void setup() {
  Serial.begin(SERIAL_BAUDRATE);
  VFD_HS.setPins(DE_PIN, RE_PIN);
  VFD_HS.begin(57600, RS485_8E1);
  VFD.attach(VFD_HS);
}

// loop() function
// --------------------
void loop() {
  uint32_t now = millis();
  if(!waiting && now - t_request >= 1000) {
    VFD.flushInput();
    // EN600: address 1, status/alarm registers 1E02/1E03.
    // Set the drive to F05.00=0, F05.01=8, F05.02=1, F05.03=1.
    // This example only reads; it does not issue motor run commands.
    waiting = VFD.sendData(1, PRDC_ModbusRTU_READ_HOLDING_REGISTERS, 0x1E02, 2);
    t_request = now;
    if(!waiting) {
      Serial.println("Request could not be sent");
    }
  }

  if(waiting && VFD.readData()) {
    waiting = false;
    if(VFD.isException()) {
      Serial.print("Modbus exception: ");
      Serial.println(VFD.exceptionCode());
    } else if(VFD.hasData()) {
      Serial.print("Status: ");
      Serial.println(VFD.registerValue(0));
      Serial.print("Alarm: ");
      Serial.println(VFD.registerValue(1));
    }
  }

  if(waiting && now - t_request >= 400) {
    waiting = false;
    VFD.flushInput();
    Serial.println("Response timeout");
  }
}
