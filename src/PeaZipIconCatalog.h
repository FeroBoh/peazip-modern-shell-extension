#pragma once
// Fixed portable icon identifiers for custom commands.
// IDs -1..31 retain old PeaZip ICL meanings; 32..39 preserve existing assigned IDs.
// IDs 40..56 add archive format artwork; 57..68 add user-approved SFX-style icons.
#include <string>
#include <windows.h>
#include <shlwapi.h>
namespace pmicons {
struct IconDef { int id; const wchar_t* name; const wchar_t* artwork; const wchar_t* upstreamIcon; };
static constexpr IconDef kChoices[] = {
    {-1,L"PeaZip application",L"",L"peazip.ico"},
    {2,L"PeaZip archive (installed icons)",L"",L"PeaZip_archive.ico"},
    {4,L"PeaZip extract (installed icons)",L"",L"PeaZip_archive.ico"},
    {7,L"PeaZip convert (installed icons)",L"",L"peazip.ico"},
    {10,L"PeaZip 7Z (installed icons)",L"",L"PeaZip_7z.ico"},
    {13,L"PeaZip ZIP (installed icons)",L"",L"PeaZip_zip.ico"},
    {0,L"PeaZip tools (installed icons)",L"",L"peazip.ico"},
    // Keep IDs 32..39 stable for existing registry values and .pzmenu exports.
    {32,L"7Z encrypted",L"encrypted7z.ico",L""},
    {33,L"Encrypted archive",L"lock.ico",L""},
    {34,L"Convert archives",L"convert.ico",L""},
    {35,L"Advanced task",L"task.ico",L""},
    {36,L"Extract files",L"extract.ico",L""},
    {37,L"Add to archive",L"add.ico",L""},
    {38,L"Configure PeaZip",L"config.ico",L""},
    {39,L"Custom command",L"custom.ico",L""},
    // Expanded palette based on the original PeaZip flat parcel silhouette.
    {40,L"7Z (green)",L"fmt7z.ico",L""},
    {41,L"ZIP (gold)",L"fmtzip.ico",L""},
    {42,L"RAR (blue)",L"fmtrar.ico",L""},
    {43,L"TAR (teal)",L"fmttar.ico",L""},
    {44,L"ARC (coral)",L"fmtarc.ico",L""},
    {45,L"Zstandard / ZST (purple)",L"fmtzstd.ico",L""},
    {46,L"XZ (plum)",L"fmtxz.ico",L""},
    {47,L"GZip (cyan)",L"fmtgzip.ico",L""},
    {48,L"BZip2 (indigo)",L"fmtbzip2.ico",L""},
    {49,L"PEA (lime)",L"fmtpea.ico",L""},
    {50,L"ZPAQ (slate)",L"fmtzpaq.ico",L""},
    {51,L"Encrypted ZIP",L"ziplock.ico",L""},
    {52,L"Encrypted RAR",L"rarlock.ico",L""},
    {53,L"Encrypted PEA",L"pealock.ico",L""},
    {54,L"Encrypted ARC",L"arclock.ico",L""},
    {55,L"Encrypted ZPAQ",L"zpaqlock.ico",L""},
    {56,L"Compression preset",L"preset.ico",L""},
    // SFX-style artwork only: the icon does not enable any command or guarantee backend SFX support.
    {57,L"7Z SFX-style",L"sfx7z.ico",L""},
    {58,L"ZIP SFX-style",L"sfxzip.ico",L""},
    {59,L"RAR SFX-style",L"sfxrar.ico",L""},
    {60,L"TAR SFX-style",L"sfxtar.ico",L""},
    {61,L"ARC SFX-style",L"sfxarc.ico",L""},
    {62,L"XZ SFX-style",L"sfxxz.ico",L""},
    {63,L"GZip SFX-style",L"sfxgzip.ico",L""},
    {64,L"BZip2 SFX-style",L"sfxbzip2.ico",L""},
    {65,L"PEA SFX-style",L"sfxpea.ico",L""},
    {66,L"ZPAQ SFX-style",L"sfxzpaq.ico",L""},
    {67,L"7Z locked SFX-style",L"sfx7zlock.ico",L""},
    {68,L"ZIP locked SFX-style",L"sfxziplock.ico",L""},
};
inline const IconDef* Find(int id) {
    for (const auto& entry : kChoices) if (entry.id == id) return &entry;
    return nullptr;
}
inline std::wstring DirectoryOf(const std::wstring& full) {
    auto pos=full.find_last_of(L"\\/");
    return pos==std::wstring::npos ? L"" : full.substr(0,pos+1);
}
inline bool IsFile(const std::wstring& path) {
    auto attrs=GetFileAttributesW(path.c_str());
    return attrs!=INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)==0;
}
inline std::wstring ArtworkPath(int id,const std::wstring& modulePath) {
    const auto* entry=Find(id);
    if (!entry || !entry->artwork || !*entry->artwork) return L"";
    const std::wstring dir=DirectoryOf(modulePath);
    const auto fromMsix=dir+L"Assets\\CustomIcons\\"+entry->artwork;
    if (IsFile(fromMsix)) return fromMsix;
    const auto fromInstaller=dir+L"Icons\\"+entry->artwork;
    if (IsFile(fromInstaller)) return fromInstaller;
    return L"";
}
inline std::wstring UpstreamPath(int id,const std::wstring& peazipExe) {
    const auto* entry=Find(id);
    if (!entry || !entry->upstreamIcon || !*entry->upstreamIcon) return L"";
    const auto full=DirectoryOf(peazipExe)+L"res\\share\\icons\\"+entry->upstreamIcon;
    return IsFile(full) ? full : L"";
}
} // pmicons
