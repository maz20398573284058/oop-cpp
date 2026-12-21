#include <cassert>
#include <cstddef>
#include <fcntl.h>
#include <io.h>
#include <iostream>

constexpr int MIN_CO2 = 350;
constexpr int MAX_CO2 = 5000;
constexpr int STALE_THRESHOLD = 1000;
constexpr int FRESH_LIMIT = 800;
constexpr int ROUND_STEP = 10;

struct FreshSpan {
    const int* start = nullptr;
    const int* finish = nullptr;
};

bool isValidSeries(const int* begin, const int* end);
const int* findFirstStale(const int* begin, const int* end);
const int* findMax(const int* begin, const int* end);
FreshSpan longestFresh(const int* begin, const int* end);
int roundTen(int* begin, int* end);
void printReport(const int* begin, const int* end);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid series ---\n";
    int validSeries[] = {420, 650, 795, 1050, 1050, 505};
    const int validCount = static_cast<int>(sizeof(validSeries) / sizeof(validSeries[0]));
    printReport(validSeries, validSeries + validCount);

    int changed = roundTen(validSeries, validSeries + validCount);
    std::wcout << L"Rounded values count: " << changed << L"\n";
    std::wcout << L"After roundTen: ";
    for (const int* p = validSeries; p != validSeries + validCount; ++p) {
        if (p != validSeries) {
            std::wcout << L", ";
        }
        std::wcout << *p;
    }
    std::wcout << L"\n\n";

    std::wcout << L"--- Scenario 2: Invalid series ---\n";
    int invalidSeries[] = {400, 300, 900};
    const int invalidCount = static_cast<int>(sizeof(invalidSeries) / sizeof(invalidSeries[0]));
    printReport(invalidSeries, invalidSeries + invalidCount);
    printReport(nullptr, invalidSeries + invalidCount);

    return 0;
}

bool isValidSeries(const int* begin, const int* end) {
    if (begin == nullptr || end == nullptr) {
        return false;
    }
    if (begin > end) {
        return false;
    }
    for (const int* p = begin; p != end; ++p) {
        if (*p < MIN_CO2 || *p > MAX_CO2) {
            return false;
        }
    }
    return true;
}

const int* findFirstStale(const int* begin, const int* end) {
    if (begin == nullptr || end == nullptr || begin > end) {
        return end;
    }
    for (const int* p = begin; p != end; ++p) {
        if (*p > STALE_THRESHOLD) {
            return p;
        }
    }
    return end;
}

const int* findMax(const int* begin, const int* end) {
    if (begin == nullptr || end == nullptr || begin >= end) {
        return nullptr;
    }
    const int* best = begin;
    for (const int* p = begin + 1; p != end; ++p) {
        if (*p > *best) {
            best = p;
        }
    }
    return best;
}

FreshSpan longestFresh(const int* begin, const int* end) {
    FreshSpan best{begin, begin};
    if (begin == nullptr || end == nullptr || begin >= end) {
        return best;
    }

    const int* curStart = nullptr;
    std::ptrdiff_t bestLen = 0;

    for (const int* p = begin; p != end; ++p) {
        if (*p <= FRESH_LIMIT) {
            if (curStart == nullptr) {
                curStart = p;
            }
            std::ptrdiff_t curLen = (p + 1) - curStart;
            if (curLen > bestLen) {
                bestLen = curLen;
                best.start = curStart;
                best.finish = p + 1;
            }
        } else {
            curStart = nullptr;
        }
    }
    return best;
}

int roundTen(int* begin, int* end) {
    if (begin == nullptr || end == nullptr || begin >= end) {
        return 0;
    }
    int changed = 0;
    for (int* p = begin; p != end; ++p) {
        int original = *p;
        int rounded = ((original + (ROUND_STEP / 2)) / ROUND_STEP) * ROUND_STEP;
        if (rounded != original) {
            *p = rounded;
            ++changed;
        }
    }
    return changed;
}

void printReport(const int* begin, const int* end) {
    if (!isValidSeries(begin, end)) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043d\u0435\u043a\u043e\u0440\u0435\u043a\u0442\u043d\u0438\u0439 \u0434\u0456\u0430\u043f\u0430\u0437\u043e\u043d CO2.\n";
        return;
    }

    const int* stale = findFirstStale(begin, end);
    const int* maxPtr = findMax(begin, end);
    FreshSpan fresh = longestFresh(begin, end);

    std::wcout << L"\u041c\u043e\u043c\u0435\u043d\u0442 \u043f\u0440\u043e\u0432\u0456\u0442\u0440\u044e\u0432\u0430\u043d\u043d\u044f: ";
    if (stale == end) {
        std::wcout << L"\u043d\u0435\u043c\u0430\u0454\n";
    } else {
        std::wcout << L"\u0456\u043d\u0434\u0435\u043a\u0441 " << (stale - begin) << L" (" << *stale << L" ppm)\n";
    }

    std::wcout << L"\u041c\u0430\u043a\u0441\u0438\u043c\u0443\u043c: ";
    if (maxPtr == nullptr) {
        std::wcout << L"\u043d\u0435\u043c\u0430\u0454\n";
    } else {
        std::wcout << *maxPtr << L" ppm (\u0456\u043d\u0434\u0435\u043a\u0441 " << (maxPtr - begin) << L")\n";
    }

    std::wcout << L"\u0412\u0456\u0434\u0440\u0456\u0437\u043e\u043a \u0441\u0432\u0456\u0436\u043e\u0433\u043e \u043f\u043e\u0432\u0456\u0442\u0440\u044f: ["
               << (fresh.start - begin) << L", " << (fresh.finish - begin) << L")\n";
}

void runTests() {
    int sample[] = {400, 1000, 1001, 1200, 1200, 700};
    const int* a = sample;
    const int* end = sample + 6;

    // R1
    assert(!isValidSeries(nullptr, end));
    assert(!isValidSeries(a + 2, a + 1));
    assert(isValidSeries(a, a));
    assert(isValidSeries(a, end));

    int bounds[] = {350, 5000};
    assert(isValidSeries(bounds, bounds + 2));
    int outLow[] = {349, 500};
    assert(!isValidSeries(outLow, outLow + 2));
    int outHigh[] = {500, 5001};
    assert(!isValidSeries(outHigh, outHigh + 2));

    // R2
    assert(findFirstStale(a, a) == a);
    assert(findFirstStale(a, end) == a + 2);
    int freshOnly[] = {400, 800};
    assert(findFirstStale(freshOnly, freshOnly + 2) == freshOnly + 2);

    assert(findMax(a, a) == nullptr);
    assert(findMax(a, end) == a + 3);

    // R3
    FreshSpan emptySpan = longestFresh(a, a);
    assert(emptySpan.start == a && emptySpan.finish == a);

    int tieFresh[] = {800, 800, 900, 800, 800};
    FreshSpan tieSpan = longestFresh(tieFresh, tieFresh + 5);
    assert(tieSpan.start == tieFresh && tieSpan.finish == tieFresh + 2);

    int single[] = {700};
    FreshSpan singleSpan = longestFresh(single, single + 1);
    assert(singleSpan.start == single && singleSpan.finish == single + 1);

    // R4
    int toRound[] = {420, 505, 795};
    assert(roundTen(toRound, toRound + 3) == 2);
    assert(*(toRound + 0) == 420);
    assert(*(toRound + 1) == 510);
    assert(*(toRound + 2) == 800);
}
