#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace router {

struct NodeConfig {
  std::string id;
  int port{};
};

struct LinkConfig {
  std::string a;
  std::string b;
  int cost{};
  bool up{true};
};

struct Route {
  int cost{};
  std::string next_hop;
};

class Topology {
 public:
  void addNode(std::string id, int port);
  void addLink(std::string a, std::string b, int cost);
  void setLinkUp(const std::string& a, const std::string& b, bool up);

  const NodeConfig& node(const std::string& id) const;
  std::vector<std::string> nodeIds() const;
  std::vector<std::pair<std::string, int>> neighbors(const std::string& id) const;
  std::map<std::string, Route> shortestPaths(const std::string& source) const;

  static Topology loadFromFile(const std::string& path);

 private:
  std::map<std::string, NodeConfig> nodes_;
  std::vector<LinkConfig> links_;
};

}  // namespace router
