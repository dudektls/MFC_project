#include "MembershipDlg.h"

BOOL CRegisterDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    CenterWindow(GetParent());
    static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_ID))->SetLimitText(24);
    static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_PASSWORD))->SetLimitText(64);
    static_cast<CEdit*>(GetDlgItem(IDC_PASSWORD_CONFIRM))->SetLimitText(64);
    return TRUE;
}

void CRegisterDlg::OnOK()
{
    CString id, password, confirmation;
    GetDlgItemText(IDC_LOGIN_ID, id);
    GetDlgItemText(IDC_LOGIN_PASSWORD, password);
    GetDlgItemText(IDC_PASSWORD_CONFIRM, confirmation);
    id.Trim();
    if (password != confirmation)
    {
        AfxMessageBox(L"비밀번호와 비밀번호 확인이 일치하지 않습니다.", MB_ICONWARNING);
        GetDlgItem(IDC_PASSWORD_CONFIRM)->SetFocus();
        return;
    }
    std::wstring error;
    if (!m_store.Register(id.GetString(), password.GetString(), error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    // 파일 저장이 성공한 계정으로 바로 로그인합니다.
    if (!m_store.Login(id.GetString(), password.GetString(), error))
    {
        AfxMessageBox(L"가입은 완료됐습니다. 로그인 창에서 다시 로그인하세요.", MB_ICONINFORMATION);
        EndDialog(IDCANCEL);
        return;
    }
    AfxMessageBox(L"회원가입이 완료되어 로그인했습니다.", MB_ICONINFORMATION);
    CDialogEx::OnOK();
}

BOOL CLoginDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    CenterWindow(GetParent());
    static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_ID))->SetLimitText(24);
    static_cast<CEdit*>(GetDlgItem(IDC_LOGIN_PASSWORD))->SetLimitText(64);
    return TRUE;
}

void CLoginDlg::OnOK()
{
    CString id, password;
    GetDlgItemText(IDC_LOGIN_ID, id);
    GetDlgItemText(IDC_LOGIN_PASSWORD, password);
    id.Trim();
    std::wstring error;
    if (!m_store.Login(id.GetString(), password.GetString(), error))
    {
        AfxMessageBox(error.c_str(), MB_ICONWARNING);
        return;
    }
    CDialogEx::OnOK();
}

BOOL CLoginDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
    if (LOWORD(wParam) == IDC_REGISTER_BUTTON && HIWORD(wParam) == BN_CLICKED)
    {
        CRegisterDlg dialog(m_store, this);
        if (dialog.DoModal() == IDOK) CDialogEx::OnOK();
        return TRUE;
    }
    return CDialogEx::OnCommand(wParam, lParam);
}
