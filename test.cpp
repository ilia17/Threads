#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>
#include <atomic>
#include <queue>
#include "thread_class.cpp"

// Use BOTH std::vector and std::queue for demonstration
std::vector<double> bids;
std::queue<double> bid_queue;
std::mutex bids_mutex;
std::atomic<int> order_count = 0;
std::condition_variable cv;
bool data_ready = false;
bool finished = false;

void insert_bid(ThreadPool& pool){
    double prices[] = {100.0, 101.0, 102.0};
    for (double price : prices) {
        {
            std::lock_guard<std::mutex> lock(bids_mutex);
            bids.push_back(price);         // Store in vector (previous behavior)
            bid_queue.push(price);         // Also put in queue for consumption
            data_ready = true;
            std::cout << "Inserted bid price: " << price << std::endl;
            order_count++;
        }
        cv.notify_one();
        pool.submit([price]{
            std::cout << "processing bid price: " << price << " on thread " << std::this_thread::get_id() << std::endl;
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    {
        std::lock_guard<std::mutex> lock(bids_mutex);
        finished = true;
        data_ready = true;
    }
    cv.notify_all();
}

void print_bids(ThreadPool& /*pool*/){
    while (true) {
        std::unique_lock<std::mutex> lock(bids_mutex);
        cv.wait(lock, []{return data_ready || finished;});

        // End loop if no more data and finished
        if(!data_ready && finished && bid_queue.empty()) break;

        // Now process the bid(s) using the queue if available
        while (!bid_queue.empty()) {
            double price = bid_queue.front();
            bid_queue.pop();
            std::cout << "Current bid price from queue: " << price << std::endl;
        }

        // Optionally, also print the whole vector's back for demonstration
        if (!bids.empty()) {
            std::cout << "Current bid price from vector: " << bids.back() << std::endl;
        }

        data_ready = false;
        if (finished && bid_queue.empty()) break;
    }
}


int main() {
    ThreadPool pool(4);
    std::thread t1(insert_bid, std::ref(pool));
    std::thread t2(print_bids, std::ref(pool));

    t1.join();
    t2.join();
}