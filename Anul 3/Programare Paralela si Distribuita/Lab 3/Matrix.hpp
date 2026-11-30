#ifndef MATRIX_HPP
#define MATRIX_HPP

#include <vector>
#include <iostream>
#include <thread>
#include <mutex>
#include <random>

class Matrix {
private:
    int rows;
    int cols;
    std::vector<int> data;

public:
    Matrix(int r, int c, bool random_fill = false) : rows(r), cols(c), data(r * c, 0) {
        if (random_fill) {
            std::mt19937 rng(42);
            std::uniform_int_distribution<int> dist(1, 10);
            for (auto& val : data) {
                val = dist(rng);
            }
        }
    }

    int get_rows() const { return rows; }
    int get_cols() const { return cols; }

    int& operator()(int r, int c) {
        return data[r * cols + c];
    }

    const int& operator()(int r, int c) const {
        return data[r * cols + c];
    }

    bool operator==(const Matrix& other) const {
        return rows == other.rows && cols == other.cols && data == other.data;
    }
};

inline std::mutex print_mtx;

inline void compute_element(const Matrix& A, const Matrix& B, Matrix& C, int row, int col, int thread_id, bool enable_debug) {
    int sum = 0;
    int K = A.get_cols();
    for (int k = 0; k < K; ++k) {
        sum += A(row, k) * B(k, col);
    }
    C(row, col) = sum;

    if (enable_debug) {
        std::lock_guard<std::mutex> lock(print_mtx);
        std::cout << "[Thread " << thread_id << "] Computing element (" << row << ", " << col << ")\n";
    }
}

inline void worker_row_consecutive(const Matrix& A, const Matrix& B, Matrix& C, 
                                   int thread_id, int total_threads, bool debug) {
    int total_elements = C.get_rows() * C.get_cols();
    int elements_per_thread = total_elements / total_threads;
    int remainder = total_elements % total_threads;

    int start_idx = thread_id * elements_per_thread + std::min(thread_id, remainder);
    int count = elements_per_thread + (thread_id < remainder ? 1 : 0);

    int cols = C.get_cols();
    for (int i = 0; i < count; ++i) {
        int idx = start_idx + i;
        int r = idx / cols;
        int c = idx % cols;
        compute_element(A, B, C, r, c, thread_id, debug);
    }
}

inline void worker_col_consecutive(const Matrix& A, const Matrix& B, Matrix& C, 
                                   int thread_id, int total_threads, bool debug) {
    int total_elements = C.get_rows() * C.get_cols();
    int elements_per_thread = total_elements / total_threads;
    int remainder = total_elements % total_threads;

    int start_idx = thread_id * elements_per_thread + std::min(thread_id, remainder);
    int count = elements_per_thread + (thread_id < remainder ? 1 : 0);

    int rows = C.get_rows();
    for (int i = 0; i < count; ++i) {
        int idx = start_idx + i;
        int r = idx % rows;
        int c = idx / rows;
        compute_element(A, B, C, r, c, thread_id, debug);
    }
}

inline void worker_strided(const Matrix& A, const Matrix& B, Matrix& C, 
                           int thread_id, int total_threads, bool debug) {
    int total_elements = C.get_rows() * C.get_cols();
    int cols = C.get_cols();

    for (int idx = thread_id; idx < total_elements; idx += total_threads) {
        int r = idx / cols;
        int c = idx % cols;
        compute_element(A, B, C, r, c, thread_id, debug);
    }
}

#endif // MATRIX_HPP