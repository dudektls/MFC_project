#include "PasswordHash.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <stdexcept>
#include <vector>
#pragma comment(lib, "bcrypt.lib")

std::string ToUtf8(const std::wstring& text)
{
    if (text.empty()) return {};
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (!length) throw std::runtime_error("Invalid Unicode");
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(),
        static_cast<int>(text.size()), result.data(), length, nullptr, nullptr);
    return result;
}
std::wstring FromUtf8(const std::string& text)
{
    if (text.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (!length) throw std::runtime_error("Invalid UTF-8");
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), result.data(), length);
    return result;
}
namespace
{
    std::string Hex(const unsigned char* bytes, std::size_t length)
    {
        constexpr char digits[] = "0123456789abcdef";
        std::string result;
        for (std::size_t i = 0; i < length; ++i)
        { result += digits[bytes[i] >> 4]; result += digits[bytes[i] & 15]; }
        return result;
    }
    bool Decode(const std::string& text, std::vector<unsigned char>& bytes)
    {
        if (text.size() % 2) return false;
        const auto digit = [](char ch) -> int
        { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1; };
        for (std::size_t i = 0; i < text.size(); i += 2)
        {
            const int high = digit(text[i]), low = digit(text[i + 1]);
            if (high < 0 || low < 0) return false;
            bytes.push_back(static_cast<unsigned char>(high * 16 + low));
        }
        return true;
    }
    bool Derive(const std::wstring& password, const std::vector<unsigned char>& salt, std::array<unsigned char, 32>& output)
    {
        BCRYPT_ALG_HANDLE algorithm = nullptr;
        if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0) return false;
        std::string utf8;
        try { utf8 = ToUtf8(password); }
        catch (...) { BCryptCloseAlgorithmProvider(algorithm, 0); return false; }
        const NTSTATUS status = BCryptDeriveKeyPBKDF2(algorithm,
            reinterpret_cast<PUCHAR>(utf8.data()), static_cast<ULONG>(utf8.size()),
            const_cast<PUCHAR>(salt.data()), static_cast<ULONG>(salt.size()), 600000,
            output.data(), static_cast<ULONG>(output.size()), 0);
        SecureZeroMemory(utf8.data(), utf8.size());
        BCryptCloseAlgorithmProvider(algorithm, 0);
        return status >= 0;
    }
}
bool CreatePasswordHash(const std::wstring& password, std::string& salt, std::string& hash)
{
    std::vector<unsigned char> bytes(16);
    std::array<unsigned char, 32> output{};
    if (BCryptGenRandom(nullptr, bytes.data(), static_cast<ULONG>(bytes.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0 ||
        !Derive(password, bytes, output)) return false;
    salt = Hex(bytes.data(), bytes.size()); hash = Hex(output.data(), output.size());
    return true;
}
bool VerifyPassword(const std::wstring& password, const std::string& salt, const std::string& hash)
{
    if (salt.size() != 32 || hash.size() != 64) return false;
    std::vector<unsigned char> saltBytes, expected;
    if (!Decode(salt, saltBytes) || !Decode(hash, expected)) return false;
    std::array<unsigned char, 32> actual{};
    if (!Derive(password, saltBytes, actual)) return false;
    unsigned char difference = 0;
    for (std::size_t i = 0; i < actual.size(); ++i) difference |= actual[i] ^ expected[i];
    return difference == 0;
}
