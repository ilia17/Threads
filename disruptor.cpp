#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <array>
#include <mutex>

// Multi-Consumer Disruptor implementation
template<typename T, int SIZE>
class MultiConsumerDisruptor {
private:
    std::array<T, SIZE> buffer;
    static const int MASK = SIZE - 1;
    
    std::atomic<long> producer_sequence{-1};
    std::atomic<long> consumer_sequences[7];  // one per account

public:
    MultiConsumerDisruptor() {
        for (auto& cs : consumer_sequences) {
            cs.store(-1, std::memory_order_relaxed);
        }
    }

    void publish(const T& value) {
        long next = producer_sequence.load(std::memory_order_relaxed) + 1;
        
        // wait until ALL consumers have read the oldest slot
        long min_consumer = consumer_sequences[0].load(std::memory_order_acquire);
        for (int i = 1; i < 7; i++) {
            long cs = consumer_sequences[i].load(std::memory_order_acquire);
            if (cs < min_consumer) min_consumer = cs;
        }
        
        while (next - min_consumer >= SIZE) {
            std::this_thread::yield();
        }
        
        buffer[next & MASK] = value;
        producer_sequence.store(next, std::memory_order_release);
    }

    bool consume(T& value, int consumer_id) {
        long next = consumer_sequences[consumer_id].load(std::memory_order_relaxed) + 1;
        
        if (next > producer_sequence.load(std::memory_order_acquire)) {
            return false;
        }
        
        value = buffer[next & MASK];
        consumer_sequences[consumer_id].store(next, std::memory_order_release);
        return true;
    }
};


int main() {
    MultiConsumerDisruptor<double, 16> disruptor;
    std::atomic<bool> done{false};

    // producer thread
    std::thread producer([&]{
        double prices[] = {100.0, 101.0, 102.0, 103.0, 104.0};
        for (double price : prices) {
            disruptor.publish(price);
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        done = true;
    });

    std::mutex cout_mutex;
    // 7 consumer threads
    std::thread consumers[7];
    for (int i = 0; i < 7; i++) {
        consumers[i] = std::thread([&, i]{
            double value;
            while (!done) {
               
                if (disruptor.consume(value, i)) {
                    std::lock_guard<std::mutex> lock(cout_mutex);
                    std::cout << "Account " << i << " consumed: " << value << "\n";
                }
            }
            while (disruptor.consume(value, i)) {
                std::lock_guard<std::mutex> lock(cout_mutex);
                std::cout << "Account " << i << " consumed: " << value << "\n";
            }
        });
    }

    producer.join();
    for (auto& c : consumers) c.join();
    
    return 0;
}