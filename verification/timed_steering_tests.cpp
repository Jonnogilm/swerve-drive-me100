// Native control-flow and PCA9685 transaction checks, without physical servos.
#define ORBOTRUCK_HARDWARE_CONFIRMED true
#include <assert.h>
#include "mocks/Arduino.h"
#include "mocks/Wire.h"
uint32_t fakeTime=0;
MockSerial Serial;
MockWire Wire;
#include "../OrboTruck/Firmware.cpp"

void send(const char *s) { strcpy(input,s); command(); }
void advance(uint32_t ms) { fakeTime+=ms; loop(); }
void arm() {
  send("CONFIRM");
  for(uint8_t i=0;i<6;i++) advance(101);
  assert(state==READY);
}
uint16_t pulseTicks(uint8_t i) {
  uint8_t reg=0x08+4*Config::SERVO_CHANNEL[i];
  return Wire.servoRegisters[reg] | ((uint16_t)Wire.servoRegisters[reg+1]<<8);
}
uint16_t expectedTicks(uint16_t us) {
  return lroundf((float)us*Config::SERVO_OSCILLATOR_HZ/
    (1000000.0f*(Wire.servoRegisters[0xFE]+1)));
}
void neutral() {
  for(uint8_t i=0;i<4;i++) assert(pulseTicks(i)==expectedTicks(Config::CONTINUOUS_NEUTRAL_US[i]));
}
void stopped() { for(uint8_t i=0;i<4;i++) assert(Wire.motor[i]==0 && commanded[i]==0); }

int main() {
  setup(); send("STEER 0 LEFT 200");
  assert(state==LOCKED && !jogActive && !timedSteering);
  arm();
  const char *invalid[]={"STEER", "STEER 4 LEFT 200", "STEER 0 UP 200",
    "STEER 0 LEFT 0", "STEER 0 LEFT -1", "STEER 0 LEFT +1", "STEER 0 LEFT 2001",
    "STEER 0 LEFT 4294967296", "STEER 0 LEFT 2x", "STEER 0 LEFT 200 extra"};
  for(const char *s:invalid) {
    send(s); assert(state==READY && !jogActive && !timedSteering);
  }
  // Exercise the actual serial parser, case conversion and CRLF handling.
  Serial.incoming="steer 0 left 200\r\n"; loop();
  assert(state==RUNNING && jogActive && timedSteering);
  assert(pulseTicks(0)==expectedTicks(1600));
  for(uint8_t i=1;i<4;i++) assert(pulseTicks(i)==expectedTicks(1500));
  stopped();
  send("STEER ALL RIGHT 100"); assert(jogDuration==200); // busy start rejected
  advance(199); assert(jogActive); stopped();
  advance(1); assert(state==READY && !jogActive); neutral(); stopped();
  advance(1000); assert(state==READY); neutral(); // no repeat
  send("FORWARD"); assert(state==READY); neutral(); // positional path stays blocked
  send("STEER ALL RIGHT 100");
  for(uint8_t i=0;i<4;i++) assert(pulseTicks(i)==expectedTicks(1400));
  advance(100); neutral(); stopped();
  send("STEER 2 LEFT 2000"); advance(10);
  Serial.incoming="STOP\n"; loop();
  assert(state==LOCKED && !jogActive); neutral(); stopped();
  advance(3000); assert(state==LOCKED); neutral();
  arm(); send("STEER 1 RIGHT 50"); advance(50); neutral(); stopped();
  // Unsigned elapsed-time comparison works across millis() wraparound.
  fakeTime=0xFFFFFFF0UL;
  send("STEER 3 LEFT 100"); advance(99); assert(jogActive);
  advance(1); assert(!jogActive && state==READY); neutral();
  // A failed final neutral write latches a fault; recovery never restarts it.
  send("STEER ALL LEFT 100"); Wire.servoFail=true; advance(100);
  assert(state==FAULT && !jogActive); stopped();
  Wire.servoFail=false; advance(300); send("CONFIRM");
  assert(state==FAULT && !jogActive);
  for(uint8_t i=0;i<4;i++) assert(Wire.servoRegisters[0x09+4*Config::SERVO_CHANNEL[i]]==0x10);
  // With a healthy bus, the fault path disables every steering output.
  fault(F("Test fault"));
  for(uint8_t i=0;i<4;i++) assert(Wire.servoRegisters[0x09+4*Config::SERVO_CHANNEL[i]]==0x10);
  send("STEER ALL RIGHT 100"); assert(state==FAULT && !jogActive);
  return 0;
}
