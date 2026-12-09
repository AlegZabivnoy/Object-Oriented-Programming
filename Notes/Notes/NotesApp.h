#pragma once
#include <Windows.h>
#include <CommCtrl.h>
#include <string>
#include "Document.h"
#include "FindReplace.h"

class NotesApp
{
public:
	static NotesApp& Instance();

	NotesApp(const NotesApp&) = delete;
	NotesApp& operator=(const NotesApp&) = delete;

	void OnCreate(HWND hWnd, HINSTANCE hInst);
	void OnSize(int width, int height);
	bool OnCommand(int id, int code);
	LRESULT OnCtlColorEdit(HDC hdc);
	LRESULT OnNotify(LPARAM lParam);
	void OnSetFocus();
	void OnDestroy();
	void OnInitMenuPopup(HMENU hMenu);
	bool OnClose();

private:
	NotesApp();
	~NotesApp();

	void CreateToolbar(HINSTANCE hInst);
	void SetDarkTheme(bool dark);
	void UpdateStatus();
	void UpdateTitle();

	std::wstring GetText();
	void SetText(const std::wstring& text);

	void FileNew();
	void FileOpen();
	void ChooseFontForEdit();
	void ShowStats();
	void WordFreq();
	void UpperCase();
	void LowerCase();
	void TitleCase();
	void SentenceCase();
	void RemoveExtraSpaces();
	void SortLines();
	void ReverseLines();
	bool FileSave();
	bool FileSaveAs();
	bool AskToSave();

	HWND m_hWnd;
	HWND m_hEdit;
	HWND m_hToolbar;
	HWND m_hStatus;
	HIMAGELIST m_hImages;
	HFONT m_hFont;
	HBRUSH m_hBackBrush;
	bool m_darkTheme;
	Document m_doc;
	FindReplaceDialog m_findDlg;
	LOGFONT m_logFont;
};