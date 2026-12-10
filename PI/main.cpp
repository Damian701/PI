#include <iostream>
#include <chrono>
#include <iomanip>
#include <string>

inline double f(double x) {
    return 4.0 / (1.0 + x * x);
}

int main(int argc, char* argv[]) {
    long long num_steps = 100000000;

    if (argc >= 2) {
        num_steps = std::stoll(argv[1]);
    }
    else {
        std::cout << "Podaj liczbe podzialow przedzialu calki: ";
        std::cin >> num_steps;
    }

    if (num_steps <= 0) {
        std::cerr << "Blad: Liczba krokow musi byc wieksza od zera.\n";
        return 1;
    }

    double step = 1.0 / static_cast<double>(num_steps);
    double sum = 0.0;

    auto start_time = std::chrono::high_resolution_clock::now();

    for (long long i = 0; i < num_steps; ++i) {
        double x = (static_cast<double>(i) + 0.5) * step;
        sum += f(x);
    }

    double pi = sum * step;

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    std::cout << std::fixed << std::setprecision(15);
    std::cout << "Wynik PI: " << pi << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Czas obliczen: " << elapsed.count() << " s\n";

    return 0;
}