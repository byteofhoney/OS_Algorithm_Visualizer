# CPU Scheduling & Memory Management Simulator

A desktop simulator built with **C++ and SFML** that visually demonstrates core Operating System algorithms for CPU scheduling and memory management.

---

## About the Project

This application provides an interactive GUI to simulate and visualize how an OS handles process scheduling and page replacement. Users can input their own processes or page reference strings and instantly see the results rendered visually.

---

## Screenshots

| Home Screen | CPU Scheduling |
|---|---|
| ![Home](screenshots/home.png) | ![CPU](screenshots/cpu.png) |

| Memory Management |
|---|
| ![Memory](screenshots/memory.png) |

---

## Features

**CPU Scheduling Module:**
- First Come First Serve (FCFS)
- Shortest Job First (SJF)
- Round Robin (RR)
- Live Gantt Chart visualization
- Results table with Arrival, Burst, Wait and Turnaround Time
- Average Waiting Time and Turnaround Time

**Memory Management Module:**
- FIFO Page Replacement
- LRU (Least Recently Used) Page Replacement
- Frame-by-frame visualization with Hit/Fault indicators
- Page fault count, hit count and fault rate

---

## Tech Stack

- **Language:** C++
- **Graphics Library:** SFML 2.6.1
- **IDE:** VS Code
- **Compiler:** g++ (via MSYS2/UCRT64)

---

## In Order to Run

### Requirements
- [SFML 2.6.1](https://www.sfml-dev.org/download.php) installed
- g++ compiler (via MSYS2 recommended on Windows)

### Steps
1. Clone the repository:
   ```bash
   git clone https://github.com/byteofhoney/OS_Algorithm_Visualizer.git
   cd OS_Algorithm_Visualizer
   ```

2. Build the project:
   ```bash
   g++ main.cpp -o OsProject.exe -I C:/msys64/ucrt64/include -L C:/msys64/ucrt64/lib -lsfml-graphics -lsfml-window -lsfml-system
   ```

3. Run the executable:
   ```bash
   ./OsProject.exe
   ```

> ! Make sure the `arial` font file is in the same folder as the executable when running.

---

## Project Structure

```
OS-Simulator/
├── main.cpp          # Main application and UI logic
├── algorithms.h      # All scheduling and page replacement algorithms
├── arial             # Font used in the UI
├── screenshots/      # App screenshots
└── .vscode/          # VS Code build and debug configuration
```

---

## Algorithms Implemented

| Algorithm | Type | Description |
|---|---|---|
| FCFS | CPU Scheduling | Runs processes in arrival order |
| SJF | CPU Scheduling | Picks shortest burst time next |
| Round Robin | CPU Scheduling | Each process gets equal time slice |
| FIFO | Page Replacement | Replaces the oldest page in memory |
| LRU | Page Replacement | Replaces the least recently used page |
