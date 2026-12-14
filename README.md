# QNX ADAS Scheduler

A C++-based Adaptive Depth Scheduling System for Advanced Driver Assistance Systems (ADAS), ported and evaluated on **QNX SDP 8.0**.

The project focuses on adaptive depth-processing decisions, fuzzy scheduling, QNX message-passing IPC, CPU and memory monitoring, timer behaviour, and scheduler performance under synthetic workloads.

---

## Table of Contents

- [Overview](#overview)
- [Motivation](#motivation)
- [Key Features](#key-features)
- [System Architecture](#system-architecture)
- [Scheduling Logic](#scheduling-logic)
- [Technology Stack](#technology-stack)
- [Repository Structure](#repository-structure)
- [Requirements](#requirements)
- [QNX Environment Setup](#qnx-environment-setup)
- [Build Instructions](#build-instructions)
- [Running the Tests](#running-the-tests)
- [Experimental Results](#experimental-results)
- [Test Coverage](#test-coverage)
- [Limitations](#limitations)
- [Future Work](#future-work)
- [Contributing](#contributing)

---

## Overview

Modern ADAS applications use computationally intensive operations such as object detection, depth estimation, lane detection, and collision-risk analysis.

Running every perception operation at the same frequency can consume significant CPU resources. However, skipping important processing during high-motion or potentially dangerous situations can affect system responsiveness.

This project explores an adaptive scheduling approach for depth processing.

The scheduler evaluates input parameters such as:

- Motion score
- Processing time
- Target frame time
- Depth-processing enable/disable state

Based on these inputs, it determines whether depth processing should execute immediately or be skipped temporarily.

The original scheduling component has been ported and tested in a QNX SDP 8.0 environment. Additional experiments evaluate its functional behaviour, execution performance, IPC communication, CPU usage, private memory reservation, and timer behaviour.

**Important:** This repository evaluates the scheduling component and supporting QNX functionality. It does not claim to run the complete video-perception pipeline on QNX.

---

## Motivation

In an ADAS environment, computational resources are limited and processing requirements can change from frame to frame.

For example:

- During low vehicle or scene motion, depth estimation may not need to execute on every frame.
- During high motion, the scheduler should prioritise depth processing.
- Under increased processing load, the scheduler should adapt its execution frequency.
- When depth processing is disabled, fuzzy scheduling should not execute unnecessarily.

The objective is to explore whether adaptive scheduling can manage depth-processing frequency while preserving important safety-related scheduling behaviour.

---

## Key Features

### 1. Adaptive Depth Scheduling

- Evaluates motion and processing-load inputs.
- Selects a depth-processing interval.
- Determines whether depth processing should run or be skipped.
- Maintains the next scheduled depth frame.

### 2. Fuzzy Scheduling

- Uses the existing fuzzy scheduling component.
- Evaluates scheduling inputs.
- Tracks the number of fuzzy-function calls.
- Supports deterministic behaviour for identical input sequences.

### 3. High-Motion Safety Override

- Detects high-motion conditions.
- Forces immediate depth processing when the override is active.
- Includes threshold-boundary validation.

### 4. QNX Compatibility

- Builds the C++ scheduler using the QNX toolchain.
- Uses QNX-specific system APIs for selected experiments.
- Evaluates scheduler execution in a QNX 8.0 environment.

### 5. QNX Message-Passing IPC

Demonstrates communication using:

- `ChannelCreate()`
- `ConnectAttach()`
- `MsgSend()`
- `MsgReceive()`
- `MsgReply()`
- `ConnectDetach()`
- `ChannelDestroy()`

The repository includes a threaded client-server IPC demonstration and a separate-process IPC experiment.

### 6. CPU and Memory Monitoring

- Measures process CPU time.
- Calculates CPU utilization on a one-core basis.
- Reads private memory reservation using QNX process-manager APIs.
- Tracks scheduler iterations and fuzzy-function calls.

### 7. Performance and Stress Testing

- Measures scheduler execution time.
- Calculates latency percentiles.
- Tests repeated benchmark runs.
- Validates scheduling behaviour over extended frame sequences.

### 8. Timer and Priority Experiments

- Tests periodic timer intervals.
- Measures timer jitter and deadline misses.
- Experiments with normal scheduling and `SCHED_RR`.
- Checks whether the requested thread scheduling policy and priority were applied.

---

## System Architecture

The project is organised around the scheduler component and independent QNX validation programs.

```text
                  ADAS INPUT PARAMETERS
                           |
                           |
              +------------+------------+
              |                         |
          Motion Score            Processing Time
              |                         |
              +------------+------------+
                           |
                           v
                +--------------------+
                |   Depth Scheduler  |
                +--------------------+
                           |
                           v
                +--------------------+
                |  Fuzzy Scheduler   |
                +--------------------+
                           |
                           v
                +--------------------+
                | Scheduling Decision|
                +--------------------+
                           |
                +----------+----------+
                |                     |
                v                     v
           RUN DEPTH              SKIP DEPTH
                |
                v
        Next Depth Frame
```

The QNX validation programs test different aspects of the implementation independently.

```text
                  QNX SDP 8.0
                       |
          +------------+------------+
          |            |            |
          v            v            v
      Scheduler      QNX IPC     Resource
       Tests         Tests       Monitoring
          |            |            |
          v            v            v
      Functional    Client-Server  CPU and
      Validation    Communication  Memory
          |
          v
      Performance
      Benchmarking

          +-------------------------+
          |                         |
          v                         v
      Timer Tests             Priority Tests
          |                         |
          v                         v
      Jitter and               Scheduling Policy
      Deadline Analysis        Verification
```

---

## Scheduling Logic

The scheduler receives the following inputs:

| Input             | Description                                  |
| ----------------- | -------------------------------------------- |
| Frame count       | Current frame number                         |
| Motion score      | Indicates the motion level                   |
| Processing time   | Time consumed by processing                  |
| Target frame time | Expected frame-processing interval           |
| Depth enabled     | Controls whether depth processing is enabled |

The scheduler produces a result containing:

| Output             | Description                                 |
| ------------------ | ------------------------------------------- |
| `run_depth_now`    | Whether depth processing should execute     |
| `high_motion`      | Whether the high-motion condition is active |
| `depth_interval`   | Selected depth-processing interval          |
| `next_depth_frame` | Next scheduled depth-processing frame       |

The tested scheduling interval remains within the range of 1–5 frames.

When the high-motion override is active, the scheduler requests immediate depth execution.

When depth processing is disabled, the scheduler avoids fuzzy scheduling calls.

For a zero target frame time, the tested implementation executes depth processing while skipping fuzzy scheduling and preserving the relevant scheduler state.

---

## Technology Stack

| Technology              | Purpose                              |
| ----------------------- | ------------------------------------ |
| C++                     | Scheduler implementation and testing |
| QNX SDP 8.0             | Target operating system              |
| QNX C++ Toolchain       | Compilation                          |
| QNX Neutrino IPC        | Message-passing communication        |
| POSIX Threads           | Thread management                    |
| `clock_gettime()`       | Timing and CPU-time measurements     |
| `clock_nanosleep()`     | Periodic timer experiments           |
| QNX Process Manager API | Private memory monitoring            |
| Make                    | Build automation                     |

---

## Repository Structure

The following is the recommended organisation for the repository. Keep the actual filenames consistent with the source files committed to GitHub.

```text
adas-qnx-scheduler/
│
├── src/
│   ├── depth_scheduler.cpp
│   └── fuzzy_scheduler.cpp
│
├── include/
│   ├── depth_scheduler.hpp
│   └── fuzzy_scheduler.hpp
│
├── tests/
│   ├── scheduler_initial_timing_test.cpp
│   ├── scheduler_performance_benchmark.cpp
│   ├── scheduler_repeated_benchmark.cpp
│   ├── scheduler_resource_monitor_test.cpp
│   ├── scheduler_realtime_priority_test.cpp
│   ├── scheduler_periodic_timer_test.cpp
│   ├── scheduler_timer_accuracy_test.cpp
│   ├── scheduler_deadline_miss_test.cpp
│   ├── scheduler_consistency_test.cpp
│   ├── scheduler_consistency_test_v2.cpp
│   ├── scheduler_extended_consistency_test.cpp
│   ├── scheduler_cpu_memory_monitor.cpp
│   └── scheduler_qnx_threaded_ipc_test.cpp
│
├── results/
│   ├── scheduler/
│   ├── ipc/
│   ├── cpu-memory/
│   └── timer/
│
├── Makefile
├── README.md
├── LICENSE
└── .gitignore
```

The structure is illustrative. Include only files that actually exist and have been verified. The separate-process IPC source and other test programs should also be added under `tests/` using their actual filenames.

---

## Requirements

### Hardware

- A computer capable of running the QNX development environment.
- Virtual machine or compatible QNX target.
- Sufficient memory and CPU resources for the development environment.

### Software

- QNX Software Development Platform 8.0.
- QNX SDP 8.0 compiler and build tools.
- C++17-compatible toolchain.
- Make.
- QNX 8.0 x86_64 target environment.

### Tested Environment

| Component           | Configuration       |
| ------------------- | ------------------- |
| QNX SDP             | 8.0                 |
| Target architecture | x86_64              |
| Compiler            | QNX `q++`           |
| C++ standard        | C++17               |
| Build system        | Make                |
| Target environment  | QNX virtual machine |

---

## QNX Environment Setup

Install QNX SDP 8.0 and configure the QNX development environment.

Open the QNX command prompt or a terminal where the QNX environment has been configured.

Verify the compiler:

```bash
q++ --version
```

Check that the QNX compiler variant is available:

```bash
q++ -Vgcc_ntox86_64
```

The project was built using the following compiler variant:

```text
gcc_ntox86_64_cxx
```

---

## Build Instructions

Clone the repository:

```bash
git clone https://github.com/Sachin1707-jpg/adas-qnx-scheduler.git
```

Enter the project directory:

```bash
cd adas-qnx-scheduler
```

Build the project using the Makefile:

```bash
make
```

If the Makefile defines a clean target:

```bash
make clean
```

Then rebuild:

```bash
make
```

The Makefile should use the QNX compiler variant:

```makefile
QXX = q++ -Vgcc_ntox86_64_cxx
```

Use the targets defined in the committed Makefile to build individual test programs.

**Note:** The exact executable names and individual Makefile target names should be documented here after confirming them against the final Makefile.

---

## Running the Tests

Run the test executables on the QNX target environment, not on a normal Linux terminal.

### 1. Functional Consistency Test

The extended consistency test validates:

- Motion-level boundaries.
- Processing-load behaviour.
- High-motion safety override.
- Disabled-depth behaviour.
- Zero target frame-time handling.
- Deterministic scheduling decisions.
- Processing-load saturation.
- Repeated high-motion boundary execution.
- 1,000-frame stress test.
- 10,000-frame extended stress test.

Expected successful output:

```text
TOTAL PASSED: 21
TOTAL FAILED: 0
RESULT: ALL TESTS PASSED
```

### 2. Scheduler Performance Benchmark

The benchmark performs:

- 1,000 warm-up iterations.
- 10,000 measured iterations.
- Average, minimum, and maximum latency calculations.
- P50, P95, and P99 latency calculations.

The repeated benchmark executes multiple independent runs to examine variation in scheduler execution time.

### 3. CPU and Memory Monitoring

The QNX resource-monitoring test:

- Runs a synthetic scheduler workload for 60 seconds.
- Samples CPU and memory every five seconds.
- Measures process CPU time.
- Reports private memory reservation.
- Tracks scheduler iterations and fuzzy-function calls.

### 4. QNX IPC Test

The threaded IPC test creates a QNX channel, starts a server thread, and sends scheduler requests from a client.

It demonstrates:

- Channel creation.
- Client-server communication.
- Scheduler execution inside the server.
- Response delivery.
- Graceful shutdown.

The separate-process IPC experiment evaluates communication between distinct processes.

### 5. Timer Stability Test

The timer experiments use periodic timing to evaluate:

- Actual timer intervals.
- Average interval.
- Minimum and maximum interval.
- Average absolute jitter.
- Maximum absolute jitter.
- Deadline misses.

### 6. Scheduling Priority Test

The priority experiment compares normal thread scheduling with `SCHED_RR`.

It also verifies the applied scheduling policy and priority using `pthread_getschedparam()`.

---

## Experimental Results

The following results were obtained from the QNX experiments shared for this project.

### 1. Scheduler Functional Validation

| Metric                      |     Result |
| --------------------------- | ---------: |
| Functional checks passed    |         21 |
| Functional checks failed    |          0 |
| Extended stress-test frames |     10,000 |
| Scheduler interval range    | 1–5 frames |
| Deterministic behaviour     |     Passed |
| High-motion override        |     Passed |

The functional validation confirmed the tested scheduler behaviour across boundary conditions and extended synthetic input sequences.

### 2. Scheduler Performance Benchmark

The scheduler benchmark used 1,000 warm-up iterations followed by 10,000 measured iterations.

| Metric           |        Run 1 |        Run 2 |        Run 3 |
| ---------------- | -----------: | -----------: | -----------: |
| Average latency  | 57,551.10 ns | 59,040.18 ns | 50,898.73 ns |
| Minimum latency  |        38 ns |        34 ns |        37 ns |
| P50 latency      |       135 ns |       137 ns |       124 ns |
| P95 latency      |   212,414 ns |   219,621 ns |   156,671 ns |
| P99 latency      |   254,825 ns |   256,260 ns |   210,820 ns |
| Maximum latency  | 2,334,386 ns |   410,881 ns | 1,378,249 ns |
| Calls above 1 ms |            4 |            0 |            2 |

These values represent the measured scheduler update-call latency in the tested environment.

The variation between runs shows why reporting only average latency would be insufficient. Tail latency and maximum latency are also important.

### 3. CPU and Memory Monitoring

Verified 60-second synthetic workload results:

| Metric                     |        Result |
| -------------------------- | ------------: |
| Monitoring duration        |    60 seconds |
| Scheduler iterations       |        14,431 |
| Fuzzy-function calls       |         7,215 |
| Total process CPU time     | 4.628 seconds |
| Average CPU utilization    |        7.713% |
| Private memory reservation |        812 KB |

The memory figure represents private memory reservation. It should not be interpreted as total process RSS or total system RAM consumption.

CPU utilization is calculated on a one-core basis.

### 4. CPU Load Impact

The scheduler was evaluated under a baseline condition and with one synthetic CPU worker.

| Metric          |     Baseline | CPU Worker Loaded |
| --------------- | -----------: | ----------------: |
| Average latency |    43.307 µs |         45.577 µs |
| P95 latency     |   153.343 µs |        158.021 µs |
| P99 latency     |   235.033 µs |        199.296 µs |
| Maximum latency | 1,631.129 µs |      1,734.145 µs |

Average latency increased by approximately 5.242% in the loaded experiment.

The results indicate that the tested synthetic CPU workload affected average scheduler latency. They do not establish behaviour under every possible system load.

### 5. Separate-Process IPC

| Metric                |                     Result |
| --------------------- | -------------------------: |
| Successful requests   |                     10,000 |
| Failed requests       |                          0 |
| Average IPC latency   |                  37.863 µs |
| Minimum latency       |                   1.856 µs |
| Maximum latency       |               1,056.312 µs |
| P95 latency           |                 120.403 µs |
| Throughput            | 26,312.906 requests/second |
| Process configuration | Separate client and server |

The experiment verified message exchange between separate processes, with no failed requests in the recorded run.

These values belong to the separate-process IPC experiment, not the 10-request threaded IPC demonstration.

### 6. Timer Stability

The Timer V2 experiment used 1,000 intervals with a nominal period of 100 ms and a deadline tolerance of 1 ms.

| Metric                     |      Result |
| -------------------------- | ----------: |
| Target interval            |      100 ms |
| Average interval           |  100.001 ms |
| Minimum interval           |   52.505 ms |
| Maximum interval           |  147.373 ms |
| Average absolute jitter    |    5.213 ms |
| Maximum absolute jitter    |   47.495 ms |
| Average lateness           |    4.536 ms |
| Maximum lateness           |   53.047 ms |
| P50 lateness               |    1.891 ms |
| P95 lateness               |   17.237 ms |
| P99 lateness               |   41.283 ms |
| Deadline misses            | 788 / 1,000 |
| Maximum consecutive misses |          29 |

The results show that the tested timer workload did not consistently meet the 1 ms deadline tolerance.

### 7. Scheduling Priority Experiment

Two experiments compared normal scheduling with `SCHED_RR` priority 20.

| Experiment                | Normal Scheduling |            SCHED_RR |
| ------------------------- | ----------------: | ------------------: |
| First experiment          |  850 misses (85%) |  879 misses (87.9%) |
| Reversed-order experiment |  980 misses (98%) | 1,000 misses (100%) |

The scheduling policy and priority were verified using `pthread_getschedparam()`.

The experiments did not show a consistent improvement in deadline misses from using `SCHED_RR` priority 20.

These results should be reported as observed, rather than claiming that priority scheduling improved timer performance.

---

## Test Coverage

The project includes independent tests for different scheduler and QNX behaviours.

| Test Area                 | Main Objective                              |
| ------------------------- | ------------------------------------------- |
| Initial timing            | Measure basic scheduler update duration     |
| Performance benchmark     | Measure average and percentile latency      |
| Repeated benchmark        | Evaluate run-to-run variation               |
| Resource monitoring       | Generate a synthetic scheduler workload     |
| Priority verification     | Check applied thread scheduling policy      |
| Periodic timer            | Validate periodic timer operation           |
| Timer accuracy            | Measure interval variation and jitter       |
| Deadline testing          | Count deadline misses                       |
| Consistency testing       | Validate functional scheduling behaviour    |
| Extended consistency      | Run 10,000-frame stress validation          |
| CPU and memory monitoring | Measure process CPU time and private memory |
| Threaded IPC              | Demonstrate QNX message passing             |
| Separate-process IPC      | Evaluate communication between processes    |

---

## Limitations

The experimental results must be interpreted within the scope of the tests.

1. **Synthetic workload:** CPU, memory, IPC, and timer tests use synthetic workloads. They are measurements of the complete ADAS perception pipeline.

2. **Complete perception pipeline on QNX:** This project validates the scheduler component and supporting QNX functionality. It does claim that YOLO, lane detection, or depth-estimation video processing runs as a complete pipeline on QNX.

3. **Timer deadline misses:** The Timer V2 experiment recorded 788 deadline misses under a 1 ms tolerance. Therefore, the current results do not demonstrate consistent compliance with that deadline.

4. **Priority experiment:** The recorded experiments did not establish a consistent improvement from `SCHED_RR` priority 20.

5. **Memory measurement:** The reported 812 KB is private memory reservation, not total process RSS.

6. **No hard real-time guarantee:** These experiments do not prove hard real-time behaviour or safety certification.

7. **Virtual-machine environment:** Results were collected in the tested QNX virtual-machine environment. Performance may differ on physical automotive hardware.

---

## Future Work

Potential areas for further development include:

- Integrating the scheduler with a complete QNX-based ADAS application.
- Connecting real perception outputs to scheduler inputs.
- Evaluating the scheduler on physical embedded hardware.
- Investigating timer deadline misses and scheduling latency.
- Improving IPC communication between independent ADAS components.
- Evaluating resource usage under more realistic workloads.
- Extending tests to longer-running workloads.
- Comparing scheduling behaviour under different system loads.
- Exploring integration with a QNX device driver such as `/dev/smart_adas`.

These are proposed development areas, not completed features.

---

## Contributing

Contributions, bug reports, and technical suggestions are welcome.

To contribute:

1. Fork the repository.
2. Create a new branch.
3. Make your changes.
4. Add or update relevant tests.
5. Verify the changes in the QNX environment.
6. Submit a pull request with a clear description.

Please preserve the original scheduler implementation and its attribution when modifying or redistributing reused code.

---

## Acknowledgements

- QNX Software Development Platform 8.0.
- QNX Neutrino message-passing and process-management APIs.
- The original ADAS scheduler implementation and its contributors.

---

**Project Focus:** Adaptive ADAS Depth Scheduling on QNX
**Operating System:** QNX SDP 8.0
**Implementation Language:** C++
**Target Architecture:** x86_64
