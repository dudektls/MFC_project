#include "ShopStore.h"
#include "FileStorage.h"
#include "PasswordHash.h"
#include <algorithm>
#include <climits>
#include <cwctype>

namespace
{
    std::wstring Lower(std::wstring text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        return text;
    }
    bool ValidId(const std::wstring& id)
    {
        return id.size() >= 3 && id.size() <= 24 &&
            std::all_of(id.begin(), id.end(), [](wchar_t ch)
            { return (ch >= L'a' && ch <= L'z') || (ch >= L'0' && ch <= L'9') || ch == L'_'; });
    }
}
ShopStore::ShopStore()
{
    m_state.products = {
        {1, L"무선 이어폰", 1, 59000, 12},
        {2, L"후드 티셔츠", 2, 39000, 30},
        {3, L"텀블러", 3, 15000, 45},
        {4, L"블루투스 스피커", 1, 49000, 18},
        {5, L"무선 마우스", 1, 25000, 25},
        {6, L"에코백", 2, 12000, 40},
        {7, L"머그컵", 3, 9000, 50}};
}
ShopStore::~ShopStore() = default;
bool ShopStore::Open(const std::filesystem::path& directory, std::wstring& error)
{
    error.clear();
    if (m_storage || IsLoggedIn() || !m_state.members.empty())
    { error = L"사용 중인 저장소를 다시 열 수 없습니다."; return false; }
    auto storage = std::make_unique<FileStorage>();
    ShopState loaded = m_state;
    if (!storage->Open(directory, error) || !storage->Load(loaded, error)) return false;
    m_state = std::move(loaded);
    m_storage = std::move(storage);
    return true;
}
const std::map<int, int>& ShopStore::Cart() const
{
    static const std::map<int, int> empty;
    const auto cart = m_state.carts.find(m_currentUser);
    return IsLoggedIn() && cart != m_state.carts.end() ? cart->second : empty;
}
std::vector<Order> ShopStore::Orders() const
{
    std::vector<Order> result;
    if (IsLoggedIn())
        for (const auto& order : m_state.orders)
            if (order.customer == m_currentUser) result.push_back(order);
    return result;
}
const Product* ShopStore::FindProduct(int id) const
{
    for (const auto& product : m_state.products)
        if (product.id == id) return &product;
    return nullptr;
}
int ShopStore::ReservedQuantity(int productId, const std::wstring& excludedUser) const
{
    int reserved = 0;
    for (const auto& cart : m_state.carts)
    {
        if (cart.first == excludedUser) continue;
        const auto line = cart.second.find(productId);
        if (line != cart.second.end()) reserved += line->second;
    }
    return reserved;
}
int ShopStore::AvailableStock(int productId) const
{
    const auto* product = FindProduct(productId);
    return product ? (std::max)(0, product->stock - ReservedQuantity(productId)) : 0;
}
int ShopStore::CartQuantityLimit(int productId) const
{
    const auto* product = FindProduct(productId);
    return product ? (std::clamp)(product->stock - ReservedQuantity(productId, m_currentUser), 0, 999) : 0;
}
std::vector<int> ShopStore::Search(int category, const std::wstring& keyword) const
{
    std::vector<int> result;
    const auto query = Lower(keyword);
    for (const auto& product : m_state.products)
        if ((category == 0 || product.category == category) &&
            Lower(product.name).find(query) != std::wstring::npos) result.push_back(product.id);
    return result;
}
std::int64_t ShopStore::CartTotal() const
{
    std::int64_t total = 0;
    for (const auto& entry : Cart())
        if (const auto* product = FindProduct(entry.first)) total += product->price * entry.second;
    return total;
}
bool ShopStore::Register(const std::wstring& id, const std::wstring& password, std::wstring& error)
{
    error.clear();
    const auto normalized = Lower(id);
    if (!ValidId(normalized)) error = L"아이디는 영문·숫자·밑줄로 3~24자 입력하세요.";
    else if (password.size() < 8 || password.size() > 64) error = L"비밀번호는 8~64자로 입력하세요.";
    else if (m_state.members.count(normalized)) error = L"이미 사용 중인 아이디입니다. (영문 대소문자 구분 없음)";
    else if (m_state.members.size() >= 10000) error = L"저장 가능한 회원 수를 초과했습니다.";
    else
    {
        Member member{normalized, {}, {}};
        if (!CreatePasswordHash(password, member.salt, member.passwordHash))
            error = L"비밀번호 처리에 실패했습니다. 다시 시도하세요.";
        else
        {
            ShopState next = m_state;
            next.members.emplace(normalized, std::move(member));
            if (m_storage && !m_storage->SaveMembers(next, error)) return false;
            m_state = std::move(next);
            return true;
        }
    }
    return false;
}
bool ShopStore::Login(const std::wstring& id, const std::wstring& password, std::wstring& error)
{
    error.clear();
    const auto member = m_state.members.find(Lower(id));
    if (password.size() < 8 || password.size() > 64 || member == m_state.members.end() ||
        !VerifyPassword(password, member->second.salt, member->second.passwordHash))
    { error = L"아이디 또는 비밀번호가 올바르지 않습니다."; return false; }
    m_currentUser = member->first;
    return true;
}
bool ShopStore::RequireLogin(std::wstring& error) const
{
    error.clear();
    if (IsLoggedIn()) return true;
    error = L"먼저 로그인하세요. 계정별로 장바구니와 주문내역을 보관합니다.";
    return false;
}
bool ShopStore::CommitShopping(ShopState&& next, std::wstring& error)
{
    if (m_storage && !m_storage->SaveShopping(next, error)) return false;
    m_state = std::move(next);
    return true;
}
bool ShopStore::SetCartQuantity(int productId, int quantity, std::wstring& error)
{
    if (!RequireLogin(error)) return false;
    const auto* product = FindProduct(productId);
    if (!product) error = L"상품을 찾을 수 없습니다.";
    else if (quantity < 1 || quantity > 999) error = L"수량은 1~999 사이의 정수로 입력하세요.";
    else if (quantity > CartQuantityLimit(productId))
        error = L"남은 재고가 부족합니다. 다른 회원의 장바구니에 확보된 수량도 반영됩니다.";
    else
    {
        ShopState next = m_state;
        next.carts[m_currentUser][productId] = quantity;
        return CommitShopping(std::move(next), error);
    }
    return false;
}
bool ShopStore::AddToCart(int productId, int quantity, std::wstring& error)
{
    if (!RequireLogin(error)) return false;
    if (quantity < 1 || quantity > 999)
    { error = L"수량은 1~999 사이의 정수로 입력하세요."; return false; }
    const auto existing = Cart().find(productId);
    const int current = existing == Cart().end() ? 0 : existing->second;
    return SetCartQuantity(productId, current + quantity, error);
}
bool ShopStore::RemoveFromCart(int productId, std::wstring& error)
{
    if (!RequireLogin(error)) return false;
    ShopState next = m_state;
    next.carts[m_currentUser].erase(productId);
    return CommitShopping(std::move(next), error);
}
bool ShopStore::ClearCart(std::wstring& error)
{
    if (!RequireLogin(error)) return false;
    if (Cart().empty()) return true;
    ShopState next = m_state;
    next.carts[m_currentUser].clear();
    return CommitShopping(std::move(next), error);
}
bool ShopStore::ResetStock(std::wstring& error)
{
    if (!RequireLogin(error)) return false;
    const ShopStore defaults;
    ShopState next = m_state;
    for (auto& product : next.products)
        if (const auto* initial = defaults.FindProduct(product.id)) product.stock = initial->stock;
    return CommitShopping(std::move(next), error);
}
bool ShopStore::PlaceOrder(const std::wstring& createdAt, int& orderId, std::wstring& error)
{
    orderId = 0;
    if (!RequireLogin(error)) return false;
    if (Cart().empty()) error = L"장바구니에 상품을 담아 주세요.";
    else if (createdAt.empty() || createdAt.size() > 64) error = L"주문일시가 올바르지 않습니다.";
    else if (m_state.nextOrderId == INT_MAX || m_state.orders.size() >= 10000)
        error = L"저장 가능한 주문 수를 초과했습니다.";
    if (!error.empty()) return false;
    Order order{m_state.nextOrderId, m_currentUser, createdAt, {}, 0};
    for (const auto& entry : Cart())
    {
        const auto* product = FindProduct(entry.first);
        if (!product || entry.second < 1 ||
            entry.second > (std::max)(0, product->stock - ReservedQuantity(entry.first, m_currentUser)))
        { error = L"재고가 부족한 상품이 있습니다. 수량을 줄이거나 삭제하세요."; return false; }
        order.lines.push_back({product->id, product->name, product->price, entry.second});
        order.total += product->price * entry.second;
    }
    ShopState next = m_state;
    next.orders.push_back(order);
    for (auto& product : next.products)
    {
        const auto entry = Cart().find(product.id);
        if (entry != Cart().end()) product.stock -= entry->second;
    }
    next.carts[m_currentUser].clear();
    // 장바구니 예약을 해제하면서 실물 재고를 차감하므로 남은 재고가 중복 차감되지 않습니다.
    ++next.nextOrderId;
    // 주문/재고/장바구니를 같은 파일에 저장한 뒤에만 메모리 상태를 교체합니다.
    if (!CommitShopping(std::move(next), error)) return false;
    orderId = order.id;
    return true;
}
std::wstring FormatWon(std::int64_t amount)
{
    std::wstring digits = std::to_wstring(amount);
    for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3)
        digits.insert(static_cast<std::size_t>(i), L",");
    return digits + L"원";
}
