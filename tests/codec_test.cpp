#include <PRDC_ModbusRTUCodec.h>
#include <cassert>
#include <iostream>
#include <vector>

using Frame = std::vector<uint8_t>;
Frame frame(Frame bytes) {
  uint16_t checksum = PRDC_ModbusRTUCodec<>::crc(bytes.data(), bytes.size());
  bytes.push_back(checksum & 0xff);
  bytes.push_back(checksum >> 8);
  return bytes;
}
template <uint16_t N>
bool receive(PRDC_ModbusRTUCodec<N>& codec, const Frame& bytes) {
  bool complete = false;
  for (auto byte : bytes) complete = codec.feed(byte) || complete;
  return complete;
}

int main() {
  uint8_t request[8];
  PRDC_ModbusRTUCodec<> codec;
  assert(!codec.feed(1)); // No response expected until a request is encoded.
  assert(codec.encode(request, 1, 3, 0, 2) == 8);
  assert(Frame(request, request + 8) == Frame({1,3,0,0,0,2,0xc4,0x0b}));
  // Independently captured EN600 frame: ready status and zero alarm.
  const Frame ready = {1,3,4,0,1,0,0,0xab,0xf3};
  assert(receive(codec, ready));
  assert(!codec.rejected && codec.registerCount() == 2);
  assert(codec.registerValue() == 1 && codec.registerValue(1) == 0);
  assert(codec.registerValue(2) == 0);

  // Invalid requests cannot replace the currently expected transaction.
  assert(!codec.encode(request, 0, 3, 0, 1));
  assert(!codec.encode(request, 248, 3, 0, 1));
  assert(!codec.encode(request, 1, 16, 0, 1));
  assert(!codec.encode(request, 1, 3, 0, 0));
  assert(!codec.encode(request, 1, 3, 0, 3));
  assert(!codec.encode(request, 1, 3, 65535, 2));
  assert(!codec.encode(nullptr, 1, 3, 0, 1));
  assert(receive(codec, ready));

  auto corrupt = ready;
  corrupt.back() ^= 1;
  assert(!receive(codec, corrupt) && codec.bad == 1);
  assert(!receive(codec, {1,3,250}) && codec.bad == 2);
  assert(receive(codec, ready));
  assert(!receive(codec, {1,4})); // Wrong function must not be accepted.
  assert(receive(codec, ready));
  assert(receive(codec, frame({1,0x83,2})));
  assert(codec.rejected && codec.exceptionCode == 2 && codec.registerCount() == 0);
  assert(receive(codec, ready));
  assert(!codec.rejected && codec.exceptionCode == 0);

  // Recover from an incomplete frame when the transport reports a gap.
  assert(!receive(codec, {1,3,4,0}));
  codec.resetFrame();
  assert(receive(codec, ready));
  assert(!receive(codec, {1,3,4,0}));
  codec.encode(request, 1, 3, 0, 2);
  assert(receive(codec, ready));

  PRDC_ModbusRTUCodec<1> single;
  assert(single.encode(request, 1, 6, 0x1234, 0xabcd) == 8);
  assert(!receive(single, frame({1,6,0x12,0x35,0xab,0xcd})));
  assert(!receive(single, frame({1,6,0x12,0x34,0xab,0xce})));
  assert(receive(single, frame({1,6,0x12,0x34,0xab,0xcd})));
  assert(single.registerCount() == 1 && single.registerValue() == 0xabcd);
  assert(single.unrelated == 2);
  assert(receive(single, frame({1,0x86,3})) && single.exceptionCode == 3);

  // Maximum legal read: 125 registers / 255-byte RTU response.
  PRDC_ModbusRTUCodec<125> full;
  assert(full.encode(request, 247, 3, 65411, 125) == 8);
  Frame maximum = {247,3,250};
  for (uint16_t i=0; i<125; ++i) {
    maximum.push_back((0x8000+i) >> 8);
    maximum.push_back((0x8000+i) & 0xff);
  }
  assert(receive(full, frame(maximum)));
  assert(full.registerCount() == 125);
  for (uint16_t i=0; i<125; ++i) assert(full.registerValue(i) == 0x8000+i);

  std::cout << "PASS: CRC fixtures, request limits, exception recovery, partial frames, write echoes and 125-register capacity\n";
}
