#pragma once
// Native Win32 Advanced Task editor. Does not launch PeaZip while configuring.
#include "CustomCommands.h"
#include "InteractivePickers.h"
#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include <vector>
namespace pmadvui {
enum : int { ADV_RAW=2101, ADV_ANALYZE, ADV_TITLE, ADV_SUMMARY, ADV_OUTPUT, ADV_FOLDER, ADV_ARCHIVE, ADV_ICON, ADV_PREVIEW, ADV_SAVE, ADV_CANCEL, ADV_NAME_MODE };
struct State {
    pmcustom::Item item;
    std::wstring peazipExe;
    bool accepted=false, analyzed=false;
    HWND window=nullptr,raw=nullptr,title=nullptr,summary=nullptr,output=nullptr,
         folder=nullptr,archive=nullptr,preview=nullptr,naming=nullptr,iconPreview=nullptr;
    HICON iconPreviewHandle=nullptr;
    std::wstring importedName;
    int icon=35;
};
inline HWND Ctrl(HWND w,const wchar_t* cls,const wchar_t* text,DWORD style,int x,int y,int width,int h,int id=0) {
    auto c=CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|style,x,y,width,h,w,
      (HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
    if(c)SendMessageW(c,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
    return c;
}
inline std::wstring Text(HWND w) {
    int n=GetWindowTextLengthW(w);
    if(n<0||n>32767)return L"";
    std::wstring result(n+1,L'\0');GetWindowTextW(w,result.data(),n+1);result.resize(n);return result;
}
inline void Update(State* s) {
    if(!s->analyzed){SetWindowTextW(s->summary,L"Paste a PeaZip Console command and select Analyze Command.");return;}
    std::wstring opts=L"7z.exe a "+s->item.taskOptions;
    if(s->item.passwordRequired)opts+=L" -p [password requested interactively at execution]";
    opts+=L" \"{OutputArchive}\" {SelectedItems}";
    pmadvanced::Task task;
    task.format=s->item.taskFormat;task.destination=(pmadvanced::Destination)s->item.outputMode;
    task.customFolder=s->item.outputFolder;task.outputName=s->item.outputName;
    task.passwordRequired=s->item.passwordRequired;
    {std::wstring cmd=L"7z "+s->item.taskOptions;int argc=0;
     LPWSTR* argv=CommandLineToArgvW(cmd.c_str(),&argc);
     if(argv){for(int i=1;i<argc;++i)task.options.emplace_back(argv[i]);LocalFree(argv);}}
    auto summary=pmadvanced::Summary(task);
    summary+=L"\r\nDestination: "+std::wstring((s->item.outputMode==0)?L"Downloads":
       (s->item.outputMode==1)?L"Same folder as selection":(s->item.outputMode==2)?L"Ask at run time":L"Custom folder");
    if(s->item.passwordRequired)summary+=L"\r\nPassword is NOT saved. 7z.exe will request it in a console window on execution.";
    SetWindowTextW(s->summary,summary.c_str());
    SetWindowTextW(s->preview,opts.c_str());
}
inline std::wstring AutomaticArchiveName(const State* s) {
    // Same placeholder interpreted by PeaZipTaskRunner::ExpandName on each invocation.
    return L"{name}."+s->item.taskFormat;
}
inline void RefreshIconPreview(State* s) {
    if(!s || !s->iconPreview) return;
    HICON icon=pmpicker::IconFor(s->icon,s->peazipExe);
    SendMessageW(s->iconPreview,STM_SETICON,reinterpret_cast<WPARAM>(icon),0);
    if(s->iconPreviewHandle) DestroyIcon(s->iconPreviewHandle);
    s->iconPreviewHandle=icon;
}
inline bool Analyze(State* s) {
    std::wstring raw=Text(s->raw);
    if(raw.empty())return s->analyzed;
    // Raw clipboard text may contain a password. Clear the edit control immediately
    // after extracting, and scrub our transient copies when analysis finishes.
    std::vector<std::wstring> values;
    int count=0;
    std::wstring diagnostic;
    const bool parsed=pmadvanced::SplitConsoleCommand(raw,values,diagnostic);
    auto result=parsed?pmadvanced::FromTokens(values):pmadvanced::Result{};
    if(!parsed) result.diagnostic=diagnostic;
    for(auto& text:values){if(!text.empty())SecureZeroMemory(text.data(),text.size()*sizeof(wchar_t));}
    if(!raw.empty())SecureZeroMemory(raw.data(),raw.size()*sizeof(wchar_t));
    SetWindowTextW(s->raw,L"");
    if(!result.ok){MessageBoxW(s->window,result.diagnostic.c_str(),L"Unsupported PeaZip Console command",MB_OK|MB_ICONWARNING);return false;}
    s->item.advanced=true;
    s->item.sw.clear();
    s->item.taskFormat=result.task.format;
    s->item.taskOptions=pmadvanced::JoinArguments(result.task.options);
    s->item.passwordRequired=result.task.passwordRequired;
    s->item.outputName=result.task.outputName;
    s->item.outputMode=(DWORD)result.task.destination;
    s->item.outputFolder=result.task.customFolder;
    s->importedName=result.task.outputName;
    s->analyzed=true;
    SendMessageW(s->output,CB_SETCURSEL,s->item.outputMode,0);
    SendMessageW(s->naming,CB_SETCURSEL,0,0);
    SetWindowTextW(s->archive,s->item.outputName.c_str());
    SetWindowTextW(s->folder,s->item.outputFolder.c_str());
    // Successful analysis is visible immediately in the Detected behavior and
    // Generated command preview fields. Do not interrupt the editor with an
    // informational popup on every Analyze Command (or on Save task).
    Update(s);
    return true;
}
inline LRESULT CALLBACK Proc(HWND hwnd,UINT m,WPARAM wp,LPARAM lp) {
    State* s=(State*)GetWindowLongPtrW(hwnd,GWLP_USERDATA);
    switch(m) {
    case WM_CREATE: {
        s=(State*)((CREATESTRUCTW*)lp)->lpCreateParams;SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)s);
        s->window=hwnd;
        Ctrl(hwnd,L"STATIC",L"Menu label",0,16,13,300,18);
        s->title=Ctrl(hwnd,L"EDIT",s->item.name.c_str(),WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,16,35,800,27,ADV_TITLE);
        Ctrl(hwnd,L"STATIC",L"Paste full command from PeaZip → Archive → Console (7z.exe a ...):",0,16,75,750,20);
        s->raw=Ctrl(hwnd,L"EDIT",L"",WS_BORDER|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,
                   16,99,800,95,ADV_RAW);
        Ctrl(hwnd,L"BUTTON",L"Analyze Command",WS_TABSTOP|BS_PUSHBUTTON,16,204,165,32,ADV_ANALYZE);
        Ctrl(hwnd,L"STATIC",L"Detected behavior",0,16,249,750,18);
        s->summary=Ctrl(hwnd,L"EDIT",L"",WS_BORDER|ES_MULTILINE|ES_READONLY|WS_VSCROLL,
                16,272,800,98,ADV_SUMMARY);
        Ctrl(hwnd,L"STATIC",L"Output destination",0,16,383,250,20);
        s->output=Ctrl(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,
               16,406,310,160,ADV_OUTPUT);
        for(const auto* name:{L"Downloads",L"Same folder as selection",L"Ask each time",L"Custom folder"})
            SendMessageW(s->output,CB_ADDSTRING,0,(LPARAM)name);
        SendMessageW(s->output,CB_SETCURSEL,s->item.outputMode<=3?s->item.outputMode:0,0);
        Ctrl(hwnd,L"STATIC",L"Custom folder (if selected)",0,347,383,400,20);
        s->folder=Ctrl(hwnd,L"EDIT",s->item.outputFolder.c_str(),WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
               347,406,469,27,ADV_FOLDER);
        Ctrl(hwnd,L"STATIC",L"Archive filename (editable or based on selected item)",0,16,452,800,20);
        s->naming=Ctrl(hwnd,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,
               16,473,188,140,ADV_NAME_MODE);
        SendMessageW(s->naming,CB_ADDSTRING,0,(LPARAM)L"Fixed / custom name");
        SendMessageW(s->naming,CB_ADDSTRING,0,(LPARAM)L"Selected item ({name})");
        SendMessageW(s->naming,CB_SETCURSEL,
            s->item.outputName==AutomaticArchiveName(s)?1:0,0);
        s->archive=Ctrl(hwnd,L"EDIT",s->item.outputName.c_str(),WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
               212,473,290,27,ADV_ARCHIVE);
        Ctrl(hwnd,L"BUTTON",L"Choose icon...",WS_TABSTOP|BS_PUSHBUTTON,514,472,142,30,ADV_ICON);
        s->iconPreview=Ctrl(hwnd,L"STATIC",L"",SS_ICON,680,466,48,48);
        RefreshIconPreview(s);
        Ctrl(hwnd,L"STATIC",L"Generated command preview (read-only, sensitive password omitted)",0,16,518,800,20);
        s->preview=Ctrl(hwnd,L"EDIT",L"",WS_BORDER|ES_MULTILINE|ES_READONLY|WS_VSCROLL,
                   16,540,800,93,ADV_PREVIEW);
        Ctrl(hwnd,L"STATIC",L"Beta supports 7Z/ZIP and ZIP AES-256 with password prompt. Unknown flags are retained. Nothing runs while editing.",
                 0,16,645,800,33);
        Ctrl(hwnd,L"BUTTON",L"Save task",WS_TABSTOP|BS_DEFPUSHBUTTON,594,686,108,32,ADV_SAVE);
        Ctrl(hwnd,L"BUTTON",L"Cancel",WS_TABSTOP|BS_PUSHBUTTON,710,686,106,32,ADV_CANCEL);
        Update(s);return 0;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==ADV_ANALYZE){Analyze(s);return 0;}
        if(LOWORD(wp)==ADV_CANCEL){DestroyWindow(hwnd);return 0;}
        if(LOWORD(wp)==ADV_ICON){int id=s->icon;
            if(pmpicker::ChooseIcon(hwnd,s->peazipExe,id)) {
                s->icon=id;
                RefreshIconPreview(s);
            }
            return 0;
        }
        if(LOWORD(wp)==ADV_NAME_MODE && HIWORD(wp)==CBN_SELCHANGE){
            // Preserve the imported (or manually edited) filename for switching back.
            const int mode=(int)SendMessageW(s->naming,CB_GETCURSEL,0,0);
            const std::wstring name=mode==1?AutomaticArchiveName(s):s->importedName;
            if(!name.empty()) SetWindowTextW(s->archive,name.c_str());
            return 0;
        }
        if(LOWORD(wp)==ADV_OUTPUT && HIWORD(wp)==CBN_SELCHANGE){
            s->item.outputMode=(DWORD)SendMessageW(s->output,CB_GETCURSEL,0,0);Update(s);return 0;
        }
        if(LOWORD(wp)==ADV_ARCHIVE && HIWORD(wp)==EN_CHANGE && s->analyzed){
            s->item.outputName=Text(s->archive);
            if(s->naming && SendMessageW(s->naming,CB_GETCURSEL,0,0)==0)
                s->importedName=s->item.outputName;
            Update(s);return 0;
        }
        if(LOWORD(wp)==ADV_SAVE){
            // Any raw pasted text must be explicitly analyzed before saving.
            if(!Text(s->raw).empty() && !Analyze(s))return 0;
            if(!s->analyzed){MessageBoxW(hwnd,L"Paste and analyze a Console command first.",L"Advanced task",MB_OK|MB_ICONWARNING);return 0;}
            s->item.name=Text(s->title);
            s->item.outputName=Text(s->archive);
            s->item.outputFolder=Text(s->folder);
            s->item.outputMode=(DWORD)SendMessageW(s->output,CB_GETCURSEL,0,0);
            s->item.icon=s->icon;
            if(s->item.name.empty()||!pmcustom::IsSane(s->item)||
              (s->item.outputMode==3 && s->item.outputFolder.empty())){
                MessageBoxW(hwnd,L"Check the task name, output name and custom destination.",L"Advanced task",MB_OK|MB_ICONWARNING);return 0;
            }
            s->accepted=true;DestroyWindow(hwnd);return 0;
        }
        return 0;
    case WM_DESTROY:
        if(s && s->iconPreviewHandle) {
            DestroyIcon(s->iconPreviewHandle);
            s->iconPreviewHandle=nullptr;
        }
        return 0;
    case WM_CLOSE:DestroyWindow(hwnd);return 0;
    }
    return DefWindowProcW(hwnd,m,wp,lp);
}
inline bool Edit(HWND owner,pmcustom::Item& item,const std::wstring& peazipExe) {
    static bool registered=false;
    HINSTANCE inst=GetModuleHandleW(nullptr);
    if(!registered){WNDCLASSW wc{};wc.hInstance=inst;wc.lpszClassName=L"PeaZipModernMenuTaskEditor";
      wc.lpfnWndProc=Proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
      wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
      if(!RegisterClassW(&wc))return false;registered=true;}
    State state;state.item=item;state.peazipExe=peazipExe;state.icon=item.icon;
    state.importedName=item.outputName;
    state.analyzed=item.advanced && !item.outputName.empty();
    HWND window=CreateWindowExW(WS_EX_DLGMODALFRAME,L"PeaZipModernMenuTaskEditor",
        L"Advanced Task Editor - PeaZip Console Import",
        WS_POPUP|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,846,768,
        owner,nullptr,inst,&state);
    if(!window)return false;
    EnableWindow(owner,FALSE);ShowWindow(window,SW_SHOW);UpdateWindow(window);
    MSG msg{};
    while(IsWindow(window)){
        BOOL status=GetMessageW(&msg,nullptr,0,0);
        if(status<=0)break;
        if(!IsDialogMessageW(window,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
    if(state.accepted)item=state.item;
    return state.accepted;
}
}
