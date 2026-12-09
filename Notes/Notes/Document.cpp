#include "framework.h"
#include "Document.h"
#include <fstream>

static std::wstring Utf8ToWide(const std::string& bytes)
{
    if (bytes.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), nullptr, 0);
    std::wstring text(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), &text[0], len);
    return text;
}

static std::string WideToUtf8(const std::wstring& text)
{
    if (text.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    std::string bytes(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &bytes[0], len, nullptr, nullptr);
    return bytes;
}

Document::Document() : m_modified(false)
{
}

void Document::Reset()
{
    m_path.clear();
    m_modified = false;
}

std::wstring Document::FileName() const
{
    if (m_path.empty())
        return L"Untitled";

    size_t slash = m_path.find_last_of(L"\\/");    
    if (slash == std::wstring::npos)
        return m_path;
    return m_path.substr(slash + 1);
}

bool Document::Load(const std::wstring& path, std::wstring& text)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return false;

    file.seekg(0, std::ios::end);
    size_t size = (size_t)file.tellg();
    file.seekg(0, std::ios::beg);
    std::string bytes(size, '\0');
    if (size > 0)
        file.read(&bytes[0], size);

    if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF &&
        (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF)
        bytes.erase(0, 3);

    std::wstring raw = Utf8ToWide(bytes);

    text.clear();
    for (size_t i = 0; i < raw.size(); ++i)
    {
        if (raw[i] == L'\n' && (i == 0 || raw[i - 1] != L'\r'))
            text += L'\r';
        text += raw[i];
    }

    m_path = path;
    m_modified = false;
    return true;
}

bool Document::Save(const std::wstring& path, const std::wstring& text)
{
    std::ofstream file(path, std::ios::binary);
    if (!file)
        return false;

    std::string bytes = WideToUtf8(text);
    file.write(bytes.c_str(), bytes.size());
    if (!file)
        return false;

    m_path = path;
    m_modified = false;
    return true;
}