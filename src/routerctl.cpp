#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "router/Packet.h"
#include "router/Topology.h"

namespace {

void usage() {
  std::cerr
      << "usage:\n"
      << "  routerctl routes <topology> <node>\n"
      << "  routerctl link <topology> <node> <link-a> <link-b> <up|down>\n"
      << "  routerctl inject <topology> <source> <destination> <ttl> <payload...>\n";
}

std::string joinPayload(int start, int argc, char** argv) {
  std::ostringstream payload;
  for (int i = start; i < argc; ++i) {
    if (i > start) {
      payload << " ";
    }
    payload << argv[i];
  }
  return payload.str();
}

int printRoutes(const router::Topology& topology, const std::string& node) {
  const auto routes = topology.shortestPaths(node);
  std::cout << "destination,next_hop,cost\n";
  for (const auto& [destination, route] : routes) {
    std::cout << destination << "," << route.next_hop << "," << route.cost << "\n";
  }
  return 0;
}

int injectPacket(const router::Topology& topology, const std::string& source,
                 const std::string& destination, int ttl, const std::string& payload) {
  const auto& source_node = topology.node(source);
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    std::cerr << "routerctl: socket failed\n";
    return 2;
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(static_cast<uint16_t>(source_node.port));

  if (::connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
    std::cerr << "routerctl: could not connect to router " << source << " on port "
              << source_node.port << "\n";
    ::close(fd);
    return 2;
  }

  const router::Packet packet{source, destination, ttl, payload};
  const std::string frame = packet.serialize();
  ::send(fd, frame.data(), frame.size(), 0);
  ::close(fd);
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    usage();
    return 1;
  }

  const std::string command = argv[1];
  try {
    if (command == "routes" && argc == 4) {
      const auto topology = router::Topology::loadFromFile(argv[2]);
      return printRoutes(topology, argv[3]);
    }

    if (command == "link" && argc == 7) {
      auto topology = router::Topology::loadFromFile(argv[2]);
      const std::string state = argv[6];
      if (state != "up" && state != "down") {
        usage();
        return 1;
      }
      topology.setLinkUp(argv[4], argv[5], state == "up");
      return printRoutes(topology, argv[3]);
    }

    if (command == "inject" && argc >= 7) {
      const auto topology = router::Topology::loadFromFile(argv[2]);
      return injectPacket(topology, argv[3], argv[4], std::stoi(argv[5]),
                          joinPayload(6, argc, argv));
    }
  } catch (const std::exception& ex) {
    std::cerr << "routerctl: " << ex.what() << "\n";
    return 2;
  }

  usage();
  return 1;
}
