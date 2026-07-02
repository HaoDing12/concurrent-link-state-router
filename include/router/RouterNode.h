#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "router/Packet.h"
#include "router/ThreadSafeQueue.h"
#include "router/Topology.h"

namespace router {

class RouterNode {
 public:
  RouterNode(std::string id, Topology topology);
  ~RouterNode();

  RouterNode(const RouterNode&) = delete;
  RouterNode& operator=(const RouterNode&) = delete;

  void start();
  void stop();
  void sendPacket(std::string destination, std::string payload, int ttl = 16);
  std::vector<Packet> deliveredPackets() const;
  std::map<std::string, Route> routingTable() const;

 private:
  void acceptLoop();
  void outboundLoop();
  void handleClient(int client_fd);
  void forward(Packet packet);
  void sendToNextHop(const std::string& next_hop, const Packet& packet);

  std::string id_;
  Topology topology_;
  int listen_fd_{-1};
  std::atomic<bool> running_{false};
  std::thread accept_thread_;
  std::thread outbound_thread_;
  ThreadSafeQueue<Packet> outbound_;
  mutable std::mutex delivered_mutex_;
  std::vector<Packet> delivered_;
};

}  // namespace router
