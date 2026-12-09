#pragma once
#include <windows.h>
#include <string>

class FindReplaceDialog
{
public:
    FindReplaceDialog();
    void Show(HINSTANCE hInst, HWND hParent, HWND hEdit);  

private:
    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void   ReadFields();                                    
    size_t Search(const std::wstring& text, size_t from);  
    std::wstring GetSelectedText();                        

    bool FindNext();              
    void ReplaceOne();             
    void ReplaceAll();              

    HWND m_hDlg;                    
    HWND m_hEdit;                   
    std::wstring m_find;            
    std::wstring m_replace;         
    bool m_matchCase;               
};