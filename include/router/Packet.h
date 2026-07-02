#pragma once

#include <sstream>
#include <stdexcept>
#include <string>

namespace router {

struct Packet {
  std::string source;
  std::string destination;
  int ttl{};
  std::string payload;

  std::string serialize() const {
    return source + "|" + destination + "|" + std::to_string(ttl) + "|" + payload + "\n";
  }

  static Packet parse(const std::string& line) {
    std::stringstream ss(line);
    Packet packet;
    std::string ttl_text;
    if (!std::getline(ss, packet.source, '|') ||
        !std::getline(ss, packet.destination, '|') ||
        !std::getline(ss, ttl_text, '|') ||
        !std::getline(ss, packet.payload)) {
      throw std::invalid_argument("invalid packet frame");
    }
    packet.ttl = std::stoi(ttl_text);
    return packet;
  }
};

}  // namespace router
