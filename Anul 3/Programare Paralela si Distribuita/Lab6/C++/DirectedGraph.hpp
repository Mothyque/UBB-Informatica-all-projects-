#ifndef DIRECTEDGRAPH_HPP
#define DIRECTEDGRAPH_HPP

#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric>
#include <random>

class DirectedGraph {
public:
    int num_vertices;
    std::vector<std::vector<int>> adj_list;

    explicit DirectedGraph(int vertices) : num_vertices(vertices), adj_list(vertices) {}

    void add_edge(int u, int v) {
        if (u != v && !has_edge(u, v)) {
            adj_list[u].push_back(v);
        }
    }

    bool has_edge(int u, int v) const {
        return std::find(adj_list[u].begin(), adj_list[u].end(), v) != adj_list[u].end();
    }

    static DirectedGraph generate(int n, int average_out_degree, bool guarantee_cycle, unsigned int seed = 42) {
        DirectedGraph graph(n);
        std::mt19937 rng(seed);
        
        if (guarantee_cycle && n > 1) {
            std::vector<int> perm(n);
            std::iota(perm.begin(), perm.end(), 0);
            std::shuffle(perm.begin(), perm.end(), rng);

            for (int i = 0; i < n; ++i) {
                int u = perm[i];
                int v = perm[(i + 1) % n];
                graph.add_edge(u, v);
            }
        } 

        std::uniform_int_distribution<int> dist(0, n - 1);
        int target_edges = n * average_out_degree;
        int attempts = 0;
        int current_edges = guarantee_cycle ? n : 0;

        while (current_edges < target_edges && attempts < target_edges * 10) {
            int u = dist(rng);
            int v = dist(rng);
            if (u != v && !graph.has_edge(u, v)) {
                graph.add_edge(u, v);
                ++current_edges;
            }
            ++attempts;
        }

        for (int i = 0; i < n; i++) {
            std::shuffle(graph.adj_list[i].begin(), graph.adj_list[i].end(), rng);
        }
        return graph;
    }
};

#endif // DIRECTEDGRAPH_HPP