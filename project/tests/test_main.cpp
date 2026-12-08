#include "core/crc32.h"
#include "core/parking_service.h"
#include "core/report_exporter.h"
#include "core/serializer.h"
#include "core/tariff_calculator.h"
#include "platform/file_storage.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

using namespace parkuchet;

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const char* name) {
    if (cond) {
        ++g_passed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++g_failed;
        std::cerr << "[FAIL] " << name << "\n";
    }
}

class FakeClock final : public IClock {
public:
    explicit FakeClock(int64_t t) : now_(t) {}
    int64_t nowMinutes() const override { return now_; }
    void set(int64_t t) { now_ = t; }
private:
    int64_t now_;
};

class InMemoryStorage final : public parkuchet::IStorage {
public:
    bool fail_next_save = false;
    ParkingState stored{};
    bool has_data = false;

    bool load(ParkingState& out_state, std::string& out_error) override {
        out_error.clear();
        out_state = has_data ? stored : ParkingState{};
        return true;
    }

    bool saveAtomic(const ParkingState& state, std::string& out_error) override {
        if (fail_next_save) {
            out_error = "Имитация сбоя диска";
            return false;
        }
        stored = state;
        has_data = true;
        out_error.clear();
        return true;
    }
};

void testBaseTariffExamples() {
    // 7 контрольных примеров REQ-FUNC-007 (Sч = 2,00 BYN/ч, Tл = 10 мин, без ночного/потолка)
    TariffCalculator calc;
    TariffSnapshot t{};
    t.day_rate_kop = 200;
    t.night_rate_kop = 200;
    t.daily_cap_kop = 0;
    t.grace_min = 10;

    int64_t base = makeEpochMinutes(2026, 12, 7, 10, 0);
    struct Case { int64_t dur; int64_t expected_h; int64_t expected_kop; };
    const Case cases[] = {
        {0, 0, 0},
        {10, 0, 0},
        {11, 1, 200},
        {60, 1, 200},
        {61, 2, 400},
        {135, 3, 600},
        {1500, 25, 5000}
    };
    bool all_ok = true;
    for (const auto& c : cases) {
        auto res = calc.calculate(base, base + c.dur, t);
        if (!res.ok() || res.value.total_hours != c.expected_h || res.value.fee_kop != c.expected_kop) {
            all_ok = false;
        }
    }
    check(all_ok, "REQ-FUNC-007: все 7 контрольных примеров базовой тарификации");
}

void testNightTariffAndDailyCap() {
    // 4 контрольных примера REQ-FUNC-015 (Sч = 2,00, Sн = 1,00, Tл = 10 мин, Sсут = 15,00)
    TariffCalculator calc;
    TariffSnapshot t{};
    t.day_rate_kop = 200;
    t.night_rate_kop = 100;
    t.daily_cap_kop = 1500;
    t.grace_min = 10;

    auto r1 = calc.calculate(makeEpochMinutes(2026, 12, 7, 14, 0),
                             makeEpochMinutes(2026, 12, 7, 16, 15), t);
    check(r1.ok() && r1.value.day_hours == 3 && r1.value.night_hours == 0 && r1.value.fee_kop == 600,
          "REQ-FUNC-015 (1): 14:00 -> 16:15 = 3 дн. / 0 ноч. = 6,00 BYN");

    auto r2 = calc.calculate(makeEpochMinutes(2026, 12, 7, 21, 30),
                             makeEpochMinutes(2026, 12, 8, 0, 10), t);
    check(r2.ok() && r2.value.day_hours == 1 && r2.value.night_hours == 2 && r2.value.fee_kop == 400,
          "REQ-FUNC-015 (2): 21:30 -> 00:10 = 1 дн. / 2 ноч. = 4,00 BYN");

    auto r3 = calc.calculate(makeEpochMinutes(2026, 12, 7, 8, 0),
                             makeEpochMinutes(2026, 12, 7, 20, 0), t);
    check(r3.ok() && r3.value.cap_applied && r3.value.fee_kop == 1500,
          "REQ-FUNC-015 (3): 08:00 -> 20:00 ограничено суточным потолком = 15,00 BYN");

    auto r4 = calc.calculate(makeEpochMinutes(2026, 12, 7, 8, 0),
                             makeEpochMinutes(2026, 12, 8, 10, 15), t);
    check(r4.ok() && r4.value.cap_applied && r4.value.fee_kop == 2100,
          "REQ-FUNC-015 (4): 08:00 (д1) -> 10:15 (д2) = 15,00 + 6,00 = 21,00 BYN");
}

void testEntryValidationDuplicateCapacityAndSnapshot() {
    FakeClock clk(makeEpochMinutes(2026, 12, 7, 9, 0));
    InMemoryStorage store;
    TariffCalculator calc;
    ParkingService svc(store, clk, calc);
    std::string err;
    svc.loadInitialState(err);

    Settings small_cap = svc.getSettings();
    small_cap.capacity = 2;
    check(svc.updateSettings(small_cap).ok(), "REQ-FUNC-014: установка вместимости = 2");

    check(!svc.registerEntry("A", "VW Polo", clk.nowMinutes()).ok(),
          "REQ-FUNC-003: отказ при длине госномера < 2");
    check(!svc.registerEntry("1234 AB-7", "Bad|Brand", clk.nowMinutes()).ok(),
          "REQ-FUNC-003: отказ при недопустимом символе '|' в марке");
    check(!svc.registerEntry("1234 AB-7", "VW Polo", clk.nowMinutes() + 5).ok(),
          "REQ-FUNC-003: отказ при времени въезда позже текущего");

    auto s1 = svc.registerEntry("1234 ab-7", "Geely Coolray", clk.nowMinutes());
    check(s1.ok() && s1.value.plate == "1234 AB-7" && svc.getActive().size() == 1,
          "REQ-FUNC-001: регистрация въезда и нормализация госномера к верхнему регистру");

    auto dup = svc.registerEntry("1234 AB-7", "Geely Coolray", clk.nowMinutes());
    check(!dup.ok() && dup.code == ErrorCode::DuplicatePlate,
          "REQ-FUNC-004: запрет повторного въезда с тем же госномером");

    auto s2 = svc.registerEntry("5678 cd-7", "VW Polo", clk.nowMinutes());
    check(s2.ok() && svc.getShiftSummary().free_spots == 0,
          "REQ-FUNC-009: корректный пересчёт свободных мест (free == 0)");

    auto full = svc.registerEntry("9012 EF-7", "Skoda Octavia", clk.nowMinutes());
    check(!full.ok() && full.code == ErrorCode::NoFreeSpots,
          "REQ-FUNC-005: запрет въезда при отсутствии свободных мест");

    auto filtered = svc.filterActive("cd");
    check(filtered.size() == 1 && filtered[0].plate == "5678 CD-7",
          "REQ-FUNC-011: регистронезависимая фильтрация по фрагменту госномера");

    // Смена тарифа не затрагивает уже стоящие автомобили (ADR-0001)
    Settings changed = svc.getSettings();
    changed.tariff.day_rate_kop = 500;
    check(svc.updateSettings(changed).ok(), "REQ-FUNC-013: изменение действующего тарифа");

    clk.set(makeEpochMinutes(2026, 12, 7, 11, 15)); // 135 мин -> 3 ч по старому 2,00 = 6,00 BYN
    auto prev = svc.previewExit(s1.value.id, clk.nowMinutes());
    check(prev.ok() && prev.value.fee.fee_kop == 600,
          "ADR-0001: снимок TariffSnapshot защищает активную сессию от смены тарифа");

    // Имитация сбоя диска при выезде -> откат состояния в памяти (State Machine + Sequence alt)
    store.fail_next_save = true;
    auto fail_exit = svc.completeExit(s1.value.id, clk.nowMinutes());
    check(!fail_exit.ok() && fail_exit.code == ErrorCode::StorageError &&
          svc.getActive().size() == 2 && svc.getHistory().empty(),
          "REQ-REL-001 / ADR-0006: при сбое saveAtomic состояние в памяти откатывается");

    store.fail_next_save = false;
    auto ok_exit = svc.completeExit(s1.value.id, clk.nowMinutes());
    check(ok_exit.ok() && svc.getActive().size() == 1 && svc.getHistory().size() == 1 &&
          svc.getShiftSummary().free_spots == 1 && svc.getShiftSummary().revenue_kop == 600,
          "REQ-FUNC-008 / REQ-FUNC-012: подтверждение выезда переносит запись в HISTORY");

    std::string csv = ReportExporter::exportCsvUtf8Bom(svc.getHistory());
    check(csv.size() > 3 && static_cast<unsigned char>(csv[0]) == 0xEF &&
          static_cast<unsigned char>(csv[1]) == 0xBB && static_cast<unsigned char>(csv[2]) == 0xBF &&
          csv.find("1234 AB-7;Geely Coolray;") != std::string::npos,
          "REQ-FUNC-016: экспорт истории в CSV (UTF-8 с BOM и разделителем ';')");
}

void testAtomicFileStorageCrc32AndPerformance() {
    wchar_t temp_dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, temp_dir);
    std::wstring test_db = std::wstring(temp_dir) + L"parkuchet_test_lab5.db";
    DeleteFileW(test_db.c_str());
    DeleteFileW((test_db + L".bak").c_str());
    DeleteFileW((test_db + L".tmp").c_str());

    FileStorage fs(test_db);
    ParkingState st{};
    st.settings.capacity = 100;
    for (int i = 1; i <= 10000; ++i) {
        HistoryRecord h{};
        h.id = static_cast<uint64_t>(i);
        h.plate = "1000 AB-7";
        h.brand = "Geely Coolray";
        h.entry_min = makeEpochMinutes(2026, 12, 1, 8, 0);
        h.exit_min = makeEpochMinutes(2026, 12, 1, 10, 15);
        h.duration_min = 135;
        h.fee_kop = 600;
        st.history.push_back(h);
    }

    std::string err;
    auto t0 = std::chrono::steady_clock::now();
    bool saved1 = fs.saveAtomic(st, err);
    bool saved2 = fs.saveAtomic(st, err); // второй вызов создаёт .bak через ReplaceFileW
    ParkingState loaded{};
    bool loaded_ok = fs.load(loaded, err);
    auto t1 = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

    check(saved1 && saved2 && loaded_ok && loaded.history.size() == 10000 && ms < 1000,
          "REQ-REL-001 / REQ-PERF-001: атомарное сохранение + загрузка 10 000 записей < 1 с");
    std::cout << "       (замер 2x saveAtomic + load для 10 000 записей: " << ms << " мс)\n";

    // Имитация порчи байта в parkuchet.db -> проверка CRC32 и автовосстановление из .bak
    {
        std::fstream f(test_db, std::ios::in | std::ios::out | std::ios::binary);
        f.seekp(30);
        char corrupt = 'X';
        f.write(&corrupt, 1);
    }
    ParkingState recovered{};
    bool rec_ok = fs.load(recovered, err);
    check(rec_ok && fs.recoveredFromBackup() && recovered.history.size() == 10000,
          "ADR-0002: обнаружение битого CRC32 и автоматическое восстановление из .bak");

    DeleteFileW(test_db.c_str());
    DeleteFileW((test_db + L".bak").c_str());
    DeleteFileW((test_db + L".tmp").c_str());
}

void testSettingsValidationRangeReportsAndSerializer() {
    FakeClock clk(makeEpochMinutes(2026, 12, 8, 10, 0));
    InMemoryStorage store;
    TariffCalculator calc;
    ParkingService svc(store, clk, calc);
    std::string err;
    svc.loadInitialState(err);

    // Проверка парсера денежных значений BYN -> копейки
    int64_t kop = 0;
    bool parse_ok = parseBynToKopeks("2,50", kop) && kop == 250 &&
                    parseBynToKopeks("15.5", kop) && kop == 1550 &&
                    parseBynToKopeks("0", kop) && kop == 0 &&
                    !parseBynToKopeks("-1,00", kop) && !parseBynToKopeks("abc", kop);
    check(parse_ok, "UI/Core: разбор денежных сумм BYN в целые копейки без погрешностей");

    // Регистрируем 2 авто и проверяем запрет снижения вместимости ниже active.size() (BR-P02)
    auto s1 = svc.registerEntry("1111 AA-7", "Audi A4", makeEpochMinutes(2026, 12, 8, 8, 0));
    auto s2 = svc.registerEntry("2222 BB-7", "BMW X3", makeEpochMinutes(2026, 12, 8, 9, 0));
    check(s1.ok() && s2.ok(), "F04: регистрация двух активных сессий для проверки настроек");

    Settings bad_cap = svc.getSettings();
    bad_cap.capacity = 1;
    check(!svc.updateSettings(bad_cap).ok() && svc.updateSettings(bad_cap).code == ErrorCode::InvalidSettings,
          "BR-P02 / F09: запрет снижения вместимости меньше числа занятых мест");

    Settings bad_grace = svc.getSettings();
    bad_grace.tariff.grace_min = 65;
    check(!svc.updateSettings(bad_grace).ok(),
          "REQ-FUNC-013 / F09: отказ при льготном периоде > 60 мин");

    // Откат настроек при сбое saveAtomic
    Settings valid_next = svc.getSettings();
    valid_next.capacity = 80;
    store.fail_next_save = true;
    auto fail_set = svc.updateSettings(valid_next);
    check(!fail_set.ok() && fail_set.code == ErrorCode::StorageError && svc.getSettings().capacity == 50,
          "REQ-REL-001 / F09: откат updateSettings при сбое файлового хранилища");
    store.fail_next_save = false;

    // Завершаем выезды в разные даты и проверяем фильтрацию периода + совпадение отчёта (F08, F10, F14)
    clk.set(makeEpochMinutes(2026, 12, 8, 10, 30)); // 150 мин -> 3 дн. ч = 6,00 BYN
    auto e1 = svc.completeExit(s1.value.id, clk.nowMinutes());
    clk.set(makeEpochMinutes(2026, 12, 9, 10, 0));  // 25 ч (09:00 -> 10:00 след. дня): 15,00 (потолок) + 2,00 = 17,00 BYN
    auto e2 = svc.completeExit(s2.value.id, clk.nowMinutes());
    check(e1.ok() && e2.ok() && e1.value.fee_kop == 600 && e2.value.fee_kop == 1700,
          "F06 / F13: завершение двух сессий (дневная и многосуточная с потолком)");

    int64_t day1_from = makeEpochMinutes(2026, 12, 8, 0, 0);
    int64_t day1_to = makeEpochMinutes(2026, 12, 8, 23, 59);
    auto h_day1 = svc.getHistoryByRange(day1_from, day1_to);
    auto sum_day1 = svc.getSummaryForRange(day1_from, day1_to);
    std::string rep_day1 = ReportExporter::formatShiftReport(sum_day1, "2026-12-08");
    check(h_day1.size() == 1 && sum_day1.exits_count == 1 && sum_day1.revenue_kop == 600 &&
          rep_day1.find("6,00 BYN") != std::string::npos,
          "F08 / F10 / F14: фильтрация истории по диапазону дат и совпадение выручки со сменным отчётом");

    // Проверка отклонения неизвестной версии схемы в deserializeState
    ParkingState bad_out{};
    std::string parse_err;
    bool bad_ver = deserializeState("PARKUCHET-DB|99\nCRC32|00000000\n", bad_out, parse_err);
    check(!bad_ver, "ADR-0002: отклонение файла parkuchet.db с неподдерживаемой версией схемы");
}

} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);
    std::cout << "=== Автоматические тесты ядра и хранилища «ПаркУчёт» 1.0 ===\n";
    testBaseTariffExamples();
    testNightTariffAndDailyCap();
    testEntryValidationDuplicateCapacityAndSnapshot();
    testAtomicFileStorageCrc32AndPerformance();
    testSettingsValidationRangeReportsAndSerializer();
    std::cout << "=== Итого: пройдено " << g_passed << ", провалено " << g_failed << " ===\n";
    return g_failed == 0 ? 0 : 1;
}
