#pragma once
#include <afxwin.h>
#include <afxdialogex.h>
#include "ShopStore.h"
#include "resource.h"

class CRegisterDlg : public CDialogEx
{
public:
    CRegisterDlg(ShopStore& store, CWnd* parent) : CDialogEx(IDD_REGISTER_DIALOG, parent), m_store(store) {}
protected:
    BOOL OnInitDialog() override;
    void OnOK() override;
private:
    ShopStore& m_store;
};

class CLoginDlg : public CDialogEx
{
public:
    CLoginDlg(ShopStore& store, CWnd* parent) : CDialogEx(IDD_LOGIN_DIALOG, parent), m_store(store) {}
protected:
    BOOL OnInitDialog() override;
    void OnOK() override;
    BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
private:
    ShopStore& m_store;
};
