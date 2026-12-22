#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

constexpr int DAY_START_MIN = 480;
constexpr int DAY_END_MIN = 1200;

enum class BookingError {
    Ok,
    InvalidRange,
    DuplicateId,
    NotFound,
    OverlapConflict,
    WorkAlreadyStarted
};

struct TimeSlot {
    int start = DAY_START_MIN;
    int end = DAY_START_MIN;
};

struct SlotFactoryResult {
    bool ok = false;
    BookingError error = BookingError::InvalidRange;
    TimeSlot slot{};
};

struct BookingSnapshot {
    int id = 0;
    int start = DAY_START_MIN;
    int end = DAY_START_MIN;
    bool started = false;
};

struct BookingRecord {
    int id = 0;
    TimeSlot slot{};
    bool started = false;
};

SlotFactoryResult makeSlot(int start, int end) {
    if (start < DAY_START_MIN || end > DAY_END_MIN || start >= end) {
        return SlotFactoryResult{false, BookingError::InvalidRange, TimeSlot{}};
    }
    return SlotFactoryResult{true, BookingError::Ok, TimeSlot{start, end}};
}

class MakerspaceSchedule {
public:
    BookingError addBooking(int id, int start, int end) {
        auto built = makeSlot(start, end);
        if (!built.ok) {
            return built.error;
        }
        for (const auto& rec : records_) {
            if (rec.id == id) {
                return BookingError::DuplicateId;
            }
            if (overlaps(built.slot, rec.slot)) {
                return BookingError::OverlapConflict;
            }
        }
        records_.push_back(BookingRecord{id, built.slot, false});
        return BookingError::Ok;
    }

    BookingError markStarted(int id) {
        for (auto& rec : records_) {
            if (rec.id == id) {
                rec.started = true;
                return BookingError::Ok;
            }
        }
        return BookingError::NotFound;
    }

    BookingError reschedule(int id, int newStart, int newEnd) {
        auto built = makeSlot(newStart, newEnd);
        if (!built.ok) {
            return built.error;
        }

        std::size_t targetIdx = records_.size();
        for (std::size_t i = 0; i < records_.size(); ++i) {
            if (records_[i].id == id) {
                targetIdx = i;
                break;
            }
        }
        if (targetIdx == records_.size()) {
            return BookingError::NotFound;
        }
        if (records_[targetIdx].started) {
            return BookingError::WorkAlreadyStarted;
        }
        for (std::size_t i = 0; i < records_.size(); ++i) {
            if (i == targetIdx) {
                continue;
            }
            if (overlaps(built.slot, records_[i].slot)) {
                return BookingError::OverlapConflict;
            }
        }

        records_[targetIdx].slot = built.slot;
        return BookingError::Ok;
    }

    std::optional<BookingSnapshot> snapshot(int id) const {
        for (const auto& rec : records_) {
            if (rec.id == id) {
                return BookingSnapshot{rec.id, rec.slot.start, rec.slot.end, rec.started};
            }
        }
        return std::nullopt;
    }

private:
    static bool overlaps(const TimeSlot& a, const TimeSlot& b) {
        return (a.start < b.end) && (b.start < a.end);
    }

    std::vector<BookingRecord> records_;
};

std::wstring toText(BookingError err) {
    switch (err) {
        case BookingError::Ok: return L"Ok";
        case BookingError::InvalidRange: return L"InvalidRange";
        case BookingError::DuplicateId: return L"DuplicateId";
        case BookingError::NotFound: return L"NotFound";
        case BookingError::OverlapConflict: return L"OverlapConflict";
        case BookingError::WorkAlreadyStarted: return L"WorkAlreadyStarted";
    }
    return L"Unknown";
}

void runTests() {
    MakerspaceSchedule sched;
    assert(sched.addBooking(1, 580, 650) == BookingError::Ok);
    assert(sched.addBooking(2, 720, 750) == BookingError::Ok);

    // 3 conflict categories
    assert(sched.addBooking(3, 400, 500) == BookingError::InvalidRange);
    assert(sched.reschedule(99, 500, 550) == BookingError::NotFound);
    assert(sched.reschedule(1, 720, 730) == BookingError::OverlapConflict);
    assert(sched.snapshot(1)->start == 580);
    assert(sched.snapshot(1)->end == 650);

    // Adjacent interval succeeds
    assert(sched.reschedule(1, 660, 720) == BookingError::Ok);
    assert(sched.snapshot(1)->start == 660);
    assert(sched.snapshot(1)->end == 720);

    // Experiment: snapshot independence + block reschedule after start
    auto snapBeforeStart = sched.snapshot(1);
    assert(snapBeforeStart.has_value() && !snapBeforeStart->started);
    assert(sched.markStarted(1) == BookingError::Ok);
    assert(!snapBeforeStart->started);
    assert(sched.reschedule(1, 500, 560) == BookingError::WorkAlreadyStarted);
    assert(sched.snapshot(1)->start == 660);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 14: all unit tests passed!\n\n";

    MakerspaceSchedule sched;
    sched.addBooking(1, 580, 650);
    sched.addBooking(2, 720, 750);

    BookingError r1 = sched.reschedule(1, 720, 730);
    BookingError r2 = sched.reschedule(1, 660, 720);

    auto s1 = sched.snapshot(1);
    auto s2 = sched.snapshot(2);
    std::wcout << L"Reschedule #1: " << toText(r1) << L"\n";
    std::wcout << L"Reschedule #2: " << toText(r2) << L"\n";
    std::wcout << L"Final ID 1: [" << s1->start << L", " << s1->end << L")\n";
    std::wcout << L"Final ID 2: [" << s2->start << L", " << s2->end << L")\n";

    auto snapCopy = *s1;
    sched.markStarted(1);
    BookingError r3 = sched.reschedule(1, 500, 560);
    std::wcout << L"After markStarted, reschedule: " << toText(r3)
               << L" | snapshot copy started=" << (snapCopy.started ? L"true" : L"false") << L"\n";

    return 0;
}
