# Work Graph Application

Parallelizes a generic "work graph" where work is randomly distributed across the vertices in the graph.

## Description

The graph is a directed graph with no multi-edges but may contain cycles. Each vertex takes a random amount of time to process, so there's no predictable pattern to the overall workload. The graph is connected, with a guaranteed path from the starting vertex to all other vertices.

## Files

- `main.cpp` - Main application with parallel graph traversal using threads
- `workgraph.cpp` - WorkGraph class implementation
- `workgraph.h` - WorkGraph class header
- `makefile` - Build configuration

## Building

```bash
g++ -std=c++17 -O2 -Wall main.cpp workgraph.cpp -fopenmp -lpthread -o work
```

Or using make:
```bash
make build
```

## Usage

```bash
./work              # Run with 1 thread (sequential)
./work -t 4         # Run with 4 threads
./work -?           # Display help
```