#include "DesktopFileAccess.h"
#include <vector>

namespace {
struct Handle {
    HANDLE value = nullptr;
    ~Handle() { if(value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
};
struct DesktopToken {
    Handle token;
    DesktopToken() {
        DWORD pid=GetCurrentProcessId();
        if(HWND shell=GetShellWindow()) {
            if(!GetWindowThreadProcessId(shell,&pid)) return;
        }
        DWORD ourSession=0, shellSession=0;
        if(!ProcessIdToSessionId(GetCurrentProcessId(),&ourSession) ||
            !ProcessIdToSessionId(pid,&shellSession) || ourSession!=shellSession) return;
        Handle process;
        process.value=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
        if(process.value) OpenProcessToken(process.value,TOKEN_QUERY|TOKEN_DUPLICATE|TOKEN_IMPERSONATE,&token.value);
    }
};
struct Impersonation {
    Handle previous;
    bool active=false;
    explicit Impersonation(HANDLE token) {
        if(!token) return;
        if(!OpenThreadToken(GetCurrentThread(),TOKEN_QUERY|TOKEN_IMPERSONATE,TRUE,&previous.value)
            && GetLastError()!=ERROR_NO_TOKEN) return;
        active=ImpersonateLoggedOnUser(token)!=FALSE;
    }
    ~Impersonation() {
        if(active) {
            if(previous.value) SetThreadToken(nullptr,previous.value);
            else RevertToSelf();
        }
    }
};
}

namespace DesktopFileAccess {
std::filesystem::path knownFolder(REFKNOWNFOLDERID folder) {
    DesktopToken desktop;
    if(!desktop.token.value) return {};
    PWSTR path=nullptr;
    const HRESULT hr=SHGetKnownFolderPath(folder,0,desktop.token.value,&path);
    std::filesystem::path result;
    if(SUCCEEDED(hr) && path) result=path;
    CoTaskMemFree(path);
    return result;
}

bool readable(const std::filesystem::path& file) {
    DesktopToken desktop;
    Impersonation scope(desktop.token.value);
    if(!scope.active) return false;
    Handle input;
    input.value=CreateFileW(file.c_str(),GENERIC_READ,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    return input.value!=INVALID_HANDLE_VALUE;
}

bool copyWithInheritedAccess(const std::filesystem::path& source, const std::filesystem::path& target) {
    bool success=false;
    bool created=false;
    {
        Handle input,output;
        input.value=CreateFileW(source.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
            OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(input.value==INVALID_HANDLE_VALUE) return false;
        output.value=CreateFileW(target.c_str(),GENERIC_WRITE,0,nullptr,
            CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(output.value==INVALID_HANDLE_VALUE) return false;
        created=true;
        std::vector<BYTE> buffer(1024*1024);
        for(;;) {
            DWORD read=0;
            if(!ReadFile(input.value,buffer.data(),static_cast<DWORD>(buffer.size()),&read,nullptr)) break;
            if(!read) { success=FlushFileBuffers(output.value)!=FALSE; break; }
            DWORD offset=0;
            while(offset<read) {
                DWORD written=0;
                if(!WriteFile(output.value,buffer.data()+offset,read-offset,&written,nullptr) || !written) break;
                offset+=written;
            }
            if(offset!=read) break;
        }
    }
    if(created && !success) DeleteFileW(target.c_str());
    return success;
}

std::filesystem::path stageForClipboard(const std::filesystem::path& source) {
    auto root=knownFolder(FOLDERID_LocalAppData);
    if(root.empty()) return {};
    GUID id{};
    if(FAILED(CoCreateGuid(&id))) return {};
    wchar_t unique[40]{};
    if(!StringFromGUID2(id,unique,40)) return {};
    auto directory=root/L"SnowAir"/L"ClipboardExports"/unique;
    std::error_code ec;
    if(!std::filesystem::create_directories(directory,ec) || ec) return {};
    auto target=directory/source.filename();
    if(copyWithInheritedAccess(source,target) && readable(target)) return target;
    std::filesystem::remove(target,ec);
    std::filesystem::remove(directory,ec);
    return {};
}

std::filesystem::path prepareClipboardFile(const std::filesystem::path& source) {
    if(readable(source)) return source;
    return stageForClipboard(source);
}
}
