#include "ShopStore.h"

#include <algorithm>
#include <cwctype>

namespace
{
    std::wstring Lower(std::wstring text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        return text;
    }
}

ShopStore::ShopStore(bool loadSampleCart)
    : m_products{
        {1, L"무선 이어폰", 1, 59000, 12},
        {2, L"후드 티셔츠", 2, 39000, 30},
        {3, L"텀블러", 3, 15000, 45}}
{
    if (loadSampleCart)
        m_cart = {{1, 1}, {3, 2}};
}

const Product* ShopStore::FindProduct(int id) const
{
    for (const auto& product : m_products)
        if (product.id == id)
            return &product;
    return nullptr;
}

std::vector<int> ShopStore::Search(int category, const std::wstring& keyword) const
{
    std::vector<int> result;
    const auto query = Lower(keyword);
    for (const auto& product : m_products)
    {
        if ((category == 0 || product.category == category) &&
            Lower(product.name).find(query) != std::wstring::npos)
            result.push_back(product.id);
    }
    return result;
}

std::int64_t ShopStore::CartTotal() const
{
    std::int64_t total = 0;
    for (const auto& entry : m_cart)
    {
        const auto* product = FindProduct(entry.first);
        if (product)
            total += product->price * entry.second;
    }
    return total;
}

bool ShopStore::Login(const std::wstring& id, const std::wstring& password)
{
    if (id != L"student" || password != L"1234")
        return false;
    m_loggedIn = true;
    return true;
}

bool ShopStore::SetCartQuantity(int productId, int quantity, std::wstring& error)
{
    error.clear();
    const auto* product = FindProduct(productId);
    if (!product)
        error = L"상품을 찾을 수 없습니다.";
    else if (quantity < 1 || quantity > 999)
        error = L"수량은 1~999 사이의 정수로 입력하세요.";
    else if (quantity > product->stock)
        error = L"재고가 부족합니다. 장바구니의 기존 수량도 확인하세요.";
    else
    {
        m_cart[productId] = quantity;
        return true;
    }
    return false;
}

bool ShopStore::AddToCart(int productId, int quantity, std::wstring& error)
{
    if (quantity < 1 || quantity > 999)
    {
        error = L"수량은 1~999 사이의 정수로 입력하세요.";
        return false;
    }
    const auto existing = m_cart.find(productId);
    const int current = existing == m_cart.end() ? 0 : existing->second;
    return SetCartQuantity(productId, current + quantity, error);
}

void ShopStore::RemoveFromCart(int productId)
{
    m_cart.erase(productId);
}

bool ShopStore::PlaceOrder(const std::wstring& createdAt, int& orderId, std::wstring& error)
{
    error.clear();
    orderId = 0;
    if (!m_loggedIn)
    {
        error = L"주문하려면 먼저 로그인하세요.";
        return false;
    }
    if (m_cart.empty())
    {
        error = L"장바구니에 상품을 담아 주세요.";
        return false;
    }

    Order order{m_nextOrderId, L"student", createdAt, {}, 0};
    // 모든 항목을 검증한 다음 한 번에 주문을 확정합니다.
    for (const auto& entry : m_cart)
    {
        const auto* product = FindProduct(entry.first);
        if (!product || entry.second < 1 || entry.second > product->stock)
        {
            error = L"재고가 부족한 상품이 있습니다. 장바구니를 확인하세요.";
            return false;
        }
        order.lines.push_back({product->name, product->price, entry.second});
        order.total += product->price * entry.second;
    }
    m_orders.push_back(order);
    for (auto& product : m_products)
    {
        const auto entry = m_cart.find(product.id);
        if (entry != m_cart.end())
            product.stock -= entry->second;
    }
    orderId = m_nextOrderId++;
    m_cart.clear();
    return true;
}

std::wstring FormatWon(std::int64_t amount)
{
    std::wstring digits = std::to_wstring(amount);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(static_cast<std::size_t>(i), L",");
    return digits + L"원";
}
