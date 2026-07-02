#include <cassert>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "router/RouterNode.h"
#include "router/Topology.h"

namespace {

router::Topology threeNodeTopology(int base_port) {
  router::Topology topology;
  topology.addNode("A", base_port);
  topology.addNode("B", base_port + 1);
  topology.addNode("C", base_port + 2);
  topology.addLink("A", "B", 1);
  topology.addLink("B", "C", 1);
  return topology;
}

bool waitForDelivered(router::RouterNode& node, std::size_t count) {
  for (int i = 0; i < 80; ++i) {
    if (node.deliveredPackets().size() >= count) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
  return false;
}

void singlePacketDelivery() {
  auto topology = threeNodeTopology(19201);

  router::RouterNode a("A", topology);
  router::RouterNode b("B", topology);
  router::RouterNode c("C", topology);

  a.start();
  b.start();
  c.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(150));

  a.sendPacket("C", "hello-through-b", 8);

  assert(waitForDelivered(c, 1));

  const auto delivered = c.deliveredPackets();
  assert(delivered.size() == 1);
  assert(delivered.front().source == "A");
  assert(delivered.front().payload == "hello-through-b");
  assert(delivered.front().ttl == 6);

  a.stop();
  b.stop();
  c.stop();
}

void ttlDropPreventsDelivery() {
  auto topology = threeNodeTopology(19301);

  router::RouterNode a("A", topology);
  router::RouterNode b("B", topology);
  router::RouterNode c("C", topology);

  a.start();
  b.start();
  c.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(150));

  a.sendPacket("C", "ttl-too-low", 1);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  assert(c.deliveredPackets().empty());

  a.stop();
  b.stop();
  c.stop();
}

void unavailableNextHopDoesNotCrashSender() {
  auto topology = threeNodeTopology(19401);

  router::RouterNode a("A", topology);
  router::RouterNode c("C", topology);

  a.start();
  c.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(150));

  a.sendPacket("C", "next-hop-b-is-down", 8);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  assert(c.deliveredPackets().empty());

  a.stop();
  c.stop();
}

void concurrentPacketDelivery() {
  auto topology = threeNodeTopology(19501);

  router::RouterNode a("A", topology);
  router::RouterNode b("B", topology);
  router::RouterNode c("C", topology);

  a.start();
  b.start();
  c.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(150));

  std::vector<std::thread> senders;
  for (int worker = 0; worker < 4; ++worker) {
    senders.emplace_back([worker, &a] {
      for (int i = 0; i < 25; ++i) {
        a.sendPacket("C", "packet-" + std::to_string(worker * 25 + i), 8);
      }
    });
  }
  for (auto& sender : senders) {
    sender.join();
  }

  assert(waitForDelivered(c, 100));
  assert(c.deliveredPackets().size() == 100);

  a.stop();
  b.stop();
  c.stop();
}

}  // namespace

int main() {
  singlePacketDelivery();
  ttlDropPreventsDelivery();
  unavailableNextHopDoesNotCrashSender();
  concurrentPacketDelivery();
}
