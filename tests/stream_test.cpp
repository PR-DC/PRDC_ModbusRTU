#include <PRDC_ModbusRTU.h>
#include <cassert>
#include <deque>
#include <iostream>
#include <vector>

using Frame = std::vector<uint8_t>;
class TestStream : public Stream {
  public:
    std::deque<uint8_t> rx;
    Frame tx;
    size_t writeLimit = 8;
    unsigned bulkWrites = 0;
    int available() override { return static_cast<int>(rx.size()); }
    int read() override {
      if(rx.empty()) return -1;
      uint8_t byte = rx.front(); rx.pop_front(); return byte;
    }
    size_t write(uint8_t byte) override { tx.push_back(byte); return 1; }
    size_t write(const uint8_t* data, size_t size) override {
      ++bulkWrites;
      size_t written = size < writeLimit ? size : writeLimit;
      tx.insert(tx.end(), data, data + written);
      return written;
    }
    void feed(const Frame& bytes) { rx.insert(rx.end(), bytes.begin(), bytes.end()); }
};

Frame frame(Frame bytes) {
  uint16_t crc = PRDC_ModbusRTUCodec<>::crc(bytes.data(), bytes.size());
  bytes.push_back(crc & 0xff); bytes.push_back(crc >> 8); return bytes;
}

int main() {
  PRDC_ModbusRTU protocol;
  assert(!protocol.sendData(1,3,0,2));
  assert(!protocol.readData() && protocol.availableData()==0 && !protocol.hasData());
  protocol.flushInput();

  TestStream bus;
  protocol.attach(bus);
  assert(protocol.sendData(1,PRDC_ModbusRTU_READ_HOLDING_REGISTERS,0,2));
  assert(bus.tx == Frame({1,3,0,0,0,2,0xc4,0x0b}) && bus.bulkWrites==1);
  const Frame ready = {1,3,4,0,1,0,0,0xab,0xf3};
  bus.feed({1,3,4});
  assert(!protocol.readData());
  bus.feed({0,1,0,0,0xab,0xf3});
  assert(protocol.readData() && protocol.hasData() && !protocol.isException());
  assert(protocol.registerCount()==2 && protocol.registerValue()==1);
  assert(protocol.registerValue(1)==0 && protocol.validFrames()==1);
  assert(!protocol.sendData(0,3,0,2));

  auto corrupt = ready; corrupt.back() ^= 1;
  bus.feed(corrupt); bus.feed(ready);
  assert(protocol.readData() && protocol.invalidFrames()==1);
  bus.feed(frame({1,0x83,2}));
  assert(protocol.readData() && protocol.isException() && protocol.exceptionCode()==2);
  assert(!protocol.hasData() && protocol.registerCount()==0 && protocol.registerValue()==0);
  bus.feed(ready); bus.feed(ready);
  assert(protocol.readData() && protocol.availableData()==ready.size());
  assert(!protocol.isException() && protocol.exceptionCode()==0);
  assert(protocol.readData() && protocol.availableData()==0);
  assert(!protocol.readData() && !protocol.hasData());

  bus.feed({1,3,4});
  assert(!protocol.readData());
  protocol.resetFrame();
  bus.feed(ready);
  assert(protocol.readData());
  bus.feed(ready);
  protocol.flushInput();
  assert(protocol.availableData()==0 && !protocol.hasData());
  bus.feed(ready);
  assert(!protocol.readData()); // flushInput cancelled the pending request.
  assert(protocol.sendData(1,3,0,2));
  bus.feed(ready);
  assert(protocol.readData());

  TestStream shortBus;
  protocol.attach(shortBus);
  shortBus.writeLimit=3;
  assert(!protocol.sendData(1,3,0,2));
  shortBus.feed(ready);
  assert(!protocol.readData());

  // Arduino Stream's inherited buffer-write fallback also works.
  class ByteStream : public Stream {
    public:
      Frame tx;
      int available() override { return 0; }
      int read() override { return -1; }
      size_t write(uint8_t byte) override { tx.push_back(byte); return 1; }
  } bytes;
  protocol.attach(bytes);
  assert(protocol.sendData(1,3,0,2));
  assert(bytes.tx == Frame({1,3,0,0,0,2,0xc4,0x0b}));

  std::cout << "PASS: Stream attachment, bulk TX, partial RX, CRC rejects, exceptions, flush, reattachment and short writes\n";
}
