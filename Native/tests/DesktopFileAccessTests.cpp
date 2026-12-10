#include "../Src/Security/DesktopFileAccess.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
static void check(bool value) { if(!value) throw std::runtime_error("desktop file access regression"); }
static std::string bytes(const std::filesystem::path& p) {
    std::ifstream file(p,std::ios::binary);
    return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}
int main() {
    const auto root=std::filesystem::current_path()/L"desktop-file-test";
    std::filesystem::create_directories(root);
    const auto source=root/L"source.gif", target=root/L"copy.gif";
    std::error_code ec;
    std::filesystem::remove(target,ec);
    std::string data="GIF89a"; data.append(2*1024*1024,'x'); data[7777]='\0'; data.back()=';';
    { std::ofstream file(source,std::ios::binary); file.write(data.data(),data.size()); }
    check(!DesktopFileAccess::knownFolder(FOLDERID_Pictures).empty());
    check(!DesktopFileAccess::knownFolder(FOLDERID_LocalAppData).empty());
    check(DesktopFileAccess::copyWithInheritedAccess(source,target));
    check(bytes(target)==data && bytes(source)==data);
    check(!DesktopFileAccess::copyWithInheritedAccess(source,target)); // no overwrite
    check(bytes(target)==data);
    check(!DesktopFileAccess::readable(root/L"missing.gif"));
    check(DesktopFileAccess::prepareClipboardFile(root/L"missing.gif").empty());
    const auto staged=DesktopFileAccess::stageForClipboard(source);
    check(!staged.empty() && staged!=source && staged.filename()==source.filename());
    check(DesktopFileAccess::readable(staged) && bytes(staged)==data);
    check(DesktopFileAccess::prepareClipboardFile(staged)==staged);
    // The reader's temporary impersonation must have been reverted.
    HANDLE threadToken=nullptr;
    check(!OpenThreadToken(GetCurrentThread(),TOKEN_QUERY,TRUE,&threadToken) && GetLastError()==ERROR_NO_TOKEN);
    std::filesystem::remove(staged); std::filesystem::remove(staged.parent_path());
    std::filesystem::remove(target); std::filesystem::remove(source); std::filesystem::remove(root);
    std::cout << "PASS: interactive folders, inherited-access byte copy, readable clipboard staging, no overwrite\n";
}
