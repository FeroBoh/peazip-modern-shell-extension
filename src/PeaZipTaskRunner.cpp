// Separate per-user task runner launched outside the Explorer COM process.
// Executable path is restricted to the bundled PeaZip 7z backend.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <string>
#include <vector>
#include <algorithm>
#include "CustomCommands.h"
#include "TaskSelection.h"
#pragma comment(lib,"Shell32.lib")
#pragma comment(lib,"Ole32.lib")
#pragma comment(lib,"Comdlg32.lib")
#pragma comment(lib,"Shlwapi.lib")

static bool File(const std::wstring& s) {auto a=GetFileAttributesW(s.c_str());return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);}
static bool Directory(const std::wstring& s) {auto a=GetFileAttributesW(s.c_str());return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY);}
static std::wstring FolderOf(const std::wstring& p){auto i=p.find_last_of(L"\\/");return i==std::wstring::npos?L"":p.substr(0,i);}
static std::wstring GetRegPath() {
    HKEY h=nullptr;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\PeaZipModernMenu",0,KEY_QUERY_VALUE,&h)!=ERROR_SUCCESS)return L"";
    wchar_t text[32768]{}; DWORD size=sizeof(text),t=0;
    auto e=RegQueryValueExW(h,L"ExecutablePath",nullptr,&t,(LPBYTE)text,&size);
    RegCloseKey(h);
    if(e!=ERROR_SUCCESS || t!=REG_SZ || size<2 || size>=sizeof(text))return L"";
    return text;
}
static std::wstring LocateBackend() {
    auto configured=GetRegPath();
    std::vector<std::wstring> sources;
    if(File(configured))sources.push_back(configured);
    for(const wchar_t* name:{L"ProgramFiles",L"ProgramFiles(x86)"}){
        wchar_t value[32768]{};
        if(GetEnvironmentVariableW(name,value,32768)) sources.push_back(std::wstring(value)+L"\\PeaZip\\peazip.exe");
    }
    for(const auto& peazip:sources){
        if(!File(peazip))continue;
        std::wstring candidate=FolderOf(peazip)+L"\\res\\bin\\7z\\7z.exe";
        if(File(candidate))return candidate;
    }
    return L"";
}
static std::wstring GetDownloads() {
    PWSTR p=nullptr;
    auto hr=SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_DEFAULT,nullptr,&p);
    if(FAILED(hr)||!p) return L"";
    std::wstring result=p;CoTaskMemFree(p);return result;
}
static bool IsAbsolute(const std::wstring& s) {
    return (s.size()>2 && iswalpha(s[0]) && s[1]==L':' && (s[2]==L'\\'||s[2]==L'/')) ||
           (s.size()>2 && s[0]==L'\\' && s[1]==L'\\');
}
static std::wstring BaseName(std::wstring p) {
    while(!p.empty() && (p.back()==L'\\'||p.back()==L'/'))p.pop_back();
    auto i=p.find_last_of(L"\\/");auto name=p.substr(i==std::wstring::npos?0:i+1);
    auto dot=name.find_last_of(L'.');if(dot!=std::wstring::npos && dot>0)name.resize(dot);
    if(name.empty())name=L"Archive";
    for(auto& c:name)if(c==L'<'||c==L'>'||c==L':'||c==L'"'||c==L'/'||c==L'\\'||c==L'|'||c==L'?'||c==L'*')c=L'_';
    return name;
}
static std::wstring ExpandName(std::wstring pattern,const std::wstring& first) {
    auto name=BaseName(first);
    size_t i=0;
    while((i=pattern.find(L"{name}",i))!=std::wstring::npos){pattern.replace(i,6,name);i+=name.size();}
    return pmadvanced::ValidName(pattern)?pattern:L"";
}
static std::wstring ChooseOutput(const pmcustom::Item& task,const std::vector<std::wstring>& input) {
    std::wstring folder;
    switch(task.outputMode) {
    case 0:folder=GetDownloads();break;
    case 1:folder=FolderOf(input.front());break;
    case 2:folder=GetDownloads();break;
    case 3:folder=task.outputFolder;break;
    default:return L"";
    }
    if(!Directory(folder) || !IsAbsolute(folder)) return L"";
    std::wstring name=ExpandName(task.outputName,input.front());
    if(name.empty())return L"";
    std::wstring path=folder+L"\\"+name;
    if(task.outputMode==2){
        wchar_t buf[32768]{};
        if(path.size()>=32767)return L"";
        wcscpy_s(buf,32768,path.c_str());
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);dialog.lpstrFile=buf;dialog.nMaxFile=32768;
        dialog.lpstrFilter=L"Archive files (*.7z;*.zip)\0*.7z;*.zip\0All files\0*.*\0\0";
        dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
        if(!GetSaveFileNameW(&dialog))return L"";
        path=buf;
    } else {
        // Never silently overwrite existing archives. Find an unused name.
        if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES){
            auto d=name.find_last_of(L'.');
            std::wstring stem=d==std::wstring::npos?name:name.substr(0,d);
            std::wstring ext=d==std::wstring::npos?L"":name.substr(d);
            bool found=false;
            for(int i=1;i<=999;++i){auto candidate=folder+L"\\"+stem+L" ("+std::to_wstring(i)+L")"+ext;
                if(GetFileAttributesW(candidate.c_str())==INVALID_FILE_ATTRIBUTES){path=candidate;found=true;break;}}
            if(!found)return L"";
        }
    }
    if(!IsAbsolute(path))return L"";
    for(const auto& in:input)if(_wcsicmp(in.c_str(),path.c_str())==0)return L"";
    return path;
}
static int Fail(const wchar_t* detail){MessageBoxW(nullptr,detail,L"PeaZip Advanced Task",MB_OK|MB_ICONERROR);return 1;}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int) {
    int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!argv)return Fail(L"Unable to parse arguments.");
    if(argc!=3){LocalFree(argv);return Fail(L"This helper must be started by the PeaZip context menu.");}
    std::wstring guid=argv[1], selectionFile=argv[2];LocalFree(argv);
    if(!pmcustom::ValidGuid(guid))return Fail(L"Invalid task identifier.");
    std::vector<std::wstring> selection;
    if(!pmselection::ReadOnce(selectionFile,selection))return Fail(L"Invalid or expired selected-item list.");
    auto tasks=pmcustom::Load();const auto* item=pmcustom::Find(tasks,guid);
    if(!item||!item->enabled||!item->advanced)return Fail(L"The selected advanced task is unavailable.");
    std::wstring commandLine=L"pzm "+item->taskOptions;
    int n=0;LPWSTR* tokens=CommandLineToArgvW(commandLine.c_str(),&n);
    if(!tokens || n<1 || n>130){if(tokens)LocalFree(tokens);return Fail(L"Invalid saved compression options.");}
    std::vector<std::wstring> options;
    for(int i=1;i<n;++i)options.emplace_back(tokens[i]);
    LocalFree(tokens);
    if(pmadvanced::HasForbiddenSwitch(options))return Fail(L"Unsafe compression switch in task definition.");
    for (const auto& opt : options) {
        const auto v=pmadvanced::Lower(opt);
        if(pmadvanced::Starts(v,L"-t") && v.size()>2 && v.substr(2)!=item->taskFormat)
            return Fail(L"Saved archive format and backend format switch disagree.");
        if(v==L"-mhe=on" && !item->passwordRequired)
            return Fail(L"Filename encryption requires password mode. Review this task.");
    }
    // Only ZIP AES-256 is permitted; never silently fall back to ZipCrypto.
    bool zipAes256=false,zipHasEncryptionMethod=false;
    for(const auto& opt:options) {
        const auto v=pmadvanced::Lower(opt);
        if(pmadvanced::Starts(v,L"-mem=")) {
            zipHasEncryptionMethod=true;
            if(v==L"-mem=aes256") zipAes256=true;
            else return Fail(L"Unsupported ZIP cipher option; this Beta permits only AES-256.");
        }
    }
    if(item->taskFormat==L"zip") {
        if(zipHasEncryptionMethod && !zipAes256)return Fail(L"Unsupported ZIP encryption method.");
        if((item->passwordRequired || zipAes256) && !(item->passwordRequired && zipAes256))
            return Fail(L"Encrypted ZIP requires both AES-256 and a runtime password prompt.");
    } else if(zipHasEncryptionMethod) return Fail(L"ZIP cipher setting cannot be used in a 7Z task.");
    auto backend=LocateBackend();if(backend.empty())return Fail(L"Could not find bundled 7z.exe. Set your PeaZip executable in Configure Menu.");
    std::wstring output=ChooseOutput(*item,selection);
    if(output.empty()) {
        if(item->outputMode==2)return 0; // user cancelled the Save dialog
        return Fail(L"Output destination is not accessible. Update task settings in Configure Menu.");
    }
    // Keep an interactive console for the backend's own password prompt (bare -p).
    // No password is stored in the registry, export, environment, temporary file or argv.
    std::vector<std::wstring> arguments{L"a"};
    arguments.insert(arguments.end(),options.begin(),options.end());
    if(item->passwordRequired)arguments.push_back(L"-p");
    // Forbid source modification; no delete-original or overwrite switches are permitted.
    arguments.push_back(output);
    arguments.insert(arguments.end(),selection.begin(),selection.end());
    std::wstring line=pmadvanced::Quote(backend)+L" "+pmadvanced::JoinArguments(arguments);
    if(line.size()>=32760)return Fail(L"Selection too large for command line. Reduce selection.");
    std::vector<wchar_t> cmd(line.begin(),line.end());cmd.push_back(0);
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    // A visible console is intentional: it supplies an interactive password prompt
    // without putting the plaintext password in the Windows process command line.
    DWORD flags=CREATE_NEW_CONSOLE;
    if(!CreateProcessW(backend.c_str(),cmd.data(),nullptr,nullptr,FALSE,flags,nullptr,FolderOf(output).c_str(),&si,&pi))
        return Fail(L"Unable to launch the PeaZip 7-Zip backend.");
    WaitForSingleObject(pi.hProcess,INFINITE);
    DWORD code=0;GetExitCodeProcess(pi.hProcess,&code);
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    if(code!=0){MessageBoxW(nullptr,(L"7-Zip returned exit code "+std::to_wstring(code)+L".\nReview the task and selected files.").c_str(),
                        L"PeaZip Advanced Task",MB_OK|MB_ICONWARNING);return (int)code;}
    return 0;
}
