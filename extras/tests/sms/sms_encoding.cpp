// Host regression for the production SMS mixin. No modem or network is used.
#include <stdio.h>
#include <stdlib.h>
#include <mixins/TinyGsmSMS.tpp>

extern "C" void          delay(unsigned long) {}
extern "C" unsigned long millis() {
  return 0;
}

class Capture : public Print {
 public:
  String bytes;
  size_t write(uint8_t c) override {
    bytes += static_cast<char>(c);
    return 1;
  }
  void flush() {}
};

class Modem : public TinyGsmSMS<Modem> {
 public:
  Capture stream;
  Capture commands;
  int     coding  = 0;
  bool    unicode = false;
  bool    prompt  = true;

  template <typename... Args>
  void sendAT(Args... args) {
    Capture command;
    append(command, args...);
    commands.print(command.bytes);
    commands.print('\n');
    if (command.bytes == "+CSMP=17,167,0,8") coding = 8;
    if (command.bytes == "+CSMP=17,167,0,0") coding = 0;
    if (command.bytes == "+CSCS=\"HEX\"") unicode = true;
    if (command.bytes == "+CSCS=\"GSM\"") unicode = false;
    if (command.bytes.startsWith("+CMGS=")) stream.bytes = "";
  }
  int waitResponse() {
    return 1;
  }
  int waitResponse(const char*) {
    return prompt ? 1 : 0;
  }
  int waitResponse(long) {
    // The modem's retained DCS=8 selects UCS-2, with its 70-character limit.
    return !unicode && coding == 8 && stream.bytes.length() > 71 ? 0 : 1;
  }

 private:
  void append(Capture&) {}
  template <typename Head, typename... Tail>
  void append(Capture& output, Head head, Tail... tail) {
    output.print(head);
    append(output, tail...);
  }
};

// Unlike assert, keep both sends and checks active with NDEBUG.
static void check(bool ok, const char* step) {
  if (!ok) {
    fprintf(stderr, "SMS check failed: %s\n", step);
    exit(1);
  }
}

int main() {
  const uint16_t unicode[] = {0x03A9};
  const char*    longMessage =
      "01234567890123456789012345678901234567890123456789"
      "01234567890123456789012345678901234567890123456789";
  Modem modem;
  check(modem.sendSMS("12345", longMessage) && modem.coding == 0,
        "initial GSM");
  check(modem.sendSMS_UTF16("12345", unicode, 1) && modem.coding == 8,
        "initial UTF-16");
  check(modem.stream.bytes == String("03A9") + static_cast<char>(0x1a),
        "UTF-16 payload");

  modem.commands.bytes = "";
  const bool sent      = modem.sendSMS("12345", longMessage);
  if (!sent || modem.coding != 0) {
    fprintf(stderr, "GSM send after UTF-16: sent=%d, DCS=%d (expected 1,0)\n",
            sent, modem.coding);
    return 1;
  }
  check(modem.commands.bytes ==
            "+CMGF=1\n+CSCS=\"GSM\"\n+CSMP=17,167,0,0\n+CMGS=\"12345\"\n",
        "restore GSM coding before the message prompt");
  check(modem.stream.bytes == String(longMessage) + static_cast<char>(0x1a),
        "GSM payload");
  check(modem.sendSMS_UTF16("12345", unicode, 1) && modem.coding == 8,
        "second UTF-16");
  check(modem.sendSMS("12345", "short") && modem.coding == 0, "short GSM");
  modem.prompt = false;
  check(!modem.sendSMS("12345", "not sent"), "rejected prompt");
  check(modem.stream.bytes.length() == 0, "no payload after rejection");
  puts("SMS encoding transition and rejected-prompt checks passed");
}
