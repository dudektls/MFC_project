#pragma once

#include <afxwin.h>
#include <afxcmn.h>
#include <afxdialogex.h>
#include "resource.h"
#include "ShopStore.h"

class CShoppingMallDlg : public CDialogEx
{
public:
    explicit CShoppingMallDlg(CWnd* parent = nullptr, std::filesystem::path directory = {});
#ifdef SHOP_UI_TESTS
    friend class ShopUiTests;
#endif

protected:
    BOOL OnInitDialog() override;
    void DoDataExchange(CDataExchange* dx) override;
    BOOL PreTranslateMessage(MSG* message) override;
    void OnOK() override; // Enter는 창을 닫지 않습니다.
    void OnCancel() override;
    afx_msg void OnSearch();
    afx_msg void OnLogin();
    afx_msg void OnRegister();
    afx_msg void OnQuantityEdited();
    afx_msg void OnAddQuantityEdited();
    afx_msg void OnQuantityFocusLost();
    afx_msg void OnQuantityStep(NMHDR* header, LRESULT* result);
    afx_msg void OnProductSelection(NMHDR* header, LRESULT* result);
    afx_msg void OnProductClicked(NMHDR* header, LRESULT* result);
    afx_msg void OnAddToCart();
    afx_msg void OnRemoveFromCart();
    afx_msg void OnClearCart();
    afx_msg void OnChangeQuantity();
    afx_msg void OnCartSelection();
    afx_msg void OnOrder();
    afx_msg void OnHistory();
    afx_msg void OnExit();
    afx_msg void OnClose();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* info);
    afx_msg void OnPaint();
    afx_msg HBRUSH OnCtlColor(CDC* dc, CWnd* window, UINT type);
    DECLARE_MESSAGE_MAP()

private:
    ShopStore m_store;
    CComboBox m_category;
    CEdit m_search;
    CListCtrl m_products;
    CListBox m_cart;
    CEdit m_quantity;
    CSpinButtonCtrl m_spin;
    CEdit m_cartQuantity;
    CSpinButtonCtrl m_cartSpin;
    CFont m_font;
    CFont m_boldFont;
    CFont m_smallFont;
    CImageList m_rowHeight;
    CBrush m_whiteBrush;
    CBrush m_headerBrush;
    bool m_ready = false;
    bool m_quantityGuard = false;
    bool m_refreshingProducts = false;
    std::filesystem::path m_dataDirectory;
    int m_dpi = 96;

    void Layout(int cx, int cy);
    void RefreshProducts();
    void RefreshStock();
    void RefreshCart(int selectedProductId = 0);
    void UpdateStatus();
    int QuantityLimit(bool cart) const;
    void UpdateQuantityLimits();
    bool ReadQuantity(int& quantity, bool notify = true, bool cart = false);
    void SetCartQuantityInput(int quantity);
    void SetQuantity(int quantity);
    int SelectedProductId() const;
    int SelectedCartProductId() const;
    bool EnsureLogin();
};
