#include "network/Discovery.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windns.h>

#include <atomic>
#include <memory>

namespace {
constexpr wchar_t TYPE[] = L"_slaylimit._tcp.local";
DNS_SERVICE_CANCEL browseCancel{};
DNS_SERVICE_REGISTER_REQUEST registration{};
bool browsing = false;
std::atomic_int resolving = 0;

// 异步解析期间需要保留服务名、取消信息和发现轮次。回调晚到时轮次用于识别旧请求，不能借用早已退出的栈帧里的临时字符串。
struct Query {
    int generation;
    std::wstring name;
    DNS_SERVICE_CANCEL cancel{};
};

std::string shortName(const std::wstring& name) {
    return {name.begin(), name.begin() + 11};
}

void WINAPI resolved(DWORD status, void* context, PDNS_SERVICE_INSTANCE service) {
    std::unique_ptr<Query> query(static_cast<Query*>(context));
    --resolving;
    char address[INET_ADDRSTRLEN]{};
    if (!status && service && service->ip4Address &&
        inet_ntop(AF_INET, service->ip4Address, address, sizeof(address))) {
        lan::serviceChanged(query->generation, shortName(query->name), address, service->wPort);
    }
    if (service) DnsServiceFreeInstance(service);
}

void WINAPI found(DWORD status, void* context, PDNS_RECORD records) {
    const int generation = static_cast<int>(reinterpret_cast<intptr_t>(context));
    if (status) lan::serviceFailed(generation);
    for (auto record = records; record; record = record->pNext) {
        if (record->wType != DNS_TYPE_PTR || !record->Data.PTR.pNameHost) continue;
        std::wstring name = record->Data.PTR.pNameHost;
        if (name.ends_with(L'.')) name.pop_back();
        if (!name.starts_with(L"SLT2-") || name.size() < 12 || name[11] != L'.' ||
            _wcsicmp(name.c_str() + 12, TYPE) != 0) continue;
        if (!record->dwTtl) {
            lan::serviceChanged(generation, shortName(name), "", 0);
        } else if (resolving < 64) {
            auto query = new Query{generation, name};
            DNS_SERVICE_RESOLVE_REQUEST request{DNS_QUERY_REQUEST_VERSION1, 0, query->name.data(), resolved, query};
            ++resolving;
            if (DnsServiceResolve(&request, &query->cancel) != DNS_REQUEST_PENDING) {
                --resolving;
                delete query;
            }
        }
    }
    if (records) DnsRecordListFree(records, DnsFreeRecordList);
}

void WINAPI registered(DWORD status, void* context, PDNS_SERVICE_INSTANCE service) {
    if (status) lan::serviceFailed(static_cast<int>(reinterpret_cast<intptr_t>(context)));
    if (service) DnsServiceFreeInstance(service);
}
}  // namespace

void lan::changeService(DiscoveryEnum mode, int generation, const std::string& name, int port) {
    if (browsing) {
        DnsServiceBrowseCancel(&browseCancel);
        browsing = false;
        browseCancel = {};
    }
    if (registration.pServiceInstance) {
        DnsServiceDeRegister(&registration, nullptr);
        DnsServiceFreeInstance(registration.pServiceInstance);
        registration = {};
    }
    auto context = reinterpret_cast<void*>(static_cast<intptr_t>(generation));
    if (mode == DiscoveryEnum::BROWSE) {
        DNS_SERVICE_BROWSE_REQUEST request{};
        request.Version = DNS_QUERY_REQUEST_VERSION1;
        request.QueryName = TYPE;
        request.pBrowseCallback = found;
        request.pQueryContext = context;
        browsing = DnsServiceBrowse(&request, &browseCancel) == DNS_REQUEST_PENDING;
        if (!browsing) serviceFailed(generation);
    } else if (mode == DiscoveryEnum::PUBLISH) {
        wchar_t computer[MAX_COMPUTERNAME_LENGTH + 1]{};
        DWORD length = MAX_COMPUTERNAME_LENGTH + 1;
        if (!GetComputerNameW(computer, &length)) { serviceFailed(generation); return; }
        std::wstring service = std::wstring(name.begin(), name.end()) + L"." + TYPE;
        std::wstring host = std::wstring(computer) + L".local";
        registration.Version = DNS_QUERY_REQUEST_VERSION1;
        registration.pQueryContext = context;
        registration.pRegisterCompletionCallback = registered;
        registration.pServiceInstance = DnsServiceConstructInstance(service.c_str(), host.c_str(),
            nullptr, nullptr, static_cast<WORD>(port), 0, 0, 0, nullptr, nullptr);
        if (!registration.pServiceInstance || DnsServiceRegister(&registration, nullptr) != DNS_REQUEST_PENDING)
            serviceFailed(generation);
    }
}
