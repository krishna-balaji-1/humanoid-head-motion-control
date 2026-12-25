// Head motion experiment. Mechanical reference: XRobots/ServoSmoothing.
// Verify the per-channel pulse limits on your own rig before enabling motion.
#include <Servo.h>

#ifndef USE_QUINTIC
#define USE_QUINTIC 1  // 0 = exponential, 1 = minimum-jerk interpolation
#endif

const unsigned long tickMs = 5;
const unsigned long segmentMs = 1500;
const unsigned long moveMs = 1100;
const int centre[] = {1200,1650,1650,1500,1550,1500,1450};
const int lowUs[]  = {1050,1500,1500,1250,1400,1500,1300};
const int highUs[] = {1350,1800,1800,1500,1700,1750,1600};
// Offsets in microseconds: rotation, common neck, differential neck, gaze.
const int poses[][4] = {
  {0,0,0,0}, {-140,80,30,130}, {140,-80,-30,-130},
  {0,0,0,0}, {0,50,-65,100}, {0,-50,65,-100}
};
const int poseCount = sizeof(poses) / sizeof(poses[0]);
Servo drives[7];
float state[4] = {};
float lid = 0;
unsigned long lastTick = 0;
unsigned long phase = 0;
bool running = false;
bool attached = false;

float blend(unsigned long elapsed, unsigned long duration) {
  if (elapsed >= duration) return 1.0f;
  float u = float(elapsed) / duration;
  return u*u*u*(10.0f + u*(-15.0f + 6.0f*u));
}

void outputPulse(int channel, float offset) {
  int us = int(centre[channel] + offset + 0.5f);
  us = constrain(us, lowUs[channel], highUs[channel]);
  drives[channel].writeMicroseconds(us);
}

void renderPose() {
  outputPulse(0, state[0]);
  outputPulse(1, state[1] - state[2]);
  outputPulse(2, state[1] + state[2]);
  outputPulse(3, -lid);
  outputPulse(4, state[3]);
  outputPulse(5, lid);
  outputPulse(6, state[3]);
}

// Two dual-axis sticks. Tune these ADC centres for the actual modules.
const int stickPin[] = {A0,A1,A2,A3};
const int stickCentre[] = {512,512,512,512};
const int travel[] = {140,80,65,130};
const int deadZone = 32;
bool manualMode = false;
unsigned long blinkClock = 0;
unsigned long returnTime = 0;
const unsigned long returnMs = 600;
float returnStart[4] = {};

void selectMode(bool manual) {
  if (manualMode == manual) return;
  manualMode = manual;
  if (!manual) {
    phase = 0;
    returnTime = returnMs;
    for (int i=0; i<4; ++i) returnStart[i] = state[i];
  } else {
    returnTime = 0;
  }
}

void followSticks() {
  for (int i=0; i<4; ++i) {
    int d = analogRead(stickPin[i]) - stickCentre[i];
    float target = 0;
    if (d > deadZone)
      target = float(d - deadZone) * travel[i] / (1023 - stickCentre[i] - deadZone);
    else if (d < -deadZone)
      target = float(d + deadZone) * travel[i] / (stickCentre[i] - deadZone);
    // Smooth live inputs without waiting for a fixed-duration move to finish.
    state[i] += 0.04f * (target - state[i]);
  }
}

void cyclePoses() {
  phase = (phase + tickMs) % (segmentMs * poseCount);
  int from = phase / segmentMs;
  int to = (from + 1) % poseCount;
  unsigned long t = phase % segmentMs;
  for (int i = 0; i < 4; ++i) {
    if (USE_QUINTIC) {
      state[i] = poses[from][i] + (poses[to][i] - poses[from][i]) * blend(t, moveMs);
    } else {
      state[i] += 0.01f * (poses[to][i] - state[i]);
    }
  }
}

void advanceMotion() {
  if (manualMode) {
    followSticks();
  } else if (returnTime) {
    returnTime -= tickMs;
    float scale = 1.0f - blend(returnMs - returnTime, returnMs);
    for (int i=0; i<4; ++i) state[i] = returnStart[i] * scale;
  } else {
    cyclePoses();
  }
  // Keep blinking through mode changes.
  blinkClock = (blinkClock + tickMs) % 4500UL;
  unsigned long b = blinkClock;
  if (b < 1150) lid = 0;
  else if (b < 1300) lid = 220 * blend(b - 1150, 100);
  else lid = 220 * (1 - blend(b - 1300, 180));
  renderPose();
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  if (Serial.available()) {
    int command = Serial.read();
    if (command == 'j' || command == 'c') {
      selectMode(command == 'j');
      Serial.println(manualMode ? "Joystick" : "Pose cycle");
    } else if (command == 'g' && !running) {
      if (!attached) {
        for (int i = 0; i < 7; ++i) {
          drives[i].attach(4 + i);
          outputPulse(i, 0);
        }
        attached = true;
      }
      lastTick = millis();
      running = true;
    } else if (command == 's') {
      running = false;  // Hold the current command, retaining servo torque.
    }
  }
  unsigned long now = millis();
  if (running && now - lastTick >= tickMs) {
    lastTick = now;
    advanceMotion();
  }
}
