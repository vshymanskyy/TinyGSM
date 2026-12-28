// Read decimal numbers and a GNSS fix the way a modem sends them.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <deque>
#include <string>
#include <Arduino.h>
#define TINY_GSM_MODEM_SIM7600
#include <TinyGsmClient.h>

static unsigned long now = 0;
extern "C" void      delay(unsigned long ms) {
  now += ms;
}
extern "C" void          yield() {}
extern "C" unsigned long millis() {
  return now;
}

// Ignores the commands and hands out a prepared reply
class ModemStream : public Stream {
 public:
  std::deque<char> reply;
  void             set(const std::string& text) {
    reply.assign(text.begin(), text.end());
  }
  size_t write(uint8_t) override {
    return 1;
  }
  using Print::write;
  int available() override {
    return reply.size();
  }
  int peek() override {
    ++now;
    return reply.empty() ? -1 : reply.front();
  }
  int read() override {
    int c = peek();
    if (c >= 0) { reply.pop_front(); }
    return c;
  }
};

class Modem : public TinyGsm {
 public:
  explicit Modem(Stream& stream) : TinyGsm(stream) {}
  using TinyGsm::streamGetFloatBefore;
  using TinyGsm::streamGetFloatLength;
};

int main() {
  ModemStream stream;
  Modem       modem(stream);

  // Coordinates, times, and voltages in the formats that modems use
  const char* numbers[] = {"31.221783",  "121.354528",   "-122.419416",
                           "117.11563",  "-0.127758",    "3113.393766",
                           "061951.000", "134221.000",   "235959.0",
                           "3.872",      "12121.176625", "14"};
  for (const char* number : numbers) {
    const float expected = strtof(number, nullptr);
    const float limit = nextafterf(fabsf(expected), INFINITY) - fabsf(expected);
    stream.set(std::string(number) + ",");
    assert(fabsf(modem.streamGetFloatBefore(',') - expected) <= limit);
    stream.set(number);
    assert(fabsf(modem.streamGetFloatLength(strlen(number)) - expected) <=
           limit);
  }

  // Position from the SIM7500/SIM7600 GNSS application note V2.00
  float lat = 0;
  float lon = 0;
  stream.set("\r\n+CGNSSINFO: 2,09,05,00,3113.393766,N,12121.176625,E,131117,"
             "091918.0,32.9,0.0,255.0,1.1,0.8,0.7\r\n\r\nOK\r\n");
  assert(modem.getGPS(&lat, &lon));
  assert(fabs(lat - 31.2232294) < 0.00001);
  assert(fabs(lon - 121.3529437) < 0.00001);
  puts("Decimal numbers and GNSS fix checks passed");
}
