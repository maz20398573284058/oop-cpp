# Лабораторна робота №4

## Виконавець
Студент: Мазолов Богдан  
Група: ПЗ-25-1д  
Варіант: 7

## Тема роботи
Моделювання складених даних за допомогою структур на C++ («Ветеринарна клініка»).

## Мета
Спроєктувати та реалізувати модель даних ветеринарної клініки зі структурами-сутностями (`Owner`, `Pet`, `Visit`), типом-значенням `Date`, перерахуваннями `enum class Species` та `enum class VisitType`, зв’язками через ідентифікатори, пошуком через `std::optional`, розрахунком вартості зі знижкою, звітами (виторг за видом тварини й рейтинг власниць/власників), перевіркою цілісності `checkIntegrity` та тестами `runTests()`.

## R1–R5. Умова та правила
* **R1.** Сутності: `Owner { id, name, phone }`, `Pet { id, name, Species { Cat, Dog, Other }, ownerId }`, `Visit { petId, date, VisitType { Checkup, Vaccine, Surgery } }`.
* **R2.** Візит записується, якщо тварина існує, на дату не більше `8` візитів у клініці і в тварини немає іншого візиту в цей день.
* **R3.** Вартість: `Checkup` — `50 000`, `Vaccine` — `35 000`, `Surgery` — `250 000` коп.; знижка `10%` з третього візиту тварини в календарному році, округлення вниз.
* **R4.** Звіт: виторг за видом тварини; власниці й власники, відсортовані за сумою витрат спадно, при рівності — за ім’ям.
* **R5.** Цілісність: унікальні `id`; тварина посилається на наявну власницю чи власника; візит — на наявну тварину; не більше `8` візитів на дату.

## Функції програми
* `isValidDate(const Date& date)` — перевірка коректності дати.
* `findOwnerById(const std::vector<Owner>& owners, int ownerId)` — пошук через `std::optional<Owner>`.
* `findPetById(const std::vector<Pet>& pets, int petId)` — пошук через `std::optional<Pet>`.
* `canScheduleVisit(const std::vector<Pet>& pets, const std::vector<Visit>& visits, const Visit& candidate)` — перевірка R2.
* `calcBasePriceKop(VisitType type)` — базова вартість візиту (R3).
* `countVisitsInYear(const std::vector<Visit>& visits, int petId, int year, size_t upToIndex)` — порядковий номер візиту тварини в році.
* `calcVisitPriceKop(const std::vector<Visit>& visits, size_t visitIndex)` — вартість візиту з урахуванням знижки `10%` з 3-го візиту (R3).
* `calcRevenueBySpecies(const std::vector<Pet>& pets, const std::vector<Visit>& visits)` — групування виторгу за `Species` (R4).
* `calcOwnerRanking(const std::vector<Owner>& owners, const std::vector<Pet>& pets, const std::vector<Visit>& visits)` — рейтинг за витратами спадно, при рівності за ім’ям (R4).
* `checkIntegrity(const std::vector<Owner>& owners, const std::vector<Pet>& pets, const std::vector<Visit>& visits)` — повертає список проблем цілісності (R5).
* `toText(Species)` / `toText(VisitType)` — текстові назви без `default`.
* `printReport(...)` — друк звітів та результату перевірки цілісності.
* `runTests()` — автоматична перевірка таблиці тестів через `assert`.

## Висновок
Модель реалізовано на C++ з прототипами вгорі файлу й визначеннями після `main`. Усі числові параметри винесені в `constexpr`, пошук повертає `std::optional`, звіти використовують строгий компаратор, а всі правила R1–R5 та порушення цілісності перевірені через `runTests()`.
