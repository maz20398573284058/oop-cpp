#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>

constexpr int MIN_STOCK = 0;
constexpr int MAX_STOCK = 100;
constexpr int DEFAULT_RESERVE = 10;
constexpr int EVEN_DIVISOR = 2;

enum class WithdrawStatus {
    Ok,
    InvalidAmount,
    EvenOnlyRequired,
    ReserveProtected
};

class PavilionStockBase {
public:
    PavilionStockBase(int initialStock, int reserve = DEFAULT_RESERVE)
        : reserve_(reserve), evenOnly_(false) {
        if (reserve_ < MIN_STOCK || reserve_ > MAX_STOCK) {
            throw std::invalid_argument("Reserve must be in [0, 100]");
        }
        if (initialStock < MIN_STOCK || initialStock > MAX_STOCK) {
            throw std::invalid_argument("Initial stock must be in [0, 100]");
        }
        stock_ = initialStock;
    }

    virtual ~PavilionStockBase() = default;

    int stock() const { return stock_; }
    int reserve() const { return reserve_; }
    bool isEvenOnly() const { return evenOnly_; }

    void setEvenOnly(bool enabled) {
        evenOnly_ = enabled;
    }

    bool refillTo(int targetStock) {
        if (targetStock < stock_ || targetStock > MAX_STOCK) {
            return false;
        }
        stock_ = targetStock;
        return true;
    }

    WithdrawStatus withdraw(int amount) {
        if (amount <= 0) {
            return WithdrawStatus::InvalidAmount;
        }
        if (evenOnly_ && (amount % EVEN_DIVISOR != 0)) {
            return WithdrawStatus::EvenOnlyRequired;
        }
        if (stock_ - amount < reserve_) {
            return WithdrawStatus::ReserveProtected;
        }
        stock_ -= amount;
        return WithdrawStatus::Ok;
    }

protected:
    int stock_ = MIN_STOCK;

private:
    int reserve_ = DEFAULT_RESERVE;
    bool evenOnly_ = false;
};

class CameraStageStock final : public PavilionStockBase {
public:
    using PavilionStockBase::PavilionStockBase;

    int availableAboveReserve() const {
        return stock_ - reserve();
    }
};

std::wstring toText(WithdrawStatus status) {
    switch (status) {
        case WithdrawStatus::Ok: return L"Ok";
        case WithdrawStatus::InvalidAmount: return L"InvalidAmount";
        case WithdrawStatus::EvenOnlyRequired: return L"EvenOnlyRequired";
        case WithdrawStatus::ReserveProtected: return L"ReserveProtected";
    }
    return L"Unknown";
}

void runTests() {
    // Control trace: 52 -> 26 -> 26 -> 10
    CameraStageStock stage(52, DEFAULT_RESERVE);
    assert(stage.withdraw(26) == WithdrawStatus::Ok);
    assert(stage.stock() == 26);
    assert(stage.withdraw(17) == WithdrawStatus::ReserveProtected);
    assert(stage.stock() == 26);
    assert(stage.withdraw(16) == WithdrawStatus::Ok);
    assert(stage.stock() == 10);

    // Experiment after refill: even 2 -> Ok, odd 3 -> EvenOnlyRequired
    assert(stage.refillTo(52));
    stage.setEvenOnly(true);
    assert(stage.withdraw(2) == WithdrawStatus::Ok);
    assert(stage.stock() == 50);
    assert(stage.withdraw(3) == WithdrawStatus::EvenOnlyRequired);
    assert(stage.stock() == 50);

    // Invalid bounds check
    bool threw = false;
    try {
        CameraStageStock invalid(105, DEFAULT_RESERVE);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 13: all unit tests passed!\n\n";

    CameraStageStock stage(52, DEFAULT_RESERVE);
    WithdrawStatus s1 = stage.withdraw(26);
    WithdrawStatus s2 = stage.withdraw(17);
    WithdrawStatus s3 = stage.withdraw(16);

    std::wcout << L"Trace: " << toText(s1) << L" (" << stage.stock() << L") -> "
               << toText(s2) << L" -> " << toText(s3) << L" (" << stage.stock() << L")\n";

    stage.refillTo(52);
    stage.setEvenOnly(true);
    WithdrawStatus e1 = stage.withdraw(2);
    WithdrawStatus e2 = stage.withdraw(3);

    std::wcout << L"Experiment (even-only): withdraw(2) -> " << toText(e1)
               << L", withdraw(3) -> " << toText(e2)
               << L", final stock=" << stage.stock() << L"\n";

    return 0;
}
