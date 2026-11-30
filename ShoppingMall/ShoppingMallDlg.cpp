#include "ShoppingMallDlg.h"
#include "MembershipDlg.h"
#include "OrdersDlg.h"
#include <shlobj.h>

#include <algorithm>

namespace
{
    CString Won(std::int64_t amount) { return CString(FormatWon(amount).c_str()); }
    bool ParseQuantity(const CString& text, int& quantity)
    {
        quantity = 0;
        if (text.IsEmpty()) return false;
        for (int i = 0; i < text.GetLength(); ++i)
        {
            if (text[i] < L'0' || text[i] > L'9') return false;
            quantity = (std::min)(1000, quantity * 10 + text[i] - L'0');
        }
        return true;
    }
}

BEGIN_MESSAGE_MAP(CShoppingMallDlg, CDialogEx)
    ON_BN_CLICKED(IDC_SEARCH_BUTTON, &CShoppingMallDlg::OnSearch)
    ON_CBN_SELCHANGE(IDC_CATEGORY, &CShoppingMallDlg::OnSearch)
    ON_BN_CLICKED(IDC_LOGIN_BUTTON, &CShoppingMallDlg::OnLogin)
    ON_BN_CLICKED(IDC_REGISTER_BUTTON, &CShoppingMallDlg::OnRegister)
    ON_EN_CHANGE(IDC_CART_QUANTITY_EDIT, &CShoppingMallDlg::OnQuantityEdited)
    ON_EN_CHANGE(IDC_QUANTITY_EDIT, &CShoppingMallDlg::OnAddQuantityEdited)
    ON_EN_KILLFOCUS(IDC_QUANTITY_EDIT, &CShoppingMallDlg::OnQuantityFocusLost)
    ON_EN_KILLFOCUS(IDC_CART_QUANTITY_EDIT, &CShoppingMallDlg::OnQuantityFocusLost)
    ON_NOTIFY(UDN_DELTAPOS, IDC_QUANTITY_SPIN, &CShoppingMallDlg::OnQuantityStep)
    ON_NOTIFY(UDN_DELTAPOS, IDC_CART_QUANTITY_SPIN, &CShoppingMallDlg::OnQuantityStep)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_PRODUCT_LIST, &CShoppingMallDlg::OnProductSelection)
    ON_NOTIFY(NM_CLICK, IDC_PRODUCT_LIST, &CShoppingMallDlg::OnProductClicked)
    ON_BN_CLICKED(IDC_ADD_BUTTON, &CShoppingMallDlg::OnAddToCart)
    ON_BN_CLICKED(IDC_REMOVE_BUTTON, &CShoppingMallDlg::OnRemoveFromCart)
    ON_BN_CLICKED(IDC_CLEAR_CART_BUTTON, &CShoppingMallDlg::OnClearCart)
    ON_BN_CLICKED(IDC_CHANGE_BUTTON, &CShoppingMallDlg::OnChangeQuantity)
    ON_LBN_SELCHANGE(IDC_CART_LIST, &CShoppingMallDlg::OnCartSelection)
    ON_BN_CLICKED(IDC_ORDER_BUTTON, &CShoppingMallDlg::OnOrder)
    ON_BN_CLICKED(IDC_HISTORY_BUTTON, &CShoppingMallDlg::OnHistory)
    ON_BN_CLICKED(IDC_EXIT_BUTTON, &CShoppingMallDlg::OnExit)
    ON_WM_CLOSE()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_PAINT()
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

CShoppingMallDlg::CShoppingMallDlg(CWnd* parent, std::filesystem::path directory)
    : CDialogEx(IDD_SHOP_DIALOG, parent),
      m_whiteBrush(RGB(255, 255, 255)), m_headerBrush(RGB(230, 232, 234)),
      m_dataDirectory(std::move(directory))
{
}

void CShoppingMallDlg::DoDataExchange(CDataExchange* dx)
{
    CDialogEx::DoDataExchange(dx);
    DDX_Control(dx, IDC_CATEGORY, m_category);
    DDX_Control(dx, IDC_SEARCH_EDIT, m_search);
    DDX_Control(dx, IDC_PRODUCT_LIST, m_products);
    DDX_Control(dx, IDC_CART_LIST, m_cart);
    DDX_Control(dx, IDC_QUANTITY_EDIT, m_quantity);
    DDX_Control(dx, IDC_QUANTITY_SPIN, m_spin);
    DDX_Control(dx, IDC_CART_QUANTITY_EDIT, m_cartQuantity);
    DDX_Control(dx, IDC_CART_QUANTITY_SPIN, m_cartSpin);
}

BOOL CShoppingMallDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    std::wstring storageError;
    if (m_dataDirectory.empty())
    {
        PWSTR localData = nullptr;
        if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &localData)))
        {
            AfxMessageBox(L"사용자 데이터 폴더를 찾을 수 없습니다.", MB_ICONERROR);
            EndDialog(IDCANCEL);
            return FALSE;
        }
        m_dataDirectory = std::filesystem::path(localData) / L"MfcShoppingMall";
        CoTaskMemFree(localData);
    }
    if (!m_store.Open(m_dataDirectory, storageError))
    {
        AfxMessageBox((storageError + L"\n\n저장 폴더: " + m_dataDirectory.wstring()).c_str(), MB_ICONERROR);
        EndDialog(IDCANCEL);
        return FALSE;
    }
    CClientDC dc(this);
    m_dpi = dc.GetDeviceCaps(LOGPIXELSX);
    m_font.CreatePointFont(130, L"맑은 고딕");
    m_boldFont.CreateFont(-MulDiv(14, m_dpi, 72), 0, 0, 0, FW_BOLD, FALSE, FALSE, 0,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"맑은 고딕");
    m_smallFont.CreatePointFont(90, L"맑은 고딕");
    for (CWnd* child = GetWindow(GW_CHILD); child; child = child->GetNextWindow())
        child->SetFont(&m_font);
    const int boldIds[] = {IDC_TITLE, IDC_CART_HEADER, IDC_TOTAL, IDC_ADD_BUTTON, IDC_ORDER_BUTTON};
    for (int id : boldIds)
        GetDlgItem(id)->SetFont(&m_boldFont);
    GetDlgItem(IDC_STATUS)->SetFont(&m_smallFont);

    m_category.AddString(L"카테고리 (전체)");
    m_category.AddString(L"전자기기");
    m_category.AddString(L"의류");
    m_category.AddString(L"생활용품");
    m_category.SetCurSel(0);
    m_search.SetCueBanner(L"검색어 입력");
    m_search.SetLimitText(100);
    m_quantity.SetLimitText(3);
    m_spin.SetBuddy(&m_quantity);
    m_spin.SetRange32(1, 999);
    UDACCEL singleStep{0, 1};
    m_spin.SetAccel(1, &singleStep); // 길게 눌러도 매번 1씩만 변경합니다.
    m_spin.SetPos32(1);
    m_cartQuantity.SetLimitText(3);
    m_cartSpin.SetBuddy(&m_cartQuantity);
    m_cartSpin.SetRange32(1, 999);
    m_cartSpin.SetAccel(1, &singleStep);

    m_products.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    m_products.SetBkColor(RGB(255, 255, 255));
    m_products.SetTextBkColor(RGB(255, 255, 255));
    m_products.InsertColumn(0, L"상품명", LVCFMT_LEFT, 350);
    m_products.InsertColumn(1, L"가격", LVCFMT_CENTER, 180);
    m_products.InsertColumn(2, L"남은 재고", LVCFMT_CENTER, 170);
    m_products.GetHeaderCtrl()->SetFont(&m_boldFont);
    m_rowHeight.Create(1, MulDiv(46, m_dpi, 96), ILC_COLOR32, 1, 1);
    m_products.SetImageList(&m_rowHeight, LVSIL_SMALL);
    m_cart.SetItemHeight(0, MulDiv(40, m_dpi, 96));
    SetIcon(AfxGetApp()->LoadStandardIcon(IDI_APPLICATION), TRUE);
    SetIcon(AfxGetApp()->LoadStandardIcon(IDI_APPLICATION), FALSE);

    RECT workArea{};
    SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);
    CRect windowRect(0, 0, MulDiv(1152, m_dpi, 96), MulDiv(672, m_dpi, 96));
    AdjustWindowRectEx(&windowRect, GetStyle(), FALSE, GetExStyle());
    SetWindowPos(nullptr, 0, 0,
        (std::min)(windowRect.Width(), static_cast<int>(workArea.right - workArea.left - 20)),
        (std::min)(windowRect.Height(), static_cast<int>(workArea.bottom - workArea.top - 20)),
        SWP_NOMOVE | SWP_NOZORDER);
    CenterWindow();
    m_ready = true;
    CRect client;
    GetClientRect(&client);
    Layout(client.Width(), client.Height());
    RefreshProducts();
    RefreshCart();
    UpdateStatus();
    return TRUE;
}

void CShoppingMallDlg::Layout(int cx, int cy)
{
    if (!m_ready)
        return;
    const auto move = [this, cx, cy](int id, int x, int y, int width, int height)
    {
        GetDlgItem(id)->MoveWindow(MulDiv(x, cx, 1152), MulDiv(y, cy, 672),
            MulDiv(width, cx, 1152), MulDiv(height, cy, 672));
    };
    move(IDC_TITLE, 18, 7, 500, 36);
    move(IDC_CATEGORY, 30, 73, 240, 230); // 높이는 펼친 목록까지 포함합니다.
    move(IDC_SEARCH_EDIT, 285, 73, 528, 46);
    move(IDC_SEARCH_BUTTON, 828, 73, 113, 46);
    move(IDC_LOGIN_BUTTON, 972, 73, 145, 46);
    move(IDC_PRODUCT_LIST, 30, 141, 784, 386);
    move(IDC_CART_HEADER, 844, 141, 274, 49);
    move(IDC_CART_LIST, 844, 189, 274, 207);
    move(IDC_CART_QUANTITY_LABEL, 850, 403, 100, 38);
    move(IDC_CART_QUANTITY_EDIT, 955, 403, 105, 38);
    move(IDC_CART_QUANTITY_SPIN, 1064, 403, 48, 38);
    m_cartSpin.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    move(IDC_TOTAL, 844, 461, 274, 38);
    move(IDC_REMOVE_BUTTON, 844, 500, 80, 28);
    move(IDC_CHANGE_BUTTON, 928, 500, 90, 28);
    move(IDC_CLEAR_CART_BUTTON, 1022, 500, 96, 28);
    GetDlgItem(IDC_REMOVE_BUTTON)->SetWindowText(L"삭제");
    for (int id : {IDC_REMOVE_BUTTON, IDC_CHANGE_BUTTON, IDC_CLEAR_CART_BUTTON})
        GetDlgItem(id)->SetFont(&m_smallFont);
    move(IDC_QUANTITY_LABEL, 365, 548, 61, 46);
    // 입력칸 안에 겹쳐 두면 편집 컨트롤의 다시 그리기가 화살표를 가립니다.
    // buddy는 값만 연결하고 위치/크기는 서로 겹치지 않게 직접 배치합니다.
    move(IDC_QUANTITY_EDIT, 428, 548, 76, 46);
    move(IDC_QUANTITY_SPIN, 508, 548, 44, 46);
    m_spin.SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    move(IDC_ADD_BUTTON, 573, 548, 241, 46);
    move(IDC_ORDER_BUTTON, 844, 548, 129, 46);
    move(IDC_HISTORY_BUTTON, 988, 548, 130, 46);
    move(IDC_EXIT_BUTTON, 972, 610, 146, 43);
    move(IDC_REGISTER_BUTTON, 30, 548, 170, 46);
    move(IDC_STATUS, 30, 610, 920, 43);
    CRect listClient;
    m_products.GetClientRect(&listClient);
    const int width = listClient.Width() - GetSystemMetrics(SM_CXVSCROLL) - 4;
    m_products.SetColumnWidth(0, width * 51 / 100);
    m_products.SetColumnWidth(1, width * 25 / 100);
    m_products.SetColumnWidth(2, width - width * 51 / 100 - width * 25 / 100);
    Invalidate(FALSE);
}

void CShoppingMallDlg::RefreshProducts()
{
    const int previous = SelectedProductId();
    CString keyword;
    m_search.GetWindowText(keyword);
    keyword.Trim();
    const auto matches = m_store.Search(m_category.GetCurSel(), keyword.GetString());
    m_refreshingProducts = true;
    m_products.SetRedraw(FALSE);
    m_products.DeleteAllItems();
    int selection = 0;
    for (int id : matches)
    {
        const auto* product = m_store.FindProduct(id);
        const int row = m_products.InsertItem(m_products.GetItemCount(), product->name.c_str());
        m_products.SetItemData(row, static_cast<DWORD_PTR>(product->id));
        m_products.SetItemText(row, 1, Won(product->price));
        CString stock;
        stock.Format(L"%d", m_store.AvailableStock(id));
        m_products.SetItemText(row, 2, stock);
        if (id == previous)
            selection = row;
    }
    if (!matches.empty())
        m_products.SetItemState(selection, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    m_products.SetRedraw(TRUE);
    m_refreshingProducts = false;
    m_products.Invalidate();
}

void CShoppingMallDlg::RefreshStock()
{
    // 목록을 다시 만들지 않아 수량 입력 중에도 선택/포커스가 유지됩니다.
    for (int row = 0; row < m_products.GetItemCount(); ++row)
    {
        CString stock;
        stock.Format(L"%d", m_store.AvailableStock(static_cast<int>(m_products.GetItemData(row))));
        m_products.SetItemText(row, 2, stock);
    }
    UpdateQuantityLimits();
}

void CShoppingMallDlg::RefreshCart(int selectedProductId)
{
    m_cart.ResetContent();
    CClientDC dc(&m_cart);
    CFont* oldFont = dc.SelectObject(&m_font);
    int extent = 0;
    for (const auto& entry : m_store.Cart())
    {
        const auto* product = m_store.FindProduct(entry.first);
        CString text;
        text.Format(L"%s x%d", product->name.c_str(), entry.second);
        extent = (std::max)(extent, static_cast<int>(dc.GetTextExtent(text).cx) + MulDiv(20, m_dpi, 96));
        const int row = m_cart.AddString(text);
        m_cart.SetItemData(row, static_cast<DWORD_PTR>(entry.first));
        if (entry.first == selectedProductId)
            m_cart.SetCurSel(row);
    }
    dc.SelectObject(oldFont);
    m_cart.SetHorizontalExtent(extent);
    SetDlgItemText(IDC_TOTAL, L"합계: " + Won(m_store.CartTotal()));
    const bool selected = m_cart.GetCurSel() != LB_ERR;
    GetDlgItem(IDC_REMOVE_BUTTON)->EnableWindow(selected);
    GetDlgItem(IDC_CHANGE_BUTTON)->EnableWindow(selected);
    m_cartQuantity.EnableWindow(selected);
    m_cartSpin.EnableWindow(selected);
    if (!selected) SetCartQuantityInput(0);
    RefreshStock();
}

void CShoppingMallDlg::UpdateStatus()
{
    SetDlgItemText(IDC_LOGIN_BUTTON, m_store.IsLoggedIn() ? L"로그아웃" : L"로그인");
    GetDlgItem(IDC_REGISTER_BUTTON)->EnableWindow(!m_store.IsLoggedIn());
    const std::wstring message = m_store.IsLoggedIn()
        ? m_store.CurrentUser() + L"님 · 자동 저장 · 담기/수량 변경 시 남은 재고와 합계 즉시 적용"
        : L"회원가입 후 로그인하세요 · 회원정보와 구매 이력은 파일로 자동 저장";
    SetDlgItemText(IDC_STATUS, message.c_str());
    SetDlgItemText(IDC_TITLE, m_store.IsLoggedIn()
        ? (L"쇼핑몰 — " + m_store.CurrentUser()).c_str() : L"쇼핑몰");
}

int CShoppingMallDlg::SelectedProductId() const
{
    const int row = m_products.GetNextItem(-1, LVNI_SELECTED);
    return row < 0 ? 0 : static_cast<int>(m_products.GetItemData(row));
}

int CShoppingMallDlg::SelectedCartProductId() const
{
    const int row = m_cart.GetCurSel();
    return row == LB_ERR ? 0 : static_cast<int>(m_cart.GetItemData(row));
}

bool CShoppingMallDlg::ReadQuantity(int& quantity, bool notify, bool cart)
{
    CString text;
    CEdit& input = cart ? m_cartQuantity : m_quantity;
    input.GetWindowText(text);
    text.Trim();
    const int limit = QuantityLimit(cart);
    if (!ParseQuantity(text, quantity) || quantity < 1 || quantity > limit)
    {
        if (notify)
        {
            CString message;
            if (limit > 0) message.Format(L"선택한 상품의 수량은 1~%d개로 입력하세요.", limit);
            else message = L"담을 수 있는 재고가 없습니다.";
            AfxMessageBox(message, MB_ICONWARNING);
            input.SetFocus();
            input.SetSel(0, -1);
        }
        return false;
    }
    return true;
}

void CShoppingMallDlg::OnSearch()
{
    RefreshProducts();
    RefreshCart();
    SetQuantity(1);
    UpdateStatus();
}

void CShoppingMallDlg::OnLogin()
{
    if (m_store.IsLoggedIn())
        m_store.Logout();
    else
    {
        CLoginDlg dialog(m_store, this);
        dialog.DoModal();
    }
    UpdateStatus();
    RefreshCart();
    SetQuantity(1);
}

void CShoppingMallDlg::OnRegister()
{
    CRegisterDlg dialog(m_store, this);
    if (dialog.DoModal() == IDOK)
    {
        RefreshCart();
        SetQuantity(1);
        UpdateStatus();
    }
}

bool CShoppingMallDlg::EnsureLogin()
{
    if (!m_store.IsLoggedIn())
    {
        CLoginDlg dialog(m_store, this);
        dialog.DoModal();
        UpdateStatus();
        RefreshCart();
        SetQuantity(1);
    }
    return m_store.IsLoggedIn();
}

void CShoppingMallDlg::OnAddToCart()
{
    const int id = SelectedProductId();
    if (!id)
    {
        AfxMessageBox(L"상품 목록에서 담을 상품을 선택하세요.", MB_ICONINFORMATION);
        return;
    }
    int quantity;
    if (!ReadQuantity(quantity))
        return;
    if (!EnsureLogin())
        return;
    std::wstring error;
    if (!m_store.AddToCart(id, quantity, error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshCart(id);
    OnCartSelection();
}

void CShoppingMallDlg::OnCartSelection()
{
    const int id = SelectedCartProductId();
    const auto entry = m_store.Cart().find(id);
    if (entry != m_store.Cart().end())
        SetCartQuantityInput(entry->second);
    else
        SetCartQuantityInput(0);
    m_cartQuantity.EnableWindow(id != 0);
    m_cartSpin.EnableWindow(id != 0);
    GetDlgItem(IDC_REMOVE_BUTTON)->EnableWindow(id != 0);
    GetDlgItem(IDC_CHANGE_BUTTON)->EnableWindow(id != 0);
    UpdateQuantityLimits();
}

void CShoppingMallDlg::OnRemoveFromCart()
{
    std::wstring error;
    if (!m_store.RemoveFromCart(SelectedCartProductId(), error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshCart();
    SetQuantity(1);
    UpdateStatus();
}

void CShoppingMallDlg::OnClearCart()
{
    if (!m_store.IsLoggedIn() || m_store.Cart().empty()) return;
    if (AfxMessageBox(L"장바구니의 모든 상품을 비우시겠습니까?", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    std::wstring error;
    if (!m_store.ClearCart(error))
    { AfxMessageBox(error.c_str(), MB_ICONWARNING); return; }
    RefreshCart();
    SetQuantity(1);
    UpdateStatus();
}

int CShoppingMallDlg::QuantityLimit(bool cart) const
{
    return cart ? m_store.CartQuantityLimit(SelectedCartProductId())
        : (std::min)(999, m_store.AvailableStock(SelectedProductId()));
}

void CShoppingMallDlg::UpdateQuantityLimits()
{
    const bool guard = m_quantityGuard;
    m_quantityGuard = true;
    const int addLimit = QuantityLimit(false);
    m_spin.SetRange32(addLimit > 0 ? 1 : 0, addLimit);
    CString text;
    m_quantity.GetWindowText(text);
    int quantity = 1;
    ParseQuantity(text, quantity);
    SetQuantity(quantity);
    m_quantity.EnableWindow(addLimit > 0);
    m_spin.EnableWindow(addLimit > 0);
    GetDlgItem(IDC_ADD_BUTTON)->EnableWindow(addLimit > 0);
    const int cartLimit = QuantityLimit(true);
    const bool selected = SelectedCartProductId() != 0;
    m_cartSpin.SetRange32(cartLimit > 0 ? 1 : 0, cartLimit);
    const auto line = m_store.Cart().find(SelectedCartProductId());
    SetCartQuantityInput(line == m_store.Cart().end() ? 0 : line->second);
    m_cartQuantity.EnableWindow(selected && cartLimit > 0);
    m_cartSpin.EnableWindow(selected && cartLimit > 0);
    GetDlgItem(IDC_CHANGE_BUTTON)->EnableWindow(selected && cartLimit > 0);
    GetDlgItem(IDC_CLEAR_CART_BUTTON)->EnableWindow(m_store.IsLoggedIn() && !m_store.Cart().empty());
    m_quantityGuard = guard;
}

void CShoppingMallDlg::SetCartQuantityInput(int quantity)
{
    const bool guard = m_quantityGuard;
    m_quantityGuard = true;
    CString desired;
    if (quantity > 0) desired.Format(L"%d", (std::min)(quantity, QuantityLimit(true)));
    CString current;
    m_cartQuantity.GetWindowText(current);
    if (current != desired)
    {
        if (quantity > 0) m_cartSpin.SetPos32((std::min)(quantity, QuantityLimit(true)));
        else m_cartQuantity.SetWindowText(L"");
    }
    m_quantityGuard = guard;
}

void CShoppingMallDlg::SetQuantity(int quantity)
{
    const bool guard = m_quantityGuard;
    m_quantityGuard = true;
    const int limit = QuantityLimit(false);
    quantity = limit > 0 ? (std::clamp)(quantity, 1, limit) : 0;
    CString desired, current;
    desired.Format(L"%d", quantity);
    m_quantity.GetWindowText(current);
    if (current != desired) m_spin.SetPos32(quantity);
    m_quantityGuard = guard;
}

void CShoppingMallDlg::OnProductSelection(NMHDR* header, LRESULT* result)
{
    *result = 0;
    const auto* change = reinterpret_cast<NMLISTVIEW*>(header);
    if (!m_ready || m_refreshingProducts || !(change->uNewState & LVIS_SELECTED) ||
        (change->uOldState & LVIS_SELECTED)) return;
    RefreshCart();
    SetQuantity(1);
    UpdateStatus();
}

void CShoppingMallDlg::OnProductClicked(NMHDR*, LRESULT* result)
{
    *result = 0;
    if (!m_ready) return;
    RefreshCart();
    SetQuantity(1);
    UpdateStatus();
}

void CShoppingMallDlg::OnQuantityEdited()
{
    if (!m_ready || m_quantityGuard) return;
    const int id = SelectedCartProductId();
    if (!id) return;
    int quantity;
    CString text;
    m_cartQuantity.GetWindowText(text);
    const int limit = QuantityLimit(true);
    if (!ParseQuantity(text, quantity) || limit < 1)
    {
        SetDlgItemText(IDC_STATUS, L"수량을 입력하세요. 입력을 마치지 않으면 기존 수량을 유지합니다.");
        return;
    }
    quantity = (std::clamp)(quantity, 1, limit);
    SetCartQuantityInput(quantity);
    const auto line = m_store.Cart().find(id);
    if (line == m_store.Cart().end() || line->second == quantity) return;
    std::wstring error;
    if (!m_store.SetCartQuantity(id, quantity, error))
    {
        SetCartQuantityInput(line->second);
        SetDlgItemText(IDC_STATUS, error.c_str());
        return;
    }
    RefreshCart(id);
    UpdateStatus();
}

void CShoppingMallDlg::OnAddQuantityEdited()
{
    if (!m_ready || m_quantityGuard) return;
    CString text;
    m_quantity.GetWindowText(text);
    int quantity;
    if (ParseQuantity(text, quantity)) SetQuantity(quantity);
}

void CShoppingMallDlg::OnQuantityFocusLost()
{
    if (!m_ready || m_quantityGuard) return;
    UpdateQuantityLimits();
}

void CShoppingMallDlg::OnQuantityStep(NMHDR* header, LRESULT* result)
{
    auto* change = reinterpret_cast<NMUPDOWN*>(header);
    // Windows의 가속/키보드 알림도 1단위로 제한합니다.
    // 값 적용은 기본 컨트롤에 한 번만 맡겨 중복 증가를 피합니다.
    change->iDelta = change->iDelta > 0 ? 1 : change->iDelta < 0 ? -1 : 0;
    *result = 0;
}

void CShoppingMallDlg::OnChangeQuantity()
{
    const int id = SelectedCartProductId();
    if (!id)
        return;
    int quantity;
    if (!ReadQuantity(quantity, true, true))
        return;
    std::wstring error;
    if (!m_store.SetCartQuantity(id, quantity, error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshCart(id);
    UpdateStatus();
}

void CShoppingMallDlg::OnOrder()
{
    if (!EnsureLogin()) return;
    if (SelectedCartProductId())
    {
        int quantity;
        if (!ReadQuantity(quantity, true, true)) return;
        std::wstring error;
        if (!m_store.SetCartQuantity(SelectedCartProductId(), quantity, error))
        { AfxMessageBox(error.c_str(), MB_ICONWARNING); return; }
    }
    if (m_store.Cart().empty())
    {
        AfxMessageBox(L"장바구니에 상품을 담아 주세요.", MB_ICONINFORMATION);
        return;
    }
    CString confirm;
    confirm.Format(L"합계 %s을 주문하시겠습니까?\n과제용 모의 주문이며 실제 결제는 발생하지 않습니다.", Won(m_store.CartTotal()).GetString());
    if (AfxMessageBox(confirm, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    int orderId;
    std::wstring error;
    const CString now = CTime::GetCurrentTime().Format(L"%Y-%m-%d %H:%M:%S");
    if (!m_store.PlaceOrder(now.GetString(), orderId, error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshProducts();
    RefreshCart();
    SetQuantity(1);
    CString message;
    message.Format(L"주문이 완료되었습니다.\n주문번호: %04d\n주문내역에서 상세 정보를 확인하세요.", orderId);
    AfxMessageBox(message, MB_ICONINFORMATION);
}

void CShoppingMallDlg::OnHistory()
{
    if (EnsureLogin())
    {
        COrdersDlg dialog(m_store, this);
        dialog.DoModal();
        RefreshStock();
    }
}

BOOL CShoppingMallDlg::PreTranslateMessage(MSG* message)
{
    if (message->message == WM_KEYDOWN && message->wParam == VK_RETURN &&
        message->hwnd == m_search.GetSafeHwnd())
    {
        OnSearch();
        return TRUE;
    }
    return CDialogEx::PreTranslateMessage(message);
}

void CShoppingMallDlg::OnOK() {}
void CShoppingMallDlg::OnCancel() { OnExit(); }
void CShoppingMallDlg::OnClose() { OnExit(); }

void CShoppingMallDlg::OnExit()
{
    EndDialog(IDCANCEL);
}

void CShoppingMallDlg::OnSize(UINT type, int cx, int cy)
{
    CDialogEx::OnSize(type, cx, cy);
    if (type != SIZE_MINIMIZED)
        Layout(cx, cy);
}

void CShoppingMallDlg::OnGetMinMaxInfo(MINMAXINFO* info)
{
    CDialogEx::OnGetMinMaxInfo(info);
    info->ptMinTrackSize.x = MulDiv(920, m_dpi, 96);
    info->ptMinTrackSize.y = MulDiv(600, m_dpi, 96);
}

void CShoppingMallDlg::OnPaint()
{
    CPaintDC dc(this);
    CRect rect;
    GetClientRect(&rect);
    const int y = MulDiv(50, rect.Height(), 672);
    CPen pen(PS_SOLID, MulDiv(2, m_dpi, 96), RGB(25, 25, 25));
    CPen* oldPen = dc.SelectObject(&pen);
    dc.MoveTo(0, y);
    dc.LineTo(rect.Width(), y);
    dc.SelectObject(oldPen);
}

HBRUSH CShoppingMallDlg::OnCtlColor(CDC* dc, CWnd* window, UINT type)
{
    const HBRUSH original = CDialogEx::OnCtlColor(dc, window, type);
    if (window->GetDlgCtrlID() == IDC_CART_HEADER)
    {
        dc->SetBkColor(RGB(230, 232, 234));
        return static_cast<HBRUSH>(m_headerBrush.GetSafeHandle());
    }
    if (type == CTLCOLOR_DLG || type == CTLCOLOR_STATIC)
    {
        dc->SetBkColor(RGB(255, 255, 255));
        dc->SetTextColor(window->GetDlgCtrlID() == IDC_STATUS ? RGB(100, 100, 100) : RGB(0, 0, 0));
        return static_cast<HBRUSH>(m_whiteBrush.GetSafeHandle());
    }
    return original;
}
