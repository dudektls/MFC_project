#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

// MFC에 의존하지 않는 데이터/업무 로직. 금액은 정수 원 단위로 계산합니다.
struct Product
{
    int id;
    std::wstring name;
    int category; // 1: 전자기기, 2: 의류, 3: 생활용품
    std::int64_t price;
    int stock;
};

struct OrderLine
{
    std::wstring name;
    std::int64_t unitPrice;
    int quantity;
};

struct Order
{
    int id;
    std::wstring customer;
    std::wstring createdAt;
    std::vector<OrderLine> lines;
    std::int64_t total;
};

class ShopStore
{
public:
    explicit ShopStore(bool loadSampleCart = true);

    const std::vector<Product>& Products() const { return m_products; }
    const std::map<int, int>& Cart() const { return m_cart; }
    const std::vector<Order>& Orders() const { return m_orders; }
    const Product* FindProduct(int id) const;
    std::vector<int> Search(int category, const std::wstring& keyword) const;
    std::int64_t CartTotal() const;
    bool IsLoggedIn() const { return m_loggedIn; }

    bool Login(const std::wstring& id, const std::wstring& password);
    void Logout() { m_loggedIn = false; }
    bool AddToCart(int productId, int quantity, std::wstring& error);
    bool SetCartQuantity(int productId, int quantity, std::wstring& error);
    void RemoveFromCart(int productId);
    bool PlaceOrder(const std::wstring& createdAt, int& orderId, std::wstring& error);

private:
    std::vector<Product> m_products;
    std::map<int, int> m_cart;
    std::vector<Order> m_orders;
    bool m_loggedIn = false;
    int m_nextOrderId = 1;
};

std::wstring FormatWon(std::int64_t amount);
