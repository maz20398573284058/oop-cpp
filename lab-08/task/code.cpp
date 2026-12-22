#include <algorithm>
#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

constexpr int INITIAL_RATING = 1000;
constexpr int MIN_RATING = 0;
constexpr int MAX_RATING = 3000;
constexpr int MATCH_DELTA = 20;

struct Leaderboard {
    std::map<std::string, int> byName;
    // Зберігаємо {-rating, nickname}, щоб стандартний порядок set давав рейтинг спадно і нікнейм за абеткою
    std::set<std::pair<int, std::string>> ordered;
};

bool registerPlayer(Leaderboard& lb, const std::string& nickname);
bool reportMatch(Leaderboard& lb, const std::string& winner, const std::string& loser);
std::optional<int> rating(const Leaderboard& lb, const std::string& nickname);
std::vector<std::pair<std::string, int>> top(const Leaderboard& lb, int k);
bool removePlayer(Leaderboard& lb, const std::string& nickname);
void printTop(const Leaderboard& lb, int k);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid leaderboard ---\n";
    Leaderboard lb;
    registerPlayer(lb, "Anna");
    registerPlayer(lb, "Bohdan");
    registerPlayer(lb, "Oleh");

    reportMatch(lb, "Anna", "Oleh");
    reportMatch(lb, "Bohdan", "Oleh");
    printTop(lb, 10);

    std::wcout << L"\nRemove Oleh: " << (removePlayer(lb, "Oleh") ? L"true" : L"false") << L"\n";
    printTop(lb, 10);

    std::wcout << L"\n--- Scenario 2: Invalid operations ---\n";
    if (!registerPlayer(lb, "")) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043f\u043e\u0440\u043e\u0436\u043d\u0456\u0439 \u043d\u0456\u043a\u043d\u0435\u0439\u043c.\n";
    }
    if (!reportMatch(lb, "Anna", "Unknown")) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u0433\u0440\u0430\u0432\u0446\u044f \u043d\u0435 \u0437\u043d\u0430\u0439\u0434\u0435\u043d\u043e.\n";
    }

    return 0;
}

bool registerPlayer(Leaderboard& lb, const std::string& nickname) {
    if (nickname.empty()) {
        return false;
    }
    if (lb.byName.find(nickname) != lb.byName.end()) {
        return false;
    }
    lb.byName[nickname] = INITIAL_RATING;
    lb.ordered.insert({-INITIAL_RATING, nickname});
    return true;
}

bool reportMatch(Leaderboard& lb, const std::string& winner, const std::string& loser) {
    if (winner == loser) {
        return false;
    }
    auto itW = lb.byName.find(winner);
    auto itL = lb.byName.find(loser);
    if (itW == lb.byName.end() || itL == lb.byName.end()) {
        return false;
    }

    lb.ordered.erase({-itW->second, itW->first});
    lb.ordered.erase({-itL->second, itL->first});

    int nextWinner = std::min(MAX_RATING, itW->second + MATCH_DELTA);
    int nextLoser = std::max(MIN_RATING, itL->second - MATCH_DELTA);

    itW->second = nextWinner;
    itL->second = nextLoser;

    lb.ordered.insert({-nextWinner, itW->first});
    lb.ordered.insert({-nextLoser, itL->first});
    return true;
}

std::optional<int> rating(const Leaderboard& lb, const std::string& nickname) {
    auto it = lb.byName.find(nickname);
    if (it == lb.byName.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<std::pair<std::string, int>> top(const Leaderboard& lb, int k) {
    std::vector<std::pair<std::string, int>> result;
    if (k <= 0 || lb.ordered.empty()) {
        return result;
    }
    int count = 0;
    for (const auto& entry : lb.ordered) {
        result.push_back({entry.second, -entry.first});
        ++count;
        if (count >= k) {
            break;
        }
    }
    return result;
}

bool removePlayer(Leaderboard& lb, const std::string& nickname) {
    auto it = lb.byName.find(nickname);
    if (it == lb.byName.end()) {
        return false;
    }
    lb.ordered.erase({-it->second, it->first});
    lb.byName.erase(it);
    return true;
}

void printTop(const Leaderboard& lb, int k) {
    auto list = top(lb, k);
    std::wcout << L"Top-" << k << L" (total=" << lb.byName.size() << L"):\n";
    for (std::size_t i = 0; i < list.size(); ++i) {
        std::wstring wname(list[i].first.begin(), list[i].first.end());
        std::wcout << L"  " << (i + 1) << L". " << wname << L" — " << list[i].second << L"\n";
    }
}

void runTests() {
    Leaderboard emptyLb;
    assert(!rating(emptyLb, "Nobody").has_value());
    assert(top(emptyLb, 5).empty());
    assert(!removePlayer(emptyLb, "Nobody"));

    Leaderboard lb;
    // R1
    assert(!registerPlayer(lb, ""));
    assert(registerPlayer(lb, "Anna"));
    assert(!registerPlayer(lb, "Anna"));
    assert(registerPlayer(lb, "Bohdan"));
    assert(registerPlayer(lb, "Oleh"));
    assert(lb.byName.size() == 3 && lb.ordered.size() == 3);

    // R2
    assert(!reportMatch(lb, "Anna", "Anna"));
    assert(!reportMatch(lb, "Anna", "Ghost"));
    assert(reportMatch(lb, "Anna", "Oleh"));
    assert(reportMatch(lb, "Bohdan", "Oleh"));
    assert(lb.byName.size() == lb.ordered.size());

    // R3
    auto rAnna = rating(lb, "Anna");
    auto rOleh = rating(lb, "Oleh");
    assert(rAnna.has_value() && *rAnna == 1020);
    assert(rOleh.has_value() && *rOleh == 960);
    assert(!rating(lb, "Ghost").has_value());

    // R4: tie-breaking and k > size
    auto tAll = top(lb, 10);
    assert(tAll.size() == 3);
    assert(tAll[0].first == "Anna" && tAll[0].second == 1020);
    assert(tAll[1].first == "Bohdan" && tAll[1].second == 1020);
    assert(tAll[2].first == "Oleh" && tAll[2].second == 960);

    // R5
    assert(removePlayer(lb, "Oleh"));
    assert(!removePlayer(lb, "Oleh"));
    assert(lb.byName.size() == 2 && lb.ordered.size() == 2);
}
