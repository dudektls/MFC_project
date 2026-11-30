#include "FileStorage.h"
#include "PasswordHash.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>

namespace
{
    void Expect(std::istream& input, const char* expected)
    {
        std::string token;
        if (!(input >> token) || token != expected) throw std::runtime_error("Invalid record");
    }
    std::size_t Count(std::istream& input, std::size_t limit)
    {
        std::size_t count = 0;
        if (!(input >> count) || count > limit) throw std::runtime_error("Invalid count");
        return count;
    }
    std::wstring Text(std::istream& input, std::size_t limit)
    {
        std::string text;
        if (!(input >> std::quoted(text)) || text.size() > limit * 4) throw std::runtime_error("Invalid text");
        auto result = FromUtf8(text);
        if (result.empty() || result.size() > limit) throw std::runtime_error("Invalid text length");
        return result;
    }
    bool ValidMemberId(const std::wstring& id)
    {
        return id.size() >= 3 && id.size() <= 24 && std::all_of(id.begin(), id.end(),
            [](wchar_t ch) { return (ch >= L'a' && ch <= L'z') || (ch >= L'0' && ch <= L'9') || ch == L'_'; });
    }
    bool ValidHex(const std::string& text, std::size_t length)
    {
        return text.size() == length && std::all_of(text.begin(), text.end(),
            [](char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'); });
    }
    void End(std::istream& input)
    {
        Expect(input, "END"); input >> std::ws;
        if (!input.eof()) throw std::runtime_error("Trailing data");
    }
    std::ifstream Read(const std::filesystem::path& path)
    {
        if (std::filesystem::file_size(path) > 16 * 1024 * 1024) throw std::runtime_error("File too large");
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("Cannot read file");
        return input;
    }
    bool AtomicWrite(const std::filesystem::path& path, const std::string& text, std::wstring& error)
    {
        if (text.size() > 16 * 1024 * 1024)
        { error = L"저장 파일의 최대 크기(16MB)를 초과했습니다."; return false; }
        auto temporary = path; temporary += L".tmp";
        HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
        { error = L"임시 저장 파일을 만들 수 없습니다. 폴더 권한과 디스크 공간을 확인하세요."; return false; }
        DWORD written = 0;
        const bool ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
            written == text.size() && FlushFileBuffers(file);
        CloseHandle(file);
        if (!ok || !MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        {
            DeleteFileW(temporary.c_str());
            error = L"저장에 실패해 변경을 적용하지 않았습니다. 폴더 권한과 디스크 공간을 확인하세요.";
            return false;
        }
        return true;
    }
}
FileStorage::~FileStorage() { if (m_lock) CloseHandle(m_lock); }
bool FileStorage::Open(const std::filesystem::path& directory, std::wstring& error)
{
    error.clear();
    std::error_code code;
    if (m_lock) { error = L"이미 열린 저장소입니다."; return false; }
    if (directory.empty()) { error = L"데이터 저장 경로가 비어 있습니다."; return false; }
    std::filesystem::create_directories(directory, code);
    if (code) { error = L"데이터 폴더를 만들 수 없습니다."; return false; }
    m_directory = directory;
    HANDLE lock = CreateFileW((directory / L"shop.lock").c_str(), GENERIC_READ | GENERIC_WRITE,
        0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (lock == INVALID_HANDLE_VALUE)
    { error = L"같은 데이터 폴더를 사용하는 앱이 실행 중이거나 폴더에 접근할 수 없습니다."; return false; }
    m_lock = lock;
    return true;
}
bool FileStorage::Load(ShopState& state, std::wstring& error)
{
    error.clear();
    try
    {
        const auto membersPath = m_directory / L"members.txt", ordersPath = m_directory / L"orders.txt";
        const bool hasMembers = std::filesystem::exists(membersPath), hasOrders = std::filesystem::exists(ordersPath);
        if (!hasMembers && !hasOrders) return SaveMembers(state, error) && SaveShopping(state, error);
        if (!hasMembers) throw std::runtime_error("Missing members file");
        auto input = Read(membersPath);
        Expect(input, "MFC_SHOP_MEMBERS_V1");
        const auto memberCount = Count(input, 10000);
        for (std::size_t i = 0; i < memberCount; ++i)
        {
            Expect(input, "MEMBER");
            Member member{Text(input, 24), {}, {}};
            if (!(input >> member.salt >> member.passwordHash) || !ValidMemberId(member.id) ||
                !ValidHex(member.salt, 32) || !ValidHex(member.passwordHash, 64) ||
                !state.members.emplace(member.id, member).second) throw std::runtime_error("Invalid member");
        }
        End(input);
        if (!hasOrders)
        {
            if (!state.members.empty()) throw std::runtime_error("Missing orders file");
            return SaveShopping(state, error);
        }
        auto shopping = Read(ordersPath);
        Expect(shopping, "MFC_SHOP_ORDERS_V1"); Expect(shopping, "NEXT_ID");
        if (!(shopping >> state.nextOrderId) || state.nextOrderId < 1) throw std::runtime_error("Invalid next id");
        Expect(shopping, "STOCK");
        const auto stockCount = Count(shopping, state.products.size());
        const bool legacyCatalog = stockCount == 3 && state.products.size() == 7;
        if (stockCount != state.products.size() && !legacyCatalog) throw std::runtime_error("Missing stock");
        std::set<int> productIds;
        for (std::size_t i = 0; i < stockCount; ++i)
        {
            int id = 0, stock = 0;
            if (!(shopping >> id >> stock) || stock < 0 || !productIds.insert(id).second) throw std::runtime_error("Invalid stock");
            auto product = std::find_if(state.products.begin(), state.products.end(), [id](const Product& item) { return item.id == id; });
            if (product == state.products.end() || stock > product->stock) throw std::runtime_error("Unknown product or invalid stock");
            product->stock = stock;
        }
        // 초기 3개 상품 파일만 명시적으로 확장합니다. 임의의 누락/손상은 허용하지 않습니다.
        if (legacyCatalog && productIds != std::set<int>{1, 2, 3})
            throw std::runtime_error("Invalid legacy catalog");
        Expect(shopping, "CARTS");
        const auto cartCount = Count(shopping, state.members.size());
        for (std::size_t i = 0; i < cartCount; ++i)
        {
            Expect(shopping, "CART");
            const auto owner = Text(shopping, 24);
            if (!state.members.count(owner) || state.carts.count(owner)) throw std::runtime_error("Invalid cart owner");
            auto& cart = state.carts[owner];
            const auto lines = Count(shopping, state.products.size());
            for (std::size_t j = 0; j < lines; ++j)
            {
                int id = 0, quantity = 0;
                if (!(shopping >> id >> quantity) || !productIds.count(id) || quantity < 1 || quantity > 999 ||
                    !cart.emplace(id, quantity).second) throw std::runtime_error("Invalid cart line");
            }
        }
        Expect(shopping, "ORDERS");
        const auto orderCount = Count(shopping, 10000);
        std::set<int> orderIds;
        for (std::size_t i = 0; i < orderCount; ++i)
        {
            Expect(shopping, "ORDER");
            Order order{};
            if (!(shopping >> order.id) || order.id < 1 || order.id >= state.nextOrderId ||
                !orderIds.insert(order.id).second) throw std::runtime_error("Invalid order id");
            order.customer = Text(shopping, 24); order.createdAt = Text(shopping, 64);
            if (!state.members.count(order.customer) || !(shopping >> order.total) || order.total < 1) throw std::runtime_error("Invalid order");
            const auto lines = Count(shopping, state.products.size());
            if (!lines) throw std::runtime_error("Empty order");
            std::int64_t total = 0;
            std::set<int> lineIds;
            for (std::size_t j = 0; j < lines; ++j)
            {
                Expect(shopping, "LINE");
                OrderLine line{};
                if (!(shopping >> line.productId) || !productIds.count(line.productId) || !lineIds.insert(line.productId).second)
                    throw std::runtime_error("Invalid order product");
                line.name = Text(shopping, 100);
                if (!(shopping >> line.unitPrice >> line.quantity) || line.unitPrice < 1 || line.unitPrice > 1000000000 ||
                    line.quantity < 1 || line.quantity > 999) throw std::runtime_error("Invalid order line");
                total += line.unitPrice * line.quantity; order.lines.push_back(std::move(line));
            }
            if (total != order.total) throw std::runtime_error("Order total mismatch");
            state.orders.push_back(std::move(order));
        }
        End(shopping);
        shopping.close();
        // 기존 회원·주문·장바구니와 세 상품의 재고를 유지하고 새 상품만 추가합니다.
        // 교체 실패 시 원본 파일이 유지되며 다음 실행에서 다시 시도할 수 있습니다.
        if (legacyCatalog) return SaveShopping(state, error);
        return true;
    }
    catch (const std::exception&)
    {
        error = L"저장 파일을 읽을 수 없거나 형식이 올바르지 않습니다. 원본을 보존했습니다.\n데이터 폴더의 members.txt와 orders.txt를 확인하세요.";
        return false;
    }
}
bool FileStorage::SaveMembers(const ShopState& state, std::wstring& error) const try
{
    std::ostringstream output;
    output << "MFC_SHOP_MEMBERS_V1\n" << state.members.size() << '\n';
    for (const auto& entry : state.members)
        output << "MEMBER " << std::quoted(ToUtf8(entry.first)) << ' ' << entry.second.salt << ' ' << entry.second.passwordHash << '\n';
    output << "END\n";
    return AtomicWrite(m_directory / L"members.txt", output.str(), error);
}
catch (const std::exception&)
{ error = L"회원정보를 저장할 수 없습니다. 변경을 적용하지 않았습니다."; return false; }
bool FileStorage::SaveShopping(const ShopState& state, std::wstring& error) const try
{
    std::ostringstream output;
    output << "MFC_SHOP_ORDERS_V1\nNEXT_ID " << state.nextOrderId << "\nSTOCK " << state.products.size() << '\n';
    for (const auto& product : state.products) output << product.id << ' ' << product.stock << '\n';
    output << "CARTS " << state.carts.size() << '\n';
    for (const auto& entry : state.carts)
    {
        output << "CART " << std::quoted(ToUtf8(entry.first)) << ' ' << entry.second.size();
        for (const auto& line : entry.second) output << ' ' << line.first << ' ' << line.second;
        output << '\n';
    }
    output << "ORDERS " << state.orders.size() << '\n';
    for (const auto& order : state.orders)
    {
        output << "ORDER " << order.id << ' ' << std::quoted(ToUtf8(order.customer)) << ' ' << std::quoted(ToUtf8(order.createdAt))
            << ' ' << order.total << ' ' << order.lines.size() << '\n';
        for (const auto& line : order.lines)
            output << "LINE " << line.productId << ' ' << std::quoted(ToUtf8(line.name)) << ' ' << line.unitPrice << ' ' << line.quantity << '\n';
    }
    output << "END\n";
    return AtomicWrite(m_directory / L"orders.txt", output.str(), error);
}
catch (const std::exception&)
{ error = L"주문정보를 저장할 수 없습니다. 변경을 적용하지 않았습니다."; return false; }
