#include "framework.h"
#include "Resource.h"
#include "FindReplace.h"

static std::wstring GetEditText(HWND hEdit)
{
    int len = GetWindowTextLength(hEdit);
    std::wstring text(len + 1, L'\0');
    GetWindowText(hEdit, &text[0], len + 1);
    text.resize(len);
    return text;
}

static std::wstring ToLower(std::wstring s)
{
    if (!s.empty())
        CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}

FindReplaceDialog::FindReplaceDialog()
    : m_hDlg(nullptr), m_hEdit(nullptr), m_matchCase(false)
{
}

void FindReplaceDialog::Show(HINSTANCE hInst, HWND hParent, HWND hEdit)
{
    m_hEdit = hEdit;
    DialogBoxParam(hInst, MAKEINTRESOURCE(IDD_REPLACE), hParent, DlgProc, (LPARAM)this);
}

INT_PTR CALLBACK FindReplaceDialog::DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    FindReplaceDialog* self;
    if (msg == WM_INITDIALOG)
    {
        self = (FindReplaceDialog*)lParam;
        SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)self);
        self->m_hDlg = hDlg;
    }
    else
        self = (FindReplaceDialog*)GetWindowLongPtr(hDlg, DWLP_USER);

    return self ? self->OnMessage(msg, wParam, lParam) : FALSE;
}

INT_PTR FindReplaceDialog::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
    {
        std::wstring selected = GetSelectedText();
        if (!selected.empty() && selected.find(L'\r') == std::wstring::npos)
            m_find = selected;

        SetDlgItemText(m_hDlg, IDC_FIND_TEXT, m_find.c_str());
        SetDlgItemText(m_hDlg, IDC_REPLACE_TEXT, m_replace.c_str());
        CheckDlgButton(m_hDlg, IDC_MATCH_CASE, m_matchCase ? BST_CHECKED : BST_UNCHECKED);
        return TRUE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_FIND_NEXT:   ReadFields(); FindNext();   return TRUE;
        case IDC_REPLACE:     ReadFields(); ReplaceOne(); return TRUE;
        case IDC_REPLACE_ALL: ReadFields(); ReplaceAll(); return TRUE;
        case IDCANCEL:        ReadFields(); EndDialog(m_hDlg, IDCANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

void FindReplaceDialog::ReadFields()
{
    WCHAR buf[256];
    GetDlgItemText(m_hDlg, IDC_FIND_TEXT, buf, 256);
    m_find = buf;
    GetDlgItemText(m_hDlg, IDC_REPLACE_TEXT, buf, 256);
    m_replace = buf;
    m_matchCase = (IsDlgButtonChecked(m_hDlg, IDC_MATCH_CASE) == BST_CHECKED);
}

size_t FindReplaceDialog::Search(const std::wstring& text, size_t from)
{
    if (m_matchCase)
        return text.find(m_find, from);
    return ToLower(text).find(ToLower(m_find), from);   
}

std::wstring FindReplaceDialog::GetSelectedText()
{
    DWORD start = 0, end = 0;
    SendMessage(m_hEdit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
    return GetEditText(m_hEdit).substr(start, end - start);
}

bool FindReplaceDialog::FindNext()
{
    if (m_find.empty())
        return false;

    std::wstring text = GetEditText(m_hEdit);

    DWORD start = 0, end = 0;
    SendMessage(m_hEdit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);

    size_t pos = Search(text, end);           
    if (pos == std::wstring::npos)
        pos = Search(text, 0);                 

    if (pos == std::wstring::npos)
    {
        std::wstring msg = L"Cannot find \"" + m_find + L"\"";
        MessageBox(m_hDlg, msg.c_str(), L"Notes", MB_ICONINFORMATION);
        return false;
    }

    SendMessage(m_hEdit, EM_SETSEL, pos, pos + m_find.size());
    SendMessage(m_hEdit, EM_SCROLLCARET, 0, 0);
    return true;
}

void FindReplaceDialog::ReplaceOne()
{
    if (m_find.empty())
        return;

    std::wstring selected = GetSelectedText();
    bool same = m_matchCase ? (selected == m_find)
        : (ToLower(selected) == ToLower(m_find));
    if (same)
        SendMessage(m_hEdit, EM_REPLACESEL, TRUE, (LPARAM)m_replace.c_str());

    FindNext();                                
}

void FindReplaceDialog::ReplaceAll()
{
    if (m_find.empty())
        return;

    std::wstring text = GetEditText(m_hEdit);
    std::wstring result;
    int count = 0;
    size_t from = 0;

    while (true)
    {
        size_t pos = Search(text, from);
        if (pos == std::wstring::npos)
            break;
        result += text.substr(from, pos - from);
        result += m_replace;
        from = pos + m_find.size();
        ++count;
    }
    result += text.substr(from);               

    if (count > 0)
    {
        SendMessage(m_hEdit, EM_SETSEL, 0, -1);
        SendMessage(m_hEdit, EM_REPLACESEL, TRUE, (LPARAM)result.c_str());
    }

    WCHAR msg[100];
    wsprintfW(msg, L"Replaced %d occurrence(s).", count);
    MessageBox(m_hDlg, msg, L"Notes", MB_ICONINFORMATION);
}