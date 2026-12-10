#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <iomanip>
#include <string>

inline double f(double x) {
    return 4.0 / (1.0 + x * x);
}

int main(int argc, char* argv[]) {
    long long num_steps = 0;
    int num_threads = 0;

    if (argc == 3) {
        num_steps = std::stoll(argv[1]);
        num_threads = std::stoi(argv[2]);
    }
    else {
        std::cout << "Podaj liczbe podzialow przedzialu calki (np. 100000000): ";
        std::cin >> num_steps;
        std::cout << "Podaj liczbe watkow (1 - 50): ";
        std::cin >> num_threads;
    }

    if (num_steps <= 0 || num_threads <= 0) {
        std::cerr << "Blad: Liczba krokow oraz liczba watkow musza byc wieksze od zera.\n";
        return 1;
    }

    if (num_threads > num_steps) {
        num_threads = static_cast<int>(num_steps);
    }

    double step = 1.0 / static_cast<double>(num_steps);
    std::vector<double> partial_sums(num_threads, 0.0);
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    auto start_time = std::chrono::high_resolution_clock::now();

    long long chunk_size = num_steps / num_threads;

    for (int t = 0; t < num_threads; ++t) {
        long long start_idx = t * chunk_size;
        long long end_idx = (t == num_threads - 1) ? num_steps : (t + 1) * chunk_size;

        threads.emplace_back([t, start_idx, end_idx, step, &partial_sums]() {
            double local_sum = 0.0;
            for (long long i = start_idx; i < end_idx; ++i) {
                double x = (static_cast<double>(i) + 0.5) * step;
                local_sum += f(x);
            }
            partial_sums[t] = local_sum;
            });
    }

    for (auto& th : threads) {
        if (th.joinable()) {
            th.join();
        }
    }

    double total_sum = 0.0;
    for (double s : partial_sums) {
        total_sum += s;
    }

    double pi = total_sum * step;

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    std::cout << std::fixed << std::setprecision(15);
    std::cout << "Wynik PI: " << pi << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Czas obliczen: " << elapsed.count() << " s\n";

    return 0;
}