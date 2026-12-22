#include <algorithm>
#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

constexpr int LATE_REJECT_ID = 22;

struct LifecycleStats {
    int created = 0;
    int destroyed = 0;
    int alive = 0;
};

LifecycleStats& stats() {
    static LifecycleStats s;
    return s;
}

void resetStats() {
    stats() = LifecycleStats{};
}

enum class CreateStatus {
    Ok,
    EarlyInvalidId,
    LateRejected
};

class ConsultationItem {
public:
    explicit ConsultationItem(int id) : id_(id) {
        ++stats().created;
        ++stats().alive;
    }

    ~ConsultationItem() {
        --stats().alive;
        ++stats().destroyed;
    }

    ConsultationItem(const ConsultationItem&) = delete;
    ConsultationItem& operator=(const ConsultationItem&) = delete;

    int id() const { return id_; }

private:
    int id_ = 0;
};

struct FactoryResult {
    CreateStatus status = CreateStatus::EarlyInvalidId;
    std::unique_ptr<ConsultationItem> item;
};

FactoryResult createConsultation(int id, bool simulateLateFailure = false) {
    if (id <= 0) {
        return FactoryResult{CreateStatus::EarlyInvalidId, nullptr};
    }
    auto ptr = std::make_unique<ConsultationItem>(id);
    if (simulateLateFailure && id == LATE_REJECT_ID) {
        ptr.reset();
        return FactoryResult{CreateStatus::LateRejected, nullptr};
    }
    return FactoryResult{CreateStatus::Ok, std::move(ptr)};
}

class ConsultationQueue {
public:
    bool push(std::unique_ptr<ConsultationItem> item) {
        if (!item) {
            return false;
        }
        items_.push_back(std::move(item));
        return true;
    }

    bool eraseById(int id) {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const std::unique_ptr<ConsultationItem>& p) {
                                   return p && p->id() == id;
                               });
        if (it == items_.end()) {
            return false;
        }
        items_.erase(it);
        return true;
    }

    std::size_t size() const { return items_.size(); }

    std::vector<int> ids() const {
        std::vector<int> out;
        out.reserve(items_.size());
        for (const auto& p : items_) {
            if (p) {
                out.push_back(p->id());
            }
        }
        return out;
    }

    void clear() { items_.clear(); }

private:
    std::vector<std::unique_ptr<ConsultationItem>> items_;
};

std::wstring toText(CreateStatus status) {
    switch (status) {
        case CreateStatus::Ok: return L"Ok";
        case CreateStatus::EarlyInvalidId: return L"EarlyInvalidId";
        case CreateStatus::LateRejected: return L"LateRejected";
    }
    return L"Unknown";
}

void runTests() {
    resetStats();
    {
        ConsultationQueue queue;
        auto r16 = createConsultation(16, false);
        auto r22 = createConsultation(22, false);
        assert(r16.status == CreateStatus::Ok && r16.item != nullptr);
        assert(r22.status == CreateStatus::Ok && r22.item != nullptr);

        const ConsultationItem* raw16 = r16.item.get();
        assert(queue.push(std::move(r16.item)));
        assert(r16.item == nullptr);
        assert(queue.push(std::move(r22.item)));
        assert(r22.item == nullptr);
        assert(queue.size() == 2);

        assert(!queue.eraseById(999));
        assert(queue.eraseById(16));
        assert(queue.size() == 1);
        assert(queue.ids().size() == 1 && queue.ids()[0] == 22);
        assert(raw16 != nullptr);

        assert(queue.eraseById(22));
        assert(queue.size() == 0);
    }
    assert(stats().alive == 0);
    assert(stats().created == stats().destroyed);

    resetStats();
    {
        auto early = createConsultation(-1, false);
        assert(early.status == CreateStatus::EarlyInvalidId && early.item == nullptr);
        assert(stats().created == 0 && stats().alive == 0);

        auto late = createConsultation(22, true);
        assert(late.status == CreateStatus::LateRejected && late.item == nullptr);
        assert(stats().created == 1 && stats().destroyed == 1 && stats().alive == 0);
    }
    assert(stats().created == stats().destroyed);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 15: all unit tests passed!\n\n";

    resetStats();
    {
        ConsultationQueue queue;
        auto r16 = createConsultation(16, false);
        auto r22 = createConsultation(22, false);
        queue.push(std::move(r16.item));
        queue.push(std::move(r22.item));

        std::wcout << L"After push 16, 22 -> size: " << queue.size() << L"\n";
        queue.eraseById(16);
        std::wcout << L"After erase 16 -> size: " << queue.size()
                   << L" (remaining ID: " << queue.ids()[0] << L")\n";
        queue.eraseById(22);
        std::wcout << L"After erase 22 -> size: " << queue.size() << L"\n";

        auto badEarly = createConsultation(-1, false);
        std::wcout << L"Early reject (-1): " << toText(badEarly.status)
                   << L" | alive=" << stats().alive << L"\n";

        auto badLate = createConsultation(22, true);
        std::wcout << L"Late reject (22): " << toText(badLate.status)
                   << L" | alive=" << stats().alive << L"\n";
    }

    std::wcout << L"After scope exit -> created=" << stats().created
               << L", destroyed=" << stats().destroyed
               << L", alive=" << stats().alive << L"\n";

    return 0;
}
