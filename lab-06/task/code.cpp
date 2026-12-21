#include <array>
#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

constexpr int MIN_CAPACITY = 1;
constexpr int MAX_CAPACITY = 30;
constexpr int MAX_WORKOUTS = 1000;
constexpr int DAYS_IN_WEEK = 7;
constexpr int MIN_DAY = 1;
constexpr int MAX_DAY = 7;
constexpr int MIN_MINUTES = 0;
constexpr int MAX_MINUTES = 300;

enum class WorkoutType { Run, Bike, Swim, Gym };

struct Workout {
    int day = 1;
    int minutes = 0;
    WorkoutType type = WorkoutType::Run;
};

struct WorkoutLog {
    std::unique_ptr<Workout[]> data;
    int size = 0;
    int capacity = 0;
    int reallocCount = 0;
};

bool initWorkoutLog(WorkoutLog& log, int initialCapacity);
bool pushWorkout(WorkoutLog& log, const Workout& item);
bool pushWorkout(WorkoutLog& log, Workout&& item);
Workout* at(WorkoutLog& log, int index);
const Workout* at(const WorkoutLog& log, int index);
int removeEmpty(WorkoutLog& log);
std::array<int, DAYS_IN_WEEK> minutesByDay(const WorkoutLog& log);
std::optional<Workout> longest(const WorkoutLog& log);
std::wstring toText(WorkoutType type);
void printReport(const WorkoutLog& log);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid workouts ---\n";
    WorkoutLog log;
    if (initWorkoutLog(log, 2)) {
        pushWorkout(log, Workout{1, 45, WorkoutType::Run});
        pushWorkout(log, Workout{1, 0, WorkoutType::Gym});
        pushWorkout(log, Workout{3, 90, WorkoutType::Bike});
        pushWorkout(log, Workout{5, 60, WorkoutType::Swim});

        printReport(log);
        int removed = removeEmpty(log);
        std::wcout << L"Removed empty workouts: " << removed << L"\n";
        printReport(log);
    }

    std::wcout << L"\n--- Scenario 2: Invalid capacity ---\n";
    WorkoutLog badLog;
    if (!initWorkoutLog(badLog, 0)) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043d\u0435\u043a\u043e\u0440\u0435\u043a\u0442\u043d\u0430 \u043f\u043e\u0447\u0430\u0442\u043a\u043e\u0432\u0430 \u043c\u0456\u0441\u0442\u043a\u0456\u0441\u0442\u044c.\n";
    }

    return 0;
}

bool isValidWorkout(const Workout& w) {
    return w.day >= MIN_DAY && w.day <= MAX_DAY &&
           w.minutes >= MIN_MINUTES && w.minutes <= MAX_MINUTES;
}

bool initWorkoutLog(WorkoutLog& log, int initialCapacity) {
    if (initialCapacity < MIN_CAPACITY || initialCapacity > MAX_CAPACITY) {
        return false;
    }
    log.data = std::make_unique<Workout[]>(static_cast<std::size_t>(initialCapacity));
    log.size = 0;
    log.capacity = initialCapacity;
    log.reallocCount = 0;
    return true;
}

bool ensureCapacityForPush(WorkoutLog& log) {
    if (log.data == nullptr || log.capacity <= 0) {
        return false;
    }
    if (log.size < log.capacity) {
        return true;
    }
    if (log.capacity >= MAX_WORKOUTS) {
        return false;
    }
    int nextCapacity = log.capacity * 2;
    if (nextCapacity > MAX_WORKOUTS) {
        nextCapacity = MAX_WORKOUTS;
    }
    auto grown = std::make_unique<Workout[]>(static_cast<std::size_t>(nextCapacity));
    for (int i = 0; i < log.size; ++i) {
        grown[i] = std::move(log.data[i]);
    }
    log.data = std::move(grown);
    log.capacity = nextCapacity;
    ++log.reallocCount;
    return true;
}

bool pushWorkout(WorkoutLog& log, const Workout& item) {
    if (!isValidWorkout(item) || !ensureCapacityForPush(log)) {
        return false;
    }
    log.data[log.size] = item;
    ++log.size;
    return true;
}

bool pushWorkout(WorkoutLog& log, Workout&& item) {
    if (!isValidWorkout(item) || !ensureCapacityForPush(log)) {
        return false;
    }
    log.data[log.size] = std::move(item);
    ++log.size;
    return true;
}

Workout* at(WorkoutLog& log, int index) {
    if (log.data == nullptr || index < 0 || index >= log.size) {
        return nullptr;
    }
    return &log.data[index];
}

const Workout* at(const WorkoutLog& log, int index) {
    if (log.data == nullptr || index < 0 || index >= log.size) {
        return nullptr;
    }
    return &log.data[index];
}

int removeEmpty(WorkoutLog& log) {
    if (log.data == nullptr || log.size <= 0) {
        return 0;
    }
    int writeIdx = 0;
    int removed = 0;
    for (int readIdx = 0; readIdx < log.size; ++readIdx) {
        if (log.data[readIdx].minutes == 0) {
            ++removed;
        } else {
            if (writeIdx != readIdx) {
                log.data[writeIdx] = std::move(log.data[readIdx]);
            }
            ++writeIdx;
        }
    }
    log.size = writeIdx;
    return removed;
}

std::array<int, DAYS_IN_WEEK> minutesByDay(const WorkoutLog& log) {
    std::array<int, DAYS_IN_WEEK> totals{};
    if (log.data == nullptr) {
        return totals;
    }
    for (int i = 0; i < log.size; ++i) {
        const Workout& w = log.data[i];
        if (w.day >= MIN_DAY && w.day <= MAX_DAY) {
            totals[static_cast<std::size_t>(w.day - 1)] += w.minutes;
        }
    }
    return totals;
}

std::optional<Workout> longest(const WorkoutLog& log) {
    if (log.data == nullptr || log.size <= 0) {
        return std::nullopt;
    }
    const Workout* best = &log.data[0];
    for (int i = 1; i < log.size; ++i) {
        if (log.data[i].minutes > best->minutes) {
            best = &log.data[i];
        }
    }
    return *best;
}

std::wstring toText(WorkoutType type) {
    switch (type) {
        case WorkoutType::Run: return L"Run";
        case WorkoutType::Bike: return L"Bike";
        case WorkoutType::Swim: return L"Swim";
        case WorkoutType::Gym: return L"Gym";
    }
    return L"";
}

void printReport(const WorkoutLog& log) {
    std::wcout << L"Size: " << log.size
               << L" | Capacity: " << log.capacity
               << L" | Reallocs: " << log.reallocCount << L"\n";

    auto days = minutesByDay(log);
    std::wcout << L"Minutes by day: ";
    for (int d = 0; d < DAYS_IN_WEEK; ++d) {
        if (d > 0) {
            std::wcout << L", ";
        }
        std::wcout << L"d" << (d + 1) << L"=" << days[static_cast<std::size_t>(d)];
    }
    std::wcout << L"\n";

    auto best = longest(log);
    if (best.has_value()) {
        std::wcout << L"Longest: day " << best->day
                   << L", " << best->minutes << L" min (" << toText(best->type) << L")\n";
    } else {
        std::wcout << L"Longest: none\n";
    }
}

void runTests() {
    WorkoutLog emptyLog;
    assert(at(emptyLog, 0) == nullptr);
    assert(!longest(emptyLog).has_value());

    // R1: capacity bounds
    assert(!initWorkoutLog(emptyLog, 0));
    assert(!initWorkoutLog(emptyLog, MAX_CAPACITY + 1));

    WorkoutLog log;
    assert(initWorkoutLog(log, 2));
    assert(log.capacity == 2 && log.reallocCount == 0);

    // R2: push & first reallocation
    assert(pushWorkout(log, Workout{1, 45, WorkoutType::Run}));
    assert(pushWorkout(log, Workout{1, 0, WorkoutType::Gym}));
    assert(pushWorkout(log, Workout{3, 90, WorkoutType::Bike}));
    assert(log.capacity == 4 && log.reallocCount == 1);

    // R3: at & const at
    const WorkoutLog& cLog = log;
    assert(at(log, 2) != nullptr && at(log, 2)->minutes == 90);
    assert(at(cLog, -1) == nullptr && at(cLog, 3) == nullptr);

    // R5: minutesByDay & longest before removal
    auto daysBefore = minutesByDay(log);
    assert(daysBefore[0] == 45 && daysBefore[2] == 90);
    auto bestBefore = longest(log);
    assert(bestBefore.has_value() && bestBefore->minutes == 90);

    // R4: removeEmpty
    assert(removeEmpty(log) == 1);
    assert(log.size == 2);
    assert(at(log, 1)->day == 3);
}
