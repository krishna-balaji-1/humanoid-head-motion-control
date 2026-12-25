#pragma once
#include <algorithm>
#include <array>
#include <cassert>
inline unsigned long clock_ms = 0;
inline unsigned long millis() { return clock_ms; }
inline int constrain(int x, int lo, int hi) { return std::clamp(x,lo,hi); }
constexpr int A0=14,A1=15,A2=16,A3=17;
inline std::array<int,4> adc{512,512,512,512};
inline int analogRead(int pin) { return adc.at(pin-A0); }
struct SerialStub {
    void println(const char*) {}
    int key = -1;
    void begin(int) {}
    bool available() { return key >= 0; }
    int read() { int k = key; key = -1; return k; }
};
inline SerialStub Serial;
inline std::array<int,7> pulse{};
class Servo {
    int pin = -1;
public:
    void attach(int p) { pin = p; }
    void writeMicroseconds(int us) { pulse.at(pin - 4) = us; }
};
