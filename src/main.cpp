#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "router/RouterNode.h"
#include "router/Topology.h"

int main(int argc, char** argv) {
  if (argc < 3) {
    std::cerr << "usage: routerd <topology-file> <node-id>\n";
    return 2;
  }

  router::Topology topology = router::Topology::loadFromFile(argv[1]);
  router::RouterNode node(argv[2], topology);
  node.start();

  std::cout << "router " << argv[2] << " listening on port " << topology.node(argv[2]).port
            << "\n";
  for (const auto& [destination, route] : node.routingTable()) {
    std::cout << destination << " via " << route.next_hop << " cost " << route.cost << "\n";
  }

  while (true) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
