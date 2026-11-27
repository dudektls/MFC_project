#include "../ShoppingMall/ShopStore.h"

#include <iostream>
#include <stdexcept>

namespace
{
    int checks = 0;
    void Check(bool condition, const char* description)
    {
        ++checks;
        if (!condition)
            throw std::runtime_error(description);
    }
}

int main()
{
    try
    {
        ShopStore demo;
        Check(demo.CartTotal() == 89000, "reference cart total");
        Check(demo.Cart().at(1) == 1 && demo.Cart().at(3) == 2, "reference cart quantities");
        Check(FormatWon(0) == L"0원", "zero money format");
        Check(FormatWon(1234567890) == L"1,234,567,890원", "money grouping");
        Check(demo.Search(0, L"").size() == 3, "all products");
        Check(demo.Search(1, L"") == std::vector<int>{1}, "category filter");
        Check(demo.Search(0, L"티셔츠") == std::vector<int>{2}, "Korean substring search");
        Check(demo.Search(1, L"텀블러").empty(), "category and keyword intersection");
        Check(demo.Search(0, L"없는 상품").empty(), "no search results");

        std::wstring error;
        int orderId = -1;
        Check(!demo.PlaceOrder(L"test", orderId, error) && orderId == 0, "login required");
        Check(demo.CartTotal() == 89000 && demo.Orders().empty() && demo.FindProduct(1)->stock == 12,
            "failed order must not mutate state");
        Check(!demo.Login(L"student", L"wrong"), "bad credentials rejected");
        Check(!demo.IsLoggedIn(), "bad login does not authenticate");
        Check(demo.Login(L"student", L"1234"), "demo login");
        Check(demo.PlaceOrder(L"2026-11-27 10:00:00", orderId, error), "sample checkout");
        Check(orderId == 1 && demo.Orders().size() == 1, "order numbering");
        Check(demo.FindProduct(1)->stock == 11 && demo.FindProduct(3)->stock == 43, "stock deduction");
        Check(demo.Cart().empty() && demo.CartTotal() == 0, "cart cleared after checkout");
        Check(demo.Orders()[0].total == 89000 && demo.Orders()[0].lines.size() == 2, "receipt snapshot");
        Check(demo.Orders()[0].createdAt == L"2026-11-27 10:00:00", "receipt timestamp");
        Check(!demo.PlaceOrder(L"test", orderId, error), "empty cart rejected");

        ShopStore shop(false);
        Check(shop.Cart().empty(), "empty initial cart option");
        Check(!shop.AddToCart(999, 1, error), "unknown product rejected");
        Check(!shop.AddToCart(1, 0, error), "zero quantity rejected");
        Check(!shop.AddToCart(1, -1, error), "negative quantity rejected");
        Check(!shop.AddToCart(1, 1000, error), "excessive quantity rejected");
        Check(shop.AddToCart(1, 10, error), "add product");
        Check(!shop.AddToCart(1, 3, error) && shop.Cart().at(1) == 10, "cumulative stock guard");
        Check(shop.AddToCart(1, 2, error) && shop.Cart().at(1) == 12, "exact stock allowed");
        Check(shop.FindProduct(1)->stock == 12, "adding to cart does not deduct stock");
        Check(!shop.SetCartQuantity(1, 13, error) && shop.Cart().at(1) == 12, "invalid edit leaves cart intact");
        Check(shop.SetCartQuantity(1, 2, error) && shop.CartTotal() == 118000, "replace cart quantity");
        shop.RemoveFromCart(1);
        Check(shop.Cart().empty(), "remove cart line");
        shop.RemoveFromCart(999);
        Check(shop.Cart().empty(), "unknown removal is harmless");
        Check(shop.AddToCart(1, 12, error), "add full stock");
        Check(shop.Login(L"student", L"1234"), "login for second store");
        Check(shop.PlaceOrder(L"first", orderId, error), "full stock checkout");
        Check(shop.FindProduct(1)->stock == 0, "sold out stock");
        Check(!shop.AddToCart(1, 1, error), "sold out cannot be added");
        Check(shop.AddToCart(2, 1, error), "add next product");
        Check(shop.PlaceOrder(L"second", orderId, error) && orderId == 2, "sequential order id");
        Check(shop.Orders()[0].total == 708000 && shop.Orders()[0].lines[0].quantity == 12,
            "older receipt remains unchanged");
        shop.Logout();
        Check(!shop.IsLoggedIn(), "logout");
        Check(shop.AddToCart(3, 1, error), "guest cart permitted");
        Check(!shop.PlaceOrder(L"third", orderId, error) && shop.FindProduct(3)->stock == 45,
            "logout prevents checkout without changing stock");
        std::cout << "PASS: " << checks << " shopping logic checks\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
