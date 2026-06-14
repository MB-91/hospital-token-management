# Hospital Token Management System

A console-based **Hospital Token Management System (HTMS)** built in C++ for a Data Structures & Algorithms lab project. It simulates patient registration, queue management, doctor assignment, and persistent storage — all implemented with classic DSA concepts (no STL containers like `vector` or `queue` for core logic).

## Features

- **Patient registration** — Regular and Emergency tokens with auto-generated IDs
- **Priority queue** — Emergency patients are served before regular ones
- **Regular FIFO queue** — First-in-first-out for standard appointments
- **Doctor management** — Add doctors, toggle availability, assign by department
- **Search** — Find patients by token (binary search) or name (linear search)
- **History stack** — Track served and cancelled patients (LIFO)
- **Statistics dashboard** — Waiting counts, served/cancelled totals, average wait time
- **CSV persistence** — Patients, doctors, history, and token counter saved to disk
- **Cross-platform** — Colored console UI on Windows; runs on Linux/macOS without colors

## Data Structures Used

| Structure | Implementation | Purpose |
|-----------|----------------|---------|
| Priority Queue | Singly linked list | Emergency-first patient ordering |
| Regular Queue | Singly linked list | FIFO for regular patients |
| History Stack | Singly linked list | Served / cancelled records |
| Doctor List | Doubly linked list | Doctor records with efficient removal |
| Patient storage | Fixed-size arrays | Main patient database |
| Search | Insertion sort + binary search | Lookup by token number |
| Search | Linear search | Lookup by patient name |

## Departments

Cardiology · Neurology · Orthopedics · Pediatrics · Emergency · General

## Requirements

- C++11 or later
- `g++` (MinGW on Windows, GCC on Linux, or Clang on macOS)

## Build & Run

### Main application

```bash
g++ -o hospital_tms hospital_tms.cpp -std=c++11
./hospital_tms          # Linux / macOS
hospital_tms.exe        # Windows
```

On first run, the program creates `patients.csv`, `doctors.csv`, `history.csv`, and `token_counter.txt` in the working directory.

### Test suite

```bash
g++ -o test_hospital test_hospital_tms.cpp -std=c++11
./test_hospital
```

The test suite covers utilities, all queue/stack/list classes, search algorithms, file I/O, and a full integration simulation with 35+ patients and 32 doctors.

## Main Menu

| Option | Action |
|--------|--------|
| 1 | Register new patient |
| 2 | Call next patient |
| 3 | Display queue |
| 4 | Search patient |
| 5 | Cancel token |
| 6 | Patient history |
| 7 | Doctor management |
| 8 | Statistics dashboard |
| 0 | Exit (saves all data) |

## Project Structure

```
├── hospital_tms.cpp       # Main application (single-file)
├── test_hospital_tms.cpp  # Comprehensive automated test suite
├── README.md
└── .gitignore
```

## Author

DSA Lab Project — Bilal

## License

This project is open source and available for educational use.
