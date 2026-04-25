#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>
#include <atomic>
#include <condition_variable>
#include <queue>
#include <functional>


std::vector<double> bids;
std::mutex bids_mutex;
std::atomic<int> order_count = 0;
std::condition_variable cv;
bool data_ready = false;
bool finished = false;

void count_orders(){
    std::this_thread::sleep_for(std::chrono::seconds(1));
    order_count++;
    std::cout << "Order count: " << order_count << std::endl;

    std::cout << "Total orders processed: " << order_count << std::endl;
}


void insert_bid(){
    double prices[] = {100.0, 101.0, 102.0};
    for (double price : prices) {
        
        {
            std::lock_guard<std::mutex> lock(bids_mutex);
            bids.push_back(price);
            data_ready = true;
            std::cout << "Inserted bid price: " << price << std::endl;
            order_count++;    
        }
        
        cv.notify_one();
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
        {
            std::lock_guard<std::mutex> lock(bids_mutex);
            finished = true;
        }
    cv.notify_one();
}

void print_bids(){
    while (true) {
        std::unique_lock<std::mutex> lock(bids_mutex);
        cv.wait(lock, []{return data_ready || finished;});
        
        if(!data_ready && finished) break;

        if (!bids.empty()) {
            std::cout << "Current bid price: " << bids.back() << std::endl;;
        }

    data_ready = false;
    }
}


int main() {

    std::thread t1(insert_bid);
    std::thread t2(print_bids);
    
    t1.join();
    t2.join();
    
    std::cout << "Total orders processed: " << order_count << std::endl;

    return 0;

}