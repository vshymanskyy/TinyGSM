# C++11 TCP send regression

This host test calls the production TCP mixin, replacing only the modem's send
buffer and acknowledgement methods. It verifies 1500/1500/1-byte chunking, invalid
socket rejection, and linking the same send-limit constant from two translation
units. No physical modem or network is used.

Use ArduinoCore-API revision `0f4e57ea193a00163ae59f0f0ff478feae7eb5db` in
`../arduino-api`. From the TinyGSM checkout:

```sh
g++ -std=c++11 -O0 -DARDUINO=100 -Iextras/tests/tcp_config -I../arduino-api -Isrc \
  extras/tests/tcp_config/*.cpp \
  ../arduino-api/api/String.cpp ../arduino-api/api/Print.cpp \
  ../arduino-api/api/IPAddress.cpp ../arduino-api/test/src/dtostrf.cpp \
  ../arduino-api/test/src/itoa.cpp -o ../tcp-config-test
../tcp-config-test
```

The original code fails to link with an undefined `kSendMaxSize` reference.
Repeat with `-std=c++17` as a control; it links before and after the change.
Keep optimization disabled so it cannot hide the missing definition.
