# Decimal number parsing regression

This host test feeds modem replies to the production stream parser. It checks that
`streamGetFloatBefore()` and `streamGetFloatLength()` stay within one step of the
closest `float`, and that `getGPS()` returns the example position of the
SIM7600 GNSS application note. No physical modem or network is used.

Use ArduinoCore-API revision `0f4e57ea193a00163ae59f0f0ff478feae7eb5db` in
`../arduino-api`. From the TinyGSM checkout:

```sh
g++ -std=c++11 -include stdlib.h -DARDUINO=100 -Iextras/tests/float_parsing \
  -I../arduino-api -Isrc extras/tests/float_parsing/float_parsing.cpp \
  ../arduino-api/api/Common.cpp ../arduino-api/api/String.cpp \
  ../arduino-api/api/Print.cpp ../arduino-api/api/Stream.cpp \
  ../arduino-api/api/IPAddress.cpp ../arduino-api/test/src/dtostrf.cpp \
  ../arduino-api/test/src/itoa.cpp -o ../float-parsing-test
../float-parsing-test
```
