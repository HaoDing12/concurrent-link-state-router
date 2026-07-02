#include <cassert>

#include "router/Topology.h"

void threeNodeReroute() {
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

void fiveNodeFailureReroute() {
  router::Topology topology;
  topology.addNode("A", 19111);
  topology.addNode("B", 19112);
  topology.addNode("C", 19113);
  topology.addNode("D", 19114);
  topology.addNode("E", 19115);
  topology.addLink("A", "B", 1);
  topology.addLink("B", "E", 2);
  topology.addLink("A", "C", 3);
  topology.addLink("C", "D", 1);
  topology.addLink("D", "E", 1);

  auto routes = topology.shortestPaths("A");
  assert(routes.at("E").next_hop == "B");
  assert(routes.at("E").cost == 3);

  topology.setLinkUp("B", "E", false);
  routes = topology.shortestPaths("A");
  assert(routes.at("E").next_hop == "C");
  assert(routes.at("E").cost == 5);
}

void tenNodeLineTopology() {
  router::Topology topology;
  for (int i = 0; i < 10; ++i) {
    topology.addNode("R" + std::to_string(i), 19210 + i);
  }
  for (int i = 0; i < 9; ++i) {
    topology.addLink("R" + std::to_string(i), "R" + std::to_string(i + 1), 1);
  }
  topology.addLink("R0", "R9", 20);

  auto routes = topology.shortestPaths("R0");
  assert(routes.at("R9").next_hop == "R1");
  assert(routes.at("R9").cost == 9);

  topology.setLinkUp("R4", "R5", false);
  routes = topology.shortestPaths("R0");
  assert(routes.at("R9").next_hop == "R9");
  assert(routes.at("R9").cost == 20);
}

int main() {
  threeNodeReroute();
  fiveNodeFailureReroute();
  tenNodeLineTopology();
}
