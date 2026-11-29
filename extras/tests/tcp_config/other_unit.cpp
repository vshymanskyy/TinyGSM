// Ensure the header definition also links across translation units.
#include <mixins/TinyGsmTCP.tpp>
using Config =
    TinyGsmTcpConfigPreset<TinyGsmTcpBufferMode::BufferReadAndCheckSize,
                           TinyGsmTcpMuxMode::Static, 10>;
const size_t* sendLimitFromOtherUnit() {
  return &Config::kSendMaxSize;
}
