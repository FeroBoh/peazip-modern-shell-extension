// Cross-platform C++17 parser tests: no Windows SDK or third-party library needed.
#include "../src/AdvancedTaskModel.h"
#include <cassert>
#include <iostream>
using namespace pmadvanced;
int main() {
 const auto sample=FromTokens({
    L"C:\\Program Files\\PeaZip\\res\\bin\\7z\\7z.exe",L"a",L"-t7z",
    L"-m0=LZMA2",L"-mmt=on",L"-mx9",L"-md=256m",L"-mfb=64",
    L"-ms=16g",L"-mqs=on",L"-sccUTF-8",L"-pNotARealPassword",L"-mhe=on",
    L"-bb0",L"-bse0",L"-bsp2",L"-wC:\\ExampleUser\\Downloads\\",
    L"-mtc=on",L"-mta=on",L"C:\\ExampleUser\\Downloads\\vysledny_archiv.7z",
    L"C:\\ExampleUser\\Desktop\\screen\\github",
    L"C:\\ExampleUser\\Desktop\\screen\\Configure_menu_2.png",
    L"C:\\ExampleUser\\Desktop\\screen\\screen.zip"
 });
 assert(sample.ok && sample.task.passwordRequired && sample.originalInputs==3);
 assert(sample.task.format==L"7z" && sample.task.outputName==L"vysledny_archiv.7z");
 auto args=JoinArguments(sample.task.options);
 assert(args.find(L"NotARealPassword")==std::wstring::npos);
 assert(args.find(L"C:\\ExampleUser")==std::wstring::npos);
 assert(Summary(sample.task).find(L"LZMA2")!=std::wstring::npos);
 assert(Summary(sample.task).find(L"256m")!=std::wstring::npos);
 assert(sample.task.destination==Destination::CustomFolder &&
        sample.task.customFolder==L"C:\\ExampleUser\\Downloads");
 assert(JoinArguments({L"C:\\folder with spaces\\",L"a\"b"})==L"\"C:\\folder with spaces\\\\\" \"a\\\"b\"");
 assert(!FromTokens({L"cmd.exe",L"/C",L"bad",L"archive.7z",L"input.txt"}).ok);
 assert(!FromTokens({L"7z.exe",L"d",L"archive.7z",L"input.txt"}).ok);
 assert(!FromTokens({L"7z.exe",L"a",L"-sdel",L"archive.7z",L"input.txt"}).ok);
 assert(!FromTokens({L"7z.exe",L"a",L"-pNotARealPassword",L"secret",L"archive.7z",L"input.txt"}).ok);
 assert(!FromTokens({L"7z.exe",L"a",L"-mhe=on",L"archive.zip",L"input.txt"}).ok);
 assert(FromTokens({L"7z.exe",L"a",L"archive.7z",L"input.txt"}).ok);
 assert(FromTokens({L"7z.exe",L"a",L"-tzip",L"archive.zip",L"input.txt"}).ok);
 assert(ValidOutputTemplate(L"{name}.7z",L"7z"));
 assert(!ValidOutputTemplate(L"{name}.zip",L"7z"));
 assert(HasForbiddenSwitch({L"-pNotARealPassword"}));
 assert(HasForbiddenSwitch({L"-sdel"}));
 assert(!HasForbiddenSwitch({L"-t7z",L"-m0=LZMA2",L"-mx9"}));
 std::cout << "PASS v1.3.0: import, dynamic paths, password redaction, flags, quoting, safety\n";
}
