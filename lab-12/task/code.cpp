#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr int MIN_MINUTES = 15;
constexpr int MAX_MINUTES = 180;
constexpr int DEFAULT_MINUTES = 60;

class TraceLog {
public:
    static void push(const std::wstring& entry) {
        entries().push_back(entry);
    }
    static void clear() {
        entries().clear();
    }
    static const std::vector<std::wstring>& entries() {
        static std::vector<std::wstring> log;
        return log;
    }
};

class HallReservation {
public:
    explicit HallReservation(std::wstring pass) : pass_(std::move(pass)) {
        TraceLog::push(L"+ ресурс (HallReservation)");
    }
    ~HallReservation() {
        TraceLog::push(L"- ресурс (HallReservation)");
    }
    HallReservation(const HallReservation&) = delete;
    HallReservation& operator=(const HallReservation&) = delete;

private:
    std::wstring pass_;
};

class ShiftClock {
public:
    explicit ShiftClock(int minutes) : minutes_(minutes) {
        TraceLog::push(L"+ ресурс (ShiftClock)");
    }
    ~ShiftClock() {
        TraceLog::push(L"- ресурс (ShiftClock)");
    }
    ShiftClock(const ShiftClock&) = delete;
    ShiftClock& operator=(const ShiftClock&) = delete;

    int minutes() const { return minutes_; }

private:
    int minutes_ = DEFAULT_MINUTES;
};

class Session {
public:
    explicit Session(std::wstring accessPass)
        : Session(std::move(accessPass), DEFAULT_MINUTES) {}

    Session(std::wstring accessPass, int minutes)
        : hall_(accessPass), clock_(validateMinutes(minutes)) {
        if (accessPass.empty()) {
            throw std::invalid_argument("Access pass must not be empty");
        }
        accessPass_ = std::move(accessPass);
        TraceLog::push(L"+ session " + std::to_wstring(clock_.minutes()));
    }

    ~Session() {
        TraceLog::push(L"- session " + std::to_wstring(clock_.minutes()));
    }

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    int minutes() const { return clock_.minutes(); }
    const std::wstring& accessPass() const { return accessPass_; }

private:
    static int validateMinutes(int minutes) {
        if (minutes < MIN_MINUTES || minutes > MAX_MINUTES) {
            throw std::out_of_range("Session minutes must be in [15, 180]");
        }
        return minutes;
    }

    HallReservation hall_;
    ShiftClock clock_;
    std::wstring accessPass_;
};

void printTrace(const std::wstring& title) {
    std::wcout << L"[" << title << L"]\n";
    for (const auto& line : TraceLog::entries()) {
        std::wcout << L"  " << line << L"\n";
    }
}

void runTests() {
    // Default & valid explicit 180
    TraceLog::clear();
    {
        Session sDef(L"PASS-DEF");
        assert(sDef.minutes() == 60);
        Session sMax(L"PASS-OK", 180);
        assert(sMax.minutes() == 180);
    }

    // Early failure: 181 -> reverse cleanup + catch
    TraceLog::clear();
    bool caughtRange = false;
    try {
        Session sBad(L"PASS-ERR", 181);
    } catch (const std::out_of_range&) {
        caughtRange = true;
        TraceLog::push(L"catch (out_of_range)");
    }
    assert(caughtRange);
    assert(TraceLog::entries().size() == 3);
    assert(TraceLog::entries()[0] == L"+ ресурс (HallReservation)");
    assert(TraceLog::entries()[1] == L"- ресурс (HallReservation)");
    assert(TraceLog::entries()[2] == L"catch (out_of_range)");

    // Late failure: empty access pass in constructor body
    TraceLog::clear();
    bool caughtEmpty = false;
    try {
        Session sEmpty(L"", 60);
    } catch (const std::invalid_argument&) {
        caughtEmpty = true;
        TraceLog::push(L"catch (invalid_argument)");
    }
    assert(caughtEmpty);
    assert(TraceLog::entries().size() == 4);
    assert(TraceLog::entries()[0] == L"+ ресурс (HallReservation)");
    assert(TraceLog::entries()[1] == L"+ ресурс (ShiftClock)");
    assert(TraceLog::entries()[2] == L"- ресурс (ShiftClock)");
    assert(TraceLog::entries()[3] == L"- ресурс (HallReservation)");
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 12: all unit tests passed!\n\n";

    TraceLog::clear();
    {
        Session sDefault(L"PASS-DEF");
        Session sValid180(L"PASS-OK", 180);
    }
    printTrace(L"Valid default (60) and explicit (180)");

    TraceLog::clear();
    try {
        Session sInvalid181(L"PASS-ERR", 181);
    } catch (const std::out_of_range& ex) {
        TraceLog::push(L"catch: " + std::wstring(ex.what(), ex.what() + std::char_traits<char>::length(ex.what())));
    }
    printTrace(L"Early failure (181)");

    TraceLog::clear();
    try {
        Session sMissingPass(L"", 60);
    } catch (const std::invalid_argument& ex) {
        TraceLog::push(L"catch: " + std::wstring(ex.what(), ex.what() + std::char_traits<char>::length(ex.what())));
    }
    printTrace(L"Late failure (empty access pass)");

    return 0;
}
