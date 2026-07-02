# Known Limitations

This project is a router simulator for systems-programming practice. It is not a full routing daemon.

- Routers still load a topology snapshot at startup. `routerctl link` previews route changes offline; it does not yet broadcast live link-state advertisements to running processes.
- Packet forwarding uses one short TCP connection per hop, which keeps framing simple but is not efficient for high-throughput routing.
- There is no authentication on the local loopback control path. The simulator assumes a trusted local developer environment.
- Delivery and drop behavior is visible through logs and tests, not through a metrics endpoint.
- Link latency and packet loss are not modeled yet; current tests focus on routing correctness, TTL drops, unavailable next hops, and concurrent packet handling.
