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

This tree lists the source, test, result, and documentation files currently present in the repository.

```text
adas-qnx-scheduler/
├── include/
│   ├── depth_scheduler.hpp
│   └── fuzzy_scheduler.hpp
├── results/
│   ├── cpu_load/
│   │   ├── ADAS_CPU_Losd_Impact_Test.png
│   │   └── Threads.png
│   ├── ipc/
│   │   ├── IPC_Configuration.png
│   │   ├── IPC_Configuration_Run.png
│   │   ├── IPC_Performance_Benchmark.png
│   │   ├── IPC_Scheduler_Test.png
│   │   └── QNX_Separate-Process IPC Test.png
│   ├── scheduler/
│   │   ├── ADAS_Repeated_Benchmark.png
│   │   ├── ADAS_Scheduler_Benchmark.png
│   │   ├── ADAS_Scheduler_Consistency_Test.png
│   │   ├── ADAS_Scheduler_Consistency_test-2.png
│   │   ├── ADAS_Scheduler_Consistency_test_final.png
│   │   ├── Depth_Scheduler_Test.png
│   │   └── QNX_configuration.png
│   └── timer/
│       ├── ADAS_Timer_Stability_Test.png
│       ├── Deadline_miss_detection.png
│       ├── Depth_scheduler_timing_test.png
│       ├── Monitoring_test-2.png
│       ├── Monitoring_test.png
│       ├── Periodic_Timer_test.png
│       └── Timer_accuracy_test.png
├── src/
│   ├── cpu_load_test.cpp
│   ├── depth_scheduler.cpp
│   ├── fuzzy_scheduler.cpp
│   ├── ipc_client.cpp
│   ├── ipc_server.cpp
│   ├── scheduler_test.cpp
│   ├── timer_priority_test.cpp
│   └── timer_stability_test.cpp
├── tests/
│   ├── scheduler_consistency_test.cpp
│   ├── scheduler_consistency_test_v2.cpp
│   ├── scheduler_cpu_memory_monitor.cpp
│   ├── scheduler_deadline_miss_test.cpp
│   ├── scheduler_extended_consistency_test.cpp
│   ├── scheduler_initial_timing_test.cpp
│   ├── scheduler_performance_benchmark.cpp
│   ├── scheduler_periodic_timer_test.cpp
│   ├── scheduler_qnx_threaded_ipc_test.cpp
│   ├── scheduler_realtime_priority_test.cpp
│   ├── scheduler_repeated_benchmark.cpp
│   ├── scheduler_resource_monitor_test.cpp
│   └── scheduler_timer_accuracy_test.cpp
├── .gitignore
├── Makefile
└── README.md
```

The separate-process IPC experiment is implemented by `src/ipc_server.cpp` and `src/ipc_client.cpp`. The separate-process client is in `src/`, not `tests/`.

---

## Requirements

### Hardware

- A computer capable of running the QNX development environment.
- Virtual machine or compatible QNX target.
- Sufficient memory and CPU resources for the development environment.

### Software

- QNX Software Development Platform 8.0.
- QNX SDP 8.0 compiler and build tools.
- A C++ toolchain; the Makefile does not select a C++ language standard.
- Make.
- QNX 8.0 x86_64 target environment.

### Tested Environment

| Component           | Configuration       |
| ------------------- | ------------------- |
| QNX SDP             | 8.0                 |
| Target architecture | x86_64              |
| Target              | `QNX8_ADAS_Target`  |
| Compiler            | QNX `q++`           |
| C++ language mode   | Not specified by the Makefile |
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

Check that the QNX x86_64 C++ compiler variant is available:

```bash
q++ -Vgcc_ntox86_64_cxx
```

The Makefile selects this same compiler variant by default for `PLATFORM=x86_64`.

---

## Build Instructions

Run Make from the repository root in the configured QNX development environment. The Makefile defaults to `PLATFORM=x86_64`, `BUILD_PROFILE=debug`, and `build/x86_64-debug/` for executable output. Its compiler is `q++ -Vgcc_ntox86_64_cxx`, with `-Iinclude` and `-Wall -fmessage-length=0 -g -O0 -fno-builtin` for the default debug profile. It does not pass a `-std` option.

`make all` builds the six executables below; `make` has the same effect because `all` is the first target.

```bash
make all
```

| Make target | Source dependencies | Output |
| ----------- | ------------------- | ------ |
| `scheduler` | `src/scheduler_test.cpp`, `src/depth_scheduler.cpp`, `src/fuzzy_scheduler.cpp` | `build/x86_64-debug/adas_qnx_scheduler` |
| `server` | `src/ipc_server.cpp`, `src/depth_scheduler.cpp`, `src/fuzzy_scheduler.cpp` | `build/x86_64-debug/adas_ipc_server` |
| `client` | `src/ipc_client.cpp` | `build/x86_64-debug/adas_ipc_client` |
| `cpu_test` | `src/cpu_load_test.cpp`, `src/depth_scheduler.cpp`, `src/fuzzy_scheduler.cpp` | `build/x86_64-debug/adas_cpu_load_test` |
| `timer_test` | `src/timer_stability_test.cpp` | `build/x86_64-debug/adas_timer_stability_test` |
| `priority_test` | `src/timer_priority_test.cpp` | `build/x86_64-debug/adas_timer_priority_test` |

Build a single executable with its listed target, for example:

```bash
make scheduler
```

Other Makefile targets are `make clean` (removes the current output directory) and `make rebuild` (runs `clean` followed by `all`). The Makefile also defines `release`, `coverage`, and `profile` flag sets; the default is `debug`. The non-default profiles use `-O2`, `-g -O0 -ftest-coverage -fprofile-arcs`, and `-g -O0 -finstrument-functions`, respectively, in addition to `-Wall -fmessage-length=0`.

The `tests/*.cpp` files are not referenced by the Makefile and have no build targets here. Their compilation commands and executable paths need confirmation; they are not included in `make all`.

---

## Running the Tests

First build the required executable(s) from the repository root using the targets above. Run the resulting binaries on `QNX8_ADAS_Target` (x86_64), not on a normal Linux terminal. The commands below assume the build outputs are available on that target. The repository does not specify a build-output transfer/deployment command, so that step needs confirmation when building on a separate host. The Makefile output paths with its default settings are:

```bash
./build/x86_64-debug/adas_qnx_scheduler
./build/x86_64-debug/adas_cpu_load_test
./build/x86_64-debug/adas_timer_stability_test
./build/x86_64-debug/adas_timer_priority_test
```

These commands run the scheduler/IPC benchmark, CPU-load test, timer stability test, and priority test, respectively. Run each separately as needed. The remaining Makefile outputs are the IPC server and client.

For the separate-process IPC test, build both processes:

```bash
make server client
```

`adas_ipc_client` starts the server itself, using the fixed path `/tmp/adas_ipc_server` in `src/ipc_client.cpp`. Before running the client, the server executable must be made available at that path on the QNX target. The repository does not define a transfer or staging command for this step, so the exact command needs confirmation. Once the server is staged, run:

```bash
./build/x86_64-debug/adas_ipc_client
```

Do not start `adas_ipc_server` separately for this client test; the client launches it as a separate process. The `tests/*.cpp` programs, including the threaded IPC test, are separate source files without Makefile targets, so their build and run commands also need confirmation.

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

1. **Synthetic workload:** CPU, memory, IPC, and timer tests use synthetic workloads. They are measurements of the complete synthetic ADAS perception pipeline.

2. **Complete perception pipeline on QNX:** This project validates the scheduler component and supporting QNX functionality and also claim that YOLO, lane detection, or depth-estimation video processing runs as a complete pipeline on QNX.

3. **No hard real-time guarantee:** These experiments do not prove hard real-time behaviour or safety certification.

4. **Virtual-machine environment:** Results were collected in the tested QNX virtual-machine environment. Performance may differ on physical automotive hardware.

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

## License
This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for the complete license text and terms.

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
