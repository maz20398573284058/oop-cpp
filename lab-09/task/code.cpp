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
#include <stdexcept>
#include <vector>

constexpr int MIN_FLAT_NUMBER = 1;
constexpr int MAX_FLAT_NUMBER = 500;
constexpr int MONTHS_COUNT = 12;
constexpr int MIN_KWH = 0;
constexpr int MAX_KWH = 5000;

class Flat {
public:
    Flat(int number, const std::array<int, MONTHS_COUNT>& monthlyKwh);

    int getNumber() const;
    int getMonthKwh(int monthIndex) const;
    long long yearTotal() const;
    bool isVacant() const;
    bool adjustMonthKwh(int monthIndex, int newValue);

private:
    int number_;
    std::array<int, MONTHS_COUNT> kwh_;
};

class Building {
public:
    bool add(const Flat& flat);
    int removeVacant();
    std::optional<Flat> findFlat(int flatNumber) const;
    bool adjustFlatMonth(int flatNumber, int monthIndex, int newValue);
    std::vector<Flat> sortedByUsage() const;
    std::array<double, MONTHS_COUNT> monthAverages() const;
    int countAbove(int monthIndex, int limit) const;
    std::size_t size() const;
    bool invariantHolds() const;

private:
    std::vector<Flat> flats_;
};

void printReport(const Building& building);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid building ---\n";
    Building building;
    building.add(Flat(101, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}));
    building.add(Flat(102, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}));
    building.add(Flat(205, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}));
    building.add(Flat(50,  {300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300}));

    int removed = building.removeVacant();
    std::wcout << L"Removed vacant flats: " << removed << L"\n";

    building.adjustFlatMonth(101, 0, 250);
    printReport(building);

    std::wcout << L"\n--- Scenario 2: Invalid flat constructor ---\n";
    try {
        Flat bad(501, {100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
        building.add(bad);
    } catch (const std::invalid_argument& ex) {
        std::wstring msg(ex.what(), ex.what() + std::char_traits<char>::length(ex.what()));
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: " << msg << L"\n";
    }

    return 0;
}

Flat::Flat(int number, const std::array<int, MONTHS_COUNT>& monthlyKwh)
    : number_(number), kwh_(monthlyKwh) {
    if (number_ < MIN_FLAT_NUMBER || number_ > MAX_FLAT_NUMBER) {
        throw std::invalid_argument("Flat number must be in [1, 500]");
    }
    bool badKwh = std::any_of(kwh_.begin(), kwh_.end(), [](int v) {
        return v < MIN_KWH || v > MAX_KWH;
    });
    if (badKwh) {
        throw std::invalid_argument("Monthly kWh must be in [0, 5000]");
    }
}

int Flat::getNumber() const {
    return number_;
}

int Flat::getMonthKwh(int monthIndex) const {
    if (monthIndex < 0 || monthIndex >= MONTHS_COUNT) {
        throw std::out_of_range("Month index must be in [0, 11]");
    }
    return kwh_[static_cast<std::size_t>(monthIndex)];
}

long long Flat::yearTotal() const {
    return std::accumulate(kwh_.begin(), kwh_.end(), 0LL);
}

bool Flat::isVacant() const {
    return std::all_of(kwh_.begin(), kwh_.end(), [](int v) { return v == 0; });
}

bool Flat::adjustMonthKwh(int monthIndex, int newValue) {
    if (monthIndex < 0 || monthIndex >= MONTHS_COUNT) {
        return false;
    }
    if (newValue < MIN_KWH || newValue > MAX_KWH) {
        return false;
    }
    kwh_[static_cast<std::size_t>(monthIndex)] = newValue;
    return true;
}

bool Building::add(const Flat& flat) {
    auto it = std::lower_bound(flats_.begin(), flats_.end(), flat.getNumber(),
                               [](const Flat& f, int num) { return f.getNumber() < num; });
    if (it != flats_.end() && it->getNumber() == flat.getNumber()) {
        return false;
    }
    flats_.insert(it, flat);
    return true;
}

int Building::removeVacant() {
    const std::size_t before = flats_.size();
    auto newEnd = std::remove_if(flats_.begin(), flats_.end(), [](const Flat& f) {
        return f.isVacant();
    });
    flats_.erase(newEnd, flats_.end());
    return static_cast<int>(before - flats_.size());
}

std::optional<Flat> Building::findFlat(int flatNumber) const {
    auto it = std::lower_bound(flats_.begin(), flats_.end(), flatNumber,
                               [](const Flat& f, int num) { return f.getNumber() < num; });
    if (it != flats_.end() && it->getNumber() == flatNumber) {
        return *it;
    }
    return std::nullopt;
}

bool Building::adjustFlatMonth(int flatNumber, int monthIndex, int newValue) {
    auto it = std::lower_bound(flats_.begin(), flats_.end(), flatNumber,
                               [](const Flat& f, int num) { return f.getNumber() < num; });
    if (it == flats_.end() || it->getNumber() != flatNumber) {
        return false;
    }
    return it->adjustMonthKwh(monthIndex, newValue);
}

std::vector<Flat> Building::sortedByUsage() const {
    std::vector<Flat> copy = flats_;
    std::sort(copy.begin(), copy.end(), [](const Flat& a, const Flat& b) {
        long long totalA = a.yearTotal();
        long long totalB = b.yearTotal();
        if (totalA != totalB) {
            return totalA > totalB;
        }
        return a.getNumber() < b.getNumber();
    });
    return copy;
}

std::array<double, MONTHS_COUNT> Building::monthAverages() const {
    std::array<double, MONTHS_COUNT> avgs{};
    if (flats_.empty()) {
        return avgs;
    }
    std::array<long long, MONTHS_COUNT> sums{};
    for (const auto& f : flats_) {
        for (int m = 0; m < MONTHS_COUNT; ++m) {
            sums[static_cast<std::size_t>(m)] += f.getMonthKwh(m);
        }
    }
    for (int m = 0; m < MONTHS_COUNT; ++m) {
        avgs[static_cast<std::size_t>(m)] =
            static_cast<double>(sums[static_cast<std::size_t>(m)]) / static_cast<double>(flats_.size());
    }
    return avgs;
}

int Building::countAbove(int monthIndex, int limit) const {
    if (monthIndex < 0 || monthIndex >= MONTHS_COUNT) {
        return 0;
    }
    return static_cast<int>(std::count_if(flats_.begin(), flats_.end(), [&](const Flat& f) {
        return f.getMonthKwh(monthIndex) > limit;
    }));
}

std::size_t Building::size() const {
    return flats_.size();
}

bool Building::invariantHolds() const {
    for (std::size_t i = 1; i < flats_.size(); ++i) {
        if (flats_[i - 1].getNumber() >= flats_[i].getNumber()) {
            return false;
        }
    }
    return true;
}

void printReport(const Building& building) {
    std::wcout << std::fixed << std::setprecision(2);
    std::wcout << L"Flats count: " << building.size()
               << L" | Invariant OK: " << (building.invariantHolds() ? L"true" : L"false") << L"\n";

    auto sorted = building.sortedByUsage();
    for (const auto& f : sorted) {
        std::wcout << L"Flat #" << f.getNumber() << L" | yearTotal=" << f.yearTotal() << L"\n";
    }
    std::wcout << L"Above 150 in m1: " << building.countAbove(0, 150) << L"\n";
}

void runTests() {
    // Constructor boundary & exception tests (R1)
    bool threwLowNum = false;
    try { Flat(0, {}); } catch (const std::invalid_argument&) { threwLowNum = true; }
    assert(threwLowNum);

    bool threwHighNum = false;
    try { Flat(501, {}); } catch (const std::invalid_argument&) { threwHighNum = true; }
    assert(threwHighNum);

    bool threwBadKwh = false;
    try { Flat(1, {5001, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}); } catch (const std::invalid_argument&) { threwBadKwh = true; }
    assert(threwBadKwh);

    // Characterization tests on empty Building (R5)
    Building empty;
    assert(empty.invariantHolds());
    assert(empty.removeVacant() == 0);
    assert(!empty.findFlat(101).has_value());
    assert(empty.countAbove(0, 100) == 0);

    // Building operations & invariant checks (R2–R5)
    Building b;
    assert(b.add(Flat(101, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100})));
    assert(b.invariantHolds());
    assert(!b.add(Flat(101, {50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50}))); // duplicate
    assert(b.invariantHolds());
    assert(b.add(Flat(102, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0})));
    assert(b.add(Flat(205, {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100})));
    assert(b.add(Flat(50,  {300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300, 300})));
    assert(b.invariantHolds());

    assert(b.removeVacant() == 1);
    assert(b.invariantHolds());
    assert(b.size() == 3);

    auto byUsage = b.sortedByUsage();
    assert(byUsage[0].getNumber() == 50);
    assert(byUsage[1].getNumber() == 101);
    assert(byUsage[2].getNumber() == 205);

    assert(b.findFlat(101).has_value());
    assert(!b.findFlat(150).has_value());

    // New operation tests (R4)
    assert(!b.adjustFlatMonth(999, 0, 100));
    assert(!b.adjustFlatMonth(101, 0, 5001));
    assert(b.adjustFlatMonth(101, 0, 250));
    assert(b.invariantHolds());
    assert(b.findFlat(101)->getMonthKwh(0) == 250);
    assert(b.countAbove(0, 150) == 2);
}
