#include "../ShoppingMall/ShoppingMallDlg.h"
#include "../ShoppingMall/MembershipDlg.h"
#include "../ShoppingMall/OrdersDlg.h"
#include <fstream>
#include <stdexcept>
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// 자체 테스트 계정/폴더만 사용합니다. 실제 사용자 인증이나 데이터에는 접근하지 않습니다.
namespace
{
    int checks = 0, questionAnswer = IDYES;
    CString lastPrompt;
    const CString password = L"UiTestOnly!2026";
    void Check(bool condition, const char* message)
    { ++checks; if (!condition) throw std::runtime_error(message); }
    CString Text(CWnd& window, int id)
    { CString result; window.GetDlgItemText(id, result); return result; }

    class RegisterScenario : public CRegisterDlg
    {
        ShopStore& m_store;
        CString m_id, m_confirm;
    public:
        RegisterScenario(ShopStore& store, CWnd* parent, CString id, CString confirm = password)
            : CRegisterDlg(store, parent), m_store(store), m_id(std::move(id)), m_confirm(std::move(confirm)) {}
    protected:
        BOOL OnInitDialog() override
        {
            CRegisterDlg::OnInitDialog();
            SetDlgItemText(IDC_LOGIN_ID, m_id);
            SetDlgItemText(IDC_LOGIN_PASSWORD, password);
            SetDlgItemText(IDC_PASSWORD_CONFIRM, m_confirm);
            PostMessage(WM_COMMAND, IDOK);
            return TRUE;
        }
        void OnOK() override
        { CRegisterDlg::OnOK(); if (!m_store.IsLoggedIn()) EndDialog(IDCANCEL); }
    };
    class LoginScenario : public CLoginDlg
    {
        ShopStore& m_store;
        CString m_id, m_password;
    public:
        LoginScenario(ShopStore& store, CWnd* parent, CString id, CString pass = password)
            : CLoginDlg(store, parent), m_store(store), m_id(std::move(id)), m_password(std::move(pass)) {}
    protected:
        BOOL OnInitDialog() override
        {
            CLoginDlg::OnInitDialog();
            SetDlgItemText(IDC_LOGIN_ID, m_id);
            SetDlgItemText(IDC_LOGIN_PASSWORD, m_password);
            PostMessage(WM_COMMAND, IDOK);
            return TRUE;
        }
        void OnOK() override
        { CLoginDlg::OnOK(); if (!m_store.IsLoggedIn()) EndDialog(IDCANCEL); }
    };
    class TestWindow : public CShoppingMallDlg
    {
    public:
        explicit TestWindow(const std::filesystem::path& path) : CShoppingMallDlg(nullptr, path) {}
        ~TestWindow()
        {
            if (AfxGetApp()->m_pMainWnd == this) AfxGetApp()->m_pMainWnd = nullptr;
            if (GetSafeHwnd()) DestroyWindow();
        }
    };
}

class ShopUiTests
{
    static void Sync(CShoppingMallDlg& shop)
    { shop.RefreshCart(); shop.SetQuantity(1); shop.UpdateStatus(); }
    static void Click(CShoppingMallDlg& shop, int id)
    { shop.SendMessage(WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), reinterpret_cast<LPARAM>(shop.GetDlgItem(id)->GetSafeHwnd())); }
    static void Select(CShoppingMallDlg& shop, int row)
    {
        shop.m_products.SetItemState(-1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        shop.m_products.SetItemState(row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    static void SpinnerLayout(CShoppingMallDlg& shop)
    {
        const int pairs[][2] = {{IDC_QUANTITY_EDIT, IDC_QUANTITY_SPIN},
            {IDC_CART_QUANTITY_EDIT, IDC_CART_QUANTITY_SPIN}};
        for (const auto& pair : pairs)
        {
            CRect edit, spin, overlap;
            shop.GetDlgItem(pair[0])->GetWindowRect(&edit);
            shop.GetDlgItem(pair[1])->GetWindowRect(&spin);
            Check(!overlap.IntersectRect(&edit, &spin) && spin.Width() > 0 && spin.Height() > 0,
                "both quantity editors cannot cover their spinners");
            for (int quarter : {1, 3})
            {
                CPoint point(spin.CenterPoint().x, spin.top + spin.Height() * quarter / 4);
                shop.ScreenToClient(&point);
                const CWnd* hit = shop.ChildWindowFromPoint(point);
                Check(hit && hit->GetSafeHwnd() == shop.GetDlgItem(pair[1])->GetSafeHwnd(),
                    "both spinner arrow areas remain clickable without sibling coverage");
            }
        }
    }
    static void PressSpin(CShoppingMallDlg& shop, bool increase, bool cart = true)
    {
        auto& spin = cart ? shop.m_cartSpin : shop.m_spin;
        CRect client;
        spin.GetClientRect(&client);
        const LPARAM point = MAKELPARAM(client.Width() / 2,
            increase ? client.Height() / 4 : client.Height() * 3 / 4);
        spin.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, point);
        spin.SendMessage(WM_LBUTTONUP, 0, point);
    }
    static void History(CShoppingMallDlg& shop, const CString& total, const CString& product)
    {
        COrdersDlg history(shop.m_store, &shop);
        Check(history.Create(IDD_ORDERS_DIALOG, &shop) != FALSE, "create history dialog");
        auto* list = static_cast<CListCtrl*>(history.GetDlgItem(IDC_ORDER_LIST));
        Check(list->GetItemCount() == 1, "history contains only current user order");
        const auto detail = Text(history, IDC_ORDER_DETAILS);
        Check(detail.Find(total) >= 0 && detail.Find(product) >= 0, "selected order detail populated");
        history.DestroyWindow();
    }
public:
    static void Run()
    {
        const auto folder = std::filesystem::current_path() /
            (L"ui-tests-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64()));
        {
            TestWindow shop(folder);
            Check(shop.Create(IDD_SHOP_DIALOG) != FALSE, "create main dialog");
            shop.ShowWindow(SW_HIDE);
            Check(Text(shop, IDC_TOTAL) == L"합계: 0원" && shop.m_cart.GetCount() == 0 && shop.m_products.GetItemCount() == 7,
                "fresh UI has seven products and empty cart");
            SpinnerLayout(shop);
            RegisterScenario alice(shop.m_store, &shop, L"alice");
            Check(alice.DoModal() == IDOK, "registration dialog success");
            Sync(shop);
            Check(Text(shop, IDC_TITLE).Find(L"alice") >= 0 && Text(shop, IDC_LOGIN_BUTTON) == L"로그아웃", "current user UI");
            Check(!shop.GetDlgItem(IDC_REGISTER_BUTTON)->IsWindowEnabled(), "signup disabled while logged in");
            Select(shop, 0);
            Click(shop, IDC_ADD_BUTTON);
            Check(shop.m_store.CartTotal() == 59000 && Text(shop, IDC_TOTAL) == L"합계: 59,000원", "add button binding");
            Check(shop.m_products.GetItemText(0, 2) == L"11", "adding to cart immediately lowers displayed stock");
            Check(shop.m_cartQuantity.IsWindowEnabled() && Text(shop, IDC_CART_QUANTITY_EDIT) == L"1", "selected cart has separate quantity control");
            shop.SetDlgItemText(IDC_QUANTITY_EDIT, L"2");
            Check(shop.m_store.Cart().at(1) == 1, "new item quantity does not edit selected cart");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"2");
            Check(shop.m_store.Cart().at(1) == 2 && Text(shop, IDC_TOTAL) == L"합계: 118,000원", "edit instant total");
            Check(shop.m_products.GetItemText(0, 2) == L"10", "quantity edit immediately lowers displayed stock");
            shop.m_cartSpin.SetPos32(3);
            Check(shop.m_store.Cart().at(1) == 3 && Text(shop, IDC_TOTAL) == L"합계: 177,000원", "spin instant total");
            Check(shop.m_products.GetItemText(0, 2) == L"9", "spinner immediately updates displayed stock");
            PressSpin(shop, true);
            Check(shop.m_store.Cart().at(1) == 4 && Text(shop, IDC_TOTAL) == L"합계: 236,000원", "upper arrow mouse click increases quantity");
            PressSpin(shop, false);
            Check(shop.m_store.Cart().at(1) == 3 && Text(shop, IDC_TOTAL) == L"합계: 177,000원", "lower arrow mouse click decreases quantity");
            Check(shop.m_products.GetItemText(0, 2) == L"9", "decreasing quantity returns displayed stock");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"1");
            for (int expected = 2; expected <= 6; ++expected)
            {
                PressSpin(shop, true);
                Check(shop.m_store.Cart().at(1) == expected && shop.m_products.GetItemText(0, 2) == std::to_wstring(12 - expected).c_str(),
                    "consecutive upper clicks update quantity and stock by one");
            }
            for (int expected = 5; expected >= 1; --expected)
            {
                PressSpin(shop, false);
                Check(shop.m_store.Cart().at(1) == expected && shop.m_products.GetItemText(0, 2) == std::to_wstring(12 - expected).c_str(),
                    "consecutive lower clicks return stock by one");
            }
            PressSpin(shop, false);
            Check(shop.m_store.Cart().at(1) == 1, "spinner cannot decrease below one");
            // OS에서 큰 증가량을 제안해도 앱은 1만 반영하는지 실제 클릭으로 검사합니다.
            UDACCEL accelerated{0, 2};
            shop.m_cartSpin.SetAccel(1, &accelerated);
            PressSpin(shop, true);
            Check(shop.m_store.Cart().at(1) == 2, "accelerated click is normalized to one");
            UDACCEL singleStep{0, 1};
            shop.m_cartSpin.SetAccel(1, &singleStep);
            shop.m_cartQuantity.SendMessage(WM_KEYDOWN, VK_UP, 1);
            shop.m_cartQuantity.SendMessage(WM_KEYUP, VK_UP, 1);
            Check(shop.m_store.Cart().at(1) == 3, "keyboard up increases exactly one");
            shop.m_cartQuantity.SendMessage(WM_KEYDOWN, VK_DOWN, 1);
            shop.m_cartQuantity.SendMessage(WM_KEYUP, VK_DOWN, 1);
            Check(shop.m_store.Cart().at(1) == 2, "keyboard down decreases exactly one");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"3");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"99");
            Check(shop.m_store.Cart().at(1) == 12 && Text(shop, IDC_CART_QUANTITY_EDIT) == L"12", "cart edit clamps to stock limit");
            Check(shop.m_products.GetItemText(0, 2) == L"0" && !shop.m_spin.IsWindowEnabled(), "reserved all stock disables further additions");
            PressSpin(shop, true);
            Check(shop.m_store.Cart().at(1) == 12, "cart upper arrow stops at available total");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"0");
            Check(shop.m_store.Cart().at(1) == 1 && Text(shop, IDC_CART_QUANTITY_EDIT) == L"1", "zero edit clamps to one");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"");
            Check(shop.m_store.Cart().at(1) == 1, "empty edit preserves quantity");
            shop.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"2");
            LRESULT result = 0;
            shop.OnProductClicked(nullptr, &result);
            shop.SetDlgItemText(IDC_QUANTITY_EDIT, L"1");
            Check(shop.m_store.Cart().at(1) == 2 && shop.m_cart.GetCurSel() == LB_ERR, "product mode preserves cart");
            Select(shop, 2);
            Click(shop, IDC_ADD_BUTTON);
            Check(shop.m_store.CartTotal() == 133000, "multi item cart");
            Check(shop.m_products.GetItemText(0, 2) == L"10" && shop.m_products.GetItemText(2, 2) == L"44",
                "each cart item reserves its own stock");
            questionAnswer = IDNO;
            Click(shop, IDC_ORDER_BUTTON);
            Check(shop.m_store.Orders().empty() && shop.m_store.CartTotal() == 133000 && shop.m_store.FindProduct(1)->stock == 12,
                "cancel checkout preserves state");
            Check(shop.m_products.GetItemText(0, 2) == L"10" && shop.m_products.GetItemText(2, 2) == L"44",
                "cancel order keeps cart reservation");
            questionAnswer = IDYES;
            Click(shop, IDC_ORDER_BUTTON);
            Check(shop.m_store.Orders().size() == 1 && shop.m_store.Orders()[0].total == 133000, "confirm checkout UI");
            Check(shop.m_store.Cart().empty() && Text(shop, IDC_TOTAL) == L"합계: 0원", "checkout cart refresh");
            Check(shop.m_store.FindProduct(1)->stock == 10 && shop.m_products.GetItemText(0, 2) == L"10", "checkout stock refresh");
            Check(shop.m_products.GetItemText(2, 2) == L"44", "checkout does not deduct displayed stock twice");
            History(shop, L"133,000원", L"무선 이어폰");
            Select(shop, 1);
            shop.SetDlgItemText(IDC_QUANTITY_EDIT, L"2");
            Click(shop, IDC_ADD_BUTTON);
            Check(shop.m_store.CartTotal() == 78000, "alice remaining cart");
            Check(shop.m_products.GetItemText(1, 2) == L"28", "new cart after checkout reserves stock");
            Click(shop, IDC_LOGIN_BUTTON);
            Check(Text(shop, IDC_TOTAL) == L"합계: 0원" && shop.m_cart.GetCount() == 0, "logout hides cart UI");
            RegisterScenario duplicate(shop.m_store, &shop, L"ALICE");
            Check(duplicate.DoModal() == IDCANCEL && lastPrompt.Find(L"이미") >= 0, "duplicate signup UI");
            RegisterScenario mismatch(shop.m_store, &shop, L"bob", L"doesnotmatch");
            Check(mismatch.DoModal() == IDCANCEL && lastPrompt.Find(L"일치") >= 0, "password confirmation UI");
            RegisterScenario bob(shop.m_store, &shop, L"bob");
            Check(bob.DoModal() == IDOK, "second signup UI");
            Sync(shop);
            Check(shop.m_cart.GetCount() == 0 && shop.m_store.Orders().empty(), "user isolation UI");
            Check(shop.m_products.GetItemText(1, 2) == L"28", "other member sees shared available stock");
            Select(shop, 1);
            Click(shop, IDC_ADD_BUTTON);
            Click(shop, IDC_ORDER_BUTTON);
            Check(shop.m_store.Orders().size() == 1 && shop.m_store.Orders()[0].id == 2, "second user checkout");
            Check(shop.m_products.GetItemText(1, 2) == L"27", "other member purchase preserves first member reservation");
            History(shop, L"39,000원", L"후드 티셔츠");
            Click(shop, IDC_LOGIN_BUTTON);
            LoginScenario wrong(shop.m_store, &shop, L"alice", L"wrongpassword");
            Check(wrong.DoModal() == IDCANCEL && lastPrompt.Find(L"올바르지") >= 0, "wrong password UI");
            LoginScenario correct(shop.m_store, &shop, L"ALICE");
            Check(correct.DoModal() == IDOK, "saved member login UI");
            Sync(shop);
            Check(shop.m_store.CartTotal() == 78000 && shop.m_cart.GetCount() == 1, "account cart restored UI");
            History(shop, L"133,000원", L"무선 이어폰");
            shop.SetDlgItemText(IDC_SEARCH_EDIT, L"후드");
            Click(shop, IDC_SEARCH_BUTTON);
            Check(shop.m_products.GetItemCount() == 1 && shop.m_products.GetItemText(0, 0) == L"후드 티셔츠", "search UI");
            shop.SetDlgItemText(IDC_SEARCH_EDIT, L"없는 상품");
            Click(shop, IDC_SEARCH_BUTTON);
            Check(shop.m_products.GetItemCount() == 0, "empty search UI");
            shop.SetDlgItemText(IDC_SEARCH_EDIT, L"");
            shop.m_category.SetCurSel(1);
            shop.SendMessage(WM_COMMAND, MAKEWPARAM(IDC_CATEGORY, CBN_SELCHANGE),
                reinterpret_cast<LPARAM>(shop.m_category.GetSafeHwnd()));
            Check(shop.m_products.GetItemCount() == 3 && shop.m_products.GetItemText(0, 0) == L"무선 이어폰", "category change binding");
            shop.SetDlgItemText(IDC_SEARCH_EDIT, L"후드");
            Click(shop, IDC_SEARCH_BUTTON);
            Check(shop.m_products.GetItemCount() == 0, "category keyword intersection UI");
            shop.SetWindowPos(nullptr, 0, 0, 920, 600, SWP_NOMOVE | SWP_NOZORDER);
            CRect client;
            shop.GetClientRect(&client);
            for (const int id : {IDC_ORDER_BUTTON, IDC_EXIT_BUTTON, IDC_QUANTITY_EDIT, IDC_QUANTITY_SPIN, IDC_CLEAR_CART_BUTTON})
            {
                CRect control;
                shop.GetDlgItem(id)->GetWindowRect(&control);
                shop.ScreenToClient(&control);
                Check(control.left >= 0 && control.top >= 0 && control.right <= client.right && control.bottom <= client.bottom,
                    "resized controls remain inside client area");
            }
            SpinnerLayout(shop);
        }
        {
            TestWindow restored(folder);
            Check(restored.Create(IDD_SHOP_DIALOG) != FALSE, "recreate main dialog");
            restored.ShowWindow(SW_HIDE);
            Check(!restored.m_store.IsLoggedIn() && restored.m_cart.GetCount() == 0, "restart requires login");
            LoginScenario login(restored.m_store, &restored, L"alice");
            Check(login.DoModal() == IDOK, "login after restart");
            Sync(restored);
            Check(Text(restored, IDC_TOTAL) == L"합계: 78,000원", "cart restored after restart UI");
            Check(restored.m_products.GetItemText(0, 2) == L"10" && restored.m_products.GetItemText(1, 2) == L"27", "reserved stock restored UI");
            History(restored, L"133,000원", L"텀블러");
            restored.m_cart.SetCurSel(0);
            restored.OnCartSelection();
            Click(restored, IDC_REMOVE_BUTTON);
            Check(restored.m_cart.GetCount() == 0 && Text(restored, IDC_TOTAL) == L"합계: 0원", "remove button UI");
            Check(restored.m_products.GetItemText(1, 2) == L"29", "removal immediately returns reserved stock");
            Select(restored, 2);
            Click(restored, IDC_ADD_BUTTON);
            Click(restored, IDC_ORDER_BUTTON);
            Check(restored.m_store.Orders().size() == 2 && restored.m_store.Orders()[1].id == 3, "same user second purchase");
            COrdersDlg multiple(restored.m_store, &restored);
            Check(multiple.Create(IDD_ORDERS_DIALOG, &restored) != FALSE, "multiple orders dialog");
            auto* list = static_cast<CListCtrl*>(multiple.GetDlgItem(IDC_ORDER_LIST));
            Check(list->GetItemCount() == 2 && list->GetItemText(0, 0) == L"0003" &&
                Text(multiple, IDC_ORDER_DETAILS).Find(L"15,000원") >= 0, "latest order selected first");
            list->SetItemState(0, 0, LVIS_SELECTED | LVIS_FOCUSED);
            list->SetItemState(1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            Check(Text(multiple, IDC_ORDER_DETAILS).Find(L"133,000원") >= 0, "older order selection updates details");
            questionAnswer = IDNO;
            multiple.SendMessage(WM_COMMAND, MAKEWPARAM(IDC_RESET_STOCK, BN_CLICKED));
            Check(restored.m_store.FindProduct(1)->stock == 10, "cancel stock reset from history");
            questionAnswer = IDYES;
            multiple.SendMessage(WM_COMMAND, MAKEWPARAM(IDC_RESET_STOCK, BN_CLICKED));
            Check(restored.m_store.FindProduct(1)->stock == 12 && restored.m_store.Orders().size() == 2,
                "confirm stock reset from history preserves orders");
            multiple.DestroyWindow();
        }
        const auto limitedFolder = folder / L"stock-limits";
        {
            TestWindow limited(limitedFolder);
            Check(limited.Create(IDD_SHOP_DIALOG) != FALSE, "create stock limit scenario");
            Check(!limited.GetDlgItem(IDC_CLEAR_CART_BUTTON)->IsWindowEnabled(), "empty guest cart cannot be cleared");
            RegisterScenario other(limited.m_store, &limited, L"other");
            Check(other.DoModal() == IDOK, "create other stock reservation member");
            std::wstring error;
            Check(limited.m_store.AddToCart(1, 9, error), "other member reserves nine");
            limited.m_store.Logout();
            RegisterScenario buyer(limited.m_store, &limited, L"buyer");
            Check(buyer.DoModal() == IDOK, "create buyer");
            Sync(limited);
            Select(limited, 0);
            int low = 0, high = 0;
            limited.m_spin.GetRange32(low, high);
            Check(low == 1 && high == 3, "add spinner maximum is remaining three");
            PressSpin(limited, true, false);
            Check(Text(limited, IDC_QUANTITY_EDIT) == L"2", "add arrow increments by one");
            PressSpin(limited, true, false);
            PressSpin(limited, true, false);
            Check(Text(limited, IDC_QUANTITY_EDIT) == L"3", "add arrow cannot exceed three");
            limited.SetDlgItemText(IDC_QUANTITY_EDIT, L"4");
            Check(Text(limited, IDC_QUANTITY_EDIT) == L"3", "manual add input clamps four to three");
            limited.SetDlgItemText(IDC_QUANTITY_EDIT, L"");
            limited.OnQuantityFocusLost();
            Check(Text(limited, IDC_QUANTITY_EDIT) == L"1", "unfinished add input normalizes on focus loss");
            limited.SetDlgItemText(IDC_QUANTITY_EDIT, L"3");
            Click(limited, IDC_ADD_BUTTON);
            Check(limited.m_store.Cart().at(1) == 3 && limited.m_products.GetItemText(0, 2) == L"0", "add all remaining stock");
            Check(!limited.m_spin.IsWindowEnabled() && !limited.GetDlgItem(IDC_ADD_BUTTON)->IsWindowEnabled() &&
                Text(limited, IDC_QUANTITY_EDIT) == L"0", "sold out product disables additional quantity and add button");
            limited.m_cartSpin.GetRange32(low, high);
            Check(low == 1 && high == 3 && limited.m_cartSpin.IsWindowEnabled(), "cart can retain own three reserved items");
            PressSpin(limited, true);
            limited.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"4");
            Check(limited.m_store.Cart().at(1) == 3 && Text(limited, IDC_CART_QUANTITY_EDIT) == L"3", "cart mouse and direct input respect other member reservations");
            limited.SetDlgItemText(IDC_CART_QUANTITY_EDIT, L"2");
            Check(limited.m_store.AvailableStock(1) == 1 && limited.m_spin.IsWindowEnabled(), "decrease returns stock and reenables additions");
            Select(limited, 2);
            Click(limited, IDC_ADD_BUTTON);
            questionAnswer = IDNO;
            Click(limited, IDC_CLEAR_CART_BUTTON);
            Check(limited.m_store.Cart().size() == 2, "cancel clear preserves every cart line");
            questionAnswer = IDYES;
            Click(limited, IDC_CLEAR_CART_BUTTON);
            Check(limited.m_store.Cart().empty() && limited.m_cart.GetCount() == 0 && Text(limited, IDC_TOTAL) == L"합계: 0원", "clear removes entire cart and resets total");
            Check(limited.m_store.AvailableStock(1) == 3 && limited.m_store.AvailableStock(3) == 45,
                "clear returns all reserved quantities without touching other member");
            Check(!limited.GetDlgItem(IDC_CLEAR_CART_BUTTON)->IsWindowEnabled() && !limited.m_cartSpin.IsWindowEnabled(), "cleared cart controls disabled");
            Select(limited, 0);
            limited.m_spin.GetRange32(low, high);
            Check(high == 3, "clear recalculates add quantity limit");
        }
        {
            TestWindow reopened(limitedFolder);
            Check(reopened.Create(IDD_SHOP_DIALOG) != FALSE, "reopen cleared cart scenario");
            LoginScenario buyer(reopened.m_store, &reopened, L"buyer");
            Check(buyer.DoModal() == IDOK, "login after clear and restart");
            Sync(reopened);
            Check(reopened.m_store.Cart().empty() && reopened.m_store.AvailableStock(1) == 3, "cleared cart persists after restart");
        }
    }
};
class CUiTestApp : public CWinApp
{
    int m_result = 1;
public:
    int DoMessageBox(LPCTSTR prompt, UINT type, UINT) override
    { lastPrompt = prompt; return (type & MB_TYPEMASK) == MB_YESNO ? questionAnswer : IDOK; }
    BOOL InitInstance() override
    {
        INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_WIN95_CLASSES};
        InitCommonControlsEx(&controls);
        CWinApp::InitInstance();
        std::ofstream report("ui-tests-result.txt");
        try
        { ShopUiTests::Run(); report << "PASS: " << checks << " native MFC dialog integration checks\n"; m_result = 0; }
        catch (const std::exception& error)
        { report << "FAIL after " << checks << " checks: " << error.what() << '\n'; }
        return FALSE;
    }
    int ExitInstance() override { CWinApp::ExitInstance(); return m_result; }
};
CUiTestApp theUiTestApp;
