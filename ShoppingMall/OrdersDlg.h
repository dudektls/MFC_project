#pragma once
#include <afxwin.h>
#include <afxcmn.h>
#include <afxdialogex.h>
#include "ShopStore.h"
#include "resource.h"

class COrdersDlg : public CDialogEx
{
public:
    COrdersDlg(ShopStore& store, CWnd* parent)
        : CDialogEx(IDD_ORDERS_DIALOG, parent), m_store(store), m_orders(store.Orders()) {}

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

    BOOL OnCommand(WPARAM wParam, LPARAM lParam) override
    {
        if (LOWORD(wParam) == IDC_RESET_STOCK && HIWORD(wParam) == BN_CLICKED)
        {
            if (AfxMessageBox(L"모든 상품의 재고를 초기 수량으로 되돌릴까요?\n주문내역과 장바구니는 유지되며, 장바구니에 담긴 수량은 남은 재고에 반영됩니다.", MB_YESNO | MB_ICONQUESTION) == IDYES)
            {
                std::wstring error;
                if (!m_store.ResetStock(error)) AfxMessageBox(error.c_str(), MB_ICONERROR);
                else AfxMessageBox(L"전체 재고를 초기화했습니다.", MB_ICONINFORMATION);
            }
            return TRUE;
        }
        return CDialogEx::OnCommand(wParam, lParam);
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
    static CString Won(std::int64_t amount) { return CString(FormatWon(amount).c_str()); }
    ShopStore& m_store;
    std::vector<Order> m_orders;
};
