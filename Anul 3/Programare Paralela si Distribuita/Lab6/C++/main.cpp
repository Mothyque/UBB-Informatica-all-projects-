#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include "DirectedGraph.hpp"
#include "HamiltonianSolver.hpp"

using Clock = std::chrono::high_resolution_clock;

bool verify_cycle(const DirectedGraph& g, const std::vector<int>& cycle, int start_vertex) {
    if (static_cast<int>(cycle.size()) != g.num_vertices + 1) return false;
    if (cycle.front() != start_vertex || cycle.back() != start_vertex) return false;

    std::vector<bool> seen(g.num_vertices, false);
    for (int i = 0; i < g.num_vertices; ++i) {
        int u = cycle[i];
        int v = cycle[i + 1];
        if (u < 0 || u >= g.num_vertices || seen[u]) return false;
        if (!g.has_edge(u, v)) return false;
        seen[u] = true;
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <num_vertices> <avg_out_degree> <num_threads> [has_cycle: 1|0]\n"
                  << "Example: " << argv[0] << " 22 4 8 42 1\n";
        return 1;
    }

    int n = std::stoi(argv[1]);
    int out_degree = std::stoi(argv[2]);
    int threads = std::stoi(argv[3]);
    bool guarantee_cycle = (argc >= 6) ? (std::stoi(argv[5]) != 0) : true;

    DirectedGraph g = DirectedGraph::generate(n, out_degree, guarantee_cycle);
    HamiltonianSolver solver(g, 0);

    auto start = Clock::now();
    std::vector<int> cycle = solver.solve(threads);
    auto end = Clock::now();

    double elapsed_ms = std::chrono::duration<double, std::milli>(end - start).count();

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "[C++ Multi-Level Threads] N=" << n
              << " | OutDeg=" << out_degree
              << " | Threads=" << threads
              << " | Time=" << elapsed_ms << " ms";

    if (!cycle.empty()) {
        bool valid = verify_cycle(g, cycle, 0);
        std::cout << " | Found=YES | Valid=" << (valid ? "PASSED" : "FAILED") << "\n";
    } else {
        std::cout << " | Found=NO (No Hamiltonian cycle exists)\n";
    }

    return 0;
}