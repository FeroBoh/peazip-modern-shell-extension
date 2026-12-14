#pragma once
// Independent, per-user custom PeaZip commands. No shell execution or external executables.
// This header is shared by the standalone configurator and Explorer COM extension.
#include <windows.h>
#include <objbase.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cwchar>
#include "AdvancedTaskModel.h"

namespace pmcustom {
static constexpr wchar_t kRoot[] = L"Software\\PeaZipModernMenu\\CustomCommands";
static constexpr size_t kMaxCustom = 64;
struct Item {
    std::wstring id;      // Persistent GUID including braces
    std::wstring name;    // User-visible menu name
    std::wstring sw;      // Single PeaZip first argument (e.g. -add2zip)
    int icon = 2;         // PeaZip ICL index (-1..31) or stable companion artwork ID (32..68)
    bool enabled = true;
    bool advanced = false;           // false=peazip.exe simple, true=7z.exe imported task
    std::wstring taskOptions;        // quoted argv (flags only, no executable/output/input/password)
    std::wstring taskFormat = L"7z";
    DWORD outputMode = 0;            // 0=Downloads, 1=selection folder, 2=ask, 3=fixed folder
    std::wstring outputFolder;
    std::wstring outputName = L"{name}.7z";
    bool passwordRequired = false;
};
inline bool ValidGuid(const std::wstring& text) {
    GUID id{};
    return text.size() == 38 && text.front() == L'{' && text.back() == L'}' &&
           SUCCEEDED(CLSIDFromString(text.c_str(), &id));
}
inline std::wstring NewId() {
    GUID id{}; wchar_t buf[40]{};
    if (FAILED(CoCreateGuid(&id))) return L"";
    StringFromGUID2(id, buf, 40);
    return buf;
}
inline std::wstring Get(HKEY key, const wchar_t* name) {
    DWORD type=0, size=0;
    if (RegQueryValueExW(key,name,nullptr,&type,nullptr,&size)!=ERROR_SUCCESS ||
        type!=REG_SZ || size<2 || size>65536) return L"";
    std::wstring value(size/sizeof(wchar_t)+1,L'\0');
    if (RegQueryValueExW(key,name,nullptr,&type,(LPBYTE)value.data(),&size)!=ERROR_SUCCESS) return L"";
    value.resize(wcsnlen_s(value.c_str(),value.size()));
    return value;
}
inline DWORD GetNum(HKEY key, const wchar_t* name, DWORD def=0) {
    DWORD value=def, size=sizeof(value), type=0;
    return RegQueryValueExW(key,name,nullptr,&type,(LPBYTE)&value,&size)==ERROR_SUCCESS &&
           type==REG_DWORD && size==sizeof(value) ? value : def;
}
inline bool Put(HKEY key, const wchar_t* name, const std::wstring& value) {
    return RegSetValueExW(key,name,0,REG_SZ,(const BYTE*)value.c_str(),
           (DWORD)((value.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
inline bool PutNum(HKEY key, const wchar_t* name, DWORD value) {
    return RegSetValueExW(key,name,0,REG_DWORD,(const BYTE*)&value,sizeof(value))==ERROR_SUCCESS;
}
inline bool IsSane(const Item& it) {
    return ValidGuid(it.id) && it.name.size()<=160 && it.sw.size()<=200 &&
           it.name.find(L'\n')==std::wstring::npos &&
           it.sw.find(L'\n')==std::wstring::npos &&
           it.icon>=-1 && it.icon<=68 && it.taskOptions.size()<=32768 &&
           it.outputFolder.size()<=1024 && it.outputName.size()<=180 &&
           it.outputMode<=3 && (!it.advanced ||
             ((it.taskFormat==L"7z" || it.taskFormat==L"zip") &&
              pmadvanced::ValidOutputTemplate(it.outputName,it.taskFormat)));
}
inline std::vector<Item> Load() {
    std::vector<Item> entries;
    HKEY root=nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,kRoot,0,KEY_ENUMERATE_SUB_KEYS|KEY_QUERY_VALUE,&root)!=ERROR_SUCCESS)
        return entries;
    for (DWORD i=0; i<256 && entries.size()<kMaxCustom; ++i) {
        wchar_t name[128]{}; DWORD len=127;
        LONG status=RegEnumKeyExW(root,i,name,&len,nullptr,nullptr,nullptr,nullptr);
        if (status==ERROR_NO_MORE_ITEMS) break;
        if (status!=ERROR_SUCCESS || !ValidGuid(name)) continue;
        HKEY sub=nullptr;
        if (RegOpenKeyExW(root,name,0,KEY_QUERY_VALUE,&sub)!=ERROR_SUCCESS) continue;
        Item e;
        e.id=name; e.name=Get(sub,L"Name"); e.sw=Get(sub,L"Switch");
        e.icon=(int)GetNum(sub,L"Icon",2);
        e.enabled=GetNum(sub,L"Enabled",1)!=0;
        e.advanced=GetNum(sub,L"Kind",0)==1;
        if(e.advanced) {
            e.taskOptions=Get(sub,L"TaskOptions");
            e.taskFormat=Get(sub,L"TaskFormat");
            e.outputMode=GetNum(sub,L"OutputMode",0);
            e.outputFolder=Get(sub,L"OutputFolder");
            e.outputName=Get(sub,L"OutputName");
            e.passwordRequired=GetNum(sub,L"AskPassword",0)!=0;
        }
        RegCloseKey(sub);
        if (IsSane(e) && !e.name.empty()) entries.push_back(std::move(e));
    }
    RegCloseKey(root);
    return entries;
}
inline bool Save(const Item& e) {
    if (!IsSane(e) || e.name.empty()) return false;
    HKEY root=nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER,kRoot,0,nullptr,0,KEY_CREATE_SUB_KEY,nullptr,&root,nullptr)!=ERROR_SUCCESS)
        return false;
    HKEY sub=nullptr;
    LONG st=RegCreateKeyExW(root,e.id.c_str(),0,nullptr,0,KEY_SET_VALUE,nullptr,&sub,nullptr);
    RegCloseKey(root);
    if (st!=ERROR_SUCCESS) return false;
    bool result=Put(sub,L"Name",e.name) && Put(sub,L"Switch",e.sw) &&
                PutNum(sub,L"Icon",(DWORD)e.icon) &&
                PutNum(sub,L"Enabled",e.enabled?1:0) && PutNum(sub,L"Kind",e.advanced?1:0);
    if (e.advanced) {
        result=Put(sub,L"TaskOptions",e.taskOptions) && Put(sub,L"TaskFormat",e.taskFormat) &&
            PutNum(sub,L"OutputMode",e.outputMode) && Put(sub,L"OutputFolder",e.outputFolder) &&
            Put(sub,L"OutputName",e.outputName) &&
            PutNum(sub,L"AskPassword",e.passwordRequired?1:0) && result;
    }
    // Clear legacy Simple extra-argument values so they cannot be silently
    // resurrected by an older experimental build. They are no longer used.
    const LONG oldExtra=RegDeleteValueW(sub,L"Extra");
    if(oldExtra!=ERROR_SUCCESS && oldExtra!=ERROR_FILE_NOT_FOUND) result=false;
    RegCloseKey(sub);
    return result;
}
inline bool Erase(const std::wstring& id) {
    if (!ValidGuid(id)) return false;
    HKEY root=nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,kRoot,0,KEY_WRITE,&root)!=ERROR_SUCCESS) return false;
    LONG st=RegDeleteTreeW(root,id.c_str());
    RegCloseKey(root);
    return st==ERROR_SUCCESS || st==ERROR_FILE_NOT_FOUND;
}
inline const Item* Find(const std::vector<Item>& entries,const std::wstring& id) {
    for (const auto& e:entries) if (_wcsicmp(e.id.c_str(),id.c_str())==0) return &e;
    return nullptr;
}
inline std::wstring Token(const std::wstring& id) { return L"custom:"+id; }
inline bool IsToken(const std::wstring& token) {
    return token.size()>7 && token.compare(0,7,L"custom:")==0 && ValidGuid(token.substr(7));
}
} // pmcustom
