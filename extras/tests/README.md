# Unit tests

These tests run on a normal PC (no Arduino needed). `mock/Arduino.h` is a tiny fake
Arduino core that records what the library writes to the 74HC595 and to the four
enable pins, so the tests can check every bit pattern and speed.

```bash
g++ -Wall -Wextra -Iextras/tests/mock -Isrc \
    extras/tests/test_BoticShieldV1.cpp src/BoticShieldV1.cpp -o test_runner
./test_runner
```

Expected output: `ALL TESTS PASSED`. GitHub Actions runs this on every push.
