#include "router/RouterNode.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace router {

RouterNode::RouterNode(std::string id, Topology topology)
    : id_(std::move(id)), topology_(std::move(topology)) {
  topology_.node(id_);
}

RouterNode::~RouterNode() {
  stop();
}

void RouterNode::start() {
  if (running_.exchange(true)) {
    return;
  }

  listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd_ < 0) {
    throw std::runtime_error("socket failed");
  }

  int reuse = 1;
  ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(static_cast<uint16_t>(topology_.node(id_).port));

  if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
    const std::string message = std::strerror(errno);
    ::close(listen_fd_);
    listen_fd_ = -1;
    throw std::runtime_error("bind failed: " + message);
  }
  if (::listen(listen_fd_, 16) < 0) {
    ::close(listen_fd_);
    listen_fd_ = -1;
    throw std::runtime_error("listen failed");
  }

  accept_thread_ = std::thread(&RouterNode::acceptLoop, this);
  outbound_thread_ = std::thread(&RouterNode::outboundLoop, this);
}

void RouterNode::stop() {
  if (!running_.exchange(false)) {
    return;
  }
  outbound_.close();
  if (listen_fd_ >= 0) {
    ::shutdown(listen_fd_, SHUT_RDWR);
    ::close(listen_fd_);
    listen_fd_ = -1;
  }
  if (accept_thread_.joinable()) {
    accept_thread_.join();
  }
  if (outbound_thread_.joinable()) {
    outbound_thread_.join();
  }
}

void RouterNode::sendPacket(std::string destination, std::string payload, int ttl) {
  outbound_.push(Packet{id_, std::move(destination), ttl, std::move(payload)});
}

std::vector<Packet> RouterNode::deliveredPackets() const {
  std::lock_guard<std::mutex> lock(delivered_mutex_);
  return delivered_;
}

std::map<std::string, Route> RouterNode::routingTable() const {
  return topology_.shortestPaths(id_);
}

void RouterNode::acceptLoop() {
  while (running_) {
    int client = ::accept(listen_fd_, nullptr, nullptr);
    if (client < 0) {
      if (running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
      continue;
    }
    std::thread(&RouterNode::handleClient, this, client).detach();
  }
}

void RouterNode::outboundLoop() {
  while (auto packet = outbound_.pop()) {
    forward(*packet);
  }
}

void RouterNode::handleClient(int client_fd) {
  std::string line;
  char buffer[256];
  ssize_t read_count = 0;
  while ((read_count = ::read(client_fd, buffer, sizeof(buffer))) > 0) {
    line.append(buffer, static_cast<std::size_t>(read_count));
    if (line.find('\n') != std::string::npos) {
      break;
    }
  }
  ::close(client_fd);

  try {
    Packet packet = Packet::parse(line.substr(0, line.find('\n')));
    forward(std::move(packet));
  } catch (const std::exception& ex) {
    std::cerr << "router " << id_ << " dropped invalid frame: " << ex.what() << "\n";
  }
}

void RouterNode::forward(Packet packet) {
  if (packet.destination == id_) {
    std::cout << "router " << id_ << " delivered packet from " << packet.source << " to "
              << packet.destination << " ttl " << packet.ttl << " payload \"" << packet.payload
              << "\"" << std::endl;
    std::lock_guard<std::mutex> lock(delivered_mutex_);
    delivered_.push_back(std::move(packet));
    return;
  }

  if (packet.ttl <= 0) {
    std::cerr << "router " << id_ << " dropped packet from " << packet.source << " to "
              << packet.destination << ": ttl expired\n";
    return;
  }
  packet.ttl -= 1;

  const auto routes = routingTable();
  const auto route = routes.find(packet.destination);
  if (route == routes.end()) {
    std::cerr << "router " << id_ << " dropped packet from " << packet.source << " to "
              << packet.destination << ": no route\n";
    return;
  }
  std::cout << "router " << id_ << " forwarding packet from " << packet.source << " to "
            << packet.destination << " via " << route->second.next_hop << " ttl " << packet.ttl
            << std::endl;
  sendToNextHop(route->second.next_hop, packet);
}

void RouterNode::sendToNextHop(const std::string& next_hop, const Packet& packet) {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    return;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(static_cast<uint16_t>(topology_.node(next_hop).port));

  if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0) {
    const std::string frame = packet.serialize();
    ::send(fd, frame.data(), frame.size(), 0);
  } else {
    std::cerr << "router " << id_ << " could not connect to next hop " << next_hop << " on port "
              << topology_.node(next_hop).port << "\n";
  }
  ::close(fd);
}

}  // namespace router
