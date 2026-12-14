// PeaZip Modern Menu configuration UI (standalone, no runtime or PowerShell).
// MIT licensed independent community companion: no PeaZip source embedded.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include <cwchar>
#include <utility>
#include <memory>
#include "CustomCommands.h"
#include "InteractivePickers.h"
#include "AdvancedTaskEditor.h"

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "Comdlg32.lib")
#pragma comment(lib, "Shlwapi.lib")
#pragma comment(lib, "Advapi32.lib")

static constexpr wchar_t kBase[] = L"Software\\PeaZipModernMenu";
static constexpr wchar_t kCommands[] = L"Software\\PeaZipModernMenu\\Commands";

struct Spec { const wchar_t* key; const wchar_t* label; bool defaultShown; };
static constexpr Spec kSpecs[] = {
    {L"ExtractDialog", L"Extract...", true},
    {L"ExtractHere", L"Extract here", true},
    {L"ExtractSmart", L"Extract here (smart new folder)", true},
    {L"ExtractNewFolder", L"Extract here (in new folder)", true},
    {L"Test", L"Test archive(s) [optional]", false},
    {L"OpenAsArchive", L"Open as archive", true},
    {L"BrowsePath", L"Browse path with PeaZip", true},
    {L"AddGUI", L"Add to archive", true},
    {L"Add7Z", L"Add to 7Z", true},
    {L"AddZIP", L"Add to ZIP", true},
    {L"Encrypt7Z", L"Encrypt (7Z)", true},
    {L"Convert", L"Convert", true},
    {L"HashTools", L"CRC, hash and file tools", true}
};
static constexpr size_t kSpecCount = sizeof(kSpecs) / sizeof(kSpecs[0]);
struct Entry {
    size_t specIndex = 0;
    bool checked = true;
    bool custom = false;
    pmcustom::Item definition;
};
static std::vector<Entry> g_entries;
static HWND g_window = nullptr, g_list = nullptr, g_detect = nullptr,
            g_separator = nullptr, g_path = nullptr, g_up = nullptr, g_down = nullptr;
static HWND g_edit = nullptr, g_remove = nullptr;
static HFONT g_font = nullptr;
static bool g_refreshing = false;

enum ControlId { ID_LIST=101, ID_UP, ID_DOWN, ID_RESTORE, ID_DETECT, ID_SEPARATOR,
                 ID_PATH, ID_BROWSE, ID_SAVE, ID_CANCEL,
                 ID_NEW_CUSTOM, ID_NEW_ADVANCED, ID_EDIT_CUSTOM, ID_REMOVE_CUSTOM,
                 ID_EXPORT, ID_IMPORT };

static DWORD ReadDword(const wchar_t* subkey, const wchar_t* key, DWORD fallback) {
    DWORD value = fallback, bytes = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, subkey, key, RRF_RT_REG_DWORD,
                        nullptr, &value, &bytes) == ERROR_SUCCESS ? value : fallback;
}

static std::wstring ReadString(const wchar_t* subkey, const wchar_t* valueName) {
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subkey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return L"";
    DWORD type = 0, bytes = 0;
    LONG err = RegQueryValueExW(key, valueName, nullptr, &type, nullptr, &bytes);
    std::wstring result;
    if (err == ERROR_SUCCESS && type == REG_SZ && bytes >= sizeof(wchar_t) && bytes <= 65536) {
        std::wstring value(bytes / sizeof(wchar_t) + 1, L'\0');
        err = RegQueryValueExW(key, valueName, nullptr, &type,
                               reinterpret_cast<BYTE*>(value.data()), &bytes);
        if (err == ERROR_SUCCESS) {
            value.resize(wcsnlen_s(value.c_str(), value.size()));
            result = std::move(value);
        }
    }
    RegCloseKey(key);
    return result;
}

static bool PutDword(HKEY key, const wchar_t* name, DWORD value) {
    return RegSetValueExW(key, name, 0, REG_DWORD,
                          reinterpret_cast<const BYTE*>(&value), sizeof(value)) == ERROR_SUCCESS;
}
static bool PutString(HKEY key, const wchar_t* name, const std::wstring& value) {
    return RegSetValueExW(key, name, 0, REG_SZ,
                          reinterpret_cast<const BYTE*>(value.c_str()),
                          static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
}

static bool EntryTokenMatches(const Entry& e, const std::wstring& token) {
    return e.custom ? pmcustom::Token(e.definition.id) == token : token == kSpecs[e.specIndex].key;
}
static void Load() {
    g_entries.clear();
    const auto custom = pmcustom::Load();
    std::wstring order = ReadString(kBase, L"CommandOrder");
    size_t start = 0;
    while (start <= order.size()) {
        size_t stop = order.find(L';', start);
        if (stop == std::wstring::npos) stop = order.size();
        const std::wstring token = order.substr(start, stop - start);
        bool exists = false;
        for (const auto& entry : g_entries) if (EntryTokenMatches(entry,token)) exists=true;
        if (!exists) {
            for (size_t i=0;i<kSpecCount;++i) {
                if (token==kSpecs[i].key) {
                    g_entries.push_back({i,ReadDword(kCommands,kSpecs[i].key,kSpecs[i].defaultShown?1U:0U)!=0,false,{}});
                    break;
                }
            }
            if (pmcustom::IsToken(token)) {
                const auto* c=pmcustom::Find(custom,token.substr(7));
                if (c) g_entries.push_back({0,c->enabled,true,*c});
            }
        }
        if (stop == order.size()) break;
        start = stop + 1;
    }
    for (size_t i=0;i<kSpecCount;++i) {
        bool found=false;
        for (const auto& e:g_entries) if (!e.custom && e.specIndex==i) found=true;
        if (!found) g_entries.push_back({i,ReadDword(kCommands,kSpecs[i].key,kSpecs[i].defaultShown?1U:0U)!=0,false,{}});
    }
    for (const auto& c:custom) {
        bool found=false;
        for (const auto& e:g_entries) if (e.custom && e.definition.id==c.id) found=true;
        if (!found) g_entries.push_back({0,c.enabled,true,c});
    }
}

static void SyncChecks() {
    for (int i = 0; i < static_cast<int>(g_entries.size()); ++i)
        g_entries[i].checked = ListView_GetCheckState(g_list, i) != FALSE;
}
static int SelectedIndex() {
    return ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
}
static void UpdateArrows() {
    int i = SelectedIndex();
    EnableWindow(g_up, i > 0);
    EnableWindow(g_down, i >= 0 && i < static_cast<int>(g_entries.size()) - 1);
    if(g_edit) EnableWindow(g_edit, i>=0 && g_entries[i].custom);
    if(g_remove) EnableWindow(g_remove, i>=0 && g_entries[i].custom);
}
static void RenderList(int select) {
    g_refreshing = true;
    ListView_DeleteAllItems(g_list);
    for (int i = 0; i < static_cast<int>(g_entries.size()); ++i) {
        const auto& entry = g_entries[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        std::wstring display=entry.custom ?
            (entry.definition.advanced?L"[Advanced] ":L"[Simple] ")+entry.definition.name :
            kSpecs[entry.specIndex].label;
        item.pszText = display.data();
        ListView_InsertItem(g_list, &item);
        ListView_SetCheckState(g_list, i, entry.checked ? TRUE : FALSE);
    }
    if (select >= 0 && select < static_cast<int>(g_entries.size())) {
        ListView_SetItemState(g_list, select, LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_list, select, FALSE);
    }
    g_refreshing = false;
    UpdateArrows();
}
static void MoveSelected(int offset) {
    const int i = SelectedIndex();
    const int j = i + offset;
    if (i < 0 || j < 0 || j >= static_cast<int>(g_entries.size())) return;
    SyncChecks();
    std::swap(g_entries[i], g_entries[j]);
    RenderList(j);
}

static bool Save() {
    SyncChecks();
    const int size = GetWindowTextLengthW(g_path);
    std::wstring path(size + 1, L'\0');
    GetWindowTextW(g_path, path.data(), size + 1);
    path.resize(size);
    if (!path.empty()) {
        const DWORD attrs = GetFileAttributesW(path.c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY) ||
            _wcsicmp(PathFindFileNameW(path.c_str()), L"peazip.exe") != 0) {
            MessageBoxW(g_window, L"Select an existing peazip.exe or leave the field empty.",
                        L"Invalid PeaZip path", MB_OK | MB_ICONWARNING);
            return false;
        }
    }
    HKEY base = nullptr, commands = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kBase, 0, nullptr, 0, KEY_SET_VALUE,
                        nullptr, &base, nullptr) != ERROR_SUCCESS ||
        RegCreateKeyExW(HKEY_CURRENT_USER, kCommands, 0, nullptr, 0, KEY_SET_VALUE,
                        nullptr, &commands, nullptr) != ERROR_SUCCESS) {
        if (base) RegCloseKey(base);
        if (commands) RegCloseKey(commands);
        MessageBoxW(g_window, L"Could not open current-user registry settings.",
                    L"Registry error", MB_OK | MB_ICONERROR);
        return false;
    }
    bool ok = true;
    std::wstring order;
    for (const auto& e : g_entries) {
        if (!order.empty()) order += L';';
        if (e.custom) {
            auto c = e.definition;
            c.enabled = e.checked;
            order += pmcustom::Token(c.id);
            ok = pmcustom::Save(c) && ok;
        } else {
            const Spec& spec = kSpecs[e.specIndex];
            order += spec.key;
            ok = PutDword(commands, spec.key, e.checked ? 1 : 0) && ok;
        }
    }
    // Remove entries the user deliberately deleted, but leave all other per-user settings intact.
    const auto existingCustom = pmcustom::Load();
    for (const auto& old:existingCustom) {
        bool keep=false;
        for (const auto& e:g_entries)
            if (e.custom && e.definition.id==old.id) { keep=true; break; }
        if (!keep) ok = pmcustom::Erase(old.id) && ok;
    }
    ok = PutString(base, L"CommandOrder", order) && ok;
    ok = PutDword(base, L"DetectArchives",
                   SendMessageW(g_detect, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0) && ok;
    ok = PutDword(base, L"ShowSeparators",
                   SendMessageW(g_separator, BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0) && ok;
    if (path.empty()) {
        const LONG status = RegDeleteValueW(base, L"ExecutablePath");
        ok = (status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND) && ok;
    } else ok = PutString(base, L"ExecutablePath", path) && ok;
    RegCloseKey(commands);
    RegCloseKey(base);
    if (!ok) {
        MessageBoxW(g_window, L"One or more settings could not be saved.",
                    L"Registry error", MB_OK | MB_ICONERROR);
        return false;
    }
    return true;
}



// Portable backup format: UTF-8 lines, no executable paths, commands or scripts are run on import.
// First line is PZM2, followed by F, B, S (Simple), or A (Advanced)
// records. Simple records have no optional argument field. Order is preserved.
static std::wstring Escape(const std::wstring& value) {
    static constexpr wchar_t hex[]=L"0123456789ABCDEF";
    std::wstring out;
    for (wchar_t c:value) {
        if (c==L'|' || c==L'%' || c==L'\r' || c==L'\n') {
            out+=L'%';
            for (int shift=12;shift>=0;shift-=4) out+=hex[(static_cast<unsigned>(c)>>shift)&15];
        } else out+=c;
    }
    return out;
}
static bool Unescape(const std::wstring& in,std::wstring& out) {
    out.clear();
    for (size_t i=0;i<in.size();++i) {
        if(in[i]!=L'%') {out+=in[i];continue;}
        if(i+4>=in.size()) return false;
        unsigned n=0;
        for(int j=1;j<=4;++j) {
            const wchar_t c=in[i+j];
            int d=(c>=L'0'&&c<=L'9')?c-L'0':(c>=L'A'&&c<=L'F')?c-L'A'+10:-1;
            if(d<0) return false;
            n=n*16+(unsigned)d;
        }
        out+=(wchar_t)n; i+=4;
    }
    return true;
}
static std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep) {
    std::vector<std::wstring> out;
    size_t pos=0;
    while(pos<=s.size()) {
        size_t e=s.find(sep,pos);
        if(e==std::wstring::npos) e=s.size();
        out.push_back(s.substr(pos,e-pos));
        if(e==s.size()) break;
        pos=e+1;
    }
    return out;
}
static std::wstring ReadText(HWND control) {
    const int count=GetWindowTextLengthW(control);
    std::wstring s(static_cast<size_t>(count)+1,L'\0');
    GetWindowTextW(control,s.data(),count+1);
    s.resize(count);
    return s;
}
static std::wstring SelectBackupFile(bool save) {
    wchar_t file[MAX_PATH]{};
    OPENFILENAMEW dlg{};
    dlg.lStructSize=sizeof(dlg);
    dlg.hwndOwner=g_window;
    dlg.lpstrFilter=L"PeaZip Menu backup (*.pzmenu)\0*.pzmenu\0All files (*.*)\0*.*\0\0";
    dlg.lpstrFile=file; dlg.nMaxFile=MAX_PATH;
    dlg.lpstrDefExt=L"pzmenu";
    dlg.Flags=OFN_PATHMUSTEXIST | (save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if ((save?GetSaveFileNameW(&dlg):GetOpenFileNameW(&dlg))) return file;
    return L"";
}
static bool Utf8Write(const std::wstring& path,const std::wstring& content) {
    const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,content.c_str(),
                                    (int)content.size(),nullptr,0,nullptr,nullptr);
    if(n<=0 || n>1048576) return false;
    std::string utf8(static_cast<size_t>(n),'\0');
    if (!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,content.c_str(),
                             (int)content.size(),utf8.data(),n,nullptr,nullptr)) return false;
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD wrote=0;
    bool ok=WriteFile(h,utf8.data(),(DWORD)utf8.size(),&wrote,nullptr)!=FALSE && wrote==utf8.size();
    CloseHandle(h);
    return ok;
}
static bool Utf8Read(const std::wstring& path,std::wstring& content) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(h,&size) || size.QuadPart<=0 || size.QuadPart>1048576) {CloseHandle(h);return false;}
    std::string bytes(static_cast<size_t>(size.QuadPart),'\0');
    DWORD read=0;
    bool ok=ReadFile(h,bytes.data(),(DWORD)bytes.size(),&read,nullptr)!=FALSE && read==bytes.size();
    CloseHandle(h);
    if(!ok) return false;
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data(),(int)bytes.size(),nullptr,0);
    if(n<=0) return false;
    content.resize(n);
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes.data(),(int)bytes.size(),content.data(),n)>0;
}
static void ExportSettings() {
    const auto path=SelectBackupFile(true);
    if(path.empty()) return;
    SyncChecks();
    std::wstring content=L"PZM2\n";
    content+=L"F|"+std::to_wstring(SendMessageW(g_detect,BM_GETCHECK,0,0)==BST_CHECKED?1:0)+L"|"+
             std::to_wstring(SendMessageW(g_separator,BM_GETCHECK,0,0)==BST_CHECKED?1:0)+L"\n";
    for(const auto& e:g_entries) {
        if(e.custom) {
            const auto& c=e.definition;
            if(c.advanced) {
                // No original paths, passwords or binary paths are exported.
                content+=L"A|"+Escape(c.id)+L"|"+Escape(c.name)+L"|"+
                         Escape(c.taskOptions)+L"|"+Escape(c.taskFormat)+L"|"+
                         std::to_wstring(c.outputMode)+L"|"+Escape(c.outputFolder)+L"|"+
                         Escape(c.outputName)+L"|"+(c.passwordRequired?L"1":L"0")+L"|"+
                         std::to_wstring(c.icon)+L"|"+(e.checked?L"1":L"0")+L"\n";
            } else {
                content+=L"S|"+Escape(c.id)+L"|"+Escape(c.name)+L"|"+Escape(c.sw)+L"|"+
                         std::to_wstring(c.icon)+L"|"+(e.checked?L"1":L"0")+L"\n";
            }
        } else {
            content+=L"B|"+Escape(kSpecs[e.specIndex].key)+L"|"+(e.checked?L"1":L"0")+L"\n";
        }
    }
    MessageBoxW(g_window,Utf8Write(path,content) ?
        L"PZM2 exported: Simple + Advanced tasks, icons, settings and order.\nNo passwords or executable paths are included." :
        L"Unable to export settings.",L"Export settings",MB_OK|MB_ICONINFORMATION);
}
static bool ParseInt(const std::wstring& v,int min,int max,int& out) {
    try {size_t size=0;int x=std::stoi(v,&size);
        if(size!=v.size() || x<min || x>max)return false;
        out=x;return true;
    } catch(...) {return false;}
}
static bool SafeAdvancedOptions(const std::wstring& args) {
    int n=0;
    std::wstring line=L"7z "+args;
    LPWSTR* argv=CommandLineToArgvW(line.c_str(),&n);
    if(!argv||n<1||n>129){if(argv)LocalFree(argv);return false;}
    std::vector<std::wstring> values;
    for(int i=1;i<n;++i)values.emplace_back(argv[i]);
    LocalFree(argv);
    return !pmadvanced::HasForbiddenSwitch(values);
}
static void ImportSettings() {
    const auto path=SelectBackupFile(false);
    if(path.empty()) return;
    std::wstring data;
    if(!Utf8Read(path,data)) {MessageBoxW(g_window,L"Cannot read UTF-8 backup (max 1 MB).",L"Import error",MB_OK|MB_ICONERROR);return;}
    auto lines=Split(data,L'\n');
    if(lines.empty() || lines[0]!=L"PZM2") {
        MessageBoxW(g_window,L"Unsupported backup format. Only PZM2 backups are supported.",
                    L"Import error",MB_OK|MB_ICONERROR);return;
    }
    std::vector<Entry> imported;
    bool detect=true,separators=true;
    size_t customCount=0;
    bool valid=true;
    bool ignoredLegacyExtras=false;
    for(size_t i=1;i<lines.size() && valid;++i) {
        std::wstring line=lines[i];
        if(!line.empty() && line.back()==L'\r')line.pop_back();
        if(line.empty())continue;
        auto parts=Split(line,L'|');
        if(parts[0]==L"F" && parts.size()==3) {
            if((parts[1]!=L"0" && parts[1]!=L"1") || (parts[2]!=L"0" && parts[2]!=L"1"))valid=false;
            else {detect=parts[1]==L"1";separators=parts[2]==L"1";}
        } else if(parts[0]==L"B" && parts.size()==3) {
            std::wstring key;
            if(!Unescape(parts[1],key) || (parts[2]!=L"0" && parts[2]!=L"1")) {valid=false;break;}
            bool known=false;
            for(size_t k=0;k<kSpecCount;++k) if(key==kSpecs[k].key) {
                known=true;bool dup=false;
                for(const auto& e:imported)if(!e.custom && e.specIndex==k)dup=true;
                if(dup)valid=false;
                else imported.push_back({k,parts[2]==L"1",false,{}});
            }
            if(!known)valid=false;
        } else if((parts[0]==L"S" && (parts.size()==6 || parts.size()==7)) || (parts[0]==L"A" && parts.size()==11)) {
            pmcustom::Item c;
            c.advanced=parts[0]==L"A";
            if(!Unescape(parts[1],c.id) || !Unescape(parts[2],c.name)){valid=false;break;}
            int icon=0;
            if(c.advanced){
                int output=0;
                if(!Unescape(parts[3],c.taskOptions) || !Unescape(parts[4],c.taskFormat) ||
                   !ParseInt(parts[5],0,3,output) || !Unescape(parts[6],c.outputFolder) ||
                   !Unescape(parts[7],c.outputName) || (parts[8]!=L"0"&&parts[8]!=L"1") ||
                   !ParseInt(parts[9],-1,68,icon) || (parts[10]!=L"0"&&parts[10]!=L"1"))valid=false;
                c.outputMode=(DWORD)output;c.passwordRequired=parts[8]==L"1";
                c.enabled=parts[10]==L"1";
                if(!SafeAdvancedOptions(c.taskOptions))valid=false;
            }else{
                // Read older private Beta PZM2 records with an Extra field,
                // but explicitly ignore that obsolete field (never execute it).
                size_t iconField=4,enabledField=5;
                if(parts.size()==7) {
                    std::wstring discarded;
                    if(!Unescape(parts[4],discarded))valid=false;
                    if(!discarded.empty())ignoredLegacyExtras=true;
                    iconField=5;enabledField=6;
                }
                if(!Unescape(parts[3],c.sw) || !ParseInt(parts[iconField],-1,68,icon) ||
                   (parts[enabledField]!=L"0"&&parts[enabledField]!=L"1"))valid=false;
                c.enabled=parts[enabledField]==L"1";
            }
            c.icon=icon;
            for(const auto& e:imported)if(e.custom && _wcsicmp(e.definition.id.c_str(),c.id.c_str())==0)valid=false;
            if(!pmcustom::IsSane(c) || c.name.empty() || ++customCount>pmcustom::kMaxCustom)valid=false;
            if(valid)imported.push_back({0,c.enabled,true,c});
        } else valid=false;
    }
    if(!valid){MessageBoxW(g_window,L"Invalid, unsafe or oversized backup. No changes were made.",L"Import error",MB_OK|MB_ICONERROR);return;}
    for(size_t k=0;k<kSpecCount;++k){
        bool found=false;for(const auto& e:imported)if(!e.custom&&e.specIndex==k)found=true;
        if(!found)imported.push_back({k,kSpecs[k].defaultShown,false,{}});
    }
    // Import updates the editor only; the user must still click Save to apply.
    // Keep an overwrite confirmation, without obsolete experimental testing warnings.
    if(MessageBoxW(g_window,
       L"Replace the current command list with the selected PZM2 backup?\n"
       L"Changes will take effect only after you click Save.",
       L"Import settings",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    g_entries=std::move(imported);RenderList(0);
    SendMessageW(g_detect,BM_SETCHECK,detect?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_separator,BM_SETCHECK,separators?BST_CHECKED:BST_UNCHECKED,0);
    MessageBoxW(g_window,ignoredLegacyExtras ?
        L"Imported. Old Simple additional arguments were discarded. Click Save to apply." :
        L"Imported into editor. Click Save to apply, or Cancel to discard.",
        L"Import complete",MB_OK|MB_ICONINFORMATION);
}

// Contextual, searchable catalog and native icon gallery.
// Both are built into Configure Menu: no PeaZip GUI is opened while editing.
enum : int { ID_EDITOR_SWITCH=1201,
             ID_EDITOR_ICON=1203, ID_EDITOR_SAVE=1204, ID_EDITOR_CANCEL=1205 };
struct EditorState {
    HWND window=nullptr, title=nullptr, sw=nullptr;
    HWND iconLabel=nullptr, iconPreview=nullptr;
    HICON previewHandle=nullptr;
    int selectedIcon=39;
    bool accepted=false;
    pmcustom::Item item;
};
static EditorState* g_editor=nullptr;
static void EditorAdd(HWND wnd,const wchar_t* cls,const wchar_t* text,DWORD style,
                      int x,int y,int w,int h,HWND* out=nullptr,int id=0) {
    HWND ctl=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,wnd,
                             reinterpret_cast<HMENU>((INT_PTR)id),GetModuleHandleW(nullptr),nullptr);
    if(g_font && ctl) SendMessageW(ctl,WM_SETFONT,(WPARAM)g_font,TRUE);
    if(out) *out=ctl;
}
static std::wstring ConfigPeaZip() {
    if(g_path) {
        const auto text=ReadText(g_path);
        if(!text.empty()) return text;
    }
    const auto saved=ReadString(kBase,L"ExecutablePath");
    if(!saved.empty()) return saved;
    // Match the native COM extension's default PeaZip path discovery.
    for (const wchar_t* variable : {L"ProgramFiles",L"ProgramFiles(x86)"}) {
        wchar_t env[32768]{};
        DWORD n=GetEnvironmentVariableW(variable,env,32768);
        if(n>0 && n<32768) {
            const std::wstring candidate=std::wstring(env)+L"\\PeaZip\\peazip.exe";
            if(pmicons::IsFile(candidate)) return candidate;
        }
    }
    return L"";
}
static void RefreshIconPreview() {
    if(!g_editor) return;
    const auto* def=pmicons::Find(g_editor->selectedIcon);
    std::wstring name=def?def->name:L"Custom PeaZip icon";
    SetWindowTextW(g_editor->iconLabel,name.c_str());
    const HICON fresh=pmpicker::IconFor(g_editor->selectedIcon,ConfigPeaZip());
    SendMessageW(g_editor->iconPreview,STM_SETICON,(WPARAM)fresh,0);
    if(g_editor->previewHandle) DestroyIcon(g_editor->previewHandle);
    g_editor->previewHandle=fresh;
}
static LRESULT CALLBACK EditorPickerShortcut(HWND ctl,UINT msg,WPARAM wp,LPARAM lp,
                                              UINT_PTR id,DWORD_PTR) {
    if(msg==WM_KEYDOWN && wp==VK_SPACE && (GetKeyState(VK_CONTROL)&0x8000)) {
        SendMessageW(GetParent(ctl),WM_COMMAND,MAKEWPARAM(ID_EDITOR_SWITCH,BN_CLICKED),0);
        return 0;
    }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(ctl,EditorPickerShortcut,id);
    return DefSubclassProc(ctl,msg,wp,lp);
}
static LRESULT CALLBACK EditorProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp) {
    if(!g_editor) return DefWindowProcW(wnd,msg,wp,lp);
    switch(msg) {
    case WM_CREATE: {
        EditorAdd(wnd,L"STATIC",L"Menu label:",0,16,15,440,20);
        EditorAdd(wnd,L"EDIT",g_editor->item.name.c_str(),WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
                  16,37,746,26,&g_editor->title);
        EditorAdd(wnd,L"STATIC",L"PeaZip command (the first argument):",0,16,76,500,20);
        EditorAdd(wnd,L"EDIT",g_editor->item.sw.c_str(),WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
                  16,98,552,26,&g_editor->sw);
        EditorAdd(wnd,L"BUTTON",L"Browse commands...",WS_TABSTOP|BS_PUSHBUTTON,
                  580,98,182,27,nullptr,ID_EDITOR_SWITCH);
        EditorAdd(wnd,L"STATIC",L"Context menu icon:",0,16,142,170,21);
        EditorAdd(wnd,L"STATIC",L"",SS_ICON,16,170,48,48,&g_editor->iconPreview);
        EditorAdd(wnd,L"STATIC",L"",0,77,180,485,28,&g_editor->iconLabel);
        EditorAdd(wnd,L"BUTTON",L"Choose icon...",WS_TABSTOP|BS_PUSHBUTTON,
                  580,168,182,32,nullptr,ID_EDITOR_ICON);
        EditorAdd(wnd,L"BUTTON",L"Save",WS_TABSTOP|BS_DEFPUSHBUTTON,
                  556,237,96,32,nullptr,ID_EDITOR_SAVE);
        EditorAdd(wnd,L"BUTTON",L"Cancel",WS_TABSTOP|BS_PUSHBUTTON,
                  664,237,96,32,nullptr,ID_EDITOR_CANCEL);
        SetWindowSubclass(g_editor->sw,EditorPickerShortcut,ID_EDITOR_SWITCH,0);
        g_editor->selectedIcon=g_editor->item.icon;
        RefreshIconPreview();
        return 0;
    }
    case WM_COMMAND: {
        const int button=LOWORD(wp);
        if(button==ID_EDITOR_CANCEL) {DestroyWindow(wnd);return 0;}
        if(button==ID_EDITOR_SWITCH) {
            std::wstring selected;
            if(pmpicker::ChooseCommand(wnd,selected)) {
                SetWindowTextW(g_editor->sw,selected.c_str());
                SetFocus(g_editor->sw);
            }
            return 0;
        }
        if(button==ID_EDITOR_ICON) {
            int selected=g_editor->selectedIcon;
            if(pmpicker::ChooseIcon(wnd,ConfigPeaZip(),selected)) {
                g_editor->selectedIcon=selected;
                RefreshIconPreview();
            }
            return 0;
        }
        if(button==ID_EDITOR_SAVE) {
            pmcustom::Item e=g_editor->item;
            e.name=ReadText(g_editor->title);
            e.sw=ReadText(g_editor->sw);
            e.icon=g_editor->selectedIcon;
            const bool syntax= !e.sw.empty() && e.sw.front()==L'-' &&
                               e.sw.find_first_of(L" \t\r\n\"")==std::wstring::npos;
            std::wstring notice;
            if (!syntax) notice=L"Possible invalid switch: expected one token starting with '-'.";
            else if (!pmcatalog::Find(e.sw))
                notice=L"Unknown / unverified PeaZip switch. It may still be valid.";
            if(e.sw==L"-add2preset" || e.sw==L"-add2custom" ||
               e.sw==L"-setcomment" || e.sw==L"-setcommentf")
                notice+=L"\nThis command requires an additional argument and may not work "
                        L"in the simplified one-switch editor.";
            if(e.sw.find(L"-add2multi")==0 || e.sw==L"-ext2multi")
                notice+=L"\nRegistry-only multi aggregation often handles one path per invocation."
                        L" It may process only the first selected file in a custom COM command.";
            if(e.sw==L"-add2wipe" || e.sw==L"-peazipreset")
                notice+=L"\nWARNING: This operation may permanently modify or delete data/settings.";
            // Advisory only. Never reject an undocumented command merely for catalog absence.
            if(!notice.empty()) MessageBoxW(wnd,notice.c_str(),
                                             L"Non-blocking command advisory",MB_OK|MB_ICONWARNING);
            if(!pmcustom::IsSane(e) || e.name.empty()) {
                MessageBoxW(wnd,L"A menu label and a valid one-token PeaZip switch are required.",
                            L"Invalid menu item",MB_OK|MB_ICONWARNING);return 0;
            }
            g_editor->item=e;g_editor->accepted=true;
            DestroyWindow(wnd);return 0;
        }
        return 0;
    }
    case WM_DESTROY:
        if(g_editor->previewHandle) {DestroyIcon(g_editor->previewHandle);g_editor->previewHandle=nullptr;}
        return 0;
    case WM_CLOSE:DestroyWindow(wnd);return 0;
    }
    return DefWindowProcW(wnd,msg,wp,lp);
}
static bool EditCommand(pmcustom::Item& e) {
    static bool registered=false;
    HINSTANCE inst=GetModuleHandleW(nullptr);
    if(!registered) {
        WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=EditorProc;
        wc.lpszClassName=L"PeaZipModernMenuCustomEditor";
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
        if(!RegisterClassW(&wc)) return false;
        registered=true;
    }
    EditorState state{};state.item=e;g_editor=&state;
    HWND wnd=CreateWindowExW(WS_EX_DLGMODALFRAME,L"PeaZipModernMenuCustomEditor",
        L"Custom PeaZip command",WS_POPUP|WS_CAPTION|WS_SYSMENU,
        CW_USEDEFAULT,CW_USEDEFAULT,793,320,g_window,nullptr,inst,nullptr);
    if(!wnd) {g_editor=nullptr;return false;}
    state.window=wnd;
    EnableWindow(g_window,FALSE);
    ShowWindow(wnd,SW_SHOW);UpdateWindow(wnd);
    MSG msg{};
    while(IsWindow(wnd)) {
        const BOOL status=GetMessageW(&msg,nullptr,0,0);
        if(status<=0) break;
        if(!IsDialogMessageW(wnd,&msg)) {TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(g_window,TRUE);SetForegroundWindow(g_window);
    const bool saved=state.accepted;
    if(saved) e=state.item;
    g_editor=nullptr;
    return saved;
}
static void AddAdvanced() {
    size_t count=0;for(const auto& e:g_entries)if(e.custom)++count;
    if(count>=pmcustom::kMaxCustom){MessageBoxW(g_window,L"Maximum 64 custom commands.",L"Limit",MB_OK);return;}
    pmcustom::Item c;
    c.id=pmcustom::NewId();c.advanced=true;c.name=L"My 7Z Task";
    c.icon=35;c.sw.clear();c.taskOptions.clear();
    if(!pmcustom::ValidGuid(c.id)||!pmadvui::Edit(g_window,c,ConfigPeaZip()))return;
    SyncChecks();int i=SelectedIndex()+1;
    if(i<=0||i>(int)g_entries.size())i=(int)g_entries.size();
    g_entries.insert(g_entries.begin()+i,{0,true,true,c});RenderList(i);
}
static void AddCustom() {
    size_t num=0;for(const auto& e:g_entries) if(e.custom) ++num;
    if(num>=pmcustom::kMaxCustom) {MessageBoxW(g_window,L"Maximum 64 custom commands.",L"Limit",MB_OK);return;}
    pmcustom::Item c{};c.id=pmcustom::NewId();c.name=L"New PeaZip command";c.sw=L"-add2archive";c.icon=39;
    if(!pmcustom::ValidGuid(c.id) || !EditCommand(c)) return;
    SyncChecks();
    int insertion=SelectedIndex()+1;
    if(insertion<=0 || insertion>(int)g_entries.size()) insertion=(int)g_entries.size();
    g_entries.insert(g_entries.begin()+insertion,{0,true,true,c});
    RenderList(insertion);
}
static void EditSelectedCustom() {
    int i=SelectedIndex();if(i<0 || !g_entries[i].custom) return;
    auto c=g_entries[i].definition;
    bool saved=c.advanced ? pmadvui::Edit(g_window,c,ConfigPeaZip()) : EditCommand(c);
    if(saved) {SyncChecks();g_entries[i].definition=c;RenderList(i);}
}
static void RemoveSelectedCustom() {
    int i=SelectedIndex();if(i<0 || !g_entries[i].custom) return;
    if(MessageBoxW(g_window,L"Remove this custom command from the configuration?\n"
       L"Changes will apply after clicking Save.",L"Remove custom command",
       MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return;
    SyncChecks();g_entries.erase(g_entries.begin()+i);
    RenderList(std::min(i,(int)g_entries.size()-1));
}
static HWND AddControl(HWND parent, DWORD ex, const wchar_t* cls, const wchar_t* caption,
                       DWORD style, int x, int y, int w, int h, int id) {
    HWND control = CreateWindowExW(ex, cls, caption, WS_CHILD | WS_VISIBLE | style,
                                   x, y, w, h, parent,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                   GetModuleHandleW(nullptr), nullptr);
    if (control && g_font) SendMessageW(control, WM_SETFONT,
                                        reinterpret_cast<WPARAM>(g_font), TRUE);
    return control;
}

static void Browse() {
    wchar_t buffer[32768]{};
    GetWindowTextW(g_path, buffer, 32768);
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_window;
    dialog.lpstrFile = buffer;
    dialog.nMaxFile = 32768;
    dialog.lpstrFilter = L"PeaZip executable (peazip.exe)\0peazip.exe\0All files\0*.*\0\0";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&dialog)) SetWindowTextW(g_path, buffer);
}

static LRESULT CALLBACK WindowProc(HWND wnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_window = wnd;
        g_font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        AddControl(wnd, 0, L"STATIC", L"Context menu commands — tick to show, select and use Move Up / Move Down",
                   0, 18, 16, 690, 24, 0);
        g_list = AddControl(wnd, WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                            LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP,
                            18, 46, 566, 345, ID_LIST);
        ListView_SetExtendedListViewStyle(g_list, LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES | LVS_EX_DOUBLEBUFFER);
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = const_cast<LPWSTR>(L"Commands (checkbox = visible)");
        col.cx = 540;
        ListView_InsertColumn(g_list, 0, &col);
        g_up = AddControl(wnd, 0, L"BUTTON", L"Move Up", BS_PUSHBUTTON | WS_TABSTOP,
                          598, 52, 115, 34, ID_UP);
        g_down = AddControl(wnd, 0, L"BUTTON", L"Move Down", BS_PUSHBUTTON | WS_TABSTOP,
                            598, 94, 115, 34, ID_DOWN);
        AddControl(wnd, 0, L"BUTTON", L"Restore defaults", BS_PUSHBUTTON | WS_TABSTOP,
                   598, 146, 115, 35, ID_RESTORE);
        AddControl(wnd, 0, L"STATIC", L"Custom commands", 0,598,198,130,24,0);
        AddControl(wnd, 0, L"BUTTON", L"New Simple", BS_PUSHBUTTON | WS_TABSTOP,
                   598, 220, 115, 32, ID_NEW_CUSTOM);
        AddControl(wnd, 0, L"BUTTON", L"New Task...", BS_PUSHBUTTON | WS_TABSTOP,
                   598, 260, 115, 32, ID_NEW_ADVANCED);
        g_edit=AddControl(wnd, 0, L"BUTTON", L"Edit...", BS_PUSHBUTTON | WS_TABSTOP,
                   598, 303, 115, 32, ID_EDIT_CUSTOM);
        g_remove=AddControl(wnd, 0, L"BUTTON", L"Remove", BS_PUSHBUTTON | WS_TABSTOP,
                   598, 344, 115, 32, ID_REMOVE_CUSTOM);
        g_detect = AddControl(wnd, 0, L"BUTTON",
                              L"Disable extraction for unrecognized file extensions",
                              BS_AUTOCHECKBOX | WS_TABSTOP, 18, 407, 685, 25, ID_DETECT);
        g_separator = AddControl(wnd, 0, L"BUTTON",
                                 L"Show automatic separators when command categories change",
                                 BS_AUTOCHECKBOX | WS_TABSTOP, 18, 436, 685, 25, ID_SEPARATOR);
        AddControl(wnd, 0, L"STATIC", L"PeaZip executable (optional — blank means automatic discovery):",
                   0, 18, 474, 690, 20, 0);
        g_path = AddControl(wnd, WS_EX_CLIENTEDGE, L"EDIT", L"",
                            ES_AUTOHSCROLL | WS_TABSTOP, 18, 497, 565, 27, ID_PATH);
        AddControl(wnd, 0, L"BUTTON", L"Browse...", BS_PUSHBUTTON | WS_TABSTOP,
                   597, 496, 116, 29, ID_BROWSE);
        AddControl(wnd, 0, L"STATIC",
                   L"Simple commands use peazip.exe; Advanced tasks use the bundled 7z.exe backend.",
                   0, 18, 540, 740, 23, 0);
        AddControl(wnd, 0, L"BUTTON", L"Export...", BS_PUSHBUTTON | WS_TABSTOP,
                   18, 575, 125, 34, ID_EXPORT);
        AddControl(wnd, 0, L"BUTTON", L"Import...", BS_PUSHBUTTON | WS_TABSTOP,
                   157, 575, 125, 34, ID_IMPORT);
        AddControl(wnd, 0, L"BUTTON", L"Save", BS_DEFPUSHBUTTON | WS_TABSTOP,
                   520, 575, 93, 34, ID_SAVE);
        AddControl(wnd, 0, L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP,
                   620, 575, 93, 34, ID_CANCEL);
        Load();
        RenderList(0);
        SendMessageW(g_detect, BM_SETCHECK,
                     ReadDword(kBase, L"DetectArchives", 1) ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(g_separator, BM_SETCHECK,
                     ReadDword(kBase, L"ShowSeparators", 1) ? BST_CHECKED : BST_UNCHECKED, 0);
        const auto path = ReadString(kBase, L"ExecutablePath");
        SetWindowTextW(g_path, path.c_str());
        return 0;
    }
    case WM_NOTIFY: {
        const auto* notification = reinterpret_cast<const NMHDR*>(lp);
        if (notification && notification->idFrom == ID_LIST &&
            notification->code == LVN_ITEMCHANGED && !g_refreshing) UpdateArrows();
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_UP: MoveSelected(-1); return 0;
        case ID_DOWN: MoveSelected(+1); return 0;
        case ID_RESTORE: {
            // Restore built-in defaults; do not silently discard the user's custom commands.
            SyncChecks();
            std::vector<Entry> custom;
            for(const auto& e:g_entries) if(e.custom) custom.push_back(e);
            g_entries.clear();
            for (size_t i = 0; i < kSpecCount; ++i)
                g_entries.push_back({i, kSpecs[i].defaultShown});
            g_entries.insert(g_entries.end(),custom.begin(),custom.end());
            RenderList(0);
            SendMessageW(g_detect, BM_SETCHECK, BST_CHECKED, 0);
            SendMessageW(g_separator, BM_SETCHECK, BST_CHECKED, 0);
            return 0;
        }
        case ID_NEW_CUSTOM: AddCustom();return 0;
        case ID_NEW_ADVANCED: AddAdvanced();return 0;
        case ID_EDIT_CUSTOM: EditSelectedCustom();return 0;
        case ID_REMOVE_CUSTOM: RemoveSelectedCustom();return 0;
        case ID_EXPORT: ExportSettings();return 0;
        case ID_IMPORT: ImportSettings();return 0;
        case ID_BROWSE: Browse(); return 0;
        case ID_SAVE:
            if (Save()) DestroyWindow(wnd);
            return 0;
        case ID_CANCEL: DestroyWindow(wnd); return 0;
        }
        break;
    case WM_CLOSE: DestroyWindow(wnd); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(wnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    INITCOMMONCONTROLSEX init{sizeof(init), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&init);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpfnWndProc = WindowProc;
    wc.lpszClassName = L"PeaZipModernMenuConfigWindow";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,0,0,LR_DEFAULTSIZE);
    wc.hIconSm = (HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,0);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    if (!RegisterClassExW(&wc)) return 1;
    HWND wnd = CreateWindowExW(0, wc.lpszClassName,
                               L"PeaZip Modern Menu — Configuration v1.3.0",
                               WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                               CW_USEDEFAULT, CW_USEDEFAULT, 752, 668,
                               nullptr, nullptr, instance, nullptr);
    if (!wnd) return 2;
    ShowWindow(wnd, show);
    UpdateWindow(wnd);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(wnd, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return static_cast<int>(message.wParam);
}
