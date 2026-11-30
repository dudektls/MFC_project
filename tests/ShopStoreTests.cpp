#include "../ShoppingMall/ShopStore.h"
#include "../ShoppingMall/PasswordHash.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace
{
    int checks = 0;
    const std::wstring password = L"TestOnly!2026";
    void Check(bool condition, const char* description)
    {
        ++checks;
        if (!condition) throw std::runtime_error(description);
    }
    std::string ReadAll(const std::filesystem::path& path)
    {
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("Cannot read test file");
        return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    }
    void Write(const std::filesystem::path& path, const std::string& text)
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        output << text;
        if (!output) throw std::runtime_error("Cannot write test file");
    }
    void Login(ShopStore& store, const std::wstring& id)
    {
        std::wstring error;
        Check(store.Login(id, password, error), "test account login");
        Check(error.empty(), "successful login clears error");
    }
    struct FileBlock
    {
        HANDLE handle;
        explicit FileBlock(const std::filesystem::path& path)
            : handle(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr))
        { if (handle == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot block test file"); }
        ~FileBlock() { CloseHandle(handle); }
    };

    void NewProductsTests()
    {
        ShopStore store;
        std::wstring error;
        int order = 0;
        Check(store.Products().size() == 7 && store.Cart().empty() && store.CartTotal() == 0,
            "seven products and empty initial cart");
        Check(store.Register(L"cataloguser", password, error), "new member for catalog test");
        Login(store, L"cataloguser");
        Check(store.Cart().empty(), "new member starts without sample items");
        for (int id : {4, 5, 6, 7})
            Check(store.AddToCart(id, 1, error), "added product can be purchased");
        Check(store.CartTotal() == 95000 && store.Cart().size() == 4, "new product prices total");
        Check(store.PlaceOrder(L"catalog", order, error), "new products checkout");
        Check(store.FindProduct(4)->stock == 17 && store.FindProduct(5)->stock == 24 &&
            store.FindProduct(6)->stock == 39 && store.FindProduct(7)->stock == 49, "new product stock deduction");
        Check(store.ResetStock(error), "reset all seven products");
        Check(store.FindProduct(4)->stock == 18 && store.FindProduct(5)->stock == 25 &&
            store.FindProduct(6)->stock == 40 && store.FindProduct(7)->stock == 50 && store.Orders().size() == 1,
            "reset restores added products without removing history");
    }

    void MemoryTests()
    {
        ShopStore store;
        std::wstring error;
        int orderId = -1;
        Check(store.Cart().empty() && store.Orders().empty(), "guest cannot see private data");
        Check(!store.AddToCart(1, 1, error), "guest cart changes rejected");
        Check(!store.RemoveFromCart(1, error), "guest removal rejected");
        Check(!store.PlaceOrder(L"now", orderId, error) && orderId == 0, "guest order rejected");
        Check(store.Search(0, L"").size() == 7, "seven products");
        Check(store.Search(1, L"") == std::vector<int>({1, 4, 5}), "electronics category filter");
        Check(store.Search(2, L"") == std::vector<int>({2, 6}), "clothing category filter");
        Check(store.Search(3, L"") == std::vector<int>({3, 7}), "home category filter");
        Check(store.Search(0, L"티셔츠") == std::vector<int>{2}, "Korean search");
        Check(store.Search(1, L"텀블러").empty(), "category and keyword intersection");
        Check(store.Search(0, L"없는 상품").empty(), "no search results");
        Check(FormatWon(0) == L"0원" && FormatWon(1234567890) == L"1,234,567,890원", "money formatting");
        Check(!store.Register(L"ab", password, error), "short id rejected");
        Check(!store.Register(L"has space", password, error), "spaces in id rejected");
        Check(!store.Register(L"한글아이디", password, error), "unsupported id characters rejected");
        Check(!store.Register(std::wstring(25, L'a'), password, error), "long id rejected");
        Check(!store.Register(L"alice", L"1234", error), "short password rejected");
        Check(!store.Register(L"alice", std::wstring(65, L'x'), error), "long password rejected");
        Check(store.Register(L"Alice", password, error), "registration");
        Check(!store.IsLoggedIn(), "registration does not implicitly authenticate core");
        Check(!store.Register(L"ALICE", password, error), "case insensitive duplicate rejected");
        Check(store.Register(L"bob", password, error), "second account");
        Check(!store.Login(L"alice", L"wrongpass", error) && !store.IsLoggedIn(), "wrong password rejected");
        Check(!store.Login(L"unknown", password, error), "unknown user rejected");
        Login(store, L"ALICE");
        Check(store.CurrentUser() == L"alice", "canonical current user");
        Check(!store.AddToCart(999, 1, error), "unknown product rejected");
        Check(!store.AddToCart(1, 0, error), "zero quantity rejected");
        Check(!store.AddToCart(1, -1, error), "negative quantity rejected");
        Check(!store.AddToCart(1, 1000, error), "quantity bound");
        Check(store.AddToCart(1, 10, error), "add ten");
        Check(store.AvailableStock(1) == 2, "cart immediately reserves remaining stock");
        Check(!store.AddToCart(1, 3, error) && store.Cart().at(1) == 10, "cumulative stock guard");
        Check(store.AddToCart(1, 2, error) && store.Cart().at(1) == 12, "exact stock accepted");
        Check(store.AvailableStock(1) == 0, "full cart reserves all stock");
        Check(!store.SetCartQuantity(1, 13, error) && store.Cart().at(1) == 12, "failed change preserves cart");
        Check(store.SetCartQuantity(1, 1, error), "replace quantity");
        Check(store.AvailableStock(1) == 11, "decreasing quantity returns stock");
        Check(store.AddToCart(3, 2, error) && store.CartTotal() == 89000, "reference total");
        Check(store.SetCartQuantity(3, 3, error) && store.CartTotal() == 104000, "immediate total calculation");
        Check(store.AvailableStock(3) == 42, "quantity edit updates remaining stock");
        Check(store.RemoveFromCart(3, error) && store.CartTotal() == 59000, "remove line");
        Check(store.AvailableStock(3) == 45, "removal returns full stock");
        Check(store.RemoveFromCart(999, error), "unknown removal harmless");
        Check(store.AddToCart(3, 2, error), "restore reference cart");
        Check(store.FindProduct(1)->stock == 12 && store.AvailableStock(1) == 11,
            "on-hand stock and available stock tracked separately");
        store.Logout();
        Check(store.Cart().empty() && store.Orders().empty(), "logout hides data");
        Login(store, L"bob");
        Check(store.Cart().empty(), "bob cannot see alice cart");
        Check(store.AvailableStock(1) == 11, "reservation survives logout and applies to other users");
        Check(!store.PlaceOrder(L"now", orderId, error), "empty order rejected");
        Check(!store.AddToCart(1, 12, error), "another user cannot take reserved stock");
        Check(store.AddToCart(1, 11, error), "bob can reserve all remaining stock");
        store.Logout();
        Login(store, L"alice");
        Check(store.CartTotal() == 89000, "alice cart restored after account switch");
        Check(!store.PlaceOrder(L"", orderId, error), "empty timestamp rejected");
        Check(store.PlaceOrder(L"2026-11-27 12:00:00", orderId, error) && orderId == 1, "alice order");
        Check(store.AvailableStock(1) == 0 && store.AvailableStock(3) == 43,
            "checkout does not deduct reserved stock twice");
        Check(store.Cart().empty() && store.FindProduct(1)->stock == 11 && store.FindProduct(3)->stock == 43,
            "order clears own cart and deducts stock");
        Check(store.Orders().size() == 1 && store.Orders()[0].customer == L"alice" && store.Orders()[0].total == 89000,
            "correct order owner and total");
        store.Logout();
        Login(store, L"bob");
        Check(store.Orders().empty() && store.Cart().at(1) == 11, "bob data isolation");
        Check(!store.AddToCart(1, 1, error) && store.Cart().at(1) == 11 && store.FindProduct(1)->stock == 11,
            "additional reservation cannot oversell");
        Check(store.SetCartQuantity(1, 11, error), "own reserved quantity remains valid at zero available");
        Check(store.PlaceOrder(L"now", orderId, error) && orderId == 2, "globally unique order number");
        Check(store.FindProduct(1)->stock == 0 && !store.AddToCart(1, 1, error), "sold out guard");
        Check(store.AvailableStock(1) == 0, "sold out available quantity is zero");
        Check(store.Orders().size() == 1 && store.Orders()[0].customer == L"bob", "bob sees only own order");
        Login(store, L"alice");
        Check(store.Orders().size() == 1 && store.Orders()[0].total == 89000 && store.Orders()[0].lines[0].quantity == 1,
            "old receipt snapshot preserved");
    }

    void PersistenceTests(const std::filesystem::path& root)
    {
        const auto folder = root / L"한글 경로";
        std::wstring error;
        int number = 0;
        {
            ShopStore store;
            Check(store.Open(folder, error), "initialize new storage");
            Check(std::filesystem::exists(folder / L"members.txt") && std::filesystem::exists(folder / L"orders.txt"), "files created");
            ShopStore second;
            Check(!second.Open(folder, error), "simultaneous storage access rejected");
            Check(store.Register(L"alice", password, error), "persist alice");
            Check(store.Register(L"bob", password, error), "persist bob");
            const auto members = ReadAll(folder / L"members.txt");
            Check(members.find("TestOnly!2026") == std::string::npos, "no plaintext passwords");
            std::istringstream parser(members);
            std::string header, tag, id, salt1, salt2, hash1, hash2;
            int count = 0;
            parser >> header >> count >> tag >> id >> salt1 >> hash1 >> tag >> id >> salt2 >> hash2;
            Check(salt1 != salt2 && hash1 != hash2, "same password has distinct salted hashes");
            Login(store, L"alice");
            Check(store.AddToCart(1, 1, error) && store.AddToCart(3, 2, error), "persistent cart changes");
            Check(store.PlaceOrder(L"2026-11-27 12:00:00", number, error) && number == 1, "persistent order");
            Check(store.AddToCart(3, 1, error), "alice remaining cart");
            Login(store, L"bob");
            Check(store.AddToCart(2, 2, error), "persist bob cart");
            Check(store.AvailableStock(2) == 28 && store.AvailableStock(3) == 42, "reservation snapshot before restart");
        }
        {
            ShopStore store;
            Check(store.Open(folder, error), "reopen saved storage");
            Check(!store.IsLoggedIn() && store.Cart().empty() && store.Orders().empty(), "session not auto restored");
            Login(store, L"alice");
            Check(store.CartTotal() == 15000 && store.Cart().at(3) == 1, "alice cart survives restart");
            const auto orders = store.Orders();
            Check(orders.size() == 1 && orders[0].total == 89000 && orders[0].createdAt == L"2026-11-27 12:00:00",
                "order survives restart");
            Check(orders[0].lines[0].name == L"무선 이어폰" && orders[0].lines[1].name == L"텀블러", "UTF8 product names");
            Check(store.FindProduct(1)->stock == 11 && store.FindProduct(3)->stock == 43, "stock survives restart");
            Check(store.AvailableStock(2) == 28 && store.AvailableStock(3) == 42, "reservations survive restart");
            Login(store, L"bob");
            Check(store.CartTotal() == 78000 && store.Orders().empty(), "account isolation after restart");
            Check(store.PlaceOrder(L"second", number, error) && number == 2, "order sequence survives restart");
        }
        {
            ShopStore store;
            Check(store.Open(folder, error), "third process state");
            Login(store, L"alice");
            const auto beforeMembers = ReadAll(folder / L"members.txt");
            {
                FileBlock block(folder / L"members.txt");
                Check(!store.Register(L"charlie", password, error), "failed member save reported");
            }
            Check(ReadAll(folder / L"members.txt") == beforeMembers, "member file preserved after save failure");
            Check(!store.Login(L"charlie", password, error), "failed registration not committed in memory");
            const auto beforeOrders = ReadAll(folder / L"orders.txt");
            const auto beforeTotal = store.CartTotal();
            {
                FileBlock block(folder / L"orders.txt");
                Check(!store.AddToCart(2, 1, error) && store.CartTotal() == beforeTotal, "failed add rolls back memory");
                Check(!store.SetCartQuantity(3, 2, error) && store.Cart().at(3) == 1, "failed quantity save rolls back");
                Check(!store.RemoveFromCart(3, error) && store.Cart().at(3) == 1, "failed removal rolls back");
                Check(!store.PlaceOrder(L"third", number, error) && number == 0, "failed order save reported");
                Check(store.AvailableStock(3) == 42, "failed writes preserve reservation count");
                Check(store.FindProduct(3)->stock == 43 && store.Orders().size() == 1 && store.CartTotal() == beforeTotal,
                    "failed checkout keeps stock order and cart consistent");
            }
            Check(ReadAll(folder / L"orders.txt") == beforeOrders, "order file preserved after save failure");
            Check(!store.PlaceOrder(std::wstring(1, static_cast<wchar_t>(0xD800)), number, error), "invalid Unicode save rejected safely");
            Check(store.FindProduct(3)->stock == 43, "invalid Unicode cannot mutate stock");
            Check(store.PlaceOrder(L"third", number, error) && number == 3, "successful retry keeps next order id");
            Check(store.AvailableStock(3) == 42, "successful checkout keeps available stock stable");
        }
        {
            ShopStore store;
            Check(store.Open(folder, error), "final reopen after failed writes");
            Login(store, L"alice");
            Check(store.Orders().size() == 2 && store.Cart().empty() && store.FindProduct(3)->stock == 42,
                "retry persisted consistently");
            Login(store, L"bob");
            Check(store.Orders().size() == 1 && store.Orders()[0].total == 78000, "other user preserved");
        }

        {
            const auto resetFolder = root / L"reset-stock";
            {
                ShopStore store;
                Check(store.Open(resetFolder, error), "open reset test storage");
                Check(store.Register(L"resetuser", password, error), "register reset user");
                Login(store, L"resetuser");
                Check(store.AddToCart(1, 3, error) && store.PlaceOrder(L"reset order", number, error), "order before reset");
                Check(store.AddToCart(1, 2, error), "reservation before reset");
                { FileBlock block(resetFolder / L"orders.txt");
                  Check(!store.ResetStock(error) && store.FindProduct(1)->stock == 9, "failed reset preserves stock"); }
                Check(store.ResetStock(error), "reset succeeds");
                Check(store.FindProduct(1)->stock == 12 && store.AvailableStock(1) == 10 && store.Cart().at(1) == 2 && store.Orders().size() == 1, "reset preserves reservations and order history");
            }
            {
                ShopStore store;
                Check(store.Open(resetFolder, error), "reopen reset state");
                Login(store, L"resetuser");
                Check(store.FindProduct(1)->stock == 12 && store.AvailableStock(1) == 10 && store.Cart().at(1) == 2 && store.Orders().size() == 1, "reset and reservations survive restart");
            }
        }

        const auto originalOrders = ReadAll(folder / L"orders.txt");
        const auto originalMembers = ReadAll(folder / L"members.txt");
        // 이전 버전에서 허용했던 초과 장바구니는 지우지 않고, 수량 조정으로 복구합니다.
        const auto legacy = root / L"legacy-carts";
        std::filesystem::create_directories(legacy);
        auto legacyOrders = originalOrders;
        const std::string emptyAlice = "CART \"alice\" 0", emptyBob = "CART \"bob\" 0";
        legacyOrders.replace(legacyOrders.find(emptyAlice), emptyAlice.size(), "CART \"alice\" 1 1 12");
        legacyOrders.replace(legacyOrders.find(emptyBob), emptyBob.size(), "CART \"bob\" 1 1 2");
        Write(legacy / L"members.txt", originalMembers);
        Write(legacy / L"orders.txt", legacyOrders);
        {
            ShopStore old;
            Check(old.Open(legacy, error), "legacy cart file loads without data loss");
            Login(old, L"alice");
            Check(old.Cart().at(1) == 12 && old.AvailableStock(1) == 0, "legacy over-reservation never displays negative stock");
            Check(!old.PlaceOrder(L"legacy", number, error), "legacy over-reserved checkout rejected");
            Check(old.SetCartQuantity(1, 9, error), "legacy cart can be reduced to remaining allowance");
            Check(old.PlaceOrder(L"legacy", number, error) && old.FindProduct(1)->stock == 2 && old.AvailableStock(1) == 0,
                "legacy repair respects other user reservation");
            Login(old, L"bob");
            Check(old.PlaceOrder(L"legacy-bob", number, error) && old.FindProduct(1)->stock == 0,
                "other reserved cart can still checkout");
        }
        const auto malformed = [&](const std::wstring& name, const std::string& orders, const std::string& members)
        {
            const auto directory = root / name;
            std::filesystem::create_directories(directory);
            Write(directory / L"members.txt", members);
            Write(directory / L"orders.txt", orders);
            ShopStore store;
            Check(!store.Open(directory, error), "malformed storage rejected");
            Check(!error.empty(), "load error explained");
            Check(ReadAll(directory / L"orders.txt") == orders && ReadAll(directory / L"members.txt") == members,
                "malformed originals never overwritten");
        };
        malformed(L"bad-header", "INVALID\n", originalMembers);
        malformed(L"truncated", originalOrders.substr(0, originalOrders.size() / 2), originalMembers);
        malformed(L"trailing", originalOrders + "garbage", originalMembers);
        malformed(L"bad-members", originalOrders, "MFC_SHOP_MEMBERS_V1\n-1\nEND\n");
        auto invalidUtf8 = originalOrders;
        const auto korean = invalidUtf8.find(ToUtf8(L"무선 이어폰"));
        Check(korean != std::string::npos, "Korean fixture exists");
        invalidUtf8[korean] = static_cast<char>(0xFF);
        malformed(L"bad-utf8", invalidUtf8, originalMembers);
        auto wrongTotal = originalOrders;
        const auto totalPosition = wrongTotal.find("89000 2");
        Check(totalPosition != std::string::npos, "receipt fixture exists");
        wrongTotal.replace(totalPosition, 7, "89001 2");
        malformed(L"wrong-total", wrongTotal, originalMembers);
        auto unknownOwner = originalOrders;
        const auto owner = unknownOwner.find("\"alice\"");
        Check(owner != std::string::npos, "test fixture owner exists");
        unknownOwner.replace(owner, 7, "\"ghost\"");
        malformed(L"unknown-owner", unknownOwner, originalMembers);
        const auto missing = root / L"missing-members";
        std::filesystem::create_directories(missing);
        Write(missing / L"orders.txt", originalOrders);
        ShopStore store;
        Check(!store.Open(missing, error) && !std::filesystem::exists(missing / L"members.txt"), "missing member file not silently recreated");
    }
    void ClearCartTests(const std::filesystem::path& root)
    {
        const auto directory = root / L"clear-cart";
        std::wstring error;
        {
            ShopStore store;
            Check(store.Open(directory, error), "open clear cart test store");
            Check(!store.ClearCart(error), "guest cannot clear cart");
            Check(store.Register(L"alice", password, error) && store.Register(L"bob", password, error), "create clear cart members");
            Login(store, L"bob");
            Check(store.AddToCart(1, 9, error), "reserve other member stock");
            Login(store, L"alice");
            Check(store.CartQuantityLimit(1) == 3 && store.AvailableStock(1) == 3, "quantity limit excludes other member reservations");
            Check(!store.AddToCart(1, 4, error) && store.AddToCart(1, 3, error), "model rejects adding four when three remain");
            Check(store.CartQuantityLimit(1) == 3 && store.AvailableStock(1) == 0, "cart limit includes own reservation");
            Check(store.AddToCart(3, 2, error), "add second line for clear");
            const auto original = ReadAll(directory / L"orders.txt");
            {
                FileBlock block(directory / L"orders.txt");
                Check(!store.ClearCart(error), "clear reports save failure");
                Check(store.Cart().size() == 2 && store.Cart().at(1) == 3 && store.AvailableStock(1) == 0,
                    "failed clear preserves cart and reservations");
                Check(ReadAll(directory / L"orders.txt") == original, "failed clear preserves saved data");
            }
            Check(store.ClearCart(error) && store.Cart().empty() && store.CartTotal() == 0, "clear all cart lines atomically");
            Check(store.AvailableStock(1) == 3 && store.AvailableStock(3) == 45 && store.FindProduct(1)->stock == 12,
                "clear releases reservations without changing on-hand stock");
            Check(store.ClearCart(error), "empty clear succeeds");
        }
        ShopStore restored;
        Check(restored.Open(directory, error), "reload cleared cart");
        Login(restored, L"alice");
        Check(restored.Cart().empty() && restored.Orders().empty(), "clear persists and does not create order");
        Login(restored, L"bob");
        Check(restored.Cart().at(1) == 9 && restored.AvailableStock(1) == 3, "clear preserves other member cart after restart");
    }
    void CatalogMigrationTests(const std::filesystem::path& root)
    {
        const auto source = root / L"한글 경로";
        const auto members = ReadAll(source / L"members.txt");
        auto oldOrders = ReadAll(source / L"orders.txt");
        const auto stockStart = oldOrders.find("STOCK 7\n");
        const auto cartsStart = oldOrders.find("CARTS ", stockStart);
        Check(stockStart != std::string::npos && cartsStart != std::string::npos, "catalog migration fixture");
        std::istringstream stocks(oldOrders.substr(stockStart, cartsStart - stockStart));
        std::string tag;
        int count = 0;
        stocks >> tag >> count;
        std::ostringstream legacyStock;
        legacyStock << "STOCK 3\n";
        for (int i = 0; i < count; ++i)
        {
            int id = 0, quantity = 0;
            stocks >> id >> quantity;
            if (id <= 3) legacyStock << id << ' ' << quantity << '\n';
        }
        oldOrders.replace(stockStart, cartsStart - stockStart, legacyStock.str());
        const std::string emptyCart = "CART \"alice\" 0";
        const auto aliceCart = oldOrders.find(emptyCart);
        Check(aliceCart != std::string::npos, "old cart fixture");
        oldOrders.replace(aliceCart, emptyCart.size(), "CART \"alice\" 1 3 1");
        const auto directory = root / L"three-to-seven";
        std::filesystem::create_directories(directory);
        Write(directory / L"members.txt", members);
        Write(directory / L"orders.txt", oldOrders);
        std::wstring error;
        {
            FileBlock block(directory / L"orders.txt");
            ShopStore failed;
            Check(!failed.Open(directory, error), "migration write failure reported");
            Check(ReadAll(directory / L"orders.txt") == oldOrders && ReadAll(directory / L"members.txt") == members,
                "failed migration preserves original files");
        }
        {
            ShopStore migrated;
            Check(migrated.Open(directory, error), "load and migrate old three-product file");
            Check(migrated.Products().size() == 7 && ReadAll(directory / L"orders.txt").find("STOCK 7\n") != std::string::npos,
                "migration persists seven products");
            Check(ReadAll(directory / L"members.txt") == members, "migration preserves member credentials");
            Login(migrated, L"alice");
            Check(migrated.Orders().size() == 2 && migrated.Orders()[0].total == 89000,
                "migration preserves previous receipts");
            Check(migrated.Cart().at(3) == 1 && migrated.CartTotal() == 15000, "migration preserves existing cart");
            Check(migrated.FindProduct(1)->stock == 11 && migrated.FindProduct(2)->stock == 28 &&
                migrated.FindProduct(3)->stock == 42 && migrated.AvailableStock(3) == 41,
                "migration preserves old stock and reservations");
            Check(migrated.AvailableStock(4) == 18 && migrated.AvailableStock(5) == 25 &&
                migrated.AvailableStock(6) == 40 && migrated.AvailableStock(7) == 50,
                "migration initializes only new stock");
            Check(migrated.AddToCart(4, 2, error), "new product available after migration");
            int order = 0;
            Check(migrated.PlaceOrder(L"after migration", order, error) && order == 4,
                "order numbering continues after migration");
        }
        {
            ShopStore reopened;
            Check(reopened.Open(directory, error), "reopen migrated file");
            Login(reopened, L"alice");
            Check(reopened.Cart().empty() && reopened.Orders().size() == 3 && reopened.Orders().back().total == 113000,
                "new orders and cart persist after migration");
            Check(reopened.FindProduct(3)->stock == 41 && reopened.FindProduct(4)->stock == 16,
                "new and existing stock persist together");
        }
        const auto broken = root / L"invalid-partial-catalog";
        std::filesystem::create_directories(broken);
        auto incomplete = oldOrders;
        const auto third = incomplete.find("3 42\n");
        Check(third != std::string::npos, "partial catalog fixture");
        incomplete.replace(third, 5, "4 18\n");
        Write(broken / L"members.txt", members);
        Write(broken / L"orders.txt", incomplete);
        ShopStore invalid;
        Check(!invalid.Open(broken, error), "partial catalog is not silently treated as legacy");
        Check(ReadAll(broken / L"orders.txt") == incomplete, "invalid catalog file preserved");
    }
}

int main()
{
    try
    {
        MemoryTests();
        NewProductsTests();
        const auto root = std::filesystem::current_path() /
            (L"store-tests-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64()));
        PersistenceTests(root);
        ClearCartTests(root);
        CatalogMigrationTests(root);
        Check(FromUtf8(ToUtf8(L"한글 테스트")) == L"한글 테스트", "Unicode conversion roundtrip");
        Check(VerifyPassword(L"한글Test!2026", "000102030405060708090a0b0c0d0e0f",
            "4fd7c8b6aa033aab8841168754a75357f31f6f31bfcdfdff74594985cba12f9e"),
            "PBKDF2 UTF8 independent hashlib vector");
        std::cout << "PASS: " << checks << " shopping, account and persistence checks\n";
        std::cout << "Fixtures kept in: " << root.filename().string() << '\n';
        return 0;
    }
    catch (const std::exception& error)
    { std::cerr << "FAIL: " << error.what() << '\n'; return 1; }
}
