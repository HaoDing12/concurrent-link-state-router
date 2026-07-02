# Decision 0001: Add routerctl Before Runtime LSA

## Context

The simulator already computes Dijkstra routes and forwards packets over loopback TCP, but operating it required multiple terminals plus manual `nc` commands. The next tempting feature is a live link-state advertisement protocol, but that would add a control plane before the current behavior is easy to inspect.

## Decision

Add `routerctl` first:

- `routes` prints a node's forwarding table.
- `inject` sends a packet frame to a running router.
- `link` applies a link-up/link-down change to a loaded topology and previews the resulting routes.

## Consequences

- The command-line workflow is easier to demo and test manually.
- Runtime link changes remain explicitly out of scope for now.
- A future LSA protocol can reuse the command vocabulary once routers have a control listener.
