# Humanoid Head Motion Control & Trajectory Generation

An Arduino-based animatronic head with seven servo motors, joystick control and automated pose sequencing for comparing different motion profiles.

![Arduino](https://img.shields.io/badge/Arduino-Uno-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Servo%20Control-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Python](https://img.shields.io/badge/Python-3-3776AB?style=for-the-badge&logo=python&logoColor=white)
![SolidWorks](https://img.shields.io/badge/CAD-SolidWorks-red?style=for-the-badge)
![Robotics](https://img.shields.io/badge/Field-Robotics-green?style=for-the-badge)

---

## Overview

This project started as a team term project for **Introduction to Robotics (ME1092M)** as part of the Robotics minor at **IIT Guwahati**.

The initial work involved studying the head assembly in SolidWorks and bench testing of servos. The current focus is on how the head accelerates, changes direction and comes to rest during a turn.

The same set of six poses is used to compare different motion profiles. Joystick control allows the neck and eyes to be moved independently during manual testing.

---

## Objectives

- Coordinate neck rotation, tilt, horizontal eye movement and blinking
- Switch between manual control and a repeatable pose sequence
- Compare exponential smoothing and minimum-jerk trajectories for the same target positions
- Study human head movement data from published research to improve the motion of the prototype

---

## Technologies Used

- Arduino Uno and Arduino Servo library
- C++ for servo control and desktop simulation
- Python and Matplotlib for plotting servo commands
- SolidWorks for the mechanical assembly study

---

## Control System

### 1. Joystick Control

Two dual-axis joysticks provide four independent inputs. Each axis has a dead zone of ±32 counts around its centre to reduce drift. The controller applies exponential smoothing with a coefficient of 0.04 every 5 ms.

| Joystick Axis | Arduino Pin | Motion |
| --- | --- | --- |
| Left X | A0 | Neck rotation |
| Left Y | A1 | Common movement of the neck servos |
| Right X | A2 | Differential movement of the neck servos |
| Right Y | A3 | Horizontal eye movement |

### 2. Automated Pose Sequencing

The head cycles through six predefined poses over nine seconds. The target changes every 1.5 seconds. Switching from joystick control to automatic mode returns the head to its neutral position over 600 ms before restarting the sequence.

Both modes use the same automatic blink sequence with a 100 ms closing time, 50 ms hold and 180 ms opening time.

### Servo Configuration

| Arduino Pin | Function |
| --- | --- |
| D4 | Neck rotation |
| D5, D6 | Paired neck servos |
| D7, D9 | Left and right eyelids |
| D8, D10 | Horizontal eye movement |

---

## Motion Profiles

### Exponential Smoothing

At each update, the controller moves the command towards the target by a fixed fraction of the remaining error.

$$
p_k = p_{k-1} + \alpha(p_{target} - p_{k-1})
$$

For the automatic sequence, $\alpha = 0.01$ and the update interval is 5 ms. The largest change occurs immediately after a new target is set.

### Minimum-Jerk Trajectory

A fifth-order polynomial interpolates between the initial and final positions over 1.1 seconds.

$$
p(t) = p_0 + (p_f - p_0)(10u^3 - 15u^4 + 6u^5), \quad u = t/T
$$

The trajectory starts and ends with zero velocity and acceleration. The controller holds the final command for the remaining 0.4 seconds of each pose.

---

## Repository Structure

| File | Description |
| --- | --- |
| [head_demo.ino](firmware/head_demo/head_demo.ino) | Arduino firmware for both control modes |
| [replay.cpp](simulation/replay.cpp) | Desktop simulation and controller tests |
| [Servo.h](simulation/Servo.h) | Simulated Arduino inputs and servo outputs |
| [plot.py](simulation/plot.py) | Builds both profile variants and plots the results |
| [replay.png](docs/replay.png) | Comparison of the first two turns |

---

## Getting Started

### Run the Simulation

Install Python 3 and a C++17 compiler available as `g++`. Run the following commands from the repository root.

```bash
python -m pip install matplotlib
python simulation/plot.py
```

### Arduino Setup

1. Open [head_demo.ino](firmware/head_demo/head_demo.ino) in the Arduino IDE, select Arduino Uno and install the Servo library.
2. Use a separate servo supply rated for the connected motors and connect its ground to the Arduino ground. Calibrate `centre`, `lowUs` and `highUs` for each servo before connecting the linkages. The supplied limits are provisional.
3. For joystick operation, connect all four analog inputs and adjust `stickCentre` for each axis at rest. Reverse an axis by changing the sign of its `travel` value.
4. Set `USE_QUINTIC` to `1` for minimum jerk or `0` for exponential smoothing in automatic mode. Upload the sketch and open the Serial Monitor at **115200 baud**.

| Command | Function |
| --- | --- |
| `g` | Start or resume motion |
| `s` | Pause motion and blinking while keeping the servos energized |
| `j` | Select joystick control |
| `c` | Select automatic pose sequencing (default) |

Send `g` to run the automatic sequence. For manual operation, centre both joysticks, send `j` and then `g`. During operation, send `j` or `c` to switch modes without uploading the sketch again.

---

## Results

### Simulated Neck Rotation

<p align="center">
  <img src="docs/replay.png" alt="D4 servo pulse width and rate of change during two consecutive head turns" width="850">
</p>

| D4 Servo Command | First Turn (1.1 s) | Return Turn (2.6 s) |
| --- | ---: | ---: |
| Target | 1060 µs | 1340 µs |
| Exponential Smoothing | 1075 µs | 1310 µs |
| Minimum Jerk | 1060 µs | 1340 µs |

### Observation

At 1.5 seconds, the direction of rotation reverses. The exponential controller changes its command rate abruptly. The minimum-jerk profile builds up speed gradually and reaches the target with zero final command rate.

The two profiles have different settling times. The lower plot shows the rate of change of pulse width averaged over 50 ms. Measuring actual head velocity requires tracking the mechanism during a physical test.

The desktop simulation passed 3,601 samples per profile over two cycles, along with tests for joystick inputs, mode switching and pause behaviour. The revised firmware still requires an Arduino Uno build and bench validation.

---

## References

The mechanical design is based on [James Bruton's animatronic head](https://www.youtube.com/watch?v=jsXolwJskKM). The [ServoSmoothing repository](https://github.com/XRobots/ServoSmoothing) contains the original CAD files and example code.
[Original MIT License](docs/UPSTREAM-LICENSE.txt)

---

## Future Improvements

- Compare trapezoidal and S-curve velocity profiles at matched turn angles and durations
- Track the head angle frame by frame to measure peak angular velocity and deceleration
- Compare measured motion with human head movement data reported in literature
- Evaluate which profiles produce the most natural-looking turns in a blinded video comparison
