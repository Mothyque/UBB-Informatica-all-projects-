#ifndef DIRECTED_GRAPH_HPP
#define DIRECTED_GRAPH_HPP

#include <vector>
#include <random>
#include <algorithm>
#include <numeric>

class DirectedGraph {
public:
    int num_vertices;
    std::vector<std::vector<int>> adj;

    explicit DirectedGraph(int n) : num_vertices(n), adj(n) {}

    void add_edge(int u, int v) {
        if (u != v && !has_edge(u, v)) {
            adj[u].push_back(v);
        }
    }

    bool has_edge(int u, int v) const {
        const auto& neighbors = adj[u];
        return std::find(neighbors.begin(), neighbors.end(), v) != neighbors.end();
    }

    static DirectedGraph generate(int n, int average_out_degree, bool guarantee_cycle, unsigned int seed = 42) {
        DirectedGraph g(n);
        std::mt19937 rng(seed);

        if (guarantee_cycle && n > 1) {
            std::vector<int> perm(n);
            std::iota(perm.begin(), perm.end(), 0);
            std::shuffle(perm.begin() + 1, perm.end(), rng);

            for (int i = 0; i < n; ++i) {
                int u = perm[i];
                int v = perm[(i + 1) % n];
                g.add_edge(u, v);
            }
        }

        std::uniform_int_distribution<int> dist(0, n - 1);
        int target_edges = n * average_out_degree;
        int attempts = 0;
        int current_edges = guarantee_cycle ? n : 0;

        while (current_edges < target_edges && attempts < target_edges * 10) {
            int u = dist(rng);
            int v = dist(rng);
            if (u != v && !g.has_edge(u, v)) {
                g.add_edge(u, v);
                current_edges++;
            }
            attempts++;
        }

        for (int i = 0; i < n; ++i) {
            std::shuffle(g.adj[i].begin(), g.adj[i].end(), rng);
        }

        return g;
    }
};

#endif // DIRECTED_GRAPH_HPP