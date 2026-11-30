#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct Product { int id; std::wstring name; int category; std::int64_t price; int stock; };
struct OrderLine { int productId; std::wstring name; std::int64_t unitPrice; int quantity; };
struct Order
{
    int id;
    std::wstring customer;
    std::wstring createdAt;
    std::vector<OrderLine> lines;
    std::int64_t total;
};
struct Member { std::wstring id; std::string salt; std::string passwordHash; };

// 저장 모듈과 업무 로직의 공유 상태. UI에는 사용자별 읽기 전용 API만 제공합니다.
struct ShopState
{
    std::vector<Product> products;
    std::map<std::wstring, Member> members;
    std::map<std::wstring, std::map<int, int>> carts;
    std::vector<Order> orders;
    int nextOrderId = 1;
};
class FileStorage;
class ShopStore
{
public:
    ShopStore();
    ~ShopStore();
    ShopStore(const ShopStore&) = delete;
    ShopStore& operator=(const ShopStore&) = delete;
    // 앱 시작 시 호출합니다. 미호출 인스턴스는 테스트용 메모리 모드입니다.
    bool Open(const std::filesystem::path& directory, std::wstring& error);
    const std::vector<Product>& Products() const { return m_state.products; }
    const std::map<int, int>& Cart() const;
    std::vector<Order> Orders() const;
    const Product* FindProduct(int id) const;
    // 다른 회원을 포함한 모든 장바구니의 예약 수량을 제외한 남은 재고입니다.
    int AvailableStock(int productId) const;
    // 현재 회원이 이미 담은 수량을 포함한 장바구니 수량 상한입니다.
    int CartQuantityLimit(int productId) const;
    std::vector<int> Search(int category, const std::wstring& keyword) const;
    std::int64_t CartTotal() const;
    bool IsLoggedIn() const { return !m_currentUser.empty(); }
    const std::wstring& CurrentUser() const { return m_currentUser; }
    bool Register(const std::wstring& id, const std::wstring& password, std::wstring& error);
    bool Login(const std::wstring& id, const std::wstring& password, std::wstring& error);
    void Logout() { m_currentUser.clear(); }
    bool AddToCart(int productId, int quantity, std::wstring& error);
    bool SetCartQuantity(int productId, int quantity, std::wstring& error);
    bool RemoveFromCart(int productId, std::wstring& error);
    bool ClearCart(std::wstring& error);
    bool ResetStock(std::wstring& error);
    bool PlaceOrder(const std::wstring& createdAt, int& orderId, std::wstring& error);
private:
    ShopState m_state;
    std::wstring m_currentUser;
    std::unique_ptr<FileStorage> m_storage;
    bool RequireLogin(std::wstring& error) const;
    bool CommitShopping(ShopState&& next, std::wstring& error);
    int ReservedQuantity(int productId, const std::wstring& excludedUser = {}) const;
};
std::wstring FormatWon(std::int64_t amount);
