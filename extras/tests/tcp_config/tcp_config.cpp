// Exercise the production TCP send path without a physical modem.
#include <assert.h>
#include <stdio.h>
#include <Arduino.h>
class DebugOutput : public Print {
 public:
  size_t write(uint8_t) override {
    return 1;
  }
};
DebugOutput debugOutput;
#define TINY_GSM_DEBUG debugOutput
#include <mixins/TinyGsmTCP.tpp>
extern "C" void          delay(unsigned long) {}
extern "C" unsigned long millis() {
  return 0;
}
using Config =
    TinyGsmTcpConfigPreset<TinyGsmTcpBufferMode::BufferReadAndCheckSize,
                           TinyGsmTcpMuxMode::Static, 10>;
class Capture : public Print {
 public:
  size_t bytes = 0;
  size_t write(uint8_t) override {
    ++bytes;
    return 1;
  }
  using Print::write;
  void flush() {}
};
class Modem : public TinyGsmTCP<Modem, Config> {
 public:
  struct Socket {
    bool sock_connected = true;
  } socket;
  Socket* sockets[10] = {&socket};
  Capture stream;
  size_t  chunks[4] = {};
  size_t  count     = 0;
  using TinyGsmTCP<Modem, Config>::modemSend;
  size_t modemWaitForSend(uint8_t, unsigned long) {
    return 4096;
  }
  bool modemBeginSend(size_t len, uint8_t) {
    chunks[count++] = len;
    return true;
  }
  size_t modemEndSend(size_t len, uint8_t) {
    return len;
  }
};
const size_t* sendLimitFromOtherUnit();
int           main() {
  assert(sendLimitFromOtherUnit() == &Config::kSendMaxSize);
  Modem   modem;
  uint8_t data[3001] = {};
  assert(modem.modemSend(data, sizeof(data), 0) == sizeof(data));
  assert(modem.stream.bytes == sizeof(data));
  assert(modem.count == 3);
  assert(modem.chunks[0] == 1500 && modem.chunks[1] == 1500 &&
         modem.chunks[2] == 1);
  assert(modem.modemSend(data, sizeof(data), 10) == 0);
  puts("TCP send chunking and invalid socket checks passed");
}
