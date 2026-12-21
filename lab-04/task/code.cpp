#include <algorithm>
#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <vector>

enum class Species { Cat, Dog, Other };
enum class VisitType { Checkup, Vaccine, Surgery };

constexpr int MAX_VISITS_PER_DAY = 8;
constexpr int DISCOUNT_START_VISIT = 3;
constexpr long long DISCOUNT_PERCENT = 10;
constexpr long long PRICE_CHECKUP_KOP = 50000;
constexpr long long PRICE_VACCINE_KOP = 35000;
constexpr long long PRICE_SURGERY_KOP = 250000;

struct Date {
    int year = 2026;
    int month = 1;
    int day = 1;

    bool operator==(const Date& other) const {
        return year == other.year && month == other.month && day == other.day;
    }
    bool operator<(const Date& other) const {
        if (year != other.year) return year < other.year;
        if (month != other.month) return month < other.month;
        return day < other.day;
    }
};

struct Owner {
    int id = 0;
    std::wstring name;
    std::wstring phone;
};

struct Pet {
    int id = 0;
    std::wstring name;
    Species species = Species::Cat;
    int ownerId = 0;
};

struct Visit {
    int petId = 0;
    Date date{};
    VisitType type = VisitType::Checkup;
};

struct SpeciesRevenue {
    Species species = Species::Cat;
    long long revenueKop = 0;
};

struct OwnerSpending {
    int ownerId = 0;
    std::wstring name;
    long long totalKop = 0;
};

bool isLeapYear(int year);
bool isValidDate(const Date& date);
std::optional<Owner> findOwnerById(const std::vector<Owner>& owners, int ownerId);
std::optional<Pet> findPetById(const std::vector<Pet>& pets, int petId);
bool canScheduleVisit(const std::vector<Pet>& pets, const std::vector<Visit>& visits, const Visit& candidate);
long long calcBasePriceKop(VisitType type);
int countVisitsInYear(const std::vector<Visit>& visits, int petId, int year, size_t upToIndex);
long long calcVisitPriceKop(const std::vector<Visit>& visits, size_t visitIndex);
std::vector<SpeciesRevenue> calcRevenueBySpecies(const std::vector<Pet>& pets, const std::vector<Visit>& visits);
std::vector<OwnerSpending> calcOwnerRanking(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
);
std::vector<std::wstring> checkIntegrity(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
);
std::wstring toText(Species species);
std::wstring toText(VisitType type);
void printReport(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::vector<Owner> owners = {
        {1, L"\u0411\u043e\u0433\u0434\u0430\u043d", L"+380501112233"},
        {2, L"\u0410\u043d\u043d\u0430", L"+380671112244"}
    };
    std::vector<Pet> pets = {
        {10, L"\u041c\u0443\u0440\u0447\u0438\u043a", Species::Cat, 1},
        {20, L"\u0420\u0435\u043a\u0441", Species::Dog, 2}
    };
    std::vector<Visit> visits = {
        {10, Date{2026, 1, 10}, VisitType::Checkup},
        {10, Date{2026, 2, 15}, VisitType::Vaccine},
        {10, Date{2026, 3, 20}, VisitType::Surgery},
        {20, Date{2026, 3, 21}, VisitType::Checkup}
    };

    std::wcout << L"--- Scenario 1: Valid clinic data ---\n";
    printReport(owners, pets, visits);

    std::wcout << L"\n--- Scenario 2: Broken integrity check ---\n";
    std::vector<Pet> badPets = pets;
    badPets.push_back(Pet{30, L"\u0425\u043c\u0430\u0440\u0430", Species::Other, 999});
    auto issues = checkIntegrity(owners, badPets, visits);
    for (const auto& issue : issues) {
        std::wcout << L"Issue: " << issue << L"\n";
    }

    return 0;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

bool isValidDate(const Date& date) {
    if (date.year < 1900 || date.month < 1 || date.month > 12 || date.day < 1) {
        return false;
    }
    int daysInMonth = 31;
    if (date.month == 4 || date.month == 6 || date.month == 9 || date.month == 11) {
        daysInMonth = 30;
    } else if (date.month == 2) {
        daysInMonth = isLeapYear(date.year) ? 29 : 28;
    }
    return date.day <= daysInMonth;
}

std::optional<Owner> findOwnerById(const std::vector<Owner>& owners, int ownerId) {
    for (const auto& o : owners) {
        if (o.id == ownerId) {
            return o;
        }
    }
    return std::nullopt;
}

std::optional<Pet> findPetById(const std::vector<Pet>& pets, int petId) {
    for (const auto& p : pets) {
        if (p.id == petId) {
            return p;
        }
    }
    return std::nullopt;
}

bool canScheduleVisit(const std::vector<Pet>& pets, const std::vector<Visit>& visits, const Visit& candidate) {
    if (!isValidDate(candidate.date)) {
        return false;
    }
    if (!findPetById(pets, candidate.petId).has_value()) {
        return false;
    }
    int visitsOnDate = 0;
    for (const auto& v : visits) {
        if (v.date == candidate.date) {
            ++visitsOnDate;
            if (v.petId == candidate.petId) {
                return false;
            }
        }
    }
    return visitsOnDate < MAX_VISITS_PER_DAY;
}

long long calcBasePriceKop(VisitType type) {
    switch (type) {
        case VisitType::Checkup: return PRICE_CHECKUP_KOP;
        case VisitType::Vaccine: return PRICE_VACCINE_KOP;
        case VisitType::Surgery: return PRICE_SURGERY_KOP;
    }
    return 0;
}

int countVisitsInYear(const std::vector<Visit>& visits, int petId, int year, size_t upToIndex) {
    int count = 0;
    for (size_t i = 0; i <= upToIndex; ++i) {
        if (visits[i].petId == petId && visits[i].date.year == year) {
            ++count;
        }
    }
    return count;
}

long long calcVisitPriceKop(const std::vector<Visit>& visits, size_t visitIndex) {
    const Visit& v = visits[visitIndex];
    long long base = calcBasePriceKop(v.type);
    int numberInYear = countVisitsInYear(visits, v.petId, v.date.year, visitIndex);
    if (numberInYear >= DISCOUNT_START_VISIT) {
        return base - (base * DISCOUNT_PERCENT) / 100;
    }
    return base;
}

std::vector<SpeciesRevenue> calcRevenueBySpecies(const std::vector<Pet>& pets, const std::vector<Visit>& visits) {
    long long catRev = 0;
    long long dogRev = 0;
    long long otherRev = 0;

    for (size_t i = 0; i < visits.size(); ++i) {
        auto petOpt = findPetById(pets, visits[i].petId);
        if (!petOpt.has_value()) {
            continue;
        }
        long long price = calcVisitPriceKop(visits, i);
        switch (petOpt->species) {
            case Species::Cat: catRev += price; break;
            case Species::Dog: dogRev += price; break;
            case Species::Other: otherRev += price; break;
        }
    }

    return {
        {Species::Cat, catRev},
        {Species::Dog, dogRev},
        {Species::Other, otherRev}
    };
}

std::vector<OwnerSpending> calcOwnerRanking(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
) {
    std::vector<OwnerSpending> ranking;
    ranking.reserve(owners.size());
    for (const auto& o : owners) {
        long long sum = 0;
        for (size_t i = 0; i < visits.size(); ++i) {
            auto petOpt = findPetById(pets, visits[i].petId);
            if (petOpt.has_value() && petOpt->ownerId == o.id) {
                sum += calcVisitPriceKop(visits, i);
            }
        }
        ranking.push_back({o.id, o.name, sum});
    }

    std::sort(ranking.begin(), ranking.end(), [](const OwnerSpending& a, const OwnerSpending& b) {
        if (a.totalKop != b.totalKop) {
            return a.totalKop > b.totalKop;
        }
        return a.name < b.name;
    });
    return ranking;
}

std::vector<std::wstring> checkIntegrity(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
) {
    std::vector<std::wstring> issues;

    std::set<int> ownerIds;
    for (const auto& o : owners) {
        if (!ownerIds.insert(o.id).second) {
            issues.push_back(L"Duplicate owner id: " + std::to_wstring(o.id));
        }
    }

    std::set<int> petIds;
    for (const auto& p : pets) {
        if (!petIds.insert(p.id).second) {
            issues.push_back(L"Duplicate pet id: " + std::to_wstring(p.id));
        }
        if (ownerIds.find(p.ownerId) == ownerIds.end()) {
            issues.push_back(L"Pet references missing ownerId: " + std::to_wstring(p.ownerId));
        }
    }

    std::vector<std::pair<Date, int>> dateCounts;
    for (const auto& v : visits) {
        if (!isValidDate(v.date)) {
            issues.push_back(L"Invalid visit date");
        }
        if (petIds.find(v.petId) == petIds.end()) {
            issues.push_back(L"Visit references missing petId: " + std::to_wstring(v.petId));
        }
        bool found = false;
        for (auto& dc : dateCounts) {
            if (dc.first == v.date) {
                ++dc.second;
                found = true;
                break;
            }
        }
        if (!found) {
            dateCounts.push_back({v.date, 1});
        }
    }

    for (const auto& dc : dateCounts) {
        if (dc.second > MAX_VISITS_PER_DAY) {
            issues.push_back(L"Too many visits on date: " + std::to_wstring(dc.second));
        }
    }

    return issues;
}

std::wstring toText(Species species) {
    switch (species) {
        case Species::Cat: return L"Cat";
        case Species::Dog: return L"Dog";
        case Species::Other: return L"Other";
    }
    return L"";
}

std::wstring toText(VisitType type) {
    switch (type) {
        case VisitType::Checkup: return L"Checkup";
        case VisitType::Vaccine: return L"Vaccine";
        case VisitType::Surgery: return L"Surgery";
    }
    return L"";
}

void printReport(
    const std::vector<Owner>& owners,
    const std::vector<Pet>& pets,
    const std::vector<Visit>& visits
) {
    auto issues = checkIntegrity(owners, pets, visits);
    std::wcout << L"Integrity issues: " << issues.size() << L"\n";

    std::wcout << L"Revenue by species:\n";
    for (const auto& sr : calcRevenueBySpecies(pets, visits)) {
        std::wcout << L"  " << toText(sr.species) << L": " << sr.revenueKop << L" kop.\n";
    }

    std::wcout << L"Owner ranking:\n";
    for (const auto& os : calcOwnerRanking(owners, pets, visits)) {
        std::wcout << L"  " << os.name << L" (id=" << os.ownerId << L"): " << os.totalKop << L" kop.\n";
    }
}

void runTests() {
    // Date validation
    assert(isValidDate(Date{2026, 2, 28}));
    assert(!isValidDate(Date{2026, 2, 29}));
    assert(isValidDate(Date{2024, 2, 29}));

    std::vector<Owner> owners = {
        {1, L"\u0411\u043e\u0433\u0434\u0430\u043d", L"111"},
        {2, L"\u0410\u043d\u043d\u0430", L"222"}
    };
    std::vector<Pet> pets = {
        {10, L"\u041c\u0443\u0440\u0447\u0438\u043a", Species::Cat, 1},
        {20, L"\u0420\u0435\u043a\u0441", Species::Dog, 2}
    };

    // Optional lookup
    assert(!findOwnerById(owners, 999).has_value());
    assert(findPetById(pets, 10).has_value());

    // Scheduling rules (R2)
    std::vector<Visit> visits = {
        {10, Date{2026, 1, 10}, VisitType::Checkup},
        {10, Date{2026, 2, 15}, VisitType::Vaccine},
        {10, Date{2026, 3, 20}, VisitType::Surgery}
    };
    assert(!canScheduleVisit(pets, visits, Visit{999, Date{2026, 4, 1}, VisitType::Checkup}));
    assert(!canScheduleVisit(pets, visits, Visit{10, Date{2026, 1, 10}, VisitType::Vaccine}));

    // Daily limit 8
    std::vector<Pet> manyPets;
    std::vector<Visit> fullDay;
    for (int i = 1; i <= 9; ++i) {
        manyPets.push_back(Pet{i, L"P", Species::Cat, 1});
        if (i <= 8) {
            fullDay.push_back(Visit{i, Date{2026, 5, 1}, VisitType::Checkup});
        }
    }
    assert(!canScheduleVisit(manyPets, fullDay, Visit{9, Date{2026, 5, 1}, VisitType::Checkup}));

    // Pricing with 10% discount from 3rd visit (R3)
    assert(calcVisitPriceKop(visits, 0) == 50000);
    assert(calcVisitPriceKop(visits, 1) == 35000);
    assert(calcVisitPriceKop(visits, 2) == 225000);

    // Revenue by species & tie-break ranking (R4)
    visits.push_back(Visit{20, Date{2026, 3, 21}, VisitType::Checkup});
    auto rev = calcRevenueBySpecies(pets, visits);
    assert(rev[0].revenueKop == 310000);
    assert(rev[1].revenueKop == 50000);

    std::vector<Visit> tieVisits = {
        {10, Date{2026, 1, 1}, VisitType::Checkup},
        {20, Date{2026, 1, 2}, VisitType::Checkup}
    };
    auto tieRank = calcOwnerRanking(owners, pets, tieVisits);
    assert(tieRank[0].ownerId == 2); // Анна before Богдан

    // Integrity checks (R5)
    assert(checkIntegrity(owners, pets, visits).empty());
    assert(!checkIntegrity({{1, L"A", L"1"}, {1, L"B", L"2"}}, pets, visits).empty());
    assert(!checkIntegrity(owners, {{10, L"C", Species::Cat, 999}}, {}).empty());
    assert(!checkIntegrity(owners, pets, {{999, Date{2026, 1, 1}, VisitType::Checkup}}).empty());

    fullDay.push_back(Visit{9, Date{2026, 5, 1}, VisitType::Checkup});
    assert(!checkIntegrity(owners, manyPets, fullDay).empty());
}
