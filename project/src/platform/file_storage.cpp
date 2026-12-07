#include "platform/file_storage.h"
#include "core/serializer.h"
#include <windows.h>

namespace parkuchet {

namespace {

class ScopedHandle {
public:
    explicit ScopedHandle(HANDLE h) : h_(h) {}
    ~ScopedHandle() {
        if (h_ != INVALID_HANDLE_VALUE && h_ != nullptr) {
            CloseHandle(h_);
        }
    }
    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;
    HANDLE get() const { return h_; }
    bool valid() const { return h_ != INVALID_HANDLE_VALUE && h_ != nullptr; }

private:
    HANDLE h_;
};

} // namespace

FileStorage::FileStorage(std::wstring db_path) : db_path_(std::move(db_path)) {}

bool FileStorage::ensureParentDirectory(const std::wstring& file_path) {
    size_t pos = file_path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return true;
    std::wstring dir = file_path.substr(0, pos);
    if (dir.empty()) return true;
    if (CreateDirectoryW(dir.c_str(), nullptr) != 0) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
}

bool FileStorage::readAllText(const std::wstring& path, std::string& out_text, bool& out_not_found) {
    out_not_found = false;
    ScopedHandle h(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!h.valid()) {
        DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) {
            out_not_found = true;
        }
        return false;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(h.get(), &size) || size.QuadPart < 0) {
        return false;
    }

    out_text.resize(static_cast<size_t>(size.QuadPart));
    DWORD total_read = 0;
    while (total_read < static_cast<DWORD>(out_text.size())) {
        DWORD chunk = 0;
        if (!ReadFile(h.get(), out_text.data() + total_read,
                      static_cast<DWORD>(out_text.size()) - total_read, &chunk, nullptr)) {
            return false;
        }
        if (chunk == 0) break;
        total_read += chunk;
    }
    out_text.resize(total_read);
    return true;
}

bool FileStorage::load(ParkingState& out_state, std::string& out_error) {
    recovered_from_backup_ = false;
    std::string primary_content;
    bool not_found = false;

    if (readAllText(db_path_, primary_content, not_found)) {
        if (deserializeState(primary_content, out_state, out_error)) {
            return true;
        }
        // Попытка восстановления из резервной копии .bak при повреждении CRC32 (ADR-0002)
        std::string bak_content;
        bool bak_not_found = false;
        std::string bak_err;
        if (readAllText(backupPath(), bak_content, bak_not_found) &&
            deserializeState(bak_content, out_state, bak_err)) {
            recovered_from_backup_ = true;
            out_error.clear();
            return true;
        }
        return false;
    }

    if (not_found) {
        // Первый запуск — создаём состояние с параметрами по умолчанию (SDD 010-deployment)
        out_state = ParkingState{};
        out_error.clear();
        return true;
    }

    out_error = "Не удалось открыть файл хранилища parkuchet.db.";
    return false;
}

bool FileStorage::saveAtomic(const ParkingState& state, std::string& out_error) {
    if (!ensureParentDirectory(db_path_)) {
        out_error = "Не удалось создать каталог хранения данных.";
        return false;
    }

    const std::string payload = serializeState(state);
    const std::wstring tmp_path = tempPath();
    const std::wstring bak_path = backupPath();

    {
        ScopedHandle h(CreateFileW(tmp_path.c_str(), GENERIC_WRITE, 0, nullptr,
                                   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (!h.valid()) {
            out_error = "Не удалось создать временный файл parkuchet.db.tmp.";
            return false;
        }

        DWORD written_total = 0;
        while (written_total < static_cast<DWORD>(payload.size())) {
            DWORD chunk = 0;
            if (!WriteFile(h.get(), payload.data() + written_total,
                           static_cast<DWORD>(payload.size()) - written_total, &chunk, nullptr)) {
                out_error = "Ошибка записи буфера во временный файл.";
                return false;
            }
            written_total += chunk;
        }

        if (!FlushFileBuffers(h.get())) {
            out_error = "Ошибка сброса кэша ОС на диск (FlushFileBuffers).";
            return false;
        }
    }

    DWORD attrs = GetFileAttributesW(db_path_.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) {
        if (!ReplaceFileW(db_path_.c_str(), tmp_path.c_str(), bak_path.c_str(),
                          REPLACEFILE_WRITE_THROUGH, nullptr, nullptr)) {
            out_error = "Ошибка атомарной замены файла (ReplaceFileW).";
            return false;
        }
    } else {
        if (!MoveFileExW(tmp_path.c_str(), db_path_.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            out_error = "Ошибка первичного сохранения файла (MoveFileExW).";
            return false;
        }
    }

    out_error.clear();
    return true;
}

} // namespace parkuchet
