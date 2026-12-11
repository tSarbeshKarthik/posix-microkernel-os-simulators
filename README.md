# POSIX Microkernel & Operating Systems Simulators

A collection of low-level systems programming implementations in C covering Inter-Process Communication (IPC), POSIX file system calls, real-time OS thread scheduling, and classical resource allocation algorithms.

## Repository Structure

| Directory | Description | Key Concepts & System Calls |
| :--- | :--- | :--- |
| `microkernel-ipc/` | Simulated microkernel architecture delegating process management, file I/O, and keyboard driver tasks to isolated child servers. | `fork()`, `pipe()`, `waitpid()`, IPC message passing |
| `custom-unix-utils/` | Custom implementations of standard Linux CLI tools (`mycp`, `myls`, `mygrep`, `dirfind`) complete with a formatted UNIX `man` page (`dirfind.1`). | `open()`, `read()`, `write()`, `opendir()`, `readdir()`, `stat()` |
| `zephyr-rtos-scheduler/` | Multi-threaded producer-worker scheduling workloads benchmarked on Zephyr RTOS v3.7.0 (`native_sim`) with configurable priority and time-slicing. | `k_thread_create()`, `k_msgq`, `k_sem`, `k_mutex`, `CONFIG_TIMESLICING` |
| `memory-and-cpu-schedulers/` | Core OS kernel algorithms for CPU scheduling, deadlock avoidance, virtual memory page replacement, and disk block allocation. | FCFS, Preemptive Priority, Banker's Algorithm, FIFO/Optimal/LRU/LFU, Global FIFO |

## How to Compile & Run (Linux / WSL)

### 1. Microkernel with Subsystems
```bash
cd microkernel-ipc
gcc -Wall -Wextra microkernel.c -o microkernel
./microkernel
```

### 2. Custom UNIX Utilities & Man Page
```bash
cd custom-unix-utils
gcc -Wall mycp.c -o mycp
gcc -Wall myls.c -o myls
gcc -Wall mygrep.c -o mygrep
gcc -Wall dirfind.c -o dirfind

# View custom manual page
man ./dirfind.1
```

### 3. Zephyr RTOS Scheduler (`native_sim`)
```bash
cd zephyr-rtos-scheduler
west build -b native_sim .
./build/zephyr/zephyr.exe
```

### 4. Kernel Scheduling & Memory Simulators
```bash
cd memory-and-cpu-schedulers
gcc -Wall cpu_schedulers.c -o cpu_schedulers
gcc -Wall bankers_algorithm.c -o bankers_algorithm
gcc -Wall page_replacement.c -o page_replacement
gcc -Wall global_fifo.c -o global_fifo
gcc -Wall file_allocation.c -o file_allocation
```

## Tech Stack
- **Language:** C (C11 / POSIX)
- **OS & RTOS:** Ubuntu Linux, Zephyr RTOS v3.7.0
- **Build & Tooling:** GCC, CMake, West

## Author
- **Sarbesh Karthik T**
