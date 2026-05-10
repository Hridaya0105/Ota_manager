# Automotive OTA Update & Rollback Manager

## Overview
This project simulates an Automotive Over-The-Air (OTA) Update System using Linux system programming concepts.

The project demonstrates:
- Multi-processing
- IPC mechanisms
- Signal handling
- Multithreading
- Logging system
- Dual partition OTA update mechanism

---

## Features

- Partition A / Partition B system
- OTA update simulation
- Rollback support
- Shared memory
- Message queue
- Signal handling
- Logging with timestamps

---

## Folder Structure

```text
src/          -> Source code
logs/         -> Log files
docs/         -> Project documentation
diagrams/     -> Architecture diagrams
```

---

## Build Instructions

```bash
make clean
make all
```

---

## Run Instructions

```bash
make run
```

---

## Signal Commands

```bash
kill -USR1 <PID>   # Trigger update
kill -USR2 <PID>   # Switch partition
kill -INT <PID>    # Exit system
```

---

## System Calls Used

- fork()
- execl()
- waitpid()
- msgget()
- msgsnd()
- msgrcv()
- shmget()
- shmat()
- signal()
- open()
- read()
- write()

---

## Sample Output

```text
>>> Partition A ACTIVE
Partition B INACTIVE

[Manager] UPDATE triggered
[Manager] Switched to B

>>> Partition B ACTIVE
```

---

## Author

HRIDAYA PATWARI
