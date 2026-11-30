#include "Matrix.hpp"
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <string>
#include <cstdlib>

enum class Strategy {
    SEQUENTIAL,
    ROW_CONSECUTIVE,
    COL_CONSECUTIVE,
    STRIDED
};

Matrix compute_sequential(const Matrix& A, const Matrix& B) {
    Matrix C(A.get_rows(), B.get_cols());
    for (int r = 0; r < C.get_rows(); ++r) {
        for (int c = 0; c < C.get_cols(); ++c) {
            compute_element(A, B, C, r, c, 0, false);
        }
    }
    return C;
}

Matrix compute_parallel(const Matrix& A, const Matrix& B, int num_threads, Strategy strat, bool debug = false) {
    Matrix C(A.get_rows(), B.get_cols());
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    for (int t = 0; t < num_threads; ++t) {
        if (strat == Strategy::ROW_CONSECUTIVE) {
            threads.emplace_back(worker_row_consecutive, std::cref(A), std::cref(B), std::ref(C), t, num_threads, debug);
        } else if (strat == Strategy::COL_CONSECUTIVE) {
            threads.emplace_back(worker_col_consecutive, std::cref(A), std::cref(B), std::ref(C), t, num_threads, debug);
        } else if (strat == Strategy::STRIDED) {
            threads.emplace_back(worker_strided, std::cref(A), std::cref(B), std::ref(C), t, num_threads, debug);
        }
    }

    for (auto& thread : threads) {
        thread.join();
    }

    return C;
}

void print_usage(const char* prog_name) {
    std::cout << "Usage:\n";
    std::cout << "  " << prog_name << " <rows> <cols> <threads> <strategy> [debug]\n\n";
    std::cout << "Arguments:\n";
    std::cout << "  <rows>     : Number of rows in matrix A & B (e.g. 500)\n";
    std::cout << "  <cols>     : Number of columns in matrix A & B (e.g. 500)\n";
    std::cout << "  <threads>  : Number of worker threads (e.g. 1, 2, 4, 8)\n";
    std::cout << "  <strategy> : 0 = Sequential (Single-Threaded)\n";
    std::cout << "               1 = Row-Consecutive\n";
    std::cout << "               2 = Column-Consecutive\n";
    std::cout << "               3 = Strided (Every k-th element)\n";
    std::cout << "  [debug]    : 1 to enable print per computed element, 0 otherwise (default: 0)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        print_usage(argv[0]);
        return 1;
    }

    int rows = std::atoi(argv[1]);
    int cols = std::atoi(argv[2]);
    int num_threads = std::atoi(argv[3]);
    int strat_code = std::atoi(argv[4]);
    bool debug = (argc >= 6) ? (std::atoi(argv[5]) == 1) : false;

    if (rows <= 0 || cols <= 0 || num_threads <= 0) {
        std::cerr << "[Error] Matrix dimensions and thread count must be positive integers.\n";
        return 1;
    }

    Strategy strat;
    std::string strat_name;
    switch (strat_code) {
        case 0:
            strat = Strategy::SEQUENTIAL;
            strat_name = "Sequential (Single-Threaded)";
            num_threads = 1;
            break;
        case 1:
            strat = Strategy::ROW_CONSECUTIVE;
            strat_name = "Row-Consecutive";
            break;
        case 2:
            strat = Strategy::COL_CONSECUTIVE;
            strat_name = "Column-Consecutive";
            break;
        case 3:
            strat = Strategy::STRIDED;
            strat_name = "Strided (Interleaved)";
            break;
        default:
            std::cerr << "[Error] Invalid strategy code. Choose 0, 1, 2, or 3.\n";
            return 1;
    }

    std::cout << "=======================================================\n";
    std::cout << "Matrix Size: " << rows << "x" << cols << "\n";
    std::cout << "Threads:     " << num_threads << "\n";
    std::cout << "Strategy:    " << strat_name << "\n";
    if (debug) std::cout << "Debug Mode:  ENABLED\n";
    std::cout << "=======================================================\n";

    Matrix A(rows, cols, true);
    Matrix B(rows, cols, true);
    Matrix C(rows, cols);

    auto start = std::chrono::high_resolution_clock::now();

    if (strat == Strategy::SEQUENTIAL) {
        C = compute_sequential(A, B);
    } else {
        C = compute_parallel(A, B, num_threads, strat, debug);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "Elapsed Time: " << elapsed << " ms\n";

    return 0;
}