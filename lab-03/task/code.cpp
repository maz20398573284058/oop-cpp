#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <string>

enum class CarType { Coupe, Platzkart, Seating };
enum class BookingStatus { Booked, Paid, Boarded, Cancelled };

struct Seat {
    int car = 1;
    int number = 1;

    bool operator==(const Seat& other) const {
        return car == other.car && number == other.number;
    }
};

struct Booking {
    Seat seat{};
    CarType carType = CarType::Coupe;
    int distanceKm = 0;
    long long priceKop = 0;
    BookingStatus status = BookingStatus::Booked;

    bool operator==(const Booking& other) const {
        return seat == other.seat &&
               carType == other.carType &&
               distanceKm == other.distanceKm &&
               priceKop == other.priceKop &&
               status == other.status;
    }
};

int getCapacity(CarType type);
bool isValidSeat(CarType type, const Seat& seat);
bool isLowerCoupeSeat(CarType type, const Seat& seat);
long long calcTicketPriceKop(CarType type, const Seat& seat, int distanceKm);
Booking createBooking(CarType type, const Seat& seat, int distanceKm);
bool changeStatus(Booking& booking, BookingStatus next);
std::wstring toText(CarType type);
std::wstring toText(BookingStatus status);
void printTicket(const Booking& booking);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid booking & transitions ---\n";
    Booking b = createBooking(CarType::Coupe, Seat{5, 1}, 500);
    printTicket(b);
    changeStatus(b, BookingStatus::Paid);
    changeStatus(b, BookingStatus::Boarded);
    printTicket(b);

    std::wcout << L"\n--- Scenario 2: Invalid seat check ---\n";
    Seat badSeat{21, 1};
    if (!isValidSeat(CarType::Coupe, badSeat)) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043d\u0435\u043a\u043e\u0440\u0435\u043a\u0442\u043d\u0435 \u043c\u0456\u0441\u0446\u0435 (car="
                   << badSeat.car << L", number=" << badSeat.number << L")\n";
    }

    return 0;
}

int getCapacity(CarType type) {
    switch (type) {
        case CarType::Coupe: return 36;
        case CarType::Platzkart: return 54;
        case CarType::Seating: return 68;
    }
    return 0;
}

bool isValidSeat(CarType type, const Seat& seat) {
    return seat.car >= 1 && seat.car <= 20 &&
           seat.number >= 1 && seat.number <= getCapacity(type);
}

bool isLowerCoupeSeat(CarType type, const Seat& seat) {
    return type == CarType::Coupe && (seat.number % 2 == 1);
}

long long calcTicketPriceKop(CarType type, const Seat& seat, int distanceKm) {
    long long rateKop = 0;
    switch (type) {
        case CarType::Coupe: rateKop = 300; break;
        case CarType::Platzkart: rateKop = 180; break;
        case CarType::Seating: rateKop = 120; break;
    }
    long long base = static_cast<long long>(distanceKm) * rateKop;
    if (isLowerCoupeSeat(type, seat)) {
        return base + (base * 10) / 100;
    }
    return base;
}

Booking createBooking(CarType type, const Seat& seat, int distanceKm) {
    Booking b{};
    b.seat = seat;
    b.carType = type;
    b.distanceKm = distanceKm;
    b.priceKop = calcTicketPriceKop(type, seat, distanceKm);
    b.status = BookingStatus::Booked;
    return b;
}

bool changeStatus(Booking& booking, BookingStatus next) {
    switch (booking.status) {
        case BookingStatus::Booked:
            if (next == BookingStatus::Paid || next == BookingStatus::Cancelled) {
                booking.status = next;
                return true;
            }
            return false;
        case BookingStatus::Paid:
            if (next == BookingStatus::Boarded || next == BookingStatus::Cancelled) {
                booking.status = next;
                return true;
            }
            return false;
        case BookingStatus::Boarded:
            return false;
        case BookingStatus::Cancelled:
            return false;
    }
    return false;
}

std::wstring toText(CarType type) {
    switch (type) {
        case CarType::Coupe: return L"\u041a\u0443\u043f\u0435";
        case CarType::Platzkart: return L"\u041f\u043b\u0430\u0446\u043a\u0430\u0440\u0442";
        case CarType::Seating: return L"\u0421\u0438\u0434\u044f\u0447\u0438\u0439";
    }
    return L"";
}

std::wstring toText(BookingStatus status) {
    switch (status) {
        case BookingStatus::Booked: return L"Booked";
        case BookingStatus::Paid: return L"Paid";
        case BookingStatus::Boarded: return L"Boarded";
        case BookingStatus::Cancelled: return L"Cancelled";
    }
    return L"";
}

void printTicket(const Booking& booking) {
    std::wcout << L"\u0412\u0430\u0433\u043e\u043d: " << booking.seat.car
               << L" | \u041c\u0456\u0441\u0446\u0435: " << booking.seat.number
               << L" | \u0422\u0438\u043f: " << toText(booking.carType)
               << L" | \u0426\u0456\u043d\u0430: " << booking.priceKop << L" \u043a\u043e\u043f."
               << L" | \u0421\u0442\u0430\u043d: " << toText(booking.status) << L"\n";
}

void runTests() {
    // R2: capacities
    assert(getCapacity(CarType::Coupe) == 36);
    assert(getCapacity(CarType::Platzkart) == 54);
    assert(getCapacity(CarType::Seating) == 68);

    // R1: seat validation
    assert(!isValidSeat(CarType::Coupe, Seat{0, 1}));
    assert(!isValidSeat(CarType::Coupe, Seat{21, 1}));
    assert(isValidSeat(CarType::Coupe, Seat{1, 36}));
    assert(!isValidSeat(CarType::Coupe, Seat{1, 37}));
    assert(isValidSeat(CarType::Platzkart, Seat{10, 54}));
    assert(isValidSeat(CarType::Seating, Seat{20, 68}));

    // R5: lower coupe seat
    assert(isLowerCoupeSeat(CarType::Coupe, Seat{5, 1}));
    assert(!isLowerCoupeSeat(CarType::Coupe, Seat{5, 2}));
    assert(!isLowerCoupeSeat(CarType::Platzkart, Seat{5, 1}));

    // R3: pricing
    assert(calcTicketPriceKop(CarType::Coupe, Seat{5, 1}, 500) == 165000);
    assert(calcTicketPriceKop(CarType::Coupe, Seat{5, 2}, 500) == 150000);
    assert(calcTicketPriceKop(CarType::Platzkart, Seat{10, 54}, 300) == 54000);
    assert(calcTicketPriceKop(CarType::Seating, Seat{2, 10}, 100) == 12000);

    // R4 & R5: booking creation, operator== and transitions
    Booking b1 = createBooking(CarType::Coupe, Seat{5, 1}, 500);
    Booking expected{Seat{5, 1}, CarType::Coupe, 500, 165000, BookingStatus::Booked};
    assert(b1 == expected);

    assert(!changeStatus(b1, BookingStatus::Boarded));
    assert(changeStatus(b1, BookingStatus::Paid));
    assert(changeStatus(b1, BookingStatus::Boarded));
    assert(!changeStatus(b1, BookingStatus::Cancelled));

    Booking b2 = createBooking(CarType::Seating, Seat{2, 10}, 100);
    assert(changeStatus(b2, BookingStatus::Cancelled));
    assert(!changeStatus(b2, BookingStatus::Paid));
}
