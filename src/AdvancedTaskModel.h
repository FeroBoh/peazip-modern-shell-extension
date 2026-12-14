#pragma once
// Pure C++17 model for a PeaZip Console -> 7z.exe task template.
// This layer NEVER executes commands. Unknown compression switches are preserved.
// Security-sensitive switches / response-file references are explicitly rejected.
#include <string>
#include <vector>
#include <cwctype>
#include <algorithm>
#include <utility>

namespace pmadvanced {
enum class Destination { Downloads = 0, SelectionFolder = 1, AskEachTime = 2, CustomFolder = 3 };
struct Task {
    std::wstring backend = L"7z";
    std::vector<std::wstring> options;
    std::wstring format = L"7z";
    Destination destination = Destination::Downloads;
    std::wstring customFolder;
    std::wstring outputName = L"{name}.7z";
    bool passwordRequired = false;
};
struct Result {
    Task task;
    std::wstring diagnostic;
    std::wstring originalOutput;
    size_t originalInputs = 0;
    bool ok = false;
};
inline bool Starts(const std::wstring& s, const wchar_t* p) { return s.rfind(p,0)==0; }
inline std::wstring Lower(std::wstring v) {
    std::transform(v.begin(),v.end(),v.begin(),[](wchar_t x){return (wchar_t)towlower(x);}); return v;
}
inline std::wstring FileName(const std::wstring& path) {
    auto i=path.find_last_of(L"\\/");return i==std::wstring::npos?path:path.substr(i+1);
}
inline bool UnsafeOption(const std::wstring& arg) {
    const auto a=Lower(arg);
    // -sdel deletes originals; input inclusion/exclusion, recursion via alternate
    // path, and stdin/stdout operators change the meaning of Explorer selection.
    return Starts(a,L"-sdel") || Starts(a,L"-si") || Starts(a,L"-so") ||
           (Starts(a,L"-spf") && a!=L"-spf2") || Starts(a,L"-i!") || Starts(a,L"-i@") ||
           Starts(a,L"-x!") || Starts(a,L"-x@") || Starts(a,L"-an") ||
           Starts(a,L"-y") || Starts(a,L"-ao") || Starts(a,L"-o") ||
           Starts(a,L"-scs") || Starts(a,L"-slt") || Starts(a,L"-snr");
}
inline bool ValidName(const std::wstring& value) {
    if(value.empty()||value.size()>180||value==L"."||value==L"..") return false;
    for (auto c : value) if(c<32 || c==L'<'||c==L'>'||c==L':'||c==L'"'||
             c==L'/'||c==L'\\'||c==L'|'||c==L'?'||c==L'*') return false;
    return true;
}
inline bool ValidOutputTemplate(const std::wstring& value,const std::wstring& format) {
    if(!ValidName(value))return false;
    auto s=Lower(value);
    const std::wstring suffix=L"."+format;
    return s.size()>suffix.size() && s.compare(s.size()-suffix.size(),suffix.size(),suffix)==0;
}
inline std::wstring FormatFromName(const std::wstring& path) {
    const auto name=Lower(FileName(path));
    const auto i=name.find_last_of(L'.');
    if(i==std::wstring::npos) return L"";
    auto f=name.substr(i+1);
    return (f==L"zip" || f==L"7z") ? f : L"";
}
// PeaZip's Console exports double-quoted Windows paths that can end in a
// single backslash, e.g. "-wC:\Temp\". CommandLineToArgvW treats the
// trailing slash as an escape for the closing quote. Unlike argv parsing for
// a real process, this is a copy/paste UI: backslash is always literal and a
// quote is always a delimiter (literal quotes cannot exist in Windows paths).
// Reject malformed quotes instead of guessing where the output archive starts.
inline bool SplitConsoleCommand(const std::wstring& raw,
                                std::vector<std::wstring>& tokens,
                                std::wstring& diagnostic) {
    tokens.clear();
    diagnostic.clear();
    if(raw.size()>32760) {diagnostic=L"Console command exceeds 32760 characters.";return false;}
    std::wstring token;
    bool quoted=false, inToken=false;
    for (wchar_t c : raw) {
        if(c==L'"') {quoted=!quoted;inToken=true;continue;}
        if(iswspace(c) && !quoted) {
            if(inToken) {tokens.push_back(std::move(token));token.clear();inToken=false;}
        } else {token+=c;inToken=true;}
        if(tokens.size()>256) {diagnostic=L"Too many arguments in the Console command.";return false;}
    }
    if(quoted) {diagnostic=L"Unclosed quoted argument in the Console command.";tokens.clear();return false;}
    if(inToken) tokens.push_back(std::move(token));
    return true;
}
// Tokens are received from SplitConsoleCommand or equivalent parsed argv.
// Exact original selection paths are discarded; every run uses current Explorer selection.
inline Result FromTokens(const std::vector<std::wstring>& tokens) {
    Result out;
    if(tokens.size()<4 || tokens.size()>256) {out.diagnostic=L"Expected a 7z.exe command, output archive and input paths.";return out;}
    auto exe=Lower(FileName(tokens[0]));
    if(exe!=L"7z.exe" && exe!=L"7zz.exe") {out.diagnostic=L"Only PeaZip's bundled 7z.exe backend is supported.";return out;}
    if(tokens[1]!=L"a") {out.diagnostic=L"Only the 7-Zip 'a' (add/archive) operation is supported.";return out;}
    bool output=false, formatSpecified=false;
    bool zipAes256=false, zipEncryptionMethod=false, filenameEncryption=false;
    for(size_t i=2;i<tokens.size();++i) {
        const auto& value=tokens[i];
        if(value.empty()) {out.diagnostic=L"Empty arguments are not supported.";return out;}
        if(!output && value[0]==L'-') {
            auto a=Lower(value);
            if(UnsafeOption(a)) {out.diagnostic=L"Unsupported option changes selection, deletes originals or redirects output: "+a.substr(0,20);return out;}
            if(Starts(a,L"-p")) {
                // No plaintext password bytes are included in the saved task.
                out.task.passwordRequired=true;
                continue;
            }
            if(Starts(a,L"-w")) continue; // replace machine-specific workdir
            if(Starts(a,L"-t") && value.size()>2) {
                out.task.format=Lower(value.substr(2));
                formatSpecified=true;
            }
            if(Starts(a,L"-mem=")) {
                zipEncryptionMethod=true;
                zipAes256=(a==L"-mem=aes256");
            }
            if(a==L"-mhe=on") {out.task.passwordRequired=true;filenameEncryption=true;}
            if(value.size()>512){out.diagnostic=L"Oversized compression argument.";return out;}
            out.task.options.push_back(value);
        } else if(!output) {
            if(value.front()==L'@') {out.diagnostic=L"Archive name must not reference a 7-Zip list file.";return out;}
            out.originalOutput=value;
            const std::wstring basename=FileName(value);
            const std::wstring fileFormat=FormatFromName(basename);
            if(!ValidName(basename) || fileFormat.empty()) {
                out.diagnostic=L"Output archive must have a recognizable .7z or .zip filename.";return out;
            }
            if(formatSpecified && out.task.format!=fileFormat) {
                out.diagnostic=L"Archive extension does not match the selected -t format.";return out;
            }
            if(!formatSpecified) out.task.format=fileFormat;
            // Preserve the imported archive name and destination as editable defaults.
            // Only source item paths become current Explorer selection at execution.
            out.task.outputName=basename;
            const auto folder=value.find_last_of(L"\\/");
            if(folder!=std::wstring::npos && folder>0) {
                out.task.destination=Destination::CustomFolder;
                out.task.customFolder=value.substr(0,folder);
            }
            output=true;
        } else {
            if(value.front()==L'@') {out.diagnostic=L"Input list-file references are not imported for security.";return out;}
            ++out.originalInputs;
        }
    }
    if(!output || !out.originalInputs){out.diagnostic=L"No input files were found after the output archive.";return out;}
    if(out.task.options.size()>128){out.diagnostic=L"Too many compression options.";return out;}
    if(out.task.format!=L"7z" && out.task.format!=L"zip") {
        out.diagnostic=L"Only 7Z and ZIP output are supported.";return out;
    }
    if(out.task.format==L"zip") {
        if(filenameEncryption) {
            out.diagnostic=L"ZIP cannot encrypt filenames; remove -mhe=on (7Z only).";return out;
        }
        if(zipEncryptionMethod && !zipAes256) {
            out.diagnostic=L"Only -mem=AES256 is supported for encrypted ZIP in this Beta.";return out;
        }
        if(out.task.passwordRequired && !zipAes256) {
            out.diagnostic=L"Password-protected ZIP requires explicit -mem=AES256 in this Beta.";return out;
        }
        // ZIP AES without -p would silently produce no encryption unless
        // password prompting is forced at execution time.
        if(zipAes256) out.task.passwordRequired=true;
    } else if(zipEncryptionMethod) {
        out.diagnostic=L"ZIP encryption method -mem=... cannot be used for a 7Z archive.";return out;
    }
    out.ok=true;
    out.diagnostic=L"Compression flags retained. Original input paths replaced with current Explorer selection; output location can be edited.";
    return out;
}
inline std::wstring Summary(const Task& t) {
    std::wstring algorithm=L"Backend default", level=L"Backend default";
    std::wstring dictionary=L"Backend default",solid=L"Backend default",threads=L"Backend default";
    bool headersEncrypted=false, fullPaths=false,zipAES256=false;
    for(const auto& x:t.options) {
        const auto v=Lower(x);
        if(Starts(v,L"-m0=") || Starts(v,L"-mm="))algorithm=x.substr(4);
        else if(Starts(v,L"-mx"))level=x.substr(3);
        else if(Starts(v,L"-md="))dictionary=x.substr(4);
        else if(Starts(v,L"-ms="))solid=x.substr(4);
        else if(Starts(v,L"-mmt="))threads=x.substr(5);
        else if(v==L"-mhe=on")headersEncrypted=true;
        else if(v==L"-spf2")fullPaths=true;
        else if(v==L"-mem=aes256")zipAES256=true;
    }
    return L"Backend: bundled 7z.exe | Format: "+t.format+
           L"\r\nCompression method: "+algorithm+L" | Level: "+level+
           L" | Dictionary: "+dictionary+L" | Solid: "+solid+
           L" | Threads: "+threads+
           L"\r\nFilename encryption: "+(headersEncrypted?L"ON":L"OFF")+
           L" | Input: current Explorer selection | Output: "+t.outputName+
           (t.format==L"zip" && zipAES256 ? L"\r\nZIP data encryption: AES-256 (filenames are visible)" : L"")+
           (fullPaths ? L"\r\nWARNING: -spf2 stores full source directory paths (without drive letter) in the archive." : L"")+
           (t.passwordRequired?L"\r\nPassword: requested at execution (not saved)":L"\r\nNo password");
}
inline std::wstring Quote(const std::wstring& arg) {
    std::wstring q=L"\"";size_t bs=0;
    for(wchar_t c:arg) {
        if(c==L'\\'){++bs;continue;}
        if(c==L'"'){q.append(bs*2+1,L'\\');q+=c;}
        else{q.append(bs,L'\\');q+=c;}
        bs=0;
    }
    q.append(bs*2,L'\\'); q+=L'"';return q;
}
inline std::wstring JoinArguments(const std::vector<std::wstring>& a) {
    std::wstring result;
    for(const auto& arg:a){if(!result.empty())result+=L' ';result+=Quote(arg);}return result;
}
inline bool HasForbiddenSwitch(const std::vector<std::wstring>& opts) {
    for(const auto& s:opts) if(s.empty() || s[0]!=L'-' || UnsafeOption(s) ||
         Starts(Lower(s),L"-p") || Starts(Lower(s),L"-w") || s.size()>512) return true;
    return opts.size()>128;
}
}
