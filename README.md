# Concurrent Link-State Router Simulator

## Overview

Concurrent Link-State Router Simulator is a C++17/Linux project that models independent router processes communicating over loopback TCP sockets. Each router computes a forwarding table from a shared topology, accepts packet frames over TCP, forwards packets to the next hop, and drops traffic when TTL expires or no route exists.

## Motivation

The project demonstrates core systems and networking concepts behind link-state routing: topology modeling, shortest-path routing, packet forwarding, connection handling, and concurrent producer-consumer processing.

## Tech Stack

- C++17
- Linux / POSIX sockets
- CMake and CTest
- Multithreading, mutexes, condition variables

## Key Features

- Configurable topology file with nodes, ports, links, and link costs.
- Dijkstra shortest-path routing table generation.
- Loopback TCP server per router node.
- Packet forwarding through next-hop routes with TTL-based loop prevention.
- Thread-safe outbound queue for concurrent packet processing.
- Link-failure simulation at the topology layer.
- Unit and integration tests without external test dependencies.

## Architecture

```mermaid
flowchart LR
    Topology["Topology file"] --> Dijkstra["Dijkstra routing table"]
    Dijkstra --> RouterA["Router A TCP server"]
    Dijkstra --> RouterB["Router B TCP server"]
    Dijkstra --> RouterC["Router C TCP server"]
    RouterA --> Queue["Thread-safe outbound queue"]
    Queue --> RouterB
    RouterB --> RouterC
```

## How to Run

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Start one router process per terminal:

```bash
./build/routerd examples/topology.txt A
./build/routerd examples/topology.txt B
./build/routerd examples/topology.txt C
```

## Testing and Validation

- `topology_test` validates Dijkstra next-hop selection and link-failure rerouting.
- `router_integration_test` starts three router nodes on loopback ports and verifies A -> B -> C packet delivery over TCP.
- GitHub Actions builds with CMake and runs CTest on every push.

## Challenges and Lessons Learned

- TCP framing needs explicit delimiters so forwarded packets can be parsed consistently.
- Router shutdown needs to close sockets and queues cleanly to avoid blocked accept/worker threads.
- Separating topology/routing logic from socket handling keeps routing tests deterministic.

## Future Improvements

- Add dynamic link-state advertisements instead of a shared topology snapshot.
- Add packet latency measurements and forwarding logs.
- Add process supervisor scripts for larger topologies.
- Add route recomputation after runtime link failure messages.
