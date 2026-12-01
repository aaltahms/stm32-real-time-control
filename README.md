# STM32 real-time control and scheduling

A 200 ms PID controller on an STM32F429, two gain trials against a simulated hot-air plant, and the scheduling experiments behind the firmware. The controller and plant math can also run on a laptop with a C99 compiler. The STM32 results below come from the original team lab.

## Closed-loop temperature control

**Situation.** A gain change can make a temperature controller respond faster initially while taking longer to settle. We needed to see the transient and check whether the controller still ran on time.

**Task.** Run an adjustable temperature loop on the STM32, expose a manual and automatic mode, and compare two trials with the PID tuning held constant.

**Action.** Our team gave one µC/OS-III task ownership of the controller and plant history. Button input, USB commands, and the LCD operated through separate tasks. We ran a 57 °C setpoint with a 200 ms sampling period, then increased the simulated plant gain by 25%. The controller applied output limits and conditional integration to handle saturation.

**Result.** The higher-gain trial reached its peak sooner, but its estimated 2% settling time increased from **2.0 to 3.6 seconds**. The firmware reported **zero late cycles** in both captured runs. The board ran the control software and plant model. The temperatures shown are model indications. [Recorded trial comparison](measurements/gain-trials.csv) · [Original controller functions](control/lab3_control.h)

| Recorded quantity | Nominal gain | Gain +25% |
| --- | ---: | ---: |
| Voltage reference | 7.128 V | 7.128 V |
| Peak output | 7.224 V | 7.335 V |
| Overshoot | 1.35% | 2.90% |
| Estimated peak time | 2.8 s | 2.2 s |
| Estimated 2% settling time | 2.0 s | 3.6 s |
| Reported late count | 0 | 0 |

### Replay the model

The host runner calls the course controller directly. Each row samples the plant output before applying the next actuator command. The time column is simulated time. Firmware scheduling and USB telemetry are measured only in the board trials.

```sh
cc -std=c99 -O2 -Wall -Wextra control/replay.c -o replay
./replay > nominal.csv
./replay gain-plus-25 > higher-gain.csv
```

![Host replay of the nominal and higher-gain step responses, showing the higher-gain model overshooting and returning toward the same reference.](measurements/model-response.svg)

Each command writes 100 samples at 200 ms intervals. Compare the peaks, the actuator's initial 10 V saturation, and the return toward the reference. The replay peaks at 7.224 V and 7.335 V when rounded to three decimals. In the higher-gain replay the actuator command is still alternating around its equilibrium at the end of the 20-second window. The published [board results](measurements/gain-trials.csv) remain separate from the generated traces.

## A queue under backpressure

**Situation.** A producer and consumer sharing a serial console can appear to run in order even when one outruns the other. **Task.** Demonstrate what happens at both ends of a bounded FreeRTOS queue. **Action.** Our team used a five-element queue of copied integers, first with a 500 ms producer and 2,000 ms consumer delay, then with the rates reversed. We observed blocked tasks, printed the received sequence, and separately exercised binary semaphore signalling and mutex-protected output. **Result.** The faster-producer capture preserved values **1 through 25** while the producer waited for space. The faster-consumer capture preserved **1 through 26** while the consumer waited for data. Neither capture showed an order error.

## Identifying the plant before tuning

**Situation.** The hot-air model changes with blower opening. **Task.** Establish controller settings from observed behaviour in LabVIEW. **Action.** Our team stepped the simulated input from 4 V to 6 V at a 60° blower opening and recorded the voltage response. In a separate closed-loop trial at a 52 °C setpoint, we increased proportional gain until the model sustained oscillation. **Result.** The step response gave a dead-time estimate of **0.2 s** and a time constant of **2.0 s**. The closed-loop trial produced an ultimate gain of **8.615** and an estimated oscillation period of **1.15 s**.

## Scheduling design study · adaptive cruise control

**Situation.** Display refresh, sensing, and control have different timing needs. **Task.** In an individual design assignment, I specified a task schedule that kept a slow display update from delaying fault handling. **Action.** I mapped the work into five tasks, a 40 ms timer interrupt, and explicit handoffs between sensing, computation, and output. **Result.** The design produced a task diagram and RTOS pseudocode that trace a sensor release through its deadline and define cancellation and fault paths. It was a scheduling design exercise. Vehicle performance and safety certification were outside the study.
