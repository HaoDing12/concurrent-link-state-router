#include <cassert>
#include <chrono>
#include <thread>

#include "router/RouterNode.h"
#include "router/Topology.h"

int main() {
  router::Topology topology;
  topology.addNode("A", 19201);
  topology.addNode("B", 19202);
  topology.addNode("C", 19203);
  topology.addLink("A", "B", 1);
  topology.addLink("B", "C", 1);

  router::RouterNode a("A", topology);
  router::RouterNode b("B", topology);
  router::RouterNode c("C", topology);

  a.start();
  b.start();
  c.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(150));

  a.sendPacket("C", "hello-through-b", 8);

  for (int i = 0; i < 30 && c.deliveredPackets().empty(); ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  const auto delivered = c.deliveredPackets();
  assert(delivered.size() == 1);
  assert(delivered.front().source == "A");
  assert(delivered.front().payload == "hello-through-b");
  assert(delivered.front().ttl == 6);
}
