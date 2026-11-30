// Runs the actual sketch and motion code on an emulated ATmega328P.
// Only GPIO/Serial/Wire/time are replaced; no duplicate motion implementation.
#define ORBOTRUCK_HARDWARE_CONFIRMED true
#include "mocks/Arduino.h"
#include "mocks/Wire.h"
uint32_t fakeTime=0;
MockSerial Serial;
MockWire Wire;
#include "../OrboTruck/Firmware.cpp"
extern "C" {
volatile uint8_t testResults[128];
volatile uint8_t testCount=0;
volatile uint8_t testDone=0;
}
void check(bool pass) { testResults[testCount++]=pass?1:2; }
bool near(float a,float b,float tolerance=0.01f) { return fabsf(a-b)<tolerance; }
void send(const char *s) { strcpy(input,s); command(); }
void clearState() {
  Wire.fail=false; Wire.shortRead=false; Wire.timeout=false;
  state=LOCKED; sequence=false; attached=false; inputLength=0; overflow=false;
  mockPinPressed[Config::MODE_BUTTON_PIN]=false;
  buttonRawPressed=buttonStablePressed=false; buttonIndex=0;
  buttonChangedAt=fakeTime;
  for(uint8_t i=0;i<4;i++) {
    wheel[i]={0,0}; commanded[i]=0; travelled[i]=goal[i]=0;
    Wire.counts[i]=0; Wire.motor[i]=0;
  }
}
void arm() {
  if(state==LOCKED) setup();
  for(uint8_t i=0;i<6;i++) { fakeTime+=101; loop(); }
}
void simulationTick(bool move=true) {
  static float remainder[4]={0,0,0,0};
  if(move) for(uint8_t i=0;i<4;i++) {
    float delta=Wire.motor[i]*0.05f*Config::COUNTS_PER_WHEEL_REV/(Motion::PI_F*Config::WHEEL_DIAMETER_MM);
    remainder[i]+=delta;
    int32_t n=(int32_t)remainder[i]; remainder[i]-=n; Wire.counts[i]+=(uint32_t)n;
  }
  fakeTime+=50; loop();
}
void buttonEdge(bool pressed) {
  mockPinPressed[Config::MODE_BUTTON_PIN]=pressed;
  loop(); fakeTime+=BUTTON_DEBOUNCE_MS; loop();
}
int main() {
  Motion::Wheel w;
  check(Motion::solve(100,0,0,100,100,-90,90,0,w) && near(w.angle,0) && near(w.speed,100));
  check(Motion::solve(-100,0,0,100,100,-90,90,0,w) && near(w.angle,0) && near(w.speed,-100));
  check(Motion::solve(0,100,0,0,0,-90,90,0,w) && near(fabsf(w.angle),90));
  check(Motion::solve(100,100,0,0,0,-90,90,0,w) && near(w.angle,45));
  check(!Motion::solve(0,100,0,0,0,-45,45,0,w));
  check(Motion::solve(0,0,0,0,0,-90,90,37,w) && near(w.angle,37) && near(w.speed,0));
  check(Motion::countDelta(1,0xFFFFFFFFUL)==2 && Motion::countDelta(0xFFFFFFFFUL,1)==-2);
  check(near(Motion::approach(0,10,4),4) && near(Motion::approach(9,10,4),10));
  check(validConfiguration());
  setup(); check(state==CONFIGURING && Wire.motor[0]==0 && !attached);
  check(Wire.servoRegisters[0xFD]==0x10 && Wire.servoRegisters[0xFE]==121);
  check(servo.pulse(3,1500) && Wire.servoRegisters[0x14]==0x33 && Wire.servoRegisters[0x15]==1);
  check(!servo.pulse(16,1500) && !servo.pulse(0,0));
  clearState(); Wire.servoFail=true; setup(); check(state==FAULT && Wire.motor[0]==0);
  Wire.servoFail=false; clearState();
  send("START"); check(state==LOCKED);
  arm(); check(state==READY && Wire.configs==31);
  for(uint8_t d=0;d<7;d++) check(buildDemo(d));
  check(buildDemo(ORBIT));
  // Reconstruct wheel vector: for orbit, u=-omega*y, v=omega*(x-radius).
  float omega=Config::DEMO_SPEED_MM_S/Config::ORBIT_RADIUS_MM;
  check(near(wheel[0].speed*cosf(wheel[0].angle*Motion::PI_F/180),-omega*Config::TRACK_MM/2));
  check(near(wheel[0].speed*sinf(wheel[0].angle*Motion::PI_F/180),omega*(Config::WHEELBASE_MM/2-Config::ORBIT_RADIUS_MM)));
  // Independently check every wheel against rigid rotation about the target.
  // Opposite signed speeds are valid only when the steering angles compensate.
  bool orbitConsistent=true, spinConsistent=true;
  for(uint8_t mode=0;mode<2;mode++) {
    bool consistent=true;
    float radius=mode?0:Config::ORBIT_RADIUS_MM;
    float rate=mode?Config::SPIN_RAD_S:omega;
    for(uint8_t pose=0;pose<3;pose++) {
      for(uint8_t i=0;i<4;i++) wheel[i].angle=pose==0?-90:(pose==1?0:90);
      if(!buildDemo(mode?SPIN:ORBIT)) consistent=false;
      float targets[4];
      for(uint8_t i=0;i<4;i++) targets[i]=wheel[i].speed;
      if(!driver.speeds(targets)) consistent=false;
      for(uint8_t i=0;i<4;i++) {
        float x=(i<2?1:-1)*Config::WHEELBASE_MM/2;
        float y=(i==0 || i==2?1:-1)*Config::TRACK_MM/2;
        float radians=wheel[i].angle*Motion::PI_F/180;
        float vx=wheel[i].speed*cosf(radians), vy=wheel[i].speed*sinf(radians);
        // Tangent velocity about (radius,0); correct magnitude and CCW sense.
        if(!near(vx,-rate*y) || !near(vy,rate*(x-radius))) consistent=false;
        uint8_t ch=Config::CHANNEL[i];
        if(Wire.motor[ch]!=(int16_t)lroundf(wheel[i].speed*Config::MOTOR_SIGN[i])) consistent=false;
        // Integer driver rounding must preserve the same physical direction.
        float actual=Wire.motor[ch]*Config::MOTOR_SIGN[i];
        if(!near(actual*cosf(radians),vx,0.51f) ||
           !near(actual*sinf(radians),vy,0.51f)) consistent=false;
      }
    }
    if(mode) spinConsistent=consistent; else orbitConsistent=consistent;
  }
  check(orbitConsistent);
  check(spinConsistent);
  // Short, slow direction checks isolate the named physical motor connector.
  const char *directionCommands[4]={"CHECKFL","CHECKFR","CHECKRL","CHECKRR"};
  bool directionChecks=true;
  for(uint8_t selected=0;selected<4;selected++) {
    clearState(); arm(); send(directionCommands[selected]);
    if(state!=SETTLING || selectedDemo!=DIRECTION_CHECK+selected) directionChecks=false;
    float peak=0;
    for(uint16_t n=0;n<150 && state!=READY && state!=FAULT;n++) {
      simulationTick();
      peak=fmaxf(peak,Wire.motor[Config::CHANNEL[selected]]*Config::MOTOR_SIGN[selected]);
      for(uint8_t i=0;i<4;i++) {
        if(!near(wheel[i].angle,0)) directionChecks=false;
        if(i!=selected && Wire.motor[Config::CHANNEL[i]]!=0) directionChecks=false;
      }
    }
    if(state!=READY || !near(peak,50) || travelled[selected]<98) directionChecks=false;
  }
  check(directionChecks);
  float values[4]={200,-200,300,500}; driver.speeds(values);
  check(Wire.lastSpeed[0]==0 && Wire.lastSpeed[1]==200 &&
        Wire.lastSpeed[2]==0 && Wire.lastSpeed[3]==200 &&
        Wire.lastSpeed[4]==254 && Wire.lastSpeed[5]==212 &&
        Wire.lastSpeed[6]==1 && Wire.lastSpeed[7]==244);
  Wire.counts[0]=0xFFFF8001UL; uint32_t count=0;
  check(driver.encoder(0,count) && count==0xFFFF8001UL);
  Wire.beginTransmission(Config::DRIVER_ADDRESS); Wire.write(0x21);
  Wire.endTransmission();
  check(Wire.requestFrom(Config::DRIVER_ADDRESS,(uint8_t)2)==0);
  uint16_t low=0;
  check(driver.read16(0x21,low) && low==0x8001);
  driver.configureStep(3);
  check(Wire.tx[0]==5 && Wire.tx[1]==0 && Wire.tx[2]==0 && Wire.tx[3]==0x86 && Wire.tx[4]==0x42);
  clearState(); arm(); send("TESTFL");
  check(attached && Wire.servoRegisters[9]==1 && Wire.servoRegisters[21]==1);
  float testPeak=0;
  for(uint16_t n=0;n<400 && state!=READY && state!=FAULT;n++) {
    simulationTick();
    testPeak=fmaxf(testPeak,Wire.motor[0]);
  }
  check(state==READY && near(testPeak,fminf(Config::TEST_SPEED_MM_S,Config::MAX_WHEEL_SPEED_MM_S)) &&
        Wire.counts[0]>0 && Wire.counts[1]==0 && Wire.counts[2]==0 && Wire.counts[3]==0);
  clearState(); arm(); send("START");
  check(state==SETTLING && Wire.motor[0]==0);
  for(uint16_t n=0;n<4000 && state!=READY && state!=FAULT;n++) simulationTick();
  check(state==READY && !sequence && sequenceIndex==7);
  check(Wire.motor[0]==0 && Wire.motor[1]==0 && Wire.motor[2]==0 && Wire.motor[3]==0);
  // Encoder variation must not brake FL against RR before an orbit is complete.
  clearState(); arm(); send("ORBIT");
  fakeTime+=Config::SETTLE_MS; loop();
  for(uint8_t n=0;n<60;n++) simulationTick();
  travelled[0]=goal[0]; // FL reports completion before the other wheels
  bool sharedMotion=true;
  for(uint8_t n=0;n<10;n++) {
    simulationTick();
    for(uint8_t i=0;i<4;i++)
      if(!near(commanded[i],wheel[i].speed)) sharedMotion=false;
  }
  check(state==RUNNING && sharedMotion && Wire.motor[0]<0 && Wire.motor[3]>0);
  for(uint8_t i=0;i<4;i++) travelled[i]=goal[i];
  simulationTick();
  check(state==PAUSING && Wire.motor[0]==0 && Wire.motor[1]==0 &&
        Wire.motor[2]==0 && Wire.motor[3]==0);
  // An early-completing wheel still needs stall protection while commanded on.
  clearState(); arm(); send("ORBIT");
  fakeTime+=Config::SETTLE_MS; loop();
  for(uint8_t n=0;n<60;n++) simulationTick();
  travelled[0]=goal[0];
  for(uint8_t n=0;n<60 && state!=FAULT;n++) {
    for(uint8_t ch=1;ch<4;ch++) {
      int32_t delta=lroundf(Wire.motor[ch]*0.05f*Config::COUNTS_PER_WHEEL_REV/
                           (Motion::PI_F*Config::WHEEL_DIAMETER_MM));
      Wire.counts[ch]+=(uint32_t)delta;
    }
    fakeTime+=50; loop(); // FL encoder stays frozen before each control tick
  }
  check(state==FAULT && Wire.motor[0]==0 && Wire.motor[1]==0 &&
        Wire.motor[2]==0 && Wire.motor[3]==0);
  clearState(); arm();
  send("FORWARD"); simulationTick(); send("STOP");
  check(state==READY && Wire.motor[0]==0);
  arm(); send("FORWARD");
  for(uint8_t n=0;n<100 && state!=FAULT;n++) simulationTick(false);
  check(state==FAULT); // stalled wheel
#ifdef HOST_TEST
  check(Serial.output.find("driver=M1")!=std::string::npos &&
        Serial.output.find("Command mm/s=500")!=std::string::npos &&
        Wire.motor[0]==0 && Wire.motor[1]==0 && Wire.motor[2]==0 && Wire.motor[3]==0);
#endif
  send("CONFIRM"); check(state==FAULT); // fault stays latched
  // A 500 mm/s target cannot bypass a frozen encoder during the slow ramp.
  clearState(); arm(); send("TESTFL");
  float stalledPeak=0;
  for(uint16_t n=0;n<200 && state!=FAULT;n++) {
    simulationTick(false);
    stalledPeak=fmaxf(stalledPeak,fabsf(commanded[0]));
  }
  check(state==FAULT && stalledPeak>0 && stalledPeak<Config::TEST_SPEED_MM_S && Wire.motor[0]==0);
  clearState(); arm(); send("FORWARD"); Wire.fail=true; fakeTime+=1000; loop();
  check(state==FAULT);
  Wire.fail=false; fakeTime+=300; loop(); check(state==FAULT && Wire.motor[0]==0);
  clearState(); arm(); Wire.shortRead=true; send("FORWARD"); fakeTime+=1100; loop();
  check(state==FAULT); // short encoder read
  clearState(); arm(); send("FORWARD");
  fakeTime+=1100; loop(); // enter RUNNING
  segmentStart=fakeTime-Config::SEGMENT_TIMEOUT_MS-1; fakeTime+=50; loop();
  check(state==FAULT);
  clearState(); arm(); send("FORWARD"); fakeTime+=1100; loop();
  Wire.counts[0]-=100; fakeTime+=50; loop(); check(state==FAULT);
  clearState(); Serial.incoming="XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXSTART\n";
  pollSerial(); pollSerial(); check(state==LOCKED && inputLength==0);
  Serial.incoming="STATUS\r\n"; pollSerial(); check(inputLength==0);
  clearState(); arm(); Wire.servoFail=true; send("FORWARD");
  check(state==FAULT && Wire.motor[0]==0 && !attached);
  Wire.servoFail=false; clearState(); Wire.servoFail=true; setup();
  check(state==FAULT && Wire.motor[0]==0);
  Wire.servoFail=false;
  clearState(); send("TESTM1"); check(state==LOCKED);
  arm(); send("TESTM1");
  check(state==SETTLING && near(wheel[sweepWheel].angle,-90) && Wire.motor[0]==0);
  bool isolated=true, linear=true;
  float sweepPeak=0, anglePeak=-90;
  for(uint16_t n=0;n<500 && state!=READY && state!=FAULT;n++) {
    simulationTick();
    for(uint8_t ch=1;ch<4;ch++) if(Wire.motor[ch]!=0) isolated=false;
    for(uint8_t j=0;j<4;j++) if(j!=sweepWheel &&
      Wire.servoRegisters[0x09+4*Config::SERVO_CHANNEL[j]]!=0x10) isolated=false;
    if(state==RUNNING) {
      float elapsed=fakeTime-segmentStart;
      float f=elapsed<=Config::M1_SWEEP_HALF_MS ? elapsed/Config::M1_SWEEP_HALF_MS :
        2-elapsed/Config::M1_SWEEP_HALF_MS;
      if(!near(commanded[sweepWheel],250*f) || !near(wheel[sweepWheel].angle,-90+180*f)) linear=false;
      sweepPeak=fmaxf(sweepPeak,commanded[sweepWheel]);
      anglePeak=fmaxf(anglePeak,wheel[sweepWheel].angle);
    }
  }
  check(isolated && linear && near(sweepPeak,250) && near(anglePeak,90));
  check(state==READY && near(wheel[sweepWheel].angle,-90) && Wire.motor[0]==0);
  send("TESTM1"); send("STOP"); check(state==READY && Wire.motor[0]==0);
  arm(); send("TESTM1");
  for(uint8_t n=0;n<60;n++) simulationTick();
  send("STOP"); check(state==READY && Wire.motor[0]==0);
  arm(); send("TESTM1");
  for(uint8_t n=0;n<120 && state!=FAULT;n++) simulationTick(false);
  check(state==FAULT && Wire.motor[0]==0);
  clearState(); arm(); send("TESTM1");
  for(uint8_t n=0;n<60;n++) simulationTick();
  Wire.servoFail=true; simulationTick();
  check(state==FAULT && Wire.motor[0]==0);
  Wire.servoFail=false;
  clearState(); send("TESTSERVO"); check(state==LOCKED && !attached);
  arm(); send("TESTSERVO");
  check(state==SETTLING && near(wheel[0].angle,-90));
  // No encoder feedback is required for a stationary steering test.
  Wire.shortRead=true;
  bool servoOnly=true, trajectory=true, reachedEnd=false;
  for(uint16_t n=0;n<400 && state!=READY && state!=FAULT;n++) {
    simulationTick(false);
    for(uint8_t i=0;i<4;i++) {
      if(Wire.motor[i]!=0 || commanded[i]!=0 || wheel[i].speed!=0) servoOnly=false;
      if(!near(wheel[i].angle,wheel[0].angle)) trajectory=false;
    }
    if(state==RUNNING) {
      float elapsed=fakeTime-segmentStart;
      float expected=elapsed<=Config::SERVO_SWEEP_MS ?
        -90+180*elapsed/Config::SERVO_SWEEP_MS :
        90-180*(elapsed-Config::SERVO_SWEEP_MS)/Config::SERVO_SWEEP_MS;
      if(!near(wheel[0].angle,expected)) trajectory=false;
      if(near(wheel[0].angle,90)) reachedEnd=true;
    }
  }
  check(servoOnly && trajectory && reachedEnd);
  bool centered=true;
  for(uint8_t i=0;i<4;i++) {
    if(!near(wheel[i].angle,0) || Wire.servoRegisters[0x08+4*Config::SERVO_CHANNEL[i]]!=0x33 ||
       Wire.servoRegisters[0x09+4*Config::SERVO_CHANNEL[i]]!=1) centered=false;
  }
  check(state==READY && centered);
  for(uint8_t n=0;n<40;n++) simulationTick(false);
  check(state==READY && near(wheel[0].angle,0)); // no automatic repeat
  Wire.shortRead=false;
  send("TESTSERVO"); send("STOP");
  check(state==READY && Wire.motor[0]==0);
  arm(); send("TESTSERVO");
  for(uint8_t n=0;n<40;n++) simulationTick(false);
  send("FORWARD"); check(state==RUNNING && selectedDemo==SERVO_SWEEP);
  send("STOP"); float heldAngle=wheel[0].angle;
  for(uint8_t n=0;n<40;n++) simulationTick(false);
  check(state==READY && near(wheel[0].angle,heldAngle) && Wire.motor[0]==0);
  arm(); send("TESTSERVO");
  for(uint8_t n=0;n<40;n++) simulationTick(false);
  Wire.servoFail=true; simulationTick(false);
  check(state==FAULT && Wire.motor[0]==0);
  Wire.servoFail=false;
  clearState(); arm(); send("TESTSERVO");
  for(uint8_t n=0;n<40;n++) simulationTick(false);
  Wire.fail=true;
  for(uint8_t n=0;n<6;n++) simulationTick(false);
  check(state==FAULT);
  Wire.fail=false;
  // A held boot button must be released before it can start a demo.
  clearState(); mockPinPressed[Config::MODE_BUTTON_PIN]=true; setup();
  check(mockPinModes[Config::MODE_BUTTON_PIN]==INPUT_PULLUP);
  arm(); check(state==READY);
  buttonEdge(false);
  // Contact bounce shorter than the debounce interval does not start motion.
  mockPinPressed[Config::MODE_BUTTON_PIN]=true; loop();
  fakeTime+=BUTTON_DEBOUNCE_MS-1; loop(); check(state==READY);
  mockPinPressed[Config::MODE_BUTTON_PIN]=false; loop();
  fakeTime+=BUTTON_DEBOUNCE_MS; loop(); check(state==READY);
  // Complete all four button movements, including the wrap back to forward.
  const uint8_t expectedDemos[5]={FORWARD,LEFT,ORBIT,SPIN,FORWARD};
  for(uint8_t press=0;press<5;press++) {
    if(press) buttonEdge(false);
    buttonEdge(true);
    uint8_t next=(press+1)%4;
    check(state==SETTLING && selectedDemo==expectedDemos[press] &&
          !sequence && buttonIndex==next);
    // Releasing and pressing during motion does not change the selection.
    buttonEdge(false); buttonEdge(true);
    check(state==SETTLING && selectedDemo==expectedDemos[press] && buttonIndex==next);
    float movementPeak[4]={0,0,0,0};
    for(uint16_t n=0;n<4000 && state!=READY && state!=FAULT;n++) {
      simulationTick();
      for(uint8_t i=0;i<4;i++) movementPeak[i]=fmaxf(movementPeak[i],fabsf(commanded[i]));
    }
    bool stopped=true;
    for(uint8_t i=0;i<4;i++) {
      if(Wire.motor[i]!=0) stopped=false;
      if((expectedDemos[press]==FORWARD || expectedDemos[press]==LEFT) &&
         !near(movementPeak[i],500)) stopped=false;
    }
    check(state==READY && stopped);
    for(uint8_t n=0;n<20;n++) simulationTick();
    check(state==READY && buttonIndex==next); // holding does not repeat
  }
  buttonEdge(false); buttonEdge(true);
  check(state==SETTLING && selectedDemo==LEFT && buttonIndex==2);
  send("STOP");
  check(state==READY && buttonIndex==2 && Wire.motor[0]==0);
  // A new press after STOP selects the next movement.
  buttonEdge(false); buttonEdge(true);
  check(state==SETTLING && selectedDemo==ORBIT && buttonIndex==3);
  send("STOP");
  // Locked/faulted presses must not advance or queue the selection.
  state=LOCKED; buttonEdge(false); buttonEdge(true);
  check(state==LOCKED && buttonIndex==3);
  arm(); check(state==READY && buttonIndex==3);
  state=FAULT; buttonEdge(false); buttonEdge(true);
  check(state==FAULT && buttonIndex==3 && Wire.motor[0]==0);
  testDone=1;
#ifdef HOST_TEST
  for(uint8_t i=0;i<testCount;i++) if(testResults[i]!=1) return i+1;
  return 0;
#else
  for(;;) {}
#endif
}
