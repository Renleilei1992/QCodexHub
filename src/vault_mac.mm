#import <Foundation/Foundation.h>
#import <Security/Security.h>
#include "connection.h"

namespace {
NSMutableDictionary *query(const QString &target) {
    return [@{(__bridge id)kSecClass:(__bridge id)kSecClassGenericPassword,
              (__bridge id)kSecAttrService:@"org.qcodexhub.manager",
              (__bridge id)kSecAttrAccount:target.toNSString()} mutableCopy];
}
class MacVault final : public Vault {
public:
    bool read(const QString &target,QString &value) override {
        auto q=query(target);
        q[(__bridge id)kSecReturnData]=@YES;
        CFTypeRef item=nullptr;
        if (SecItemCopyMatching((__bridge CFDictionaryRef)q,&item)!=errSecSuccess) return false;
        NSData *data=CFBridgingRelease(item);
        value=QString::fromUtf8(static_cast<const char *>(data.bytes),qsizetype(data.length));
        return !value.isEmpty();
    }
    bool write(const QString &target,const QString &value) override {
        auto q=query(target);
        q[(__bridge id)kSecValueData]=[value.toNSString() dataUsingEncoding:NSUTF8StringEncoding];
        return SecItemAdd((__bridge CFDictionaryRef)q,nullptr)==errSecSuccess;
    }
    bool erase(const QString &target) override {
        auto q=query(target);
        const auto status=SecItemDelete((__bridge CFDictionaryRef)q);
        return status==errSecSuccess || status==errSecItemNotFound;
    }
};
}
Vault &systemVault() {
    static MacVault store;
    return store;
}
