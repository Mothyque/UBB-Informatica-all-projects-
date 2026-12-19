#include <mpi.h>
#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <iomanip>
#include "PolynomialMPI.hpp"

Poly generate_random_poly(int degree, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int64_t> dist(-10, 10);
    Poly p(degree + 1);
    for (int i = 0; i <= degree; ++i) {
        p[i] = dist(rng);
    }
    return p;
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int world_size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);

    if (argc < 2) {
        if (rank == 0) {
            std::cerr << "Usage: mpirun -np <num_procs> " << argv[0] << " <poly_degree> [run_seq: 1|0]\n"
                      << "Example: mpirun -np 4 " << argv[0] << " 20000 1\n";
        }
        MPI_Finalize();
        return 1;
    }

    int degree = std::stoi(argv[1]);
    bool run_seq = (argc >= 3) ? (std::stoi(argv[2]) != 0) : (world_size == 1);
    
    Poly A, B;
    Poly ref_seq_classic, ref_seq_karatsuba;
    double seq_classic_ms = 0.0;
    double seq_karatsuba_ms = 0.0;

    if (rank == 0) {
        A = generate_random_poly(degree, 42);
        B = generate_random_poly(degree, 1337);

        if (run_seq) {
            double t0 = MPI_Wtime();
            ref_seq_classic = PolynomialOps::multiply_classic_seq(A, B);
            double t1 = MPI_Wtime();
            seq_classic_ms = (t1 - t0) * 1000.0;

            double t2 = MPI_Wtime();
            ref_seq_karatsuba = PolynomialOps::multiply_karatsuba_seq(A, B);
            double t3 = MPI_Wtime();
            seq_karatsuba_ms = (t3 - t2) * 1000.0;
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double c_start = MPI_Wtime();
    Poly mpi_classic = PolynomialOps::multiply_classic_mpi(A, B, rank, world_size);
    MPI_Barrier(MPI_COMM_WORLD);
    double c_end = MPI_Wtime();
    double mpi_classic_ms = (c_end - c_start) * 1000.0;

    MPI_Barrier(MPI_COMM_WORLD);
    double k_start = MPI_Wtime();
    Poly mpi_karatsuba = PolynomialOps::multiply_karatsuba_mpi(A, B, rank, world_size);
    MPI_Barrier(MPI_COMM_WORLD);
    double k_end = MPI_Wtime();
    double mpi_karatsuba_ms = (k_end - k_start) * 1000.0;

    if (rank == 0) {
        std::cout << std::fixed << std::setprecision(3);
        std::cout << "=== Polynomial Multiplication (Degree=" << degree
                  << ", Size=" << (degree + 1)
                  << ", MPI Procs=" << world_size << ") ===\n";

        if (run_seq) {
            bool seq_match = (ref_seq_classic == ref_seq_karatsuba);
            std::cout << "[CPU Seq Classic O(n^2)]   Time = " << seq_classic_ms << " ms\n";
            std::cout << "[CPU Seq Karatsuba]        Time = " << seq_karatsuba_ms
                      << " ms | Match = " << (seq_match ? "PASSED" : "FAILED") << "\n";
        }

        std::cout << "[MPI Classic O(n^2)]       Time = " << mpi_classic_ms << " ms";
        if (run_seq) {
            std::cout << " | Valid = " << (mpi_classic == ref_seq_classic ? "PASSED" : "FAILED");
        }
        std::cout << "\n";

        std::cout << "[MPI Karatsuba]            Time = " << mpi_karatsuba_ms << " ms";
        if (run_seq) {
            std::cout << " | Valid = " << (mpi_karatsuba == ref_seq_karatsuba ? "PASSED" : "FAILED");
        }
        std::cout << "\n\n";
    }

    MPI_Finalize();
    return 0;
}