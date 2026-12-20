#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <string>

bool isValidInput(long long number, int base);
void divMod(long long number, int base, long long& quotient, long long& remainder);
wchar_t digitToChar(long long digit);
std::wstring convertRecursive(long long number, int base);
int recordConversion();
std::wstring toBase(long long number);
std::wstring toBase(long long number, int base);
void printResult(long long number, int base);
void runTests();

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"All unit tests passed!\n\n";

    std::wcout << L"--- Scenario 1: Valid inputs ---\n";
    printResult(13, 2);
    printResult(255, 16);

    std::wcout << L"\n--- Scenario 2: Invalid inputs ---\n";
    printResult(-5, 2);
    printResult(100, 17);

    return 0;
}

bool isValidInput(long long number, int base) {
    return number >= 0 && number <= 1000000 && base >= 2 && base <= 16;
}

void divMod(long long number, int base, long long& quotient, long long& remainder) {
    quotient = number / base;
    remainder = number % base;
}

wchar_t digitToChar(long long digit) {
    if (digit < 10) {
        return static_cast<wchar_t>(L'0' + digit);
    }
    return static_cast<wchar_t>(L'A' + (digit - 10));
}

std::wstring convertRecursive(long long number, int base) {
    if (number < base) {
        return std::wstring(1, digitToChar(number));
    }
    long long q = 0;
    long long r = 0;
    divMod(number, base, q, r);
    return convertRecursive(q, base) + digitToChar(r);
}

int recordConversion() {
    static int count = 0;
    return ++count;
}

std::wstring toBase(long long number) {
    return toBase(number, 2);
}

std::wstring toBase(long long number, int base) {
    recordConversion();
    return convertRecursive(number, base);
}

void printResult(long long number, int base) {
    if (!isValidInput(number, base)) {
        std::wcout << L"\u041f\u043e\u043c\u0438\u043b\u043a\u0430: \u043d\u0435\u043a\u043e\u0440\u0435\u043a\u0442\u043d\u0456 \u0432\u0445\u0456\u0434\u043d\u0456 \u0434\u0430\u043d\u0456 (number="
                   << number << L", base=" << base << L")\n";
        return;
    }
    std::wstring converted = toBase(number, base);
    std::wcout << L"\u0427\u0438\u0441\u043b\u043e " << number
               << L" \u0432 \u0441\u0438\u0441\u0442\u0435\u043c\u0456 " << base
               << L" = " << converted << L"\n";
}

void runTests() {
    // R1: validation
    assert(!isValidInput(-1, 10));
    assert(isValidInput(0, 2));
    assert(isValidInput(1000000, 16));
    assert(!isValidInput(1000001, 10));
    assert(!isValidInput(10, 1));
    assert(!isValidInput(10, 17));

    // R2: output parameters
    long long q = 0;
    long long r = 0;
    divMod(13, 2, q, r);
    assert(q == 6 && r == 1);

    divMod(255, 16, q, r);
    assert(q == 15 && r == 15);

    // R5: recursion
    assert(convertRecursive(0, 2) == L"0");
    assert(convertRecursive(13, 2) == L"1101");
    assert(convertRecursive(255, 16) == L"FF");

    // R3 & R4: overloading and static counter
    int c1 = recordConversion();
    assert(toBase(10) == L"1010");
    assert(toBase(26, 16) == L"1A");
    int c2 = recordConversion();
    assert(c2 > c1);
}
