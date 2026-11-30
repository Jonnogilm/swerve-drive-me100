#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#ifdef HOST_TEST
#include <sstream>
#include <string>
#endif
typedef char __FlashStringHelper;
#define F(x) (x)
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
extern uint32_t fakeTime;
inline uint32_t millis() { return fakeTime; }
inline void delay(unsigned long ms) { fakeTime+=ms; }
const uint8_t LOW=0, HIGH=1, INPUT_PULLUP=2;
static uint8_t mockPinModes[20]={0};
static bool mockPinPressed[20]={false};
inline void pinMode(uint8_t pin,uint8_t mode) { mockPinModes[pin]=mode; }
inline int digitalRead(uint8_t pin) { return mockPinPressed[pin]?LOW:HIGH; }
struct MockSerial {
  const char *incoming=nullptr;
#ifdef HOST_TEST
  std::string output;
  template<class T> void print(T value) { std::ostringstream s; s<<value; output+=s.str(); }
  template<class T> void print(T value,int) { print(value); }
  template<class T> void println(T value) { print(value); output+='\n'; }
  template<class T> void println(T value,int) { println(value); }
#else
  template<class T> void print(T) {}
  template<class T> void print(T,int) {}
  template<class T> void println(T) {}
  template<class T> void println(T,int) {}
#endif
  void begin(unsigned long) {}
  int available() { return incoming && *incoming; }
  char read() { return *incoming++; }
};
extern MockSerial Serial;
