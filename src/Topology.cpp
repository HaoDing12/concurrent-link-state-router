#include "router/Topology.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace router {

void Topology::addNode(std::string id, int port) {
  nodes_[id] = NodeConfig{id, port};
}

void Topology::addLink(std::string a, std::string b, int cost) {
  if (nodes_.count(a) == 0 || nodes_.count(b) == 0) {
    throw std::invalid_argument("link references unknown node");
  }
  if (cost <= 0) {
    throw std::invalid_argument("link cost must be positive");
  }
  links_.push_back(LinkConfig{std::move(a), std::move(b), cost, true});
}

void Topology::setLinkUp(const std::string& a, const std::string& b, bool up) {
  for (auto& link : links_) {
    const bool same_direction = link.a == a && link.b == b;
    const bool reverse_direction = link.a == b && link.b == a;
    if (same_direction || reverse_direction) {
      link.up = up;
      return;
    }
  }
  throw std::invalid_argument("link not found");
}

const NodeConfig& Topology::node(const std::string& id) const {
  auto it = nodes_.find(id);
  if (it == nodes_.end()) {
    throw std::out_of_range("unknown node: " + id);
  }
  return it->second;
}

std::vector<std::string> Topology::nodeIds() const {
  std::vector<std::string> ids;
  for (const auto& [id, _] : nodes_) {
    ids.push_back(id);
  }
  return ids;
}

std::vector<std::pair<std::string, int>> Topology::neighbors(const std::string& id) const {
  std::vector<std::pair<std::string, int>> result;
  for (const auto& link : links_) {
    if (!link.up) {
      continue;
    }
    if (link.a == id) {
      result.emplace_back(link.b, link.cost);
    } else if (link.b == id) {
      result.emplace_back(link.a, link.cost);
    }
  }
  return result;
}

std::map<std::string, Route> Topology::shortestPaths(const std::string& source) const {
  node(source);

  constexpr int inf = std::numeric_limits<int>::max() / 4;
  std::map<std::string, int> dist;
  std::map<std::string, std::string> previous;
  for (const auto& [id, _] : nodes_) {
    dist[id] = inf;
  }
  dist[source] = 0;

  using QueueItem = std::pair<int, std::string>;
  std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> pq;
  pq.push({0, source});

  while (!pq.empty()) {
    const auto [cost, current] = pq.top();
    pq.pop();
    if (cost != dist[current]) {
      continue;
    }
    for (const auto& [neighbor, edge_cost] : neighbors(current)) {
      const int candidate = cost + edge_cost;
      if (candidate < dist[neighbor]) {
        dist[neighbor] = candidate;
        previous[neighbor] = current;
        pq.push({candidate, neighbor});
      }
    }
  }

  std::map<std::string, Route> routes;
  for (const auto& [destination, cost] : dist) {
    if (destination == source || cost == inf) {
      continue;
    }
    std::string next = destination;
    while (previous.count(next) && previous[next] != source) {
      next = previous[next];
    }
    if (previous.count(next) == 0 && next != destination) {
      continue;
    }
    routes[destination] = Route{cost, next};
  }
  return routes;
}

Topology Topology::loadFromFile(const std::string& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("could not open topology file: " + path);
  }

  Topology topology;
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    std::stringstream ss(line);
    std::string kind;
    ss >> kind;
    if (kind == "node") {
      std::string id;
      int port;
      ss >> id >> port;
      topology.addNode(id, port);
    } else if (kind == "link") {
      std::string a;
      std::string b;
      int cost;
      ss >> a >> b >> cost;
      topology.addLink(a, b, cost);
    } else {
      throw std::invalid_argument("unknown topology directive: " + kind);
    }
  }
  return topology;
}

}  // namespace router
