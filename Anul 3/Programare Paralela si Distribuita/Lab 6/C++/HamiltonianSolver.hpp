#ifndef HAMILTONIAN_SOLVER_HPP
#define HAMILTONIAN_SOLVER_HPP

#include <vector>
#include <future>
#include <atomic>
#include "DirectedGraph.hpp"

class HamiltonianSolver {
private:
    const DirectedGraph& graph;
    int start_vertex;
    std::atomic<bool> found{false};

    std::vector<int> search_sequential(int current, std::vector<int>& path, std::vector<bool>& visited) {
        if (found.load(std::memory_order_relaxed)) {
            return {};
        }

        if (static_cast<int>(path.size()) == graph.num_vertices) {
            if (graph.has_edge(current, start_vertex)) {
                bool expected = false;
                if (found.compare_exchange_strong(expected, true)) {
                    std::vector<int> cycle = path;
                    cycle.push_back(start_vertex);
                    return cycle;
                }
            }
            return {};
        }

        for (int next : graph.adj[current]) {
            if (found.load(std::memory_order_relaxed)) {
                return {};
            }
            if (!visited[next]) {
                visited[next] = true;
                path.push_back(next);

                std::vector<int> res = search_sequential(next, path, visited);
                if (!res.empty()) {
                    return res;
                }

                path.pop_back();
                visited[next] = false;
            }
        }
        return {};
    }

    std::vector<int> search_parallel(int current, std::vector<int> path, std::vector<bool> visited, int allocated_threads) {
        if (found.load(std::memory_order_relaxed)) {
            return {};
        }

        if (static_cast<int>(path.size()) == graph.num_vertices) {
            if (graph.has_edge(current, start_vertex)) {
                bool expected = false;
                if (found.compare_exchange_strong(expected, true)) {
                    std::vector<int> cycle = path;
                    cycle.push_back(start_vertex);
                    return cycle;
                }
            }
            return {};
        }

        if (allocated_threads <= 1) {
            return search_sequential(current, path, visited);
        }

        std::vector<int> unvisited_neighbors;
        for (int next : graph.adj[current]) {
            if (!visited[next]) {
                unvisited_neighbors.push_back(next);
            }
        }

        int k = static_cast<int>(unvisited_neighbors.size());
        if (k == 0) {
            return {};
        }

        std::vector<std::future<std::vector<int>>> futures;
        std::vector<int> valid_result;

        if (allocated_threads >= k) {
            int base_threads = allocated_threads / k;
            int remainder = allocated_threads % k;

            for (int i = 0; i < k - 1; ++i) {
                int branch_threads = base_threads + (i < remainder ? 1 : 0);
                int next_node = unvisited_neighbors[i];

                std::vector<int> next_path = path;
                next_path.push_back(next_node);
                std::vector<bool> next_visited = visited;
                next_visited[next_node] = true;

                futures.push_back(std::async(std::launch::async, &HamiltonianSolver::search_parallel, this,
                                             next_node, std::move(next_path), std::move(next_visited), branch_threads));
            }

            int last_node = unvisited_neighbors[k - 1];
            path.push_back(last_node);
            visited[last_node] = true;
            valid_result = search_parallel(last_node, std::move(path), std::move(visited), base_threads);

        } else {
            int base_neighbors = k / allocated_threads;
            int remainder = k % allocated_threads;

            int idx = 0;
            for (int t = 0; t < allocated_threads - 1; ++t) {
                int count = base_neighbors + (t < remainder ? 1 : 0);
                std::vector<int> group(unvisited_neighbors.begin() + idx, unvisited_neighbors.begin() + idx + count);
                idx += count;

                futures.push_back(std::async(std::launch::async, [this, path, visited, group]() -> std::vector<int> {
                    std::vector<int> local_path = path;
                    std::vector<bool> local_visited = visited;
                    for (int next_node : group) {
                        if (found.load(std::memory_order_relaxed)) return {};
                        local_visited[next_node] = true;
                        local_path.push_back(next_node);
                        std::vector<int> res = search_sequential(next_node, local_path, local_visited);
                        if (!res.empty()) return res;
                        local_path.pop_back();
                        local_visited[next_node] = false;
                    }
                    return {};
                }));
            }

            for (int i = idx; i < k; ++i) {
                if (found.load(std::memory_order_relaxed)) break;
                int next_node = unvisited_neighbors[i];
                visited[next_node] = true;
                path.push_back(next_node);
                std::vector<int> res = search_sequential(next_node, path, visited);
                if (!res.empty()) {
                    valid_result = std::move(res);
                    break;
                }
                path.pop_back();
                visited[next_node] = false;
            }
        }

        for (auto& fut : futures) {
            std::vector<int> sub_res = fut.get();
            if (valid_result.empty() && !sub_res.empty()) {
                valid_result = std::move(sub_res);
            }
        }

        return valid_result;
    }

public:
    HamiltonianSolver(const DirectedGraph& g, int start = 0)
        : graph(g), start_vertex(start) {}

    std::vector<int> solve(int num_threads) {
        found.store(false);

        if (graph.num_vertices == 0) return {};
        if (graph.num_vertices == 1) {
            return graph.has_edge(start_vertex, start_vertex)
                       ? std::vector<int>{start_vertex, start_vertex}
                       : std::vector<int>{};
        }

        std::vector<int> initial_path = { start_vertex };
        std::vector<bool> initial_visited(graph.num_vertices, false);
        initial_visited[start_vertex] = true;

        return search_parallel(start_vertex, std::move(initial_path), std::move(initial_visited), num_threads);
    }
};

#endif // HAMILTONIAN_SOLVER_HPP