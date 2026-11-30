#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>
#include "Polynomial.hpp"

using Clock = std::chrono::high_resolution_clock;

void print_usage(const char* prog_name) {
    std::cerr << "Usage: " << prog_name << " <variant> <poly_size> [num_threads]\n"
              << "  variant:\n"
              << "    1 - Classic Sequential\n"
              << "    2 - Classic Parallel\n"
              << "    3 - Karatsuba Sequential\n"
              << "    4 - Karatsuba Parallel\n"
              << "  poly_size   : number of coefficients (e.g., 1000, 10000, 50000)\n"
              << "  num_threads : required for variants 2 and 4 (default: 1)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    int variant = std::stoi(argv[1]);
    size_t n = std::stoull(argv[2]);
    int threads = (argc >= 4) ? std::stoi(argv[3]) : 1;

    if (variant < 1 || variant > 4 || n == 0 || threads < 1) {
        print_usage(argv[0]);
        return 1;
    }

    Polynomial A = Polynomial::random(n, 101);
    Polynomial B = Polynomial::random(n, 202);
    Polynomial C;

    std::string variant_name;
    auto start = Clock::now();

    switch (variant) {
        case 1:
            variant_name = "Classic Sequential";
            C = multiply_classic_seq(A, B);
            break;
        case 2:
            variant_name = "Classic Parallel";
            C = multiply_classic_par(A, B, threads);
            break;
        case 3:
            variant_name = "Karatsuba Sequential";
            C = karatsuba_seq(A, B);
            break;
        case 4:
            variant_name = "Karatsuba Parallel";
            C = multiply_karatsuba_parallel(A, B, threads);
            break;
    }

    auto end = Clock::now();
    double elapsed_ms = std::chrono::duration<double, std::milli>(end - start).count();

    Polynomial verify = karatsuba_seq(A, B);
    bool is_correct = (C == verify);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "[" << variant_name << "] "
              << "N=" << n
              << " | Threads=" << ((variant == 1 || variant == 3) ? "Sequential" : std::to_string(threads))
              << " | Time=" << elapsed_ms << " ms"
              << " | C[0]=" << C.coefficients[0] << "\n"
              << " | Verification: " << (is_correct ? "PASSED" : "FAILED") << "\n";
    return 0;
}