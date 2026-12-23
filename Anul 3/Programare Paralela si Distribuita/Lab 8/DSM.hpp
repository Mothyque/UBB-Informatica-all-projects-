#ifndef DSM_HPP
#define DSM_HPP

#include <mpi.h>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

class DSM {
public:
    using Callback = std::function<void(int var_id, int new_val, int rank, int lamport_ts)>;

private:
    enum MessageTag {
        MSG_WRITE_REQ = 1,
        MSG_CAS_REQ   = 2,
        MSG_COMMIT    = 3,
        MSG_CLOSE     = 4
    };

    struct DSMMessage {
        int var_id;
        int value;       
        int new_value;   
        int origin_rank;
        int timestamp;
    };

    int rank_;
    int world_size_;
    Callback callback_;

    std::map<int, int> values_;
    std::map<int, std::set<int>> subscribers_;
    std::map<int, int> leaders_;

    std::atomic<int> lamport_clock_{0};
    std::mutex mtx_;
    std::thread listener_thread_;
    std::atomic<bool> running_{true};

    std::vector<std::tuple<int, int, int, int>> history_; 

    int next_timestamp(int received_ts = 0) {
        int cur = lamport_clock_.load();
        int updated;
        do {
            updated = std::max(cur, received_ts) + 1;
        } while (!lamport_clock_.compare_exchange_weak(cur, updated));
        return updated;
    }

    bool is_subscriber(int var_id) const {
        auto it = subscribers_.find(var_id);
        return it != subscribers_.end() && it->second.count(rank_) > 0;
    }

    void broadcast_to_subscribers(int var_id, const DSMMessage& msg, int tag) {
        for (int sub : subscribers_[var_id]) {
            if (sub == rank_) {
                apply_commit(msg);
            } else {
                MPI_Send(&msg, sizeof(DSMMessage), MPI_BYTE, sub, tag, MPI_COMM_WORLD);
            }
        }
    }

    void apply_commit(const DSMMessage& msg) {
        std::lock_guard<std::mutex> lock(mtx_);
        values_[msg.var_id] = msg.value;
        history_.emplace_back(msg.timestamp, msg.var_id, msg.value, msg.origin_rank);
        if (callback_) {
            callback_(msg.var_id, msg.value, rank_, msg.timestamp);
        }
    }

    void listener_loop() {
        while (running_) {
            DSMMessage msg;
            MPI_Status status;
            MPI_Recv(&msg, sizeof(DSMMessage), MPI_BYTE, MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &status);

            if (status.MPI_TAG == MSG_CLOSE) {
                break;
            }

            int ts = next_timestamp(msg.timestamp);

            if (status.MPI_TAG == MSG_WRITE_REQ) {
                DSMMessage commit{msg.var_id, msg.value, 0, msg.origin_rank, ts};
                broadcast_to_subscribers(msg.var_id, commit, MSG_COMMIT);
            } else if (status.MPI_TAG == MSG_CAS_REQ) {
                bool match = false;
                {
                    std::lock_guard<std::mutex> lock(mtx_);
                    if (values_[msg.var_id] == msg.value) {
                        match = true;
                    }
                }
                if (match) {
                    DSMMessage commit{msg.var_id, msg.new_value, 0, msg.origin_rank, ts};
                    broadcast_to_subscribers(msg.var_id, commit, MSG_COMMIT);
                }
            } else if (status.MPI_TAG == MSG_COMMIT) {
                apply_commit(msg);
            }
        }
    }

public:
    DSM(int rank, int world_size, Callback cb)
        : rank_(rank), world_size_(world_size), callback_(std::move(cb)) {}

    void register_variable(int var_id, int initial_value, const std::set<int>& subs) {
        subscribers_[var_id] = subs;
        leaders_[var_id] = *subs.begin(); 
        if (subs.count(rank_) > 0) {
            values_[var_id] = initial_value;
        }
    }

    void start() {
        listener_thread_ = std::thread(&DSM::listener_loop, this);
    }

    void write(int var_id, int new_val) {
        if (!is_subscriber(var_id)) {
            std::cerr << "[Rank " << rank_ << "] ERROR: Not subscribed to variable " << var_id << "\n";
            return;
        }
        int leader = leaders_[var_id];
        int ts = next_timestamp();
        DSMMessage msg{var_id, new_val, 0, rank_, ts};

        if (rank_ == leader) {
            DSMMessage commit{var_id, new_val, 0, rank_, ts};
            broadcast_to_subscribers(var_id, commit, MSG_COMMIT);
        } else {
            MPI_Send(&msg, sizeof(DSMMessage), MPI_BYTE, leader, MSG_WRITE_REQ, MPI_COMM_WORLD);
        }
    }

    void compare_and_exchange(int var_id, int expected_val, int new_val) {
        if (!is_subscriber(var_id)) {
            std::cerr << "[Rank " << rank_ << "] ERROR: Not subscribed to variable " << var_id << "\n";
            return;
        }
        int leader = leaders_[var_id];
        int ts = next_timestamp();
        DSMMessage msg{var_id, expected_val, new_val, rank_, ts};

        if (rank_ == leader) {
            bool match = false;
            {
                std::lock_guard<std::mutex> lock(mtx_);
                if (values_[var_id] == expected_val) {
                    match = true;
                }
            }
            if (match) {
                DSMMessage commit{var_id, new_val, 0, rank_, ts};
                broadcast_to_subscribers(var_id, commit, MSG_COMMIT);
            }
        } else {
            MPI_Send(&msg, sizeof(DSMMessage), MPI_BYTE, leader, MSG_CAS_REQ, MPI_COMM_WORLD);
        }
    }

    void close() {
        running_ = false;
        DSMMessage close_msg{0, 0, 0, rank_, 0};
        MPI_Send(&close_msg, sizeof(DSMMessage), MPI_BYTE, rank_, MSG_CLOSE, MPI_COMM_WORLD);
        if (listener_thread_.joinable()) {
            listener_thread_.join();
        }
    }
};

#endif // DSM_HPP