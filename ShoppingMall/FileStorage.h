#pragma once
#include "ShopStore.h"
class FileStorage
{
public:
    FileStorage() = default;
    ~FileStorage();
    FileStorage(const FileStorage&) = delete;
    FileStorage& operator=(const FileStorage&) = delete;
    bool Open(const std::filesystem::path& directory, std::wstring& error);
    bool Load(ShopState& state, std::wstring& error);
    bool SaveMembers(const ShopState& state, std::wstring& error) const;
    bool SaveShopping(const ShopState& state, std::wstring& error) const;
private:
    std::filesystem::path m_directory;
    void* m_lock = nullptr;
};
