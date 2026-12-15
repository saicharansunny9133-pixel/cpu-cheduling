# CPU Scheduling Simulator

A menu-driven, terminal-based CPU scheduling simulator written in C.

## Algorithms
- FCFS
- SJF (non-preemptive)
- SRTF (preemptive SJF)
- Priority (non-preemptive and preemptive; lower number = higher priority)
- Round Robin (custom time quantum)

## Build and run
    make
    ./cpu_scheduler

Or without make:

    gcc -O2 -Wall -o cpu_scheduler cpu_scheduler.c
    ./cpu_scheduler

## Features
- Enter processes manually or load sample data
- Colored Gantt chart (with idle gaps)
- Per-process completion, turnaround, waiting and response times
- Averages, CPU utilization, throughput, context switches
- Compare all algorithms side by side

Requires a terminal with ANSI color support (Linux, macOS, Windows Terminal).
