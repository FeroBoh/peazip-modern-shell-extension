#pragma once
// Native, searchable PeaZip CLI catalog and icon gallery.
// This UI does not start PeaZip or execute a command. It only returns a selection.
#include "PeaZipCommandCatalog.h"
#include "PeaZipIconCatalog.h"
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <cwctype>
#include <algorithm>
namespace pmpicker {
enum : int { ID_SEARCH=910, ID_LIST=911, ID_INSERT=912, ID_CANCEL=913 };
struct State {
    bool icons=false, accepted=false;
    int iconResult=-1;
    int selected=-1;
    std::wstring textResult;
    std::wstring peazipExe;
    HWND window=nullptr, search=nullptr, list=nullptr, details=nullptr, insert=nullptr;
    HIMAGELIST images=nullptr;
    std::vector<const pmcatalog::Entry*> matches;
    std::vector<int> iconIds;
};
inline HWND Control(HWND owner,const wchar_t* cls,const wchar_t* title,DWORD styles,
                    int x,int y,int w,int h,int id=0,DWORD ex=0) {
    auto ctl=CreateWindowExW(ex,cls,title,styles|WS_CHILD|WS_VISIBLE,x,y,w,h,owner,
              reinterpret_cast<HMENU>((INT_PTR)id),GetModuleHandleW(nullptr),nullptr);
    if(ctl) SendMessageW(ctl,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
    return ctl;
}
inline std::wstring Text(HWND handle) {
    const int n=GetWindowTextLengthW(handle);
    std::wstring s(static_cast<size_t>(n)+1,L'\0');
    GetWindowTextW(handle,s.data(),n+1);s.resize(n);return s;
}
inline std::wstring Lower(std::wstring text) {
    std::transform(text.begin(),text.end(),text.begin(),[](wchar_t c){return towlower(c);});
    return text;
}
inline const pmcatalog::Entry* SelectedCommand(State* state) {
    const int index=ListView_GetNextItem(state->list,-1,LVNI_SELECTED);
    return index>=0 && index < (int)state->matches.size() ? state->matches[index] : nullptr;
}
inline void RefreshDetails(State* state) {
    if(state->icons) {
        const int row=ListView_GetNextItem(state->list,-1,LVNI_SELECTED);
        state->selected=row;
        EnableWindow(state->insert,row>=0);
        if(state->details && row>=0 && row<(int)state->iconIds.size()) {
            const auto* icon=pmicons::Find(state->iconIds[row]);
            SetWindowTextW(state->details,icon?icon->name:L"");
        }
        return;
    }
    const auto* e=SelectedCommand(state);
    EnableWindow(state->insert,e!=nullptr);
    if(!e) {SetWindowTextW(state->details,L"Select a command to read its behavior and limitations.");return;}
    std::wstring detail=std::wstring(L"Command: ")+e->token+L"\r\nCategory: "+e->category+
        L"\r\n\r\n"+e->description;
    if(*e->sample) detail+=L"\r\n\r\nNote: this switch may require more parameters. Simple Commands pass only the chosen switch; use only self-contained commands.";
    if(*e->caution) detail+=std::wstring(L"\r\n\r\n")+e->caution;
    detail+=L"\r\n\r\nSelected file paths are appended automatically by the extension.";
    if(std::wstring(e->category)==L"Registry-only")
        detail+=L"\r\nRegistry aggregation switches are designed for one path per invocation; for custom multiple selection prefer direct -add2... switches.";
    SetWindowTextW(state->details,detail.c_str());
}
inline void RefreshCatalog(State* state) {
    const auto filter=Lower(Text(state->search));
    state->matches.clear();ListView_DeleteAllItems(state->list);
    for(const auto& e:pmcatalog::kCommands) state->matches.push_back(&e);
    std::vector<const pmcatalog::Entry*> matched;
    for(const auto* e:state->matches) {
        const std::wstring hay=Lower(std::wstring(e->token)+L" "+e->category+L" "+e->description);
        if(!filter.empty() && hay.find(filter)==std::wstring::npos) continue;
        matched.push_back(e);
    }
    state->matches=std::move(matched);
    for(size_t i=0;i<state->matches.size();++i) {
        LVITEMW item{};item.mask=LVIF_TEXT;item.iItem=(int)i;
        item.pszText=const_cast<LPWSTR>(state->matches[i]->token);
        ListView_InsertItem(state->list,&item);
        ListView_SetItemText(state->list,(int)i,1,const_cast<LPWSTR>(state->matches[i]->category));
    }
    if(!state->matches.empty()) {
        ListView_SetItemState(state->list,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    }
    RefreshDetails(state);
}
inline HICON IconFor(int id,const std::wstring& peazipExe) {
    wchar_t currentExe[MAX_PATH]{};
    GetModuleFileNameW(nullptr,currentExe,MAX_PATH);
    HICON icon=nullptr;
    // Prefer the EXACT legacy ICL index that the Explorer extension will use.
    if(id>=0 && id<32 && !peazipExe.empty()) {
        const auto icl=pmicons::DirectoryOf(peazipExe)+L"res\\share\\icons\\peazip_seven.icl";
        if(pmicons::IsFile(icl)) ExtractIconExW(icl.c_str(),id,&icon,nullptr,1);
    }
    std::wstring path=pmicons::ArtworkPath(id,currentExe);
    if(path.empty()) path=pmicons::UpstreamPath(id,peazipExe);
    if(!icon && !path.empty()) icon=(HICON)LoadImageW(nullptr,path.c_str(),IMAGE_ICON,48,48,LR_LOADFROMFILE);
    if(!icon && id==-1 && !peazipExe.empty())
        ExtractIconExW(peazipExe.c_str(),0,&icon,nullptr,1);
    if(!icon) {
        path=pmicons::ArtworkPath(39,currentExe);
        if(!path.empty()) icon=(HICON)LoadImageW(nullptr,path.c_str(),IMAGE_ICON,48,48,LR_LOADFROMFILE);
    }
    return icon;
}
inline void BuildIconGallery(State* s) {
    s->images=ImageList_Create(48,48,ILC_COLOR32|ILC_MASK,16,8);
    if(s->images) ListView_SetImageList(s->list,s->images,LVSIL_NORMAL);
    int row=0;
    for(const auto& def:pmicons::kChoices) {
        HICON ico=IconFor(def.id,s->peazipExe);
        int imageIndex=ico?ImageList_AddIcon(s->images,ico):-1;
        if(ico) DestroyIcon(ico);
        LVITEMW item{};item.mask=LVIF_TEXT|LVIF_IMAGE;item.iItem=row;item.iImage=imageIndex;
        item.pszText=const_cast<LPWSTR>(def.name);
        ListView_InsertItem(s->list,&item);
        s->iconIds.push_back(def.id);
        ++row;
    }
    if(row) ListView_SetItemState(s->list,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    RefreshDetails(s);
}
inline void Accept(State* s) {
    int idx=ListView_GetNextItem(s->list,-1,LVNI_SELECTED);
    if(idx<0) return;
    if(s->icons) {
        if(idx>=(int)s->iconIds.size()) return;
        s->iconResult=s->iconIds[idx];
    } else {
        const auto* entry=SelectedCommand(s);
        if(!entry) return;
        s->textResult=entry->token;
    }
    s->accepted=true;
    DestroyWindow(s->window);
}
inline LRESULT CALLBACK Proc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp) {
    State* s=reinterpret_cast<State*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    switch(message) {
    case WM_CREATE: {
        s=reinterpret_cast<State*>(((CREATESTRUCTW*)lp)->lpCreateParams);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)s);
        s->window=hwnd;
        if(!s->icons) {
            Control(hwnd,L"STATIC",L"Search PeaZip frontend commands (offline manual + official CLI guide):",
                    0,16,14,748,22);
            s->search=Control(hwnd,L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,
                    16,40,744,26,ID_SEARCH);
            s->list=Control(hwnd,WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,
                    16,76,744,233,ID_LIST,WS_EX_CLIENTEDGE);
            ListView_SetExtendedListViewStyle(s->list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
            LVCOLUMNW col{};col.mask=LVCF_TEXT|LVCF_WIDTH;col.pszText=(LPWSTR)L"Command / option";col.cx=228;
            ListView_InsertColumn(s->list,0,&col);
            col.pszText=(LPWSTR)L"Category";col.cx=182;ListView_InsertColumn(s->list,1,&col);
        } else {
            Control(hwnd,L"STATIC",L"Choose a PeaZip or companion-style icon (preview below):",0,
                        16,14,748,22);
            s->list=Control(hwnd,WC_LISTVIEWW,L"",LVS_ICON|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,
                        16,45,744,264,ID_LIST,WS_EX_CLIENTEDGE);
            ListView_SetIconSpacing(s->list,151,87);
        }
        s->details=Control(hwnd,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_BORDER,
                           16,320,744,138,0,WS_EX_CLIENTEDGE);
        s->insert=Control(hwnd,L"BUTTON",s->icons?L"Use icon":L"Insert",BS_DEFPUSHBUTTON|WS_TABSTOP,
                          556,468,94,34,ID_INSERT);
        Control(hwnd,L"BUTTON",L"Cancel",BS_PUSHBUTTON|WS_TABSTOP,
                664,468,96,34,ID_CANCEL);
        if(s->icons) BuildIconGallery(s); else RefreshCatalog(s);
        return 0;
    }
    case WM_NOTIFY: {
        const auto* h=(const NMHDR*)lp;
        if(h && h->idFrom==ID_LIST) {
            if(h->code==LVN_ITEMCHANGED) RefreshDetails(s);
            if(h->code==NM_DBLCLK) Accept(s);
        }
        return 0;
    }
    case WM_COMMAND:
        if(LOWORD(wp)==ID_SEARCH && HIWORD(wp)==EN_CHANGE) {RefreshCatalog(s);return 0;}
        if(LOWORD(wp)==ID_INSERT) {Accept(s);return 0;}
        if(LOWORD(wp)==ID_CANCEL) {DestroyWindow(hwnd);return 0;}
        break;
    case WM_CLOSE:DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        if(s && s->images) {ImageList_Destroy(s->images);s->images=nullptr;}
        return 0;
    }
    return DefWindowProcW(hwnd,message,wp,lp);
}
inline bool Show(HWND owner,State& state) {
    static bool registered=false;
    HINSTANCE inst=GetModuleHandleW(nullptr);
    if(!registered) {
        WNDCLASSW cls{};cls.hInstance=inst;cls.lpfnWndProc=Proc;
        cls.lpszClassName=L"PeaZipModernMenuInteractivePicker";
        cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
        if(!RegisterClassW(&cls)) return false;
        registered=true;
    }
    HWND hwnd=CreateWindowExW(WS_EX_DLGMODALFRAME,L"PeaZipModernMenuInteractivePicker",
        state.icons?L"PeaZip icon gallery":L"PeaZip command catalog",
        WS_POPUP|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,792,550,owner,nullptr,inst,&state);
    if(!hwnd) return false;
    EnableWindow(owner,FALSE);ShowWindow(hwnd,SW_SHOW);UpdateWindow(hwnd);
    if(state.search) SetFocus(state.search);
    MSG msg{};
    while(IsWindow(hwnd)) {
        const BOOL status=GetMessageW(&msg,nullptr,0,0);
        if(status<=0) break;
        if(!IsDialogMessageW(hwnd,&msg)) {TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    EnableWindow(owner,TRUE);SetForegroundWindow(owner);
    return state.accepted;
}
inline bool ChooseCommand(HWND owner,std::wstring& output) {
    State state;
    if(!Show(owner,state)) return false;
    output=state.textResult;return true;
}
inline bool ChooseIcon(HWND owner,const std::wstring& peazipExe,int& output) {
    State state;state.icons=true;state.peazipExe=peazipExe;
    if(!Show(owner,state)) return false;
    output=state.iconResult;return true;
}
} // namespace pmpicker
