#include "algomotion.hpp"
#include <iostream>

int main() {
    am::Graph graph = AM_STEP(am::Graph("Directed", true));
    auto a = AM_STEP(graph.add_node(1));
    auto b = AM_STEP(graph.add_node(2));
    auto c = AM_STEP(graph.add_node(3));
    auto d = AM_STEP(graph.add_node(4));
    AM_STEP(graph.add_edge(a, b));
    AM_STEP(graph.add_edge(b, a));
    AM_STEP(graph.add_edge(a, c));
    AM_STEP(graph.add_edge(b, d));
    AM_STEP(graph.add_edge(c, d));
    for (const auto& node : {a, b, c, d}) AM_STEP(graph.visit(node));
    AM_STEP(graph.remove_edge(a, c));
    AM_STEP(graph.remove_node(b));
    am::Graph other = AM_STEP(am::Graph("Undirected"));
    auto x = AM_STEP(other.add_node(7));
    auto y = AM_STEP(other.add_node(7));
    AM_STEP(other.add_edge(x, y));
    std::cout << "Graph changes recorded\n";
}
