# Лабораторна робота №3

## Виконавець
Студент: Мазолов Богдан  
Група: ПЗ-25-1д  
Варіант: 7

## Тема роботи
Структури та перерахування на C++ («Поїзди й вагони»).

## Мета
Реалізувати модель бронювання залізничного квитка з використанням вкладеної структури `Seat` у `Booking`, перерахувань `enum class CarType` і `enum class BookingStatus`, функцій перевірки, розрахунку ціни в копійках (`long long`), переходів станів, `toText`, `operator==` та автоматичного тестування `runTests()`.

## R1–R5. Умова та правила
* **Вхідні дані:** тип вагона (`CarType`), номер вагона (`1–20`), номер місця, відстань у км.
* **R1.** Структура `Seat { int car = 1; int number = 1; }` вкладена в `Booking`; номер вагона `1–20`, місце коректне за типом вагона.
* **R2.** `enum class CarType { Coupe, Platzkart, Seating };` місткість: `Coupe` — 36, `Platzkart` — 54, `Seating` — 68.
* **R3.** Ціна за км: `Coupe` — 300, `Platzkart` — 180, `Seating` — 120 коп./км; нижні місця купе (непарні) `+10%`, округлення вниз.
* **R4.** `enum class BookingStatus { Booked, Paid, Boarded, Cancelled };`: `Booked → Paid | Cancelled`; `Paid → Boarded | Cancelled`; `Boarded` і `Cancelled` — кінцеві стани.
* **R5.** Функція створення повертає `Booking` у стані `Booked`; окрема функція визначає нижнє місце для купе; звіт друкує вагон, місце, тип, ціну й стан.

## Функції програми
* `getCapacity(CarType type)` — місткість вагона (R2).
* `isValidSeat(CarType type, const Seat& seat)` — перевірка вагона й місця (R1).
* `isLowerCoupeSeat(CarType type, const Seat& seat)` — ознака нижнього (непарного) місця в купе (R5).
* `calcTicketPriceKop(CarType type, const Seat& seat, int distanceKm)` — ціна квитка в копійках (R3).
* `createBooking(CarType type, const Seat& seat, int distanceKm)` — створення `Booking` у стані `Booked` (R5).
* `changeStatus(Booking& booking, BookingStatus next)` — валідований перехід стану (R4).
* `toText(CarType type)` / `toText(BookingStatus status)` — текстове представлення без `default` у `switch`.
* `printTicket(const Booking& booking)` — друк квитка.
* `runTests()` — автоматична перевірка таблиці тестів через `assert`.

## Висновок
Модель реалізовано на C++ з прототипами вгорі файлу й визначеннями після `main`. Усі `switch` за `enum class` перелічують усі значення без `default`, обчислювальні функції не містять друку, а всі правила R1–R5 та переходи станів підтверджено тестами `runTests()`.
