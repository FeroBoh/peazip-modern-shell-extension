#include "../src/AdvancedTaskModel.h"
#include <cassert>
#include <iostream>
using namespace pmadvanced;
static Result parse(const std::wstring& raw, size_t expectedInputs, const std::wstring& expectedOutput) {
  std::vector<std::wstring> args;
  std::wstring error;
  bool parsed=SplitConsoleCommand(raw,args,error);
  if (!parsed) {std::wcerr << L"Tokenizer rejected: " << error << L"\n";return {};}
  Result result=FromTokens(args);
  if(!result.ok) std::wcerr << L"FromTokens rejected: " << result.diagnostic << L"\n";
  assert(result.ok);
  assert(result.originalInputs==expectedInputs);
  assert(result.originalOutput==expectedOutput);
  return result;
}
int main() {
  const auto base=L"\"C:\\Program Files\\PeaZip\\res\\bin\\7z\\7z.exe\" a ";
  const auto full=std::wstring(base)+L"-tzip -mtp=0 -mm=LZMA -mmt=on -mx3 -md=4m -mfb=48 -sccUTF-8 -mcu=on \"-pDEMO_PASSWORD\" -mem=AES256 -bb0 -bse0 -bsp2 \"-wC:\\MMMM\\\" -spf2 -snl -mtc=on -mta=on \"C:\\MMMM\\Nový priečinok.zip\" \"C:\\Users\\24145\\Desktop\\Nový priečinok\\TEST.zip\" \"C:\\Users\\24145\\Desktop\\out\\PeaZipModernMenuCommunity.cer\" \"C:\\Users\\24145\\Desktop\\out\\TEST2.7z\"";
  auto a=parse(full,3,L"C:\\MMMM\\Nový priečinok.zip");
  assert(a.task.format==L"zip" && a.task.outputName==L"Nový priečinok.zip" && a.task.passwordRequired);
  assert(a.task.destination==Destination::CustomFolder && a.task.customFolder==L"C:\\MMMM");
  auto options=JoinArguments(a.task.options);
  assert(options.find(L"DEMO_PASSWORD")==std::wstring::npos);
  assert(options.find(L"C:\\MMMM")==std::wstring::npos);
  assert(options.find(L"-mem=AES256")!=std::wstring::npos);
  assert(Summary(a.task).find(L"LZMA")!=std::wstring::npos);
  assert(Summary(a.task).find(L"AES-256")!=std::wstring::npos);
  assert(options.find(L"-spf2")!=std::wstring::npos);
  parse(std::wstring(base)+L"-tzip -mx5 \"-wC:\\Temp\\\" C:\\Temp\\archive.zip C:\\In\\file1.txt",1,L"C:\\Temp\\archive.zip");
  parse(std::wstring(base)+L"-t7z -m0=LZMA2 -mx9 \"-wC:\\Temp\\\" C:\\Temp\\archive.7z C:\\In\\file1.txt",1,L"C:\\Temp\\archive.7z");
  parse(std::wstring(base)+L"-t7z -m0=LZMA2 -mx9 C:\\Temp\\archive.7z C:\\In\\file1.txt",1,L"C:\\Temp\\archive.7z");
  parse(std::wstring(base)+L"-tzip C:\\Out\\test.zip C:\\In\\f1.txt C:\\In\\f2.txt",2,L"C:\\Out\\test.zip");
  parse(std::wstring(base)+L"-t7z \"C:\\Out\\archive with spaces.7z\" \"C:\\In\\many files.txt\"",1,L"C:\\Out\\archive with spaces.7z");
  parse(std::wstring(base)+L"-tzip \"-wC:\\Working Dir\\\" \"C:\\Out\\archive.zip\" \"C:\\In\\A B\\\"",1,L"C:\\Out\\archive.zip");
  std::vector<std::wstring> tokens;
  std::wstring error;
  assert(!SplitConsoleCommand(std::wstring(base)+L"-t7z \"broken.7z file.txt",tokens,error));
  assert(!FromTokens({L"7z.exe",L"a",L"-sdel",L"archive.7z",L"foo"}).ok);
  assert(!FromTokens({L"7z.exe",L"a",L"-tzip",L"-psecret",L"bad.zip",L"foo"}).ok);
  assert(FromTokens({L"7z.exe",L"a",L"-tzip",L"-mem=AES256",L"-psecret",L"safe.zip",L"foo"}).ok);
  assert(!FromTokens({L"7z.exe",L"a",L"-tzip",L"-mhe=on",L"archive.zip",L"foo"}).ok);
  std::cout << "PASS v1.3.0 parser: 7Z/ZIP, quoted trailing working dir, spaced/unspaced output, Unicode, multi-selection, secrets and forbidden options\n";
}
