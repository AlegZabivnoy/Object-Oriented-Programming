#include "framework.h"
#include "Resource.h"
#include "NotesApp.h"
#include <commdlg.h>
#include <map>
#include <cwctype>
#include <algorithm>
#include <vector>
#pragma comment(lib, "comdlg32.lib")

const COLORREF LIGHT_BACK = RGB(250, 250, 250);
const COLORREF LIGHT_TEXT = RGB(34, 34, 34);
const COLORREF DARK_BACK = RGB(30, 30, 30);
const COLORREF DARK_TEXT = RGB(212, 212, 212);
const wchar_t FILE_FILTER[] = L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0";
const int ID_EDIT = 1001;
const int ID_STATUS = 1002;

const int TOOLBAR_CMDS[] =
{
	ID_FILE_NEW, ID_FILE_OPEN, ID_FILE_SAVE, 0,
	ID_EDIT_UNDO, 0,
	ID_EDIT_CUT, ID_EDIT_COPY, ID_EDIT_PASTE, 0,
	ID_EDIT_REPLACE, 0,
	ID_TEXT_UPPER, ID_TEXT_LOWER, 0,
	ID_ANALYSIS_STATS, ID_ANALYSIS_FREQ, 0,
	ID_VIEW_DARK
};

const int TOOLBAR_COUNT = sizeof(TOOLBAR_CMDS) / sizeof(TOOLBAR_CMDS[0]);
const int ICON_SIZE = 32;

NotesApp& NotesApp::Instance()
{
	static NotesApp app;
	return app;
}

NotesApp::NotesApp()
	: m_hWnd(nullptr),
	m_hEdit(nullptr),
	m_hToolbar(nullptr),
	m_hStatus(nullptr),
	m_hImages(nullptr),
	m_hFont(nullptr),
	m_hBackBrush(nullptr),
	m_darkTheme(false)
{
}

NotesApp::~NotesApp()
{
}

void NotesApp::OnCreate(HWND hWnd, HINSTANCE hInst)
{
	m_hWnd = hWnd;

	INITCOMMONCONTROLSEX icex = { sizeof(icex), ICC_BAR_CLASSES };
	InitCommonControlsEx(&icex);

	CreateToolbar(hInst);

	m_hEdit = CreateWindowEx(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL | ES_WANTRETURN, 0, 0, 0, 0, hWnd, (HMENU)ID_EDIT, hInst, nullptr);
	SendMessage(m_hEdit, EM_SETLIMITTEXT, 0, 0);

	int dpi = GetDpiForWindow(hWnd);
	m_hFont = CreateFont(-MulDiv(11, dpi, 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
	GetObject(m_hFont, sizeof(m_logFont), &m_logFont);
	SendMessage(m_hEdit, WM_SETFONT, (WPARAM)m_hFont, TRUE);

	int margin = MulDiv(12, dpi, 96);
	SendMessage(m_hEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));

	m_hStatus = CreateWindowEx(0, STATUSCLASSNAME, nullptr, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, hWnd, (HMENU)ID_STATUS, hInst, nullptr);
	m_hBackBrush = CreateSolidBrush(LIGHT_BACK);

	UpdateStatus();
	UpdateTitle();
	SetFocus(m_hEdit);
}

void NotesApp::CreateToolbar(HINSTANCE hInst)
{
	m_hToolbar = CreateWindowEx(0, TOOLBARCLASSNAME, nullptr, WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_NODIVIDER, 0, 0, 0, 0, m_hWnd, nullptr, hInst, nullptr);
	SendMessage(m_hToolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

	m_hImages = ImageList_LoadImage(hInst, MAKEINTRESOURCE(IDB_TOOLBAR), ICON_SIZE, 0, RGB(255, 255, 255), IMAGE_BITMAP, LR_CREATEDIBSECTION);
	SendMessage(m_hToolbar, TB_SETIMAGELIST, 0, (LPARAM)m_hImages);

	TBBUTTON buttons[TOOLBAR_COUNT] = {};
	int image = 0;                                 
	for (int i = 0; i < TOOLBAR_COUNT; ++i)
	{
		if (TOOLBAR_CMDS[i] == 0)
		{
			buttons[i].fsStyle = BTNS_SEP;          
		}
		else
		{
			buttons[i].iBitmap = image++;
			buttons[i].idCommand = TOOLBAR_CMDS[i];
			buttons[i].fsState = TBSTATE_ENABLED;
			buttons[i].fsStyle = BTNS_BUTTON;
		}
	}
	SendMessage(m_hToolbar, TB_ADDBUTTONS, TOOLBAR_COUNT, (LPARAM)buttons);
	SendMessage(m_hToolbar, TB_AUTOSIZE, 0, 0);
}

void NotesApp::OnSize(int width, int height)
{
	SendMessage(m_hToolbar, TB_AUTOSIZE, 0, 0);            
	SendMessage(m_hStatus, WM_SIZE, 0, 0);                 

	RECT rt, rs;
	GetWindowRect(m_hToolbar, &rt);
	GetWindowRect(m_hStatus, &rs);
	int toolbarHeight = rt.bottom - rt.top;
	int statusHeight = rs.bottom - rs.top;
	MoveWindow(m_hEdit, 0, toolbarHeight, width, height - toolbarHeight - statusHeight, TRUE);
}

bool NotesApp::OnCommand(int id, int code)
{
	if (id == ID_EDIT)
	{
		if (code == EN_CHANGE)                  
		{
			UpdateStatus();
			if (!m_doc.IsModified())            
			{
				m_doc.SetModified(true);
				UpdateTitle();
			}
		}
		return true;
	}

	switch (id)
	{
	case ID_FILE_NEW:       FileNew();                              return true;
	case ID_FILE_OPEN:      FileOpen();                             return true;
	case ID_FILE_SAVE:      FileSave();                             return true;
	case ID_FILE_SAVEAS:    FileSaveAs();                           return true;

	case ID_EDIT_UNDO:      SendMessage(m_hEdit, EM_UNDO, 0, 0);    return true;
	case ID_EDIT_CUT:       SendMessage(m_hEdit, WM_CUT, 0, 0);     return true;
	case ID_EDIT_COPY:      SendMessage(m_hEdit, WM_COPY, 0, 0);    return true;
	case ID_EDIT_PASTE:     SendMessage(m_hEdit, WM_PASTE, 0, 0);   return true;
	case ID_EDIT_DELETE:    SendMessage(m_hEdit, WM_CLEAR, 0, 0);   return true;
	case ID_EDIT_SELECTALL: SendMessage(m_hEdit, EM_SETSEL, 0, -1); return true;
	case ID_EDIT_REPLACE:   m_findDlg.Show(GetModuleHandle(nullptr), m_hWnd, m_hEdit); return true;

	case ID_VIEW_DARK:      SetDarkTheme(!m_darkTheme);             return true;
	case ID_VIEW_FONT:	    ChooseFontForEdit();                    return true;

	case ID_ANALYSIS_STATS: ShowStats();                            return true;
	case ID_ANALYSIS_FREQ:  WordFreq();                             return true;

	case ID_TEXT_UPPER:     UpperCase();                            return true;
	case ID_TEXT_LOWER:     LowerCase();                            return true;
	case ID_TEXT_TITLE:     TitleCase();                            return true;
	case ID_TEXT_SENTENCE:  SentenceCase();                         return true;
	case ID_TEXT_TRIM:      RemoveExtraSpaces();                    return true;
	case ID_TEXT_SORT:      SortLines();                            return true;
	case ID_TEXT_REVERSE:   ReverseLines();                         return true;
	}
	return false;      
}

LRESULT NotesApp::OnNotify(LPARAM lParam)
{
	LPNMHDR hdr = (LPNMHDR)lParam;
	if (hdr->code == TTN_GETDISPINFO)              
	{
		LPNMTTDISPINFO info = (LPNMTTDISPINFO)lParam;
		WCHAR text[80];
		GetMenuString(GetMenu(m_hWnd), (UINT)hdr->idFrom, text, 80, MF_BYCOMMAND);

		int j = 0;
		for (int i = 0; text[i] != L'\0' && text[i] != L'\t'; ++i)
			if (text[i] != L'&')
				info->szText[j++] = text[i];
		info->szText[j] = L'\0';
	}
	return 0;
}

void NotesApp::OnInitMenuPopup(HMENU hMenu)
{
	DWORD start = 0, end = 0;
	SendMessage(m_hEdit, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
	UINT selected = (start != end) ? MF_ENABLED : MF_GRAYED;
	EnableMenuItem(hMenu, ID_EDIT_CUT, MF_BYCOMMAND | selected);
	EnableMenuItem(hMenu, ID_EDIT_COPY, MF_BYCOMMAND | selected);
	EnableMenuItem(hMenu, ID_EDIT_DELETE, MF_BYCOMMAND | selected);
	UINT canUndo = SendMessage(m_hEdit, EM_CANUNDO, 0, 0) ? MF_ENABLED : MF_GRAYED;
	UINT canPaste = IsClipboardFormatAvailable(CF_UNICODETEXT) ? MF_ENABLED : MF_GRAYED;
	EnableMenuItem(hMenu, ID_EDIT_UNDO, MF_BYCOMMAND | canUndo);
	EnableMenuItem(hMenu, ID_EDIT_PASTE, MF_BYCOMMAND | canPaste);
	CheckMenuItem(hMenu, ID_VIEW_DARK, MF_BYCOMMAND | (m_darkTheme ? MF_CHECKED : MF_UNCHECKED));
}

LRESULT NotesApp::OnCtlColorEdit(HDC hdc)
{
	SetBkColor(hdc, m_darkTheme ? DARK_BACK : LIGHT_BACK);
	SetTextColor(hdc, m_darkTheme ? DARK_TEXT : LIGHT_TEXT);
	return (LRESULT)m_hBackBrush;
}

void NotesApp::SetDarkTheme(bool dark)
{
	m_darkTheme = dark;

	DeleteObject(m_hBackBrush);                             
	m_hBackBrush = CreateSolidBrush(dark ? DARK_BACK : LIGHT_BACK);

	InvalidateRect(m_hEdit, nullptr, TRUE);                
}

void NotesApp::OnSetFocus()
{
	SetFocus(m_hEdit);
}

void NotesApp::OnDestroy()
{
	DeleteObject(m_hFont);
	DeleteObject(m_hBackBrush);
	ImageList_Destroy(m_hImages);
}

void NotesApp::UpdateStatus()
{
	int lines = (int)SendMessage(m_hEdit, EM_GETLINECOUNT, 0, 0);
	int chars = GetWindowTextLength(m_hEdit);

	WCHAR buf[100];
	wsprintfW(buf, L" Lines: %d  Characters: %d", lines, chars);
	SendMessage(m_hStatus, SB_SETTEXT, 0, (LPARAM)buf);
}

void NotesApp::FileNew()
{
	if (!AskToSave())
		return;

	SetText(L"");
	m_doc.Reset();              
	UpdateTitle();
}

void NotesApp::FileOpen()
{
	if (!AskToSave())
		return;

	WCHAR path[MAX_PATH] = L"";
	OPENFILENAME ofn = {};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = m_hWnd;
	ofn.lpstrFilter = FILE_FILTER;
	ofn.lpstrFile = path;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

	if (!GetOpenFileName(&ofn))         
		return;

	std::wstring text;
	if (!m_doc.Load(path, text))
	{
		MessageBox(m_hWnd, L"Cannot open the file.", L"Notes", MB_ICONERROR);
		return;
	}

	SetText(text);
	m_doc.SetModified(false);           
	UpdateTitle();
}

bool NotesApp::FileSave()
{
	if (!m_doc.HasPath())               
		return FileSaveAs();

	if (!m_doc.Save(m_doc.Path(), GetText()))
	{
		MessageBox(m_hWnd, L"Cannot save the file.", L"Notes", MB_ICONERROR);
		return false;
	}
	UpdateTitle();
	return true;
}

bool NotesApp::FileSaveAs()
{
	WCHAR path[MAX_PATH] = L"";
	if (m_doc.HasPath())
		wcscpy_s(path, m_doc.Path().c_str());
	else
		wcscpy_s(path, L"Untitled.txt");

	OPENFILENAME ofn = {};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = m_hWnd;
	ofn.lpstrFilter = FILE_FILTER;
	ofn.lpstrFile = path;
	ofn.nMaxFile = MAX_PATH;
	ofn.lpstrDefExt = L"txt";
	ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

	if (!GetSaveFileName(&ofn))       
		return false;

	if (!m_doc.Save(path, GetText()))
	{
		MessageBox(m_hWnd, L"Cannot save the file.", L"Notes", MB_ICONERROR);
		return false;
	}
	UpdateTitle();
	return true;
}

bool NotesApp::AskToSave()
{
	if (!m_doc.IsModified())
		return true;

	std::wstring question = L"Do you want to save changes to " + m_doc.FileName() + L"?";
	int answer = MessageBox(m_hWnd, question.c_str(), L"Notes", MB_YESNOCANCEL | MB_ICONQUESTION);

	if (answer == IDYES) return FileSave();    
	if (answer == IDNO)  return true;           
	return false;                               
}

bool NotesApp::OnClose()
{
	return AskToSave();
}

std::wstring NotesApp::GetText()
{
	int len = GetWindowTextLength(m_hEdit);
	std::wstring text(len + 1, L'\0');
	GetWindowText(m_hEdit, &text[0], len + 1);
	text.resize(len);                  
	return text;
}

void NotesApp::SetText(const std::wstring& text)
{
	SetWindowText(m_hEdit, text.c_str());
}

void NotesApp::UpdateTitle()
{
	std::wstring title = m_doc.FileName();
	if (m_doc.IsModified())
		title += L"*";
	title += L" - Notes";
	SetWindowText(m_hWnd, title.c_str());
}

void NotesApp::ChooseFontForEdit()
{
	CHOOSEFONTW cf = {};
	cf.lStructSize = sizeof(cf);
	cf.hwndOwner = m_hWnd;
	cf.lpLogFont = &m_logFont;
	cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;

	if (!ChooseFontW(&cf))
		return;

	HFONT newFont = CreateFontIndirectW(&m_logFont);
	if (!newFont)
		return;

	SendMessage(m_hEdit, WM_SETFONT, (WPARAM)newFont, TRUE);

	if (m_hFont)
		DeleteObject(m_hFont);
		m_hFont = newFont;
}

void NotesApp::ShowStats()
{
	std::wstring text = GetText();
	int lines = (int)SendMessage(m_hEdit, EM_GETLINECOUNT, 0, 0);
	int chars = (int)text.size();
	int words = 0;
	bool inWord = false;
	for (wchar_t ch : text)
	{
		if (iswspace(ch))
		{
			if (inWord)
			{
				inWord = false;
				++words;
			}
		}
		else
		{
			inWord = true;
		}
	}
	if (inWord)
		++words;
	WCHAR buf[100];
	wsprintfW(buf, L"Lines: %d\nWords: %d\nCharacters: %d", lines, words, chars);
	MessageBox(m_hWnd, buf, L"Statistics", MB_OK | MB_ICONINFORMATION);
}

void NotesApp::WordFreq()
{
	std::wstring text = GetText();
	std::map<std::wstring, int> wordFreq;
	std::wstring word;

	auto saveWord = [&]()
		{
			if (!word.empty())
			{
				if (!wordFreq[word])
					wordFreq[word] = 0;

				++wordFreq[word];
				word.clear();
			}
		};

	for (wchar_t ch : text)
	{
		if (iswalnum(ch))
		{
			word += (wchar_t)towlower(ch);
		}
		else
		{
			saveWord();
		}
	}

	saveWord();

	if (wordFreq.empty())
	{
		MessageBoxW(m_hWnd, L"No words in the note.", L"Word Frequency",
			MB_OK | MB_ICONINFORMATION);
		return;
	}

	std::vector<std::pair<std::wstring, int>> sortedWords(
		wordFreq.begin(), wordFreq.end());

	std::sort(sortedWords.begin(), sortedWords.end(),
		[](const auto& a, const auto& b)
		{
			if (a.second != b.second)
				return a.second > b.second;

			return a.first < b.first;
		});

	std::wstring output = L"Word - Count:\n";

	for (const auto& item : sortedWords)
	{
		output += item.first;
		output += L" - ";
		output += std::to_wstring(item.second);
		output += L"\n";
	}

	MessageBoxW(m_hWnd, output.c_str(), L"Word Frequency",
		MB_OK | MB_ICONINFORMATION);
}

void NotesApp::UpperCase()
{
	std::wstring text = GetText();
	CharUpperBuffW(text.data(), static_cast<DWORD>(text.size()));
	SetText(text);
}

void NotesApp::LowerCase()
{
	std::wstring text = GetText();
	CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
	SetText(text);
}

void NotesApp::TitleCase()
{
	std::wstring text = GetText();
	bool newWord = true;
	for (wchar_t& ch : text)
	{
		if (iswspace(ch))
		{
			newWord = true;
		}
		else
		{
			if (newWord)
			{
				CharUpperBuffW(&ch, 1);
				newWord = false;
			}
			else
			{
				CharLowerBuffW(&ch, 1);
			}
		}
	}
	SetText(text);
}

void NotesApp::SentenceCase()
{
	std::wstring text = GetText();
	bool newSentence = true;
	for (wchar_t& ch : text)
	{
		if (newSentence && iswalpha(ch))
		{
			CharUpperBuffW(&ch, 1);
			newSentence = false;
		}
		else
		{
			CharLowerBuffW(&ch, 1);
		}
		if (ch == L'.' || ch == L'!' || ch == L'?')
		{
			newSentence = true;
		}
	}
	SetText(text);
}

void NotesApp::RemoveExtraSpaces()
{
	std::wstring text = GetText();
	std::wstring result;
	bool inSpace = false;
	for (wchar_t ch : text)
	{
		if (iswspace(ch))
		{
			if (!inSpace)
			{
				result += L' ';
				inSpace = true;
			}
		}
		else
		{
			result += ch;
			inSpace = false;
		}
	}
	SetText(result);
}

void NotesApp::SortLines()
{
	std::wstring text = GetText();
	std::vector<std::wstring> lines;
	size_t start = 0;
	size_t end = text.find(L'\n');
	while (end != std::wstring::npos)
	{
		lines.push_back(text.substr(start, end - start));
		start = end + 1;
		end = text.find(L'\n', start);
	}
	lines.push_back(text.substr(start));
	std::sort(lines.begin(), lines.end());
	std::wstring sortedText;
	for (const auto& line : lines)
	{
		sortedText += line + L'\n';
	}
	SetText(sortedText);
}

void NotesApp::ReverseLines()
{
	std::wstring text = GetText();
	std::vector<std::wstring> lines;

	size_t start = 0;
	size_t end = text.find(L'\n');

	while (end != std::wstring::npos)
	{
		std::wstring line = text.substr(start, end - start);

		if (!line.empty() && line.back() == L'\r')
			line.pop_back();

		lines.push_back(line);
		start = end + 1;
		end = text.find(L'\n', start);
	}

	if (start < text.size())
		lines.push_back(text.substr(start));

	std::reverse(lines.begin(), lines.end());

	std::wstring reversedText;

	for (size_t i = 0; i < lines.size(); ++i)
	{
		if (i > 0)
			reversedText += L"\r\n";

		reversedText += lines[i];
	}

	SetText(reversedText);
}