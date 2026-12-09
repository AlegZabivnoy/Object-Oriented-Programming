#pragma once
#include <string>

class Document
{
public:
    Document();

    bool Load(const std::wstring& path, std::wstring& text);        
    bool Save(const std::wstring& path, const std::wstring& text);  
    void Reset();                                                    

    std::wstring Path() const { return m_path; }
    std::wstring FileName() const;                  
    bool HasPath() const { return !m_path.empty(); }

    bool IsModified() const { return m_modified; }
    void SetModified(bool value) { m_modified = value; }

private:
    std::wstring m_path;    
    bool m_modified;        
};