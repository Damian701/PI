#include <algorithm>
#include <charconv>
#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

inline double f(double x) {
    return 4.0 / (1.0 + x * x);
}

bool positive(const std::string& s, long long& value) {
    const char* end = s.data() + s.size();
    auto result = std::from_chars(s.data(), end, value);

    return result.ec == std::errc{}
        && result.ptr == end
        && value > 0;
}

double integrate(long long n, int k) {
    const double step = 1.0 / static_cast<double>(n);

    std::vector<double> partial(k);
    std::vector<std::thread> threads;

    threads.reserve(k);

    const long long q = n / k;
    const long long r = n % k;

    long long begin = 0;

    try {
        for (int t = 0; t < k; ++t) {
            const long long end = begin + q + (t < r ? 1 : 0);

            threads.emplace_back([t, begin, end, step, &partial]() {
                double local = 0.0;

                for (long long i = begin; i < end; ++i) {
                    local += f((static_cast<double>(i) + 0.5) * step);
                }

                partial[t] = local;
                });

            begin = end;
        }
    }
    catch (...) {
        for (auto& worker : threads) {
            worker.join();
        }

        throw;
    }

    for (auto& worker : threads) {
        worker.join();
    }

    double total = 0.0;

    for (double s : partial) {
        total += s;
    }

    return total * step;
}

int main(int argc, char* argv[]) {
    std::string a, b;

    if (argc == 3) {
        a = argv[1];
        b = argv[2];
    }
    else if (argc == 1) {
        std::cout << "Podaj liczbe podzialow: ";
        std::cin >> a;

        std::cout << "Podaj liczbe watkow (1-50): ";
        std::cin >> b;
    }
    else {
        std::cerr << "Uzycie: PI N K\n";
        return 1;
    }

    long long n = 0;
    long long requested = 0;

    if (!positive(a, n) || !positive(b, requested)
        || requested > 50) {
        std::cerr << "Blad: wymagane liczby calkowite N > 0 oraz 1 <= K <= 50.\n";
        return 1;
    }

    const int k = static_cast<int>(std::min(n, requested));

    try {
        using Clock = std::chrono::steady_clock;

        const auto start = Clock::now();

        const double pi = integrate(n, k);

        const std::chrono::duration<double> elapsed =
            Clock::now() - start;

        std::cout << "Watki: " << k << "\n"
            << std::fixed
            << std::setprecision(15)
            << "Wynik PI: " << pi << "\n"
            << std::setprecision(9)
            << "Czas obliczen: "
            << elapsed.count() << " s\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Blad wykonania: " << e.what() << "\n";
        return 2;
    }

    return 0;
}