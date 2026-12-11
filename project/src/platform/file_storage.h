#pragma once

#include "core/interfaces.h"
#include <string>

namespace parkuchet {

class FileStorage final : public IStorage {
public:
    explicit FileStorage(std::wstring db_path);

    bool load(ParkingState& out_state, std::string& out_error) override;
    bool saveAtomic(const ParkingState& state, std::string& out_error) override;

    bool recoveredFromBackup() const { return recovered_from_backup_; }
    const std::wstring& dbPath() const { return db_path_; }
    std::wstring backupPath() const { return db_path_ + L".bak"; }
    std::wstring tempPath() const { return db_path_ + L".tmp"; }

private:
    static bool readAllText(const std::wstring& path, std::string& out_text, bool& out_not_found);
    static bool ensureParentDirectory(const std::wstring& file_path);

    std::wstring db_path_;
    bool recovered_from_backup_ = false;
};

} // namespace parkuchet
