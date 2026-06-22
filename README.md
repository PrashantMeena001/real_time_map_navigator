# 🚦 Real-Time Map Navigator & Traffic Simulator

A high-performance, interactive C++ application built with SDL2 that simulates city traffic and visualizes dynamic pathfinding algorithms in real-time. 

Watch as your personal vehicle dynamically reroutes around heavy traffic jams mid-journey, while hundreds of simulated background vehicles organically create dynamic congestion across a procedurally generated city grid!

---

## ✨ Key Features

- **Dynamic Real-Time Rerouting:** Set a source and destination, and your vehicle will continuously travel along the optimal path. If traffic builds up ahead, the remaining path is instantly recalculated to detour around the congestion!
- **Continuous Looping Journeys:** When your vehicle reaches the destination, it instantly loops back to the start for an infinite simulation loop, allowing you to observe long-term traffic patterns.
- **Three Pathfinding Algorithms:** Seamlessly switch between algorithms to see how they perform and visually compare the number of nodes they explore:
  - 🟡 **Dijkstra:** The classic shortest-path algorithm.
  - 🟢 **A* (A-Star):** Uses a spatial heuristic for vastly optimized pathfinding.
  - 🟣 **Bidirectional Dijkstra:** Searches from both the source and destination simultaneously to meet in the middle.
- **Organic Traffic Simulation:** Hundreds of individual vehicles are simulated simultaneously. The weight of every road is penalized quadratically based on the number of vehicles currently driving on it.
- **Procedural City Generation:** Every run generates a unique, highly connected graph-based city grid with highways, main roads, and residential streets.
- **Interactive Camera:** Smoothly pan and zoom around the map using your mouse to inspect intricate traffic interactions up close.

---

## 🎮 Controls

### Mouse Controls
- **Hover + `[S]` Key:** Set the **Source** node (marked with a permanent green dot).
- **Hover + `[E]` Key:** Set the **Destination** node (marked with a red dot).
- **Scroll Wheel:** Zoom in and out smoothly.
- **Middle Click / Ctrl+Drag:** Pan the camera around the map.

### Keyboard Controls
- `[1]`: Use Dijkstra's Algorithm
- `[2]`: Use A* Algorithm (Default)
- `[3]`: Use Bidirectional Dijkstra
- `[C]`: Toggle Comparison Mode (Visually compares the explored nodes of all algorithms simultaneously)
- `[+]` or `[=]`: Spawn 20 more background vehicles
- `[-]`: Remove 20 background vehicles
- `[D]`: Toggle dynamic rerouting for background vehicles
- `[F]`: Fast forward simulation (2x speed)
- `[G]`: Slow down simulation (0.5x speed)
- `[SPACE]`: Pause/Resume simulation
- `[HOME]`: Reset camera to fit the map
- `[R]`: Reset user path
- `[ESC]`: Quit the application

---

## 🛠️ Build & Run Instructions

### Prerequisites
You need **C++17** and the **SDL2** library installed on your system.

**macOS (Homebrew):**
```bash
brew install sdl2
```

**Linux (Ubuntu/Debian):**
```bash
sudo apt-get install libsdl2-dev
```

### Building the Project
Simply clone the repository and run `make` in the project root directory:

```bash
make clean
make
```

### Running
Execute the compiled binary:
```bash
./map-navigator
```

---

## 🏗️ Architecture Overview

The codebase is structured to strictly separate the logic from the rendering, ensuring high performance at 60 FPS:

- `main.cpp`: Manages the main game loop, user input, camera state, and user journey tracking.
- `graph.cpp / graph.h`: Represents the city as a mathematical graph of Nodes and Edges. Dynamically calculates edge weights based on real-time vehicle load.
- `pathfinder.cpp`: Contains the implementations for Dijkstra, A*, and Bidirectional Dijkstra.
- `traffic_sim.cpp`: Manages the background swarm of vehicles. Updates their positions, handles their independent rerouting, and continuously updates the global congestion map.
- `renderer.cpp`: Handles all SDL2 graphics drawing, from the color-coded congestion roads to the thick user paths and smooth camera scaling.
- `map_generator.cpp`: Procedurally generates the nodes and edges for the city grid.

---

*Built with C++17 and SDL2.*
