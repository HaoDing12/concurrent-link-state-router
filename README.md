# Concurrent Link-State Router Simulator

[![C++ CI](https://github.com/HaoDing12/concurrent-link-state-router/actions/workflows/ci.yml/badge.svg)](https://github.com/HaoDing12/concurrent-link-state-router/actions/workflows/ci.yml)

A C++17 link-state routing simulator that runs each router as an independent TCP server on loopback. Routers load the same topology snapshot, compute shortest paths with Dijkstra's algorithm, accept framed packets over POSIX sockets, and forward each packet to the next hop until it is delivered, dropped by TTL, or dropped because no route exists.

The project is intentionally small, but it exercises the same systems concerns that show up in real routing software: graph modeling, deterministic route computation, socket lifecycle management, packet framing, concurrent queues, and integration testing across live TCP connections.

## What It Demonstrates

- Link-state topology modeling with weighted, undirected links.
- Per-router forwarding tables generated from Dijkstra shortest paths.
- One loopback TCP listener per router process.
- New client connection handling on detached worker threads.
- Thread-safe outbound packet processing with mutexes and condition variables.
- TTL-based loop prevention and explicit drop behavior.
- Link-failure rerouting at the topology layer.
- `routerctl` helper for route inspection, packet injection, and offline link-change previews.
- CMake/CTest validation plus GitHub Actions CI.

## Architecture

```mermaid
flowchart LR
    File["topology.txt"] --> Topology["Topology model"]
    Topology --> Dijkstra["Dijkstra shortest paths"]
    Dijkstra --> TableA["Router A forwarding table"]
    Dijkstra --> TableB["Router B forwarding table"]
    Dijkstra --> TableC["Router C forwarding table"]
    Client["packet frame"] --> A["Router A TCP listener"]
    A --> QueueA["A outbound queue"]
    QueueA --> B["Router B TCP listener"]
    B --> QueueB["B outbound queue"]
    QueueB --> C["Router C TCP listener"]
    C --> Delivered["delivered packet log"]
```

## Repository Layout

```text
.
|-- include/router/
|   |-- Packet.h              # newline-delimited packet frame parser/serializer
|   |-- RouterNode.h          # router process abstraction
|   |-- ThreadSafeQueue.h     # blocking producer-consumer queue
|   `-- Topology.h            # graph, links, nodes, shortest paths
|-- src/
|   |-- main.cpp              # routerd CLI entrypoint
|   |-- routerctl.cpp         # route inspection and packet injection helper
|   |-- RouterNode.cpp        # TCP accept loop, forwarding, delivery/drop logs
|   `-- Topology.cpp          # topology loader and Dijkstra implementation
|-- tests/
|   |-- topology_test.cpp     # route selection and link-failure rerouting
|   `-- router_integration_test.cpp
|-- examples/topology.txt     # three-node A/B/C topology
|-- examples/ten-node-topology.txt
`-- .github/workflows/ci.yml  # Ubuntu CMake + CTest workflow
```

## Requirements

- Linux or Linux-like POSIX environment
- CMake 3.16+
- C++17 compiler
- pthreads
- `nc`/netcat for the manual TCP demo

## Build and Test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CTest builds two dependency-free executables:

- `topology_test` checks three-node, five-node, and ten-node shortest-path behavior, including link-failure rerouting.
- `router_integration_test` starts in-process router nodes and verifies live TCP delivery, TTL drop behavior, unavailable next-hop handling, and 100 concurrent packets.

## Run a Local Simulation

Start one router process per terminal:

```bash
./build/routerd examples/topology.txt A
./build/routerd examples/topology.txt B
./build/routerd examples/topology.txt C
```

The example topology gives A a direct expensive path to C and a cheaper path through B:

```text
A --1-- B --2-- C
 \------10------/
```

Inject a packet into router A with netcat:

```bash
printf 'A|C|8|hello-through-b\n' | nc 127.0.0.1 19101
```

Or use `routerctl`:

```bash
./build/routerctl inject examples/topology.txt A C 8 hello-through-b
./build/routerctl routes examples/topology.txt A
./build/routerctl link examples/topology.txt A B C down
```

Expected routing behavior:

- Router A forwards to B because A -> B -> C has total cost 3.
- Router B forwards to C.
- Router C logs delivery of the packet payload.

Example logs:

```text
router A forwarding packet from A to C via B ttl 7
router B forwarding packet from A to C via C ttl 6
router C delivered packet from A to C ttl 6 payload "hello-through-b"
```

Stop the router processes with `Ctrl-C` when finished.

## Topology Format

Topology files are plain text. Blank lines and lines beginning with `#` are ignored.

```text
# node <id> <loopback-port>
node A 19101
node B 19102
node C 19103

# link <node-a> <node-b> <positive-cost>
link A B 1
link B C 2
link A C 10
```

Rules enforced by the loader:

- Every link must reference nodes that were already declared.
- Link costs must be positive.
- Links are treated as undirected.
- Routers use a shared topology snapshot at startup.

## Packet Frame Format

Routers accept one newline-delimited packet per TCP connection:

```text
<source>|<destination>|<ttl>|<payload>\n
```

Example:

```text
A|C|8|hello-through-b
```

Forwarding semantics:

- If the current router is the destination, the packet is recorded as delivered.
- Otherwise, the router decrements TTL before forwarding.
- TTL `0` or lower is dropped.
- Unknown destinations or unreachable destinations are dropped.
- Payload text may contain additional `|` characters because the parser treats the fourth field as the remainder of the frame.

## Implementation Notes

- `Topology::shortestPaths` uses a priority queue based Dijkstra implementation and returns a destination-to-route map containing total cost and next hop.
- `RouterNode::start` creates a loopback TCP socket, enables address reuse, binds to the node's configured port, and starts accept and outbound worker threads.
- `ThreadSafeQueue` provides blocking `pop`, close-aware shutdown, and condition-variable notification for outbound packets.
- The integration test uses the same router abstraction as the CLI, so test traffic exercises the real socket path rather than a mocked transport.

## Current Scope

This simulator models link-state routing from a shared topology file. It does not yet exchange live link-state advertisements between router processes. `routerctl link` previews route changes from a topology file; it does not mutate running routers. See [docs/known-limitations.md](docs/known-limitations.md).

## Roadmap

- Add dynamic link-state advertisements instead of a shared startup snapshot.
- Recompute routes after runtime link-up/link-down events.
- Add latency and hop-count metrics for delivered packets.
- Add a supervisor script for launching larger topologies from one command.
