#pragma once
#include <stdint.h>

namespace Config {
// Set true ONLY after completing the guide's measurements and power checks.
#ifndef ORBOTRUCK_HARDWARE_CONFIRMED
#define ORBOTRUCK_HARDWARE_CONFIRMED true
#endif
const bool HARDWARE_CONFIRMED = ORBOTRUCK_HARDWARE_CONFIRMED;
const uint8_t DRIVER_ADDRESS = 0x26;
// Uno R3 pin labeled "2" in the DIGITAL row (not A2); button goes to GND.
// Firmware enables INPUT_PULLUP, so no 5 V connection is needed.
const uint8_t MODE_BUTTON_PIN = 2;
const float WHEEL_DIAMETER_MM = 67.0f; // example; still needs measurement
const float WHEELBASE_MM = 270.0f; // measured front-to-rear wheel spacing
const float TRACK_MM = 190.0f; // measured left-to-right wheel spacing
const uint16_t GEAR_RATIO = 30;
const uint16_t ENCODER_LINES = 11;
// Expected quadrature x4: measure counts for one OUTPUT shaft revolution.
const float COUNTS_PER_WHEEL_REV = 1320.0f;
const uint16_t MOTOR_DEADZONE = 1900; // Yahboom Uno example; tune unloaded

// Logical order: front-left, front-right, rear-left, rear-right.
const uint8_t SERVO_ADDRESS = 0x40; // Inland KS0065/PCA9685, address jumpers open
const uint8_t SERVO_CHANNEL[4] = {0,1,2,3}; // board outputs FL,FR,RL,RR
const uint16_t SERVO_FREQUENCY_HZ = 50;
const uint32_t SERVO_OSCILLATOR_HZ = 25000000UL; // nominal; calibrate if needed
const uint8_t CHANNEL[4] = {0,1,2,3}; // zero based: FL=M1, FR=M2, RL=M3, RR=M4
const int8_t MOTOR_SIGN[4] = {1,-1,-1,1}; // FL/M1, FR/M2, RL/M3, RR/M4; rear directions flipped
const int8_t ENCODER_SIGN[4] = {1,-1,-1,1}; // normalize encoder progress to logical wheel direction
const int8_t SERVO_SIGN[4] = {1,1,1,1};
const uint16_t SERVO_CENTER_US[4] = {1500,1500,1500,1500};
const uint16_t SERVO_MIN_US[4] = {1000,1000,1000,1000};
const uint16_t SERVO_MAX_US[4] = {2000,2000,2000,2000};
const float US_PER_DEGREE[4] = {5.55556f,5.55556f,5.55556f,5.55556f};
// EXAMPLE limits: do not assume an MG996R has 180 degrees of usable travel.
const float MIN_ANGLE[4] = {-90,-90,-90,-90};
const float MAX_ANGLE[4] = {90,90,90,90};

const float DEMO_SPEED_MM_S = 150;
const float MAX_WHEEL_SPEED_MM_S = 500;
const float TEST_SPEED_MM_S = 500; // individual drive tests; capped by maximum above
const float TEST_DISTANCE_MM = 2500; // full ramp to 500 mm/s, then a short cruise
const uint32_t M1_SWEEP_HALF_MS = 10000UL; // TESTM1: 10 s out, 10 s back; peak 50% of max speed
const uint32_t SERVO_SWEEP_MS = 10000UL; // TESTSERVO: 10 s from 0 to 180, 5 s back to center
const float ACCEL_MM_S2 = 80;
const float TRANSLATION_ACCEL_MM_S2 = 300; // reaches 500 mm/s within the 600 mm crabwalk
const float STRAIGHT_MM = 1200;
const float SIDEWAYS_MM = 600;
const float DIAGONAL_MM = 150;
const float ORBIT_RADIUS_MM = 400; // point initially straight ahead of truck
const float SPIN_RAD_S = 0.25f;
const uint16_t SETTLE_MS = 1000;
const uint16_t PAUSE_MS = 1000;
const uint16_t TICK_MS = 50;
const uint16_t STALL_MS = 2500;
const uint32_t SEGMENT_TIMEOUT_MS = 120000UL;
const uint32_t I2C_TIMEOUT_US = 25000UL;
const float MIN_MOVING_MM_S = 8;
const float POSITION_TOLERANCE_MM = 2;
}
