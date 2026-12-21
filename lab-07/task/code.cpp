#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <fcntl.h>
#include <iomanip>
#include <io.h>
#include <iostream>
#include <numeric>
#include <optional>
#include <span>
#include <vector>

constexpr int MIN_FLAT_NUMBER = 1;
constexpr int MAX_FLAT_NUMBER = 500;
constexpr int MONTHS_COUNT = 12;
constexpr int MIN_KWH = 0;
constexpr int MAX_KWH = 5000;

struct Flat {
    int number = 0;
    std::array<int, MONTHS_COUNT> kwh{};
};

bool isValidFlat(const std::vector<Flat>& flats, const Flat& candidate);
bool addFlat(std::vector<Flat>& flats, const Flat& candidate);
long long yearTotal(std::span<const int> monthlyKwh);
int removeVacant(std::vector<Flat>& flats);
void sortByUsage(std::vector<Flat>& flats);
std::vector<Flat> sortedByNumberCopy(const std::vector<Flat>& flats);
std::optional<Flat> findFlatByNumber(const std::vector<Flat>& sortedByNum, int targetNumber);
std::array<double, MONTHS_COUNT> monthAverages(const std::vector<Flat>& flats);
int countAbove(const std::vector<Flat>& flats, int monthIndex, int limit);
void printReport(const std::vector<Flat>& flats);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid house data ---\n";
    std::vector<Flat> house;
    Flat f1{101, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
    Flat f2{102, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    Flat f3{205, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
    Flat f4{50,  {300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300}};
    addFlat(house, f1);
    addFlat(house, f2);
    addFlat(house, f3);
    addFlat(house, f4);

    int removed = removeVacant(house);
    std::wcout << L"Removed vacant flats: " << removed << L"\n";
    sortByUsage(house);
    printReport(house);

    auto byNum = sortedByNumberCopy(house);
    auto found = findFlatByNumber(byNum, 101);
    if (found.has_value()) {
        std::wcout << L"Binary search found flat #" << found->number
                   << L" (year total=" << yearTotal(found->kwh) << L")\n";
    }

    std::wcout << L"\n--- Scenario 2: Invalid flat ---\n";
    Flat badFlat{501, {100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    if (!addFlat(house, badFlat)) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043d\u0435\u043a\u043e\u0440\u0435\u043a\u0442\u043d\u0456 \u0434\u0430\u043d\u0456 \u043a\u0432\u0430\u0440\u0442\u0438\u0440\u0438 #"
                   << badFlat.number << L"\n";
    }

    return 0;
}

bool isValidFlat(const std::vector<Flat>& flats, const Flat& candidate) {
    if (candidate.number < MIN_FLAT_NUMBER || candidate.number > MAX_FLAT_NUMBER) {
        return false;
    }
    bool hasBadKwh = std::any_of(candidate.kwh.begin(), candidate.kwh.end(), [](int v) {
        return v < MIN_KWH || v > MAX_KWH;
    });
    if (hasBadKwh) {
        return false;
    }
    bool isDuplicate = std::any_of(flats.begin(), flats.end(), [&](const Flat& f) {
        return f.number == candidate.number;
    });
    return !isDuplicate;
}

bool addFlat(std::vector<Flat>& flats, const Flat& candidate) {
    if (!isValidFlat(flats, candidate)) {
        return false;
    }
    flats.push_back(candidate);
    return true;
}

long long yearTotal(std::span<const int> monthlyKwh) {
    return std::accumulate(monthlyKwh.begin(), monthlyKwh.end(), 0LL);
}

int removeVacant(std::vector<Flat>& flats) {
    const std::size_t before = flats.size();
    auto newEnd = std::remove_if(flats.begin(), flats.end(), [](const Flat& f) {
        return std::all_of(f.kwh.begin(), f.kwh.end(), [](int v) { return v == 0; });
    });
    flats.erase(newEnd, flats.end());
    return static_cast<int>(before - flats.size());
}

void sortByUsage(std::vector<Flat>& flats) {
    std::sort(flats.begin(), flats.end(), [](const Flat& a, const Flat& b) {
        long long totalA = yearTotal(a.kwh);
        long long totalB = yearTotal(b.kwh);
        if (totalA != totalB) {
            return totalA > totalB;
        }
        return a.number < b.number;
    });
}

std::vector<Flat> sortedByNumberCopy(const std::vector<Flat>& flats) {
    std::vector<Flat> copy = flats;
    std::sort(copy.begin(), copy.end(), [](const Flat& a, const Flat& b) {
        return a.number < b.number;
    });
    return copy;
}

std::optional<Flat> findFlatByNumber(const std::vector<Flat>& sortedByNum, int targetNumber) {
    auto it = std::lower_bound(sortedByNum.begin(), sortedByNum.end(), targetNumber,
                               [](const Flat& f, int val) { return f.number < val; });
    if (it != sortedByNum.end() && it->number == targetNumber) {
        return *it;
    }
    return std::nullopt;
}

std::array<double, MONTHS_COUNT> monthAverages(const std::vector<Flat>& flats) {
    std::array<double, MONTHS_COUNT> avgs{};
    if (flats.empty()) {
        return avgs;
    }
    std::array<long long, MONTHS_COUNT> sums{};
    for (const auto& f : flats) {
        for (std::size_t m = 0; m < MONTHS_COUNT; ++m) {
            sums[m] += f.kwh[m];
        }
    }
    for (std::size_t m = 0; m < MONTHS_COUNT; ++m) {
        avgs[m] = static_cast<double>(sums[m]) / static_cast<double>(flats.size());
    }
    return avgs;
}

int countAbove(const std::vector<Flat>& flats, int monthIndex, int limit) {
    if (monthIndex < 0 || monthIndex >= MONTHS_COUNT) {
        return 0;
    }
    std::size_t idx = static_cast<std::size_t>(monthIndex);
    return static_cast<int>(std::count_if(flats.begin(), flats.end(), [&](const Flat& f) {
        return f.kwh[idx] > limit;
    }));
}

void printReport(const std::vector<Flat>& flats) {
    std::wcout << std::fixed << std::setprecision(2);
    for (const auto& f : flats) {
        std::wcout << L"Flat #" << f.number << L" | yearTotal=" << yearTotal(f.kwh) << L"\n";
    }
    auto avgs = monthAverages(flats);
    std::wcout << L"Month averages: ";
    for (std::size_t m = 0; m < MONTHS_COUNT; ++m) {
        if (m > 0) {
            std::wcout << L", ";
        }
        std::wcout << L"m" << (m + 1) << L"=" << avgs[m];
    }
    std::wcout << L"\nAbove 150 in m1: " << countAbove(flats, 0, 150) << L"\n";
}

void runTests() {
    std::vector<Flat> empty;
    assert(removeVacant(empty) == 0);
    assert(!findFlatByNumber(empty, 101).has_value());
    assert(countAbove(empty, 0, 100) == 0);

    std::vector<Flat> flats;
    Flat f1{101, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
    Flat f2{102, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    Flat f3{205, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
    Flat f4{50,  {300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300}};

    assert(addFlat(flats, f1));
    assert(!addFlat(flats, f1)); // duplicate
    assert(addFlat(flats, f2));
    assert(addFlat(flats, f3));
    assert(addFlat(flats, f4));

    assert(removeVacant(flats) == 1);
    assert(flats.size() == 3);

    sortByUsage(flats);
    assert(flats[0].number == 50);
    assert(flats[1].number == 101);
    assert(flats[2].number == 205);

    auto byNum = sortedByNumberCopy(flats);
    assert(findFlatByNumber(byNum, 101).has_value());
    assert(!findFlatByNumber(byNum, 150).has_value()); // between existing

    assert(countAbove(flats, 0, 150) == 1);
}
