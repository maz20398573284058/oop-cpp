#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>

constexpr int DEFAULT_CAPACITY = 100;
constexpr int MAX_PER_REQUEST_LIMITED = 5;

enum class IssueStatus {
    Ok,
    InvalidRequest,
    InsufficientStock,
    LimitExceeded
};

class TicketSlot {
public:
    TicketSlot(std::wstring code, int initialStock, int capacity = DEFAULT_CAPACITY)
        : code_(std::move(code)), stock_(initialStock), capacity_(capacity), limitEnabled_(false) {
        if (code_.empty()) {
            throw std::invalid_argument("Slot code must not be empty");
        }
        if (capacity_ <= 0) {
            throw std::invalid_argument("Capacity must be positive");
        }
        if (stock_ < 0 || stock_ > capacity_) {
            throw std::invalid_argument("Initial stock must be in [0, capacity]");
        }
    }

    const std::wstring& code() const { return code_; }
    int stock() const { return stock_; }
    int capacity() const { return capacity_; }
    bool isLimitEnabled() const { return limitEnabled_; }

    void setOrderLimitEnabled(bool enabled) {
        limitEnabled_ = enabled;
    }

    IssueStatus issue(int qty) {
        if (qty <= 0) {
            return IssueStatus::InvalidRequest;
        }
        if (limitEnabled_ && qty > MAX_PER_REQUEST_LIMITED) {
            return IssueStatus::LimitExceeded;
        }
        if (qty > stock_) {
            return IssueStatus::InsufficientStock;
        }
        stock_ -= qty;
        return IssueStatus::Ok;
    }

private:
    std::wstring code_;
    int stock_ = 0;
    int capacity_ = DEFAULT_CAPACITY;
    bool limitEnabled_ = false;
};

std::wstring toText(IssueStatus status) {
    switch (status) {
        case IssueStatus::Ok: return L"Ok";
        case IssueStatus::InvalidRequest: return L"InvalidRequest";
        case IssueStatus::InsufficientStock: return L"InsufficientStock";
        case IssueStatus::LimitExceeded: return L"LimitExceeded";
    }
    return L"Unknown";
}

void runTests() {
    // Constructor validation
    bool threwEmpty = false;
    try { TicketSlot bad(L"", 10, 100); } catch (const std::invalid_argument&) { threwEmpty = true; }
    assert(threwEmpty);

    bool threwStock = false;
    try { TicketSlot bad(L"WS-X", 101, 100); } catch (const std::invalid_argument&) { threwStock = true; }
    assert(threwStock);

    // Control trace with two independent instances
    TicketSlot slotA(L"WS-A", 22, DEFAULT_CAPACITY);
    TicketSlot slotB(L"WS-B", 10, DEFAULT_CAPACITY);

    assert(slotA.issue(17) == IssueStatus::Ok);
    assert(slotA.stock() == 5);
    assert(slotA.issue(7) == IssueStatus::InsufficientStock);
    assert(slotA.stock() == 5);
    assert(slotB.stock() == 10);

    // Boundary checks: 0, 1, capacity
    TicketSlot edge(L"WS-E", 100, DEFAULT_CAPACITY);
    assert(edge.issue(0) == IssueStatus::InvalidRequest);
    assert(edge.issue(1) == IssueStatus::Ok);
    assert(edge.stock() == 99);
    assert(edge.issue(100) == IssueStatus::InsufficientStock);

    // Requirement change experiment: max 5 per request
    slotA.setOrderLimitEnabled(true);
    slotB.setOrderLimitEnabled(true);
    assert(slotA.issue(5) == IssueStatus::Ok);
    assert(slotA.stock() == 0);
    assert(slotB.issue(6) == IssueStatus::LimitExceeded);
    assert(slotB.stock() == 10);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 11: all unit tests passed!\n\n";

    TicketSlot slotA(L"WS-A", 22, DEFAULT_CAPACITY);
    TicketSlot slotB(L"WS-B", 10, DEFAULT_CAPACITY);

    IssueStatus s1 = slotA.issue(17);
    IssueStatus s2 = slotA.issue(7);

    std::wcout << L"Trace A.issue(17) -> " << toText(s1)
               << L", A.issue(7) -> " << toText(s2) << L"\n";
    std::wcout << L"Final A/B = " << slotA.stock() << L"/" << slotB.stock() << L"\n\n";

    slotA.setOrderLimitEnabled(true);
    slotB.setOrderLimitEnabled(true);
    IssueStatus expA = slotA.issue(5);
    IssueStatus expB = slotB.issue(6);

    std::wcout << L"Experiment (limit 5): A.issue(5) -> " << toText(expA)
               << L" (stock=" << slotA.stock() << L"), B.issue(6) -> " << toText(expB)
               << L" (stock=" << slotB.stock() << L")\n";

    return 0;
}
