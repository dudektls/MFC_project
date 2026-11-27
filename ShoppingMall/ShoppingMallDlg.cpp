#include "ShoppingMallDlg.h"

#include <algorithm>

namespace
{
    CString Won(std::int64_t amount) { return CString(FormatWon(amount).c_str()); }

    class CLoginDlg : public CDialogEx
    {
    public:
        CLoginDlg(ShopStore& store, CWnd* parent)
            : CDialogEx(IDD_LOGIN_DIALOG, parent), m_store(store) {}

    protected:
        BOOL OnInitDialog() override
        {
            CDialogEx::OnInitDialog();
            CenterWindow(GetParent());
            static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_ID))->SetLimitText(40);
            static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_PASSWORD))->SetLimitText(40);
            return TRUE;
        }

        void OnOK() override
        {
            CString id, password;
            GetDlgItemText(IDC_LOGIN_ID, id);
            GetDlgItemText(IDC_LOGIN_PASSWORD, password);
            id.Trim();
            if (!m_store.Login(id.GetString(), password.GetString()))
            {
                AfxMessageBox(L"아이디 또는 비밀번호가 올바르지 않습니다.\n데모 계정: student / 1234", MB_ICONWARNING);
                return;
            }
            CDialogEx::OnOK();
        }

    private:
        ShopStore& m_store;
    };

    class COrdersDlg : public CDialogEx
    {
    public:
        COrdersDlg(const std::vector<Order>& orders, CWnd* parent)
            : CDialogEx(IDD_ORDERS_DIALOG, parent), m_orders(orders) {}

    protected:
        BOOL OnInitDialog() override
        {
            CDialogEx::OnInitDialog();
            CenterWindow(GetParent());
            auto* list = static_cast<CListCtrl*>(GetDlgItem(IDC_ORDER_LIST));
            list->SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
            CRect client;
            list->GetClientRect(&client);
            const int width = client.Width() - GetSystemMetrics(SM_CXVSCROLL) - 4;
            list->InsertColumn(0, L"주문번호", LVCFMT_CENTER, width * 16 / 100);
            list->InsertColumn(1, L"주문일시", LVCFMT_LEFT, width * 46 / 100);
            list->InsertColumn(2, L"합계", LVCFMT_RIGHT, width * 22 / 100);
            list->InsertColumn(3, L"계정", LVCFMT_CENTER, width * 16 / 100);
            for (int index = static_cast<int>(m_orders.size()) - 1; index >= 0; --index)
            {
                const auto& order = m_orders[static_cast<std::size_t>(index)];
                CString number;
                number.Format(L"%04d", order.id);
                const int row = list->InsertItem(list->GetItemCount(), number);
                list->SetItemText(row, 1, order.createdAt.c_str());
                list->SetItemText(row, 2, Won(order.total));
                list->SetItemText(row, 3, order.customer.c_str());
                list->SetItemData(row, static_cast<DWORD_PTR>(index));
            }
            if (list->GetItemCount() > 0)
                list->SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            else
                SetDlgItemText(IDC_ORDER_DETAILS, L"아직 주문내역이 없습니다. 메인 화면에서 상품을 주문해 보세요.");
            return TRUE;
        }

        BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* result) override
        {
            const auto* header = reinterpret_cast<NMHDR*>(lParam);
            if (header->idFrom == IDC_ORDER_LIST && header->code == LVN_ITEMCHANGED)
            {
                auto* list = static_cast<CListCtrl*>(GetDlgItem(IDC_ORDER_LIST));
                const int row = list->GetNextItem(-1, LVNI_SELECTED);
                if (row >= 0)
                {
                    const auto& order = m_orders[list->GetItemData(row)];
                    CString text;
                    text.Format(L"주문번호: %04d    주문일시: %s\r\n\r\n", order.id, order.createdAt.c_str());
                    for (const auto& line : order.lines)
                    {
                        CString item;
                        item.Format(L"%s  x%d    %s × %d = %s\r\n", line.name.c_str(),
                            line.quantity, Won(line.unitPrice).GetString(), line.quantity,
                            Won(line.unitPrice * line.quantity).GetString());
                        text += item;
                    }
                    text += L"\r\n합계: " + Won(order.total);
                    SetDlgItemText(IDC_ORDER_DETAILS, text);
                }
                *result = 0;
                return TRUE;
            }
            return CDialogEx::OnNotify(wParam, lParam, result);
        }

    private:
        const std::vector<Order>& m_orders;
    };
}

BEGIN_MESSAGE_MAP(CShoppingMallDlg, CDialogEx)
    ON_BN_CLICKED(IDC_SEARCH_BUTTON, &CShoppingMallDlg::OnSearch)
    ON_CBN_SELCHANGE(IDC_CATEGORY, &CShoppingMallDlg::OnSearch)
    ON_BN_CLICKED(IDC_LOGIN_BUTTON, &CShoppingMallDlg::OnLogin)
    ON_BN_CLICKED(IDC_ADD_BUTTON, &CShoppingMallDlg::OnAddToCart)
    ON_BN_CLICKED(IDC_REMOVE_BUTTON, &CShoppingMallDlg::OnRemoveFromCart)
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

CShoppingMallDlg::CShoppingMallDlg(CWnd* parent)
    : CDialogEx(IDD_SHOP_DIALOG, parent),
      m_whiteBrush(RGB(255, 255, 255)), m_headerBrush(RGB(230, 232, 234))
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
}

BOOL CShoppingMallDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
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
    m_spin.SetPos32(1);

    m_products.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    m_products.SetBkColor(RGB(255, 255, 255));
    m_products.SetTextBkColor(RGB(255, 255, 255));
    m_products.InsertColumn(0, L"상품명", LVCFMT_LEFT, 350);
    m_products.InsertColumn(1, L"가격", LVCFMT_CENTER, 180);
    m_products.InsertColumn(2, L"재고", LVCFMT_CENTER, 170);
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
    move(IDC_CART_LIST, 844, 189, 274, 257);
    move(IDC_TOTAL, 844, 461, 274, 38);
    move(IDC_REMOVE_BUTTON, 844, 500, 130, 28);
    move(IDC_CHANGE_BUTTON, 984, 500, 134, 28);
    move(IDC_QUANTITY_LABEL, 365, 548, 61, 46);
    move(IDC_QUANTITY_EDIT, 428, 548, 115, 46);
    move(IDC_QUANTITY_SPIN, 517, 549, 25, 44);
    move(IDC_ADD_BUTTON, 573, 548, 241, 46);
    move(IDC_ORDER_BUTTON, 844, 548, 129, 46);
    move(IDC_HISTORY_BUTTON, 988, 548, 130, 46);
    move(IDC_EXIT_BUTTON, 972, 610, 146, 43);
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
        stock.Format(L"%d", product->stock);
        m_products.SetItemText(row, 2, stock);
        if (id == previous)
            selection = row;
    }
    if (!matches.empty())
        m_products.SetItemState(selection, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    m_products.SetRedraw(TRUE);
    m_products.Invalidate();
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
}

void CShoppingMallDlg::UpdateStatus()
{
    SetDlgItemText(IDC_LOGIN_BUTTON, m_store.IsLoggedIn() ? L"로그아웃" : L"로그인");
    SetDlgItemText(IDC_STATUS, m_store.IsLoggedIn()
        ? L"student님 로그인 중 · 과제용 데모 · 종료 시 데이터 초기화"
        : L"데모 계정: student / 1234 · 장바구니 선택 후 수량 변경 가능 · 종료 시 초기화");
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

bool CShoppingMallDlg::ReadQuantity(int& quantity)
{
    CString text;
    m_quantity.GetWindowText(text);
    text.Trim();
    quantity = 0;
    bool valid = !text.IsEmpty() && text.GetLength() <= 3;
    for (int i = 0; valid && i < text.GetLength(); ++i)
    {
        if (text[i] < L'0' || text[i] > L'9')
            valid = false;
        else
            quantity = quantity * 10 + text[i] - L'0';
    }
    if (!valid || quantity < 1 || quantity > 999)
    {
        AfxMessageBox(L"수량은 1~999 사이의 정수로 입력하세요.", MB_ICONWARNING);
        m_quantity.SetFocus();
        m_quantity.SetSel(0, -1);
        return false;
    }
    return true;
}

void CShoppingMallDlg::OnSearch() { RefreshProducts(); }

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
}

bool CShoppingMallDlg::EnsureLogin()
{
    if (!m_store.IsLoggedIn())
    {
        CLoginDlg dialog(m_store, this);
        dialog.DoModal();
        UpdateStatus();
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
    std::wstring error;
    if (!m_store.AddToCart(id, quantity, error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshCart(id);
}

void CShoppingMallDlg::OnCartSelection()
{
    const int id = SelectedCartProductId();
    const auto entry = m_store.Cart().find(id);
    if (entry != m_store.Cart().end())
        m_spin.SetPos32(entry->second);
    GetDlgItem(IDC_REMOVE_BUTTON)->EnableWindow(id != 0);
    GetDlgItem(IDC_CHANGE_BUTTON)->EnableWindow(id != 0);
}

void CShoppingMallDlg::OnRemoveFromCart()
{
    m_store.RemoveFromCart(SelectedCartProductId());
    RefreshCart();
}

void CShoppingMallDlg::OnChangeQuantity()
{
    const int id = SelectedCartProductId();
    if (!id)
        return;
    int quantity;
    if (!ReadQuantity(quantity))
        return;
    std::wstring error;
    if (!m_store.SetCartQuantity(id, quantity, error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    RefreshCart(id);
}

void CShoppingMallDlg::OnOrder()
{
    if (m_store.Cart().empty())
    {
        AfxMessageBox(L"장바구니에 상품을 담아 주세요.", MB_ICONINFORMATION);
        return;
    }
    if (!EnsureLogin())
        return;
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
    CString message;
    message.Format(L"주문이 완료되었습니다.\n주문번호: %04d\n주문내역에서 상세 정보를 확인하세요.", orderId);
    AfxMessageBox(message, MB_ICONINFORMATION);
}

void CShoppingMallDlg::OnHistory()
{
    if (EnsureLogin())
    {
        COrdersDlg dialog(m_store.Orders(), this);
        dialog.DoModal();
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
    if (!m_store.Orders().empty() && AfxMessageBox(
        L"종료하면 주문내역과 재고 변경이 초기화됩니다. 종료하시겠습니까?",
        MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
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
