#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <atomic>

class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queue_mutex;
    std::condition_variable cv;
    std::atomic<bool> running;

    void worker_loop() {
        while (running) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(queue_mutex);
                cv.wait(lock, [this]{ 
                    return !tasks.empty() || !running; 
                });
                if (!running && tasks.empty()) return;
                task = tasks.front();
                tasks.pop();
            }
            task();  // execute outside lock
        }
    }

public:
    ThreadPool(int num_threads) : running(true) {
        for (int i = 0; i < num_threads; i++) {
            workers.emplace_back(&ThreadPool::worker_loop, this);
        }
    }

    void submit(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            tasks.push(task);
        }
        cv.notify_one();
    }

    ~ThreadPool() {
        running = false;
        cv.notify_all();
        for (auto& w : workers) {
            w.join();
        }
    }
};

