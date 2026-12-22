/**
 * @file main.cpp
 * @brief Wielowątkowe obliczanie przybliżenia liczby PI metodą całkowania numerycznego.
 *
 * Program wyznacza wartość liczby PI poprzez numeryczne obliczenie całki
 * oznaczonej z funkcji \f$ f(x) = \frac{4}{1 + x^2} \f$ na przedziale \f$ [0, 1] \f$
 * z wykorzystaniem metody prostokątów (punktów środkowych) oraz równoległego
 * przetwarzania w wątkach.
 */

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

 /**
  * @brief Funkcja podcałkowa służąca do wyznaczania liczby PI.
  *
  * Oblicza wartość wyrażenia \f$ \frac{4}{1 + x^2} \f$, którego całka
  * na przedziale \f$ [0, 1] \f$ jest równa \f$ \pi \f$.
  *
  * @param x Argument funkcji (punkt na osi OX).
  * @return Wartość funkcji podcałkowej dla zadanego argumentu @p x.
  */
inline double f(double x) {
    return 4.0 / (1.0 + x * x);
}

/**
 * @brief Konwertuje napis na dodatnią liczbę całkowitą.
 *
 * Parsuje cały ciąg znaków @p s za pomocą `std::from_chars` i weryfikuje,
 * czy reprezentuje on poprawną liczbę całkowitą większą od zera bez
 * nadmiarowych znaków.
 *
 * @param[in]  s     Napis wejściowy do sparsowania.
 * @param[out] value Zmienna, do której zostanie zapisana odczytana wartość.
 * @return `true`, jeśli konwersja się powiodła i wartość jest dodatnia;
 *         `false` w przeciwnym przypadku.
 */
bool positive(const std::string& s, long long& value) {
    const char* end = s.data() + s.size();
    auto result = std::from_chars(s.data(), end, value);

    return result.ec == std::errc{}
        && result.ptr == end
        && value > 0;
}

/**
 * @brief Oblicza przybliżenie liczby PI metodą prostokątów w sposób wielowątkowy.
 *
 * Dzieli przedział całkowania \f$ [0, 1] \f$ na @p n równych podprzedziałów
 * i rozdziela obliczenia równomiernie pomiędzy @p k wątków roboczych.
 * Każdy wątek sumuje wartości w swoim zakresie lokalnie, co eliminuje
 * konieczność synchronizacji w trakcie obliczeń.
 *
 * @param n Liczba podziałów przedziału całkowania (musi być większa od 0).
 * @param k Liczba wątków roboczych (musi być z zakresu \f$ [1, n] \f$).
 * @return Obliczone przybliżenie liczby PI.
 * @throws std::system_error W przypadku niepowodzenia utworzenia wątku
 *                           (przed propagacją wyjątku wszystkie uruchomione
 *                           wcześniej wątki są bezpiecznie dołączane).
 */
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

/**
 * @brief Punkt wejścia programu.
 *
 * Pobiera liczbę podziałów (N) oraz żądaną liczbę wątków (K) z argumentów
 * wiersza poleceń lub ze standardowego wejścia, waliduje dane, uruchamia
 * obliczenia z pomiarem czasu i wypisuje wynik.
 *
 * @param argc Liczba argumentów wiersza poleceń (oczekiwane 1 lub 3).
 * @param argv Tablica argumentów wiersza poleceń (`argv[1]` to N, `argv[2]` to K).
 * @return Kod zakończenia programu:
 *         - `0` – poprawne zakończenie obliczeń,
 *         - `1` – błędna liczba lub wartość argumentów wejściowych,
 *         - `2` – błąd wykonania (wyjątek) w trakcie obliczeń.
 */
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