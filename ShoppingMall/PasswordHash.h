#pragma once
#include <string>
// PBKDF2-HMAC-SHA256, 무작위 16바이트 솔트, 600,000회, 32바이트 출력.
bool CreatePasswordHash(const std::wstring& password, std::string& salt, std::string& hash);
bool VerifyPassword(const std::wstring& password, const std::string& salt, const std::string& hash);
std::string ToUtf8(const std::wstring& text);
std::wstring FromUtf8(const std::string& text);
