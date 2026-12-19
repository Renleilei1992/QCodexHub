#include "connection.h"
#include <windows.h>
#include <wincred.h>

namespace {
class WindowsVault final : public Vault {
public:
    bool read(const QString &target,QString &value) override {
        PCREDENTIALW record=nullptr;
        if (!CredReadW(reinterpret_cast<LPCWSTR>(target.utf16()),CRED_TYPE_GENERIC,0,&record))
            return false;
        value=QString::fromUtf8(reinterpret_cast<const char *>(record->CredentialBlob),record->CredentialBlobSize);
        if (record->CredentialBlob) SecureZeroMemory(record->CredentialBlob,record->CredentialBlobSize);
        CredFree(record);
        return !value.isEmpty();
    }
    bool write(const QString &target,const QString &value) override {
        auto name=target.toStdWString();
        auto bytes=value.toUtf8();
        CREDENTIALW record{};
        record.Type=CRED_TYPE_GENERIC;
        record.TargetName=name.data();
        record.Persist=CRED_PERSIST_LOCAL_MACHINE;
        record.CredentialBlob=reinterpret_cast<LPBYTE>(bytes.data());
        record.CredentialBlobSize=DWORD(bytes.size());
        const bool ok=CredWriteW(&record,0);
        SecureZeroMemory(bytes.data(),size_t(bytes.size()));
        return ok;
    }
    bool erase(const QString &target) override {
        return CredDeleteW(reinterpret_cast<LPCWSTR>(target.utf16()),CRED_TYPE_GENERIC,0) ||
               GetLastError()==ERROR_NOT_FOUND;
    }
};
}
Vault &systemVault() {
    static WindowsVault store;
    return store;
}
