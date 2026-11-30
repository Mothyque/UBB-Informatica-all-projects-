#ifndef POLYNOMIAL_HPP
#define POLYNOMIAL_HPP

#include <vector>
#include <random>
#include <iostream>
#include <algorithm>
#include <thread>
#include <atomic>

class Polynomial {
public: 
    std::vector<long long> coefficients;

    explicit Polynomial(size_t size = 0) : coefficients(size, 0) {}

    explicit Polynomial(const std::vector<long long> coeffs) : coefficients(std::move(coeffs)) {}

    size_t size() const {
        return coefficients.size();
    }

    static Polynomial random(size_t size, unsigned int seed = 42) {
        Polynomial poly(size);
        std::mt19937 rng(seed);
        std::uniform_int_distribution<long long> dist(1, 10);
        for (size_t i = 0; i < size; ++i) {
            poly.coefficients[i] = dist(rng);
        }
        return poly;
    }

    void trim() {
        while (!coefficients.empty() && coefficients.back() == 0) {
            coefficients.pop_back();
        }
    }

    bool operator==(const Polynomial& other) const {
        Polynomial a = *this;
        Polynomial b = other;
        a.trim();
        b.trim();
        return a.coefficients == b.coefficients;
    }
};

    inline Polynomial multiply_classic_seq(const Polynomial& A, const Polynomial& B) {
        if (A.size() == 0 || B.size() == 0) {
            return Polynomial(0);
        }


        size_t n = A.size();
        size_t m = B.size();
        Polynomial C(n + m - 1);
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < m; ++j) {
                C.coefficients[i + j] += A.coefficients[i] * B.coefficients[j];
            }
        }
        return C;
    }

    inline Polynomial multiply_classic_par(const Polynomial& A, const Polynomial& B, int num_threads) {
        if (A.size() == 0 || B.size() == 0) {
            return Polynomial(0);
        }

        size_t n = A.size();
        size_t m = B.size();
        size_t total_length = n + m - 1;
        Polynomial C(total_length);

        if (num_threads <= 1) {
            return multiply_classic_seq(A, B);
        }

        std::vector<std::thread> threads;
        threads.reserve(num_threads);

        size_t chunk_size = total_length / num_threads;
        size_t remainder = total_length % num_threads;

        size_t current_start = 0;
        for (int t = 0; t < num_threads; ++t) {
            size_t current_chunk_size = chunk_size + (t < remainder ? 1 : 0);
            size_t current_end = current_start + current_chunk_size;

            if (current_start < current_end) {
                threads.emplace_back([&A, &B, &C, n, m, current_start, current_end]() {
                    for (size_t i = current_start; i < current_end; ++i) {
                        long long sum = 0;
                        size_t i_min = (i >= m) ? (i - m + 1) : 0;
                        size_t i_max = std::min(n - 1, i);

                        for (size_t j = i_min; j <= i_max; ++j) {
                            sum += A.coefficients[j] * B.coefficients[i - j];
                        }
                        C.coefficients[i] += sum;
                    }
                });
            }
            current_start = current_end;
        }

        for (auto& thread : threads) {
            thread.join();
        }

        return C;
    }

    inline std::vector<long long> add_vectors(const std::vector<long long>& a, const std::vector<long long>& b) {
        size_t max_size = std::max(a.size(), b.size());
        std::vector<long long> result(max_size, 0);

        for (size_t i = 0; i < max_size; ++i) {
            long long a_val = (i < a.size()) ? a[i] : 0;
            long long b_val = (i < b.size()) ? b[i] : 0;
            result[i] = a_val + b_val;
        }

        return result;
    }


    inline std::vector<long long> subtract_vectors(const std::vector<long long>& a, const std::vector<long long>& b) {
        size_t max_size = std::max(a.size(), b.size());
        std::vector<long long> result(max_size, 0);

        for (size_t i = 0; i < max_size; ++i) {
            long long a_val = (i < a.size()) ? a[i] : 0;
            long long b_val = (i < b.size()) ? b[i] : 0;
            result[i] = a_val - b_val;
        }

        return result;
    }

    inline size_t next_power_of_two(size_t n) {
        if (n == 0) return 1;
        size_t power = 1;
        while (power < n) {
            power <<= 1;
        }
        return power;
    }

    constexpr size_t threshold = 64;

    inline std::vector<long long> karatsuba_seq_recursive(const std::vector<long long>&A, const std::vector<long long>& B) {
        size_t n = A.size();

        if (n <= threshold) {
            std::vector<long long> C(2 * n - 1, 0);
            for (size_t i = 0; i < n; ++i) {
                for (size_t j = 0; j < n; ++j) {
                    C[i + j] += A[i] * B[j];
                }
            }
            return C;
        }

        size_t half = n / 2;

        std::vector<long long> A1(A.begin(), A.begin() + half);
        std::vector<long long> A2(A.begin() + half, A.end());
        std::vector<long long> B1(B.begin(), B.begin() + half);
        std::vector<long long> B2(B.begin() + half, B.end());

        std::vector<long long> P1 = karatsuba_seq_recursive(A1, B1);
        std::vector<long long> P2 = karatsuba_seq_recursive(A2, B2);
        std::vector<long long> A1_plus_A2 = add_vectors(A1, A2);
        std::vector<long long> B1_plus_B2 = add_vectors(B1, B2);
        std::vector<long long> P3 = karatsuba_seq_recursive(A1_plus_A2, B1_plus_B2);

        std::vector<long long> middle = subtract_vectors(subtract_vectors(P3, P1), P2);

        std::vector<long long> C(2 * n - 1, 0);
        for (size_t i = 0; i < P1.size(); ++i) {
            C[i] += P1[i];
        }
        for (size_t i = 0; i < middle.size(); ++i) {
            C[i + half] += middle[i];
        }
        for (size_t i = 0; i < P2.size(); ++i) {
            C[i + 2 * half] += P2[i];
        }

        return C;
    }

    inline Polynomial karatsuba_seq(const Polynomial& A, const Polynomial& B) {
        size_t n = std::max(A.size(), B.size());
        size_t m = next_power_of_two(n);

        std::vector<long long> A_padded = A.coefficients;
        std::vector<long long> B_padded = B.coefficients;
        A_padded.resize(m, 0);
        B_padded.resize(m, 0);

        std::vector<long long> C_coeffs = karatsuba_seq_recursive(A_padded, B_padded);
        return Polynomial(C_coeffs);
    }

    inline std::vector<long long> karatsuba_parallel_recursive(const std::vector<long long>& A, const std::vector<long long>& B, std::atomic<int>& available_threads) {
        size_t n = A.size();

        if (n <= threshold || available_threads.load(std::memory_order_relaxed) <= 0) {
            return karatsuba_seq_recursive(A, B);
        }

        size_t half = n / 2;

        std::vector<long long> A1(A.begin(), A.begin() + half);
        std::vector<long long> A2(A.begin() + half, A.end());
        std::vector<long long> B1(B.begin(), B.begin() + half);
        std::vector<long long> B2(B.begin() + half, B.end());

        std::vector<long long> P1, P2, P3;
        
        int spawned = 0;
        while (spawned < 2) {
            int current = available_threads.load(std::memory_order_relaxed);
            if (current <= 0) {
                break;
            }
            if (available_threads.compare_exchange_weak(current, current - 1, std::memory_order_relaxed)) {
                ++spawned;
            }
        }

        if (spawned == 2) {
            std::thread t1([&]() { P1 = karatsuba_parallel_recursive(A1, B1, available_threads); });
            std::thread t2([&]() { P2 = karatsuba_parallel_recursive(A2, B2, available_threads); });
            P3 = karatsuba_parallel_recursive(add_vectors(A1, A2), add_vectors(B1, B2), available_threads);
            t1.join();
            t2.join();
        }
        else if (spawned == 1) {
            std::thread t1([&]() { P1 = karatsuba_parallel_recursive(A1, B1, available_threads); });
            P2 = karatsuba_parallel_recursive(A2, B2, available_threads);
            P3 = karatsuba_parallel_recursive(add_vectors(A1, A2), add_vectors(B1, B2), available_threads);
            t1.join();
        }
        else {
            return karatsuba_seq_recursive(A, B);
        }

        std::vector<long long> middle = subtract_vectors(subtract_vectors(P3, P1), P2);

        std::vector<long long> C(2 * n - 1, 0);
        for (size_t i = 0; i < P1.size(); ++i) {
            C[i] += P1[i];
        }
        for (size_t i = 0; i < middle.size(); ++i) {
            C[i + half] += middle[i];
        }
        for (size_t i = 0; i < P2.size(); ++i) {
            C[i + 2 * half] += P2[i];
        }

        return C;
    }

    inline Polynomial multiply_karatsuba_parallel(const Polynomial& A, const Polynomial& B, int num_threads) {
        if (A.size() == 0 || B.size() == 0) {
            return Polynomial(0);
        }

        if (num_threads <= 1) {
            return karatsuba_seq(A, B);
        }

        size_t exact_result_size = A.size() + B.size() - 1;
        size_t n = next_power_of_two(std::max(A.size(), B.size()));

        std::vector<long long> A_padded = A.coefficients;
        std::vector<long long> B_padded = B.coefficients;
        A_padded.resize(n, 0);
        B_padded.resize(n, 0);

        std::atomic<int> available_threads(num_threads - 1);
        std::vector<long long> C_coeffs = karatsuba_parallel_recursive(A_padded, B_padded, available_threads);
        C_coeffs.resize(exact_result_size);
        return Polynomial(std::move(C_coeffs));
    }

#endif // POLYNOMIAL_HPP    