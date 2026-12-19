#ifndef POLYNOMIAL_MPI_HPP
#define POLYNOMIAL_MPI_HPP

#include <mpi.h>
#include <vector>
#include <algorithm>
#include <cstdint>

using Poly = std::vector<int64_t>;

namespace PolynomialOps {

    inline Poly multiply_classic_seq(const Poly& A, const Poly& B) {
        if (A.empty() || B.empty()) return {};
        size_t n = A.size();
        size_t m = B.size();
        Poly C(n + m - 1, 0);

        for (size_t i = 0; i < n; ++i) {
            if (A[i] == 0) continue;
            for (size_t j = 0; j < m; ++j) {
                C[i + j] += A[i] * B[j];
            }
        }
        return C;
    }

    inline Poly add_poly(const Poly& A, const Poly& B) {
        size_t n = std::max(A.size(), B.size());
        Poly res(n, 0);
        for (size_t i = 0; i < A.size(); ++i) res[i] += A[i];
        for (size_t i = 0; i < B.size(); ++i) res[i] += B[i];
        return res;
    }

    inline Poly sub_poly(const Poly& A, const Poly& B) {
        size_t n = std::max(A.size(), B.size());
        Poly res(n, 0);
        for (size_t i = 0; i < A.size(); ++i) res[i] += A[i];
        for (size_t i = 0; i < B.size(); ++i) res[i] -= B[i];
        return res;
    }

    inline Poly multiply_karatsuba_seq(const Poly& A, const Poly& B) {
        size_t n = std::max(A.size(), B.size());
        if (n <= 64 || A.empty() || B.empty()) {
            return multiply_classic_seq(A, B);
        }

        size_t mid = n / 2;

        Poly A0(A.begin(), A.begin() + std::min(mid, A.size()));
        Poly A1 = (A.size() > mid) ? Poly(A.begin() + mid, A.end()) : Poly{};

        Poly B0(B.begin(), B.begin() + std::min(mid, B.size()));
        Poly B1 = (B.size() > mid) ? Poly(B.begin() + mid, B.end()) : Poly{};

        Poly P1 = multiply_karatsuba_seq(A0, B0);
        Poly P2 = multiply_karatsuba_seq(A1, B1);

        Poly sumA = add_poly(A0, A1);
        Poly sumB = add_poly(B0, B1);
        Poly P3 = multiply_karatsuba_seq(sumA, sumB);

        Poly middle = sub_poly(sub_poly(P3, P1), P2);

        size_t res_size = A.size() + B.size() - 1;
        Poly C(res_size, 0);

        for (size_t i = 0; i < P1.size() && i < res_size; ++i) {
            C[i] += P1[i];
        }
        for (size_t i = 0; i < middle.size() && (i + mid) < res_size; ++i) {
            C[i + mid] += middle[i];
        }
        for (size_t i = 0; i < P2.size() && (i + 2 * mid) < res_size; ++i) {
            C[i + 2 * mid] += P2[i];
        }

        return C;
    }

    inline Poly multiply_classic_mpi(const Poly& A, const Poly& B, int rank, int world_size) {
        int n = 0;
        int m = 0;
        if (rank == 0) {
            n = static_cast<int>(A.size());
            m = static_cast<int>(B.size());
        }

        MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
        MPI_Bcast(&m, 1, MPI_INT, 0, MPI_COMM_WORLD);

        if (n == 0 || m == 0) return {};

        Poly local_B = (rank == 0) ? B : Poly(m);
        MPI_Bcast(local_B.data(), m, MPI_INT64_T, 0, MPI_COMM_WORLD);

        std::vector<int> counts(world_size, 0);
        std::vector<int> displs(world_size, 0);
        int base = n / world_size;
        int rem = n % world_size;
        int offset = 0;
        for (int p = 0; p < world_size; ++p) {
            counts[p] = base + (p < rem ? 1 : 0);
            displs[p] = offset;
            offset += counts[p];
        }

        Poly local_A(counts[rank]);
        MPI_Scatterv(
            rank == 0 ? A.data() : nullptr,
            counts.data(),
            displs.data(),
            MPI_INT64_T,
            local_A.data(),
            counts[rank],
            MPI_INT64_T,
            0,
            MPI_COMM_WORLD
        );

        int total_size = n + m - 1;
        Poly local_C(total_size, 0);
        int start_idx = displs[rank];

        for (int i = 0; i < counts[rank]; ++i) {
            int64_t val = local_A[i];
            if (val == 0) continue;
            for (int j = 0; j < m; ++j) {
                local_C[start_idx + i + j] += val * local_B[j];
            }
        }

        Poly global_C;
        if (rank == 0) {
            global_C.resize(total_size, 0);
        }

        MPI_Reduce(
            local_C.data(),
            rank == 0 ? global_C.data() : nullptr,
            total_size,
            MPI_INT64_T,
            MPI_SUM,
            0,
            MPI_COMM_WORLD
        );

        return global_C;
    }

    inline void send_poly_pair(const Poly& a, const Poly& b, int dest, int tag_base) {
        int sizes[2] = { static_cast<int>(a.size()), static_cast<int>(b.size()) };
        MPI_Send(sizes, 2, MPI_INT, dest, tag_base, MPI_COMM_WORLD);
        if (sizes[0] > 0) MPI_Send(a.data(), sizes[0], MPI_INT64_T, dest, tag_base + 1, MPI_COMM_WORLD);
        if (sizes[1] > 0) MPI_Send(b.data(), sizes[1], MPI_INT64_T, dest, tag_base + 2, MPI_COMM_WORLD);
    }

    inline std::pair<Poly, Poly> recv_poly_pair(int src, int tag_base) {
        int sizes[2] = { 0, 0 };
        MPI_Recv(sizes, 2, MPI_INT, src, tag_base, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        Poly a(sizes[0]);
        Poly b(sizes[1]);
        if (sizes[0] > 0) MPI_Recv(a.data(), sizes[0], MPI_INT64_T, src, tag_base + 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (sizes[1] > 0) MPI_Recv(b.data(), sizes[1], MPI_INT64_T, src, tag_base + 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        return { a, b };
    }

    inline Poly multiply_karatsuba_mpi(const Poly& A, const Poly& B, int rank, int world_size) {
        if (world_size == 1) {
            return (rank == 0) ? multiply_karatsuba_seq(A, B) : Poly{};
        }

        int depth = (world_size > 3) ? 2 : 1;

        if (rank == 0) {
            size_t n = std::max(A.size(), B.size());
            if (n <= 128 || A.empty() || B.empty()) {
                for (int w = 1; w < world_size; ++w) {
                    send_poly_pair({}, {}, w, 100);
                }
                return multiply_karatsuba_seq(A, B);
            }

            size_t mid1 = n / 2;
            Poly A0(A.begin(), A.begin() + std::min(mid1, A.size()));
            Poly A1 = (A.size() > mid1) ? Poly(A.begin() + mid1, A.end()) : Poly{};
            Poly B0(B.begin(), B.begin() + std::min(mid1, B.size()));
            Poly B1 = (B.size() > mid1) ? Poly(B.begin() + mid1, B.end()) : Poly{};
            Poly sumA = add_poly(A0, A1);
            Poly sumB = add_poly(B0, B1);

            struct SubTask {
                Poly a;
                Poly b;
            };
            std::vector<SubTask> tasks;

            size_t mid2_0 = 0, mid2_1 = 0, mid2_s = 0;

            if (depth == 1) {
                tasks = { {A0, B0}, {A1, B1}, {sumA, sumB} };
            } else {
                auto split_pair = [](const Poly& X, const Poly& Y, size_t& mid_out, std::vector<SubTask>& out) {
                    size_t sz = std::max(X.size(), Y.size());
                    mid_out = sz / 2;
                    Poly X0(X.begin(), X.begin() + std::min(mid_out, X.size()));
                    Poly X1 = (X.size() > mid_out) ? Poly(X.begin() + mid_out, X.end()) : Poly{};
                    Poly Y0(Y.begin(), Y.begin() + std::min(mid_out, Y.size()));
                    Poly Y1 = (Y.size() > mid_out) ? Poly(Y.begin() + mid_out, Y.end()) : Poly{};
                    out.push_back({ X0, Y0 });
                    out.push_back({ X1, Y1 });
                    out.push_back({ add_poly(X0, X1), add_poly(Y0, Y1) });
                };

                split_pair(A0, B0, mid2_0, tasks);
                split_pair(A1, B1, mid2_1, tasks);
                split_pair(sumA, sumB, mid2_s, tasks);
            }

            int num_tasks = static_cast<int>(tasks.size());
            std::vector<Poly> task_results(num_tasks);

            for (int t = 0; t < num_tasks; ++t) {
                int target_rank = t % world_size;
                if (target_rank != 0) {
                    send_poly_pair(tasks[t].a, tasks[t].b, target_rank, 100 + t * 10);
                }
            }

            for (int w = 1; w < world_size; ++w) {
                send_poly_pair({}, {}, w, 990);
            }

            for (int t = 0; t < num_tasks; ++t) {
                if (t % world_size == 0) {
                    task_results[t] = multiply_karatsuba_seq(tasks[t].a, tasks[t].b);
                }
            }

            for (int t = 0; t < num_tasks; ++t) {
                int src_rank = t % world_size;
                if (src_rank != 0) {
                    int res_size = 0;
                    MPI_Recv(&res_size, 1, MPI_INT, src_rank, 500 + t, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    task_results[t].resize(res_size);
                    if (res_size > 0) {
                        MPI_Recv(task_results[t].data(), res_size, MPI_INT64_T, src_rank, 600 + t, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    }
                }
            }

            auto combine_karatsuba = [](const Poly& p1, const Poly& p2, const Poly& p3, size_t mid, size_t out_sz) {
                Poly mid_poly = sub_poly(sub_poly(p3, p1), p2);
                Poly res(out_sz, 0);
                for (size_t i = 0; i < p1.size() && i < out_sz; ++i) res[i] += p1[i];
                for (size_t i = 0; i < mid_poly.size() && (i + mid) < out_sz; ++i) res[i + mid] += mid_poly[i];
                for (size_t i = 0; i < p2.size() && (i + 2 * mid) < out_sz; ++i) res[i + 2 * mid] += p2[i];
                return res;
            };

            Poly P1, P2, P3;
            if (depth == 1) {
                P1 = std::move(task_results[0]);
                P2 = std::move(task_results[1]);
                P3 = std::move(task_results[2]);
            } else {
                size_t sz0 = (A0.empty() || B0.empty()) ? 0 : (A0.size() + B0.size() - 1);
                size_t sz1 = (A1.empty() || B1.empty()) ? 0 : (A1.size() + B1.size() - 1);
                size_t szs = (sumA.empty() || sumB.empty()) ? 0 : (sumA.size() + sumB.size() - 1);

                P1 = combine_karatsuba(task_results[0], task_results[1], task_results[2], mid2_0, sz0);
                P2 = combine_karatsuba(task_results[3], task_results[4], task_results[5], mid2_1, sz1);
                P3 = combine_karatsuba(task_results[6], task_results[7], task_results[8], mid2_s, szs);
            }

            size_t total_out = A.size() + B.size() - 1;
            return combine_karatsuba(P1, P2, P3, mid1, total_out);

        } else {
            int num_tasks = (depth == 1) ? 3 : 9;
            for (int t = 0; t < num_tasks; ++t) {
                if (t % world_size == rank) {
                    auto [sub_a, sub_b] = recv_poly_pair(0, 100 + t * 10);
                    if (sub_a.empty() && sub_b.empty()) {
                        return {};
                    }
                    Poly local_res = multiply_karatsuba_seq(sub_a, sub_b);
                    int res_size = static_cast<int>(local_res.size());
                    MPI_Send(&res_size, 1, MPI_INT, 0, 500 + t, MPI_COMM_WORLD);
                    if (res_size > 0) {
                        MPI_Send(local_res.data(), res_size, MPI_INT64_T, 0, 600 + t, MPI_COMM_WORLD);
                    }
                }
            }
            recv_poly_pair(0, 990);
            return {};
        }
    }

} // namespace PolynomialOps

#endif // POLYNOMIAL_MPI_HPP