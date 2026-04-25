#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>


template<typename T>
class SPSCQueue {
private:
    static const int SIZE = 1024;
    T buffer[SIZE];
    std::atomic<int> head{0};
    std::atomic<int> tail{0};

public:
    bool push(const T& value) {
        int current_tail = tail.load(std::memory_order_relaxed);
        int next_tail = (current_tail + 1) % SIZE;
        if (next_tail == head.load(std::memory_order_acquire)) {
            return false;  // full
        }
        buffer[current_tail] = value;
        tail.store(next_tail, std::memory_order_release);
        return true;
    }

    bool pop(T& value) {
        int current_head = head.load(std::memory_order_relaxed);
        if (current_head == tail.load(std::memory_order_acquire)) {
            return false;  // empty
        }
        value = buffer[current_head];
        head.store((current_head + 1) % SIZE, std::memory_order_release);
        return true;
    }
};


SPSCQueue<double> queue;  // shared between threads
std::atomic<bool> done = false;

void producer() {
    double prices[] = {100.0, 101.0, 102.0, 103.0, 104.0};
    for (double price : prices) {
        while (!queue.push(price)) {}  // spin until push succeeds
        std::cout << "Pushed: " << price << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    done = true;
}

void consumer() {
    double value;
    while (!done) {
        if (queue.pop(value)) {
            std::cout << "Popped: " << value << "\n";
        }
    }
    // drain remaining items after done
    while (queue.pop(value)) {
        std::cout << "Popped: " << value << "\n";
    }
}



int main() {
    std::thread producer_thread(producer);
    std::thread consumer_thread(consumer);

    producer_thread.join();
    consumer_thread.join();

    std::cout << "Test finished.\n";
    return 0;
}
