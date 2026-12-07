#pragma once

#include "core/interfaces.h"
#include <string>
#include <vector>

namespace parkuchet {

class ParkingService {
public:
    ParkingService(IStorage& storage, IClock& clock, ITariffCalculator& calculator);

    bool loadInitialState(std::string& out_error);

    static std::string normalizePlate(const std::string& raw);
    static bool isValidPlate(const std::string& normalized_plate);
    static bool isValidBrand(const std::string& brand);

    Result<Session> registerEntry(const std::string& raw_plate,
                                  const std::string& raw_brand,
                                  int64_t entry_min);

    Result<ExitPreview> previewExit(uint64_t session_id, int64_t exit_min) const;
    Result<HistoryRecord> completeExit(uint64_t session_id, int64_t exit_min);

    std::vector<Session> filterActive(const std::string& query) const;
    const std::vector<Session>& getActive() const { return state_.active; }
    const std::vector<HistoryRecord>& getHistory() const { return state_.history; }
    std::vector<HistoryRecord> getHistoryByRange(int64_t from_min, int64_t to_min) const;

    const Settings& getSettings() const { return state_.settings; }
    Result<Settings> updateSettings(const Settings& next_settings);

    ShiftSummary getShiftSummary() const;
    ShiftSummary getSummaryForRange(int64_t from_min, int64_t to_min) const;

private:
    IStorage& storage_;
    IClock& clock_;
    ITariffCalculator& calculator_;
    ParkingState state_;
};

} // namespace parkuchet
