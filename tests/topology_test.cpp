#include <cassert>

#include "router/Topology.h"

int main() {
  router::Topology topology;
  topology.addNode("A", 19101);
  topology.addNode("B", 19102);
  topology.addNode("C", 19103);
  topology.addLink("A", "B", 1);
  topology.addLink("B", "C", 2);
  topology.addLink("A", "C", 10);

  auto routes = topology.shortestPaths("A");
  assert(routes.at("B").next_hop == "B");
  assert(routes.at("B").cost == 1);
  assert(routes.at("C").next_hop == "B");
  assert(routes.at("C").cost == 3);

  topology.setLinkUp("B", "C", false);
  routes = topology.shortestPaths("A");
  assert(routes.at("C").next_hop == "C");
  assert(routes.at("C").cost == 10);
}
