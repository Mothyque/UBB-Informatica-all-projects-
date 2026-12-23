#include <mpi.h>
#include <chrono>
#include <iostream>
#include <thread>
#include "DSM.hpp"

int main(int argc, char** argv) {
    int provided = 0;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_MULTIPLE, &provided);

    int rank, world_size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &world_size);

    if (provided < MPI_THREAD_MULTIPLE) {
        if (rank == 0) {
            std::cerr << "Warning: MPI does not support MPI_THREAD_MULTIPLE fully (provided="
                      << provided << ").\n";
        }
    }

    if (world_size < 3) {
        if (rank == 0) {
            std::cerr << "Please run with at least 3 processes: mpiexec -n 3 ./dsm.exe\n";
        }
        MPI_Finalize();
        return 1;
    }

    DSM dsm(rank, world_size, [](int var_id, int new_val, int r, int ts) {
        std::cout << "[Rank " << r << "] CALLBACK (ts=" << ts
                  << "): var" << var_id << " -> " << new_val << "\n" << std::flush;
    });

    dsm.register_variable(0, 0, {0, 1});
    dsm.register_variable(1, 10, {1, 2});
    dsm.register_variable(2, 100, {0, 1, 2});

    dsm.start();
    MPI_Barrier(MPI_COMM_WORLD);

    if (rank == 0) {
        dsm.write(0, 5);
        dsm.compare_and_exchange(2, 100, 200);
        dsm.write(1, 999);
    } else if (rank == 1) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        dsm.write(1, 25);
        dsm.compare_and_exchange(0, 5, 50);
    } else if (rank == 2) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        dsm.compare_and_exchange(1, 25, 30);
        dsm.write(2, 300);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    MPI_Barrier(MPI_COMM_WORLD);

    dsm.close();
    MPI_Finalize();
    return 0;
}