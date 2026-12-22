#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

constexpr int MIN_HOURS = 1;
constexpr int MAX_HOURS = 72;
constexpr long long RATE_A_KOP = 3000;
constexpr long long RATE_B_KOP = 1500;
constexpr long long MIN_FEE_B_KOP = 8500;

class TariffItem {
public:
    explicit TariffItem(int hours) : hours_(hours) {
        if (!isValidHours(hours)) {
            hours_ = MIN_HOURS;
        }
    }
    virtual ~TariffItem() = default;

    static bool isValidHours(int hours) {
        return hours >= MIN_HOURS && hours <= MAX_HOURS;
    }

    int hours() const { return hours_; }

    bool extend(int deltaHours) {
        if (deltaHours <= 0) {
            return false;
        }
        long long nextHours = static_cast<long long>(hours_) + static_cast<long long>(deltaHours);
        if (nextHours < MIN_HOURS || nextHours > MAX_HOURS) {
            return false;
        }
        hours_ = static_cast<int>(nextHours);
        return true;
    }

    virtual std::wstring code() const = 0;
    virtual long long costKop() const = 0;

protected:
    int hours_ = MIN_HOURS;
};

class TariffA final : public TariffItem {
public:
    using TariffItem::TariffItem;
    std::wstring code() const override { return L"A"; }
    long long costKop() const override {
        return static_cast<long long>(hours_) * RATE_A_KOP;
    }
};

class TariffB final : public TariffItem {
public:
    using TariffItem::TariffItem;
    std::wstring code() const override { return L"B"; }
    long long costKop() const override {
        long long linear = static_cast<long long>(hours_) * RATE_B_KOP;
        return linear > MIN_FEE_B_KOP ? linear : MIN_FEE_B_KOP;
    }
};

class Invoice {
public:
    bool addItem(std::unique_ptr<TariffItem> item) {
        if (!item || !TariffItem::isValidHours(item->hours())) {
            return false;
        }
        items_.push_back(std::move(item));
        return true;
    }

    bool extendItem(std::size_t index, int deltaHours) {
        if (index >= items_.size()) {
            return false;
        }
        return items_[index]->extend(deltaHours);
    }

    std::size_t size() const { return items_.size(); }

    int itemHours(std::size_t index) const {
        return items_.at(index)->hours();
    }

    long long totalKop() const {
        long long sum = 0;
        for (const auto& item : items_) {
            sum += item->costKop();
        }
        return sum;
    }

    void print(std::wostream& out) const {
        out << L"Lab 10 | Items: " << items_.size() << L"\n";
        for (std::size_t i = 0; i < items_.size(); ++i) {
            out << L"  [" << i << L"] Tariff " << items_[i]->code()
                << L" (" << items_[i]->hours() << L" h): "
                << items_[i]->costKop() << L" kop.\n";
        }
        out << L"Total: " << totalKop() << L" kop.\n";
    }

private:
    std::vector<std::unique_ptr<TariffItem>> items_;
};

void runTests() {
    Invoice empty;
    assert(empty.totalKop() == 0);

    assert(!TariffItem::isValidHours(0));
    assert(TariffItem::isValidHours(1));
    assert(TariffItem::isValidHours(72));
    assert(!TariffItem::isValidHours(73));

    TariffB b5(5);
    TariffB b6(6);
    assert(b5.costKop() == 8500);
    assert(b6.costKop() == 9000);

    Invoice inv;
    assert(inv.addItem(std::make_unique<TariffA>(3)));
    assert(inv.addItem(std::make_unique<TariffB>(5)));
    assert(inv.totalKop() == 17500);

    assert(!inv.extendItem(1, 70));
    assert(inv.itemHours(1) == 5);
    assert(inv.totalKop() == 17500);

    assert(inv.extendItem(1, 1));
    assert(inv.itemHours(1) == 6);
    assert(inv.totalKop() == 18000);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 10: all unit tests passed!\n\n";

    Invoice inv;
    inv.addItem(std::make_unique<TariffA>(3));
    inv.addItem(std::make_unique<TariffB>(5));
    inv.print(std::wcout);

    std::wcout << L"\nReject extension (+70 h on B):\n";
    inv.extendItem(1, 70);
    inv.print(std::wcout);

    std::wcout << L"\nExperiment (+1 h on B -> 6 h):\n";
    inv.extendItem(1, 1);
    inv.print(std::wcout);

    return 0;
}
