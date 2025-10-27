#include <iostream>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <condition_variable>


// Shared counter
int counter = 0;
// Only protect std::cout to avoid interleaved output
std::mutex cout_mutex;

// Condition variable and associated mutex/flag to order threads
std::mutex cv_mutex;
std::condition_variable cv;
bool ready_for_countdown = false;

// Function for counting up
void count_up() {
    for (int i = 0; i <= 20; ++i) {
        // Update shared counter
        counter = i;

        // Prepare the full output message outside any lock to avoid holding mutex
        std::ostringstream oss;
        oss << "Count Up: " << i << '\n';

        // Lock only for the final output operation (short critical section)
        {
            std::lock_guard<std::mutex> guard(cout_mutex);
            std::cout << oss.str();
            std::cout.flush();
        }
    }

    // Signal that counting up has fully completed (notify after loop)
    {
        std::lock_guard<std::mutex> lk(cv_mutex);
        ready_for_countdown = true;
    }
    cv.notify_one();
}

// Function for counting down (waits until count_up signals completion)
void count_down() {
    // Wait until count_up signals that it's reached 20
    {
        std::unique_lock<std::mutex> lk(cv_mutex);
        cv.wait(lk, []{ return ready_for_countdown; });
    }

    // Perform the countdown
    for (int i = 20; i >= 0; --i) {
        // Update shared counter
        counter = i;

        // Buffer output to avoid interleaving between threads
        std::ostringstream oss;
        oss << "Count Down: " << i << '\n';

        // Short lock for printing
        {
            std::lock_guard<std::mutex> guard(cout_mutex);
            std::cout << oss.str();
            std::cout.flush();
        }
    }
}

// Main function
int main() {
    // Start the up thread first so it performs counting and sets the condition,
    // then start the down thread which will wait on the condition variable.
    std::thread up_thread(count_up);
    std::thread down_thread(count_down);

    // Wait for both to finish
    up_thread.join();
    down_thread.join();
    return 0;
}
