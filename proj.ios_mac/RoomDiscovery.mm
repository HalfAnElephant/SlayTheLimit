#import <Foundation/Foundation.h>
#include <arpa/inet.h>
#include "network/Discovery.h"

static NSString *const serviceType = @"_slaylimit._tcp.";

// 通过两个委托协议分别接收服务浏览和单个服务解析的结果。strong 在异步操作期间保留对象，generation 用于区分前后两轮搜索。
@interface RoomDiscovery : NSObject <NSNetServiceBrowserDelegate, NSNetServiceDelegate>
@property(nonatomic) int generation;
@property(nonatomic, strong) NSNetServiceBrowser *browser;
@property(nonatomic, strong) NSNetService *published;
@property(nonatomic, strong) NSMutableDictionary<NSString *, NSNetService *> *services;
@end

@implementation RoomDiscovery

- (void)netServiceBrowser:(NSNetServiceBrowser *)browser didFindService:(NSNetService *)service
               moreComing:(BOOL)more {
    if (![service.name hasPrefix:@"SLT1-"] || self.services.count >= 64) return;
    self.services[service.name] = service;
    service.delegate = self;
    [service resolveWithTimeout:5.0];
}

- (void)netServiceBrowser:(NSNetServiceBrowser *)browser didRemoveService:(NSNetService *)service
               moreComing:(BOOL)more {
    [self.services[service.name] stop];
    [self.services removeObjectForKey:service.name];
    lan::serviceChanged(self.generation, service.name.UTF8String, "", 0);
}

- (void)netServiceDidResolveAddress:(NSNetService *)service {
    if (self.services[service.name] != service) return;
    for (NSData *address in service.addresses) {
        if (address.length < sizeof(sockaddr_in)) continue;
        const auto *ip = static_cast<const sockaddr_in *>(address.bytes);
        char buffer[INET_ADDRSTRLEN]{};
        if (ip->sin_family == AF_INET && inet_ntop(AF_INET, &ip->sin_addr, buffer, sizeof(buffer)) &&
            lan::isLocalAddress(buffer)) {
            lan::serviceChanged(self.generation, service.name.UTF8String, buffer, (int)service.port);
            return;
        }
    }
}

- (void)netServiceBrowser:(NSNetServiceBrowser *)browser didNotSearch:(NSDictionary *)error {
    lan::serviceFailed(self.generation);
}

- (void)netService:(NSNetService *)service didNotPublish:(NSDictionary *)error {
    lan::serviceFailed(self.generation);
}

- (void)netService:(NSNetService *)service didNotResolve:(NSDictionary *)error {
    [self.services removeObjectForKey:service.name];
}

- (void)stop {
    [self.browser stop];
    [self.published stop];
    for (NSNetService *service in self.services.allValues) [service stop];
}
@end

void lan::changeService(DiscoveryEnum mode, int generation, const std::string& name, int port) {
    static RoomDiscovery *active;
    [active stop];
    active = nil;
    if (mode == DiscoveryEnum::STOP) return;
    active = [RoomDiscovery new];
    active.generation = generation;
    if (mode == DiscoveryEnum::PUBLISH) {
        active.published = [[NSNetService alloc] initWithDomain:@"local." type:serviceType
            name:[NSString stringWithUTF8String:name.c_str()] port:port];
        active.published.delegate = active;
        [active.published publishWithOptions:NSNetServiceNoAutoRename];
    } else {
        active.services = [NSMutableDictionary dictionary];
        active.browser = [NSNetServiceBrowser new];
        active.browser.delegate = active;
        [active.browser searchForServicesOfType:serviceType inDomain:@"local."];
    }
}
