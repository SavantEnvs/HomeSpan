// Host-side stand-in for the Arduino-ESP32 core, just enough for HomeSpan's TLV8.cpp/PSRAM.h to
// build on Linux. Not upstream code; lives only under mayhem/.
#pragma once

#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <string>
#include <memory>
#include <sstream>
#include <list>
#include <vector>
#include <unordered_map>
#include <map>
#include <shared_mutex>
#include <mutex>
#include <functional>
#include <cmath>
#include <type_traits>
#include <algorithm>

typedef bool boolean;
typedef uint8_t byte;
extern "C" void init(void);
#define log_i(...) do {} while (0)
#define log_e(...) do {} while (0)
#define log_w(...) do {} while (0)
#define log_d(...) do {} while (0)

// Arduino String: HomeSpan only uses c_str(), construction from an integer and operator+.
class String : public std::string {
 public:
  String() {}
  String(const char *s) : std::string(s ? s : "") {}
  String(const std::string &s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(unsigned int v) : std::string(std::to_string(v)) {}
  String(unsigned char v) : std::string(std::to_string((unsigned)v)) {}
  String(long v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  void toUpperCase() { for (auto &c : *this) c = toupper((unsigned char)c); }
  void toLowerCase() { for (auto &c : *this) c = tolower((unsigned char)c); }
};

inline std::string hs_to_str(const char *v) { return v ? v : ""; }
inline std::string hs_to_str(char *v) { return v ? v : ""; }
inline std::string hs_to_str(const std::string &v) { return v; }
class String;
std::string hs_to_str(const String &v);
inline std::string hs_to_str(char v) { return std::string(1, v); }
template <class T> std::string hs_to_str(const T &v) {
  if constexpr (std::is_arithmetic_v<T>) return std::to_string(v);
  else return v.toString();
}

// Serial: printf output is collected into a buffer (the test reads it; the fuzzer clears it per input).
struct HostSerial {
  std::string out;
  template <class T> size_t print(const T &v) { std::string t = hs_to_str(v); out += t; return t.size(); }
  template <class T> size_t println(const T &v) { size_t n = print(v); out += "\n"; return n + 1; }
  size_t println() { out += "\n"; return 1; }
  int available() { return 0; }
  int read() { return -1; }
  void begin(unsigned long) {}
  void flush() {}
  int printf(const char *fmt, ...) __attribute__((format(printf, 2, 3))) {
    char tmp[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n > 0) out.append(tmp, (size_t)n < sizeof(tmp) ? (size_t)n : sizeof(tmp) - 1);
    return n;
  }
};
extern HostSerial Serial;

// On the ESP32 (newlib) operator delete is free(), so HomeSpan's tlv8_t keeps malloc/realloc'd
// buffers in std::unique_ptr<uint8_t> (TLV8.h). On a host ASan reports that pairing as
// alloc-dealloc-mismatch on every non-empty record, which would hide everything else, so the
// deleter for this one type mirrors the target platform and calls free().
namespace std {
template <> struct default_delete<uint8_t> {
  constexpr default_delete() noexcept = default;
  void operator()(uint8_t *p) const noexcept { std::free(p); }
};
}  // namespace std

// GPIO
#define HIGH 1
#define LOW 0
#define INPUT 1
#define OUTPUT 3
#define INPUT_PULLUP 5
#define INPUT_PULLDOWN 9
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return 0; }

#define TWO_PI 6.283185307179586476925286766559
#define PI 3.1415926535897932384626433832795
// time is under harness control (hs_now_ms), so runs are deterministic
extern uint64_t hs_now_ms;
inline unsigned long millis() { return (unsigned long)hs_now_ms; }
inline unsigned long micros() { return (unsigned long)(hs_now_ms * 1000); }
inline void delay(unsigned long ms) { hs_now_ms += ms; }
inline void yield() {}
#define ARDUINO_BOARD "host"
#define ARDUINO_VARIANT "host"
inline std::string hs_to_str(const String &v) { return v; }
// newlib (the ESP32 libc) declares these C-style, returning char * for a const char * argument,
// and HomeSpan relies on that; glibc's C++ overloads return const char *.
// The ESP32 is ILP32: long is 32 bits and uint32_t is unsigned long, so HomeSpan scans
// uint32_t/int32_t with %lu/%ld. On LP64 that would write 8 bytes into 4, so sscanf gets
// the target's meaning of 'l' for integer conversions (%ll and %lg/%lf are unchanged).
inline int hs_sscanf(const char *str, const char *fmt, ...) {
  std::string f;
  for (const char *p = fmt; *p; p++) {
    f += *p;
    if (*p != '%') continue;
    if (p[1] == '%') { f += *++p; continue; }
    while (p[1] && strchr("0123456789*", p[1])) f += *++p;
    if (p[1] == 'l' && p[2] != 'l' && p[2] && strchr("diouxXn", p[2])) p++;  // drop the single 'l'
  }
  va_list ap;
  va_start(ap, fmt);
  int r = vsscanf(str, f.c_str(), ap);
  va_end(ap);
  return r;
}
#define sscanf hs_sscanf
#define strchr(s, c) ((char *)strchr(s, c))
#define strrchr(s, c) ((char *)strrchr(s, c))
#define strstr(h, n) ((char *)strstr(h, n))
#define strcasestr(h, n) ((char *)strcasestr(h, n))
#define index(s, c) ((char *)index(s, c))
#include "esp/hs_host.h"
