#pragma once
#include "connection.h"

struct TestVault : Vault {
    QMap<QString,QString> items;
    int writesLeft=100;
    bool read(const QString &target,QString &value) override {
        value=items.value(target);
        return items.contains(target);
    }
    bool write(const QString &target,const QString &value) override {
        if (--writesLeft<0) return false;
        items.insert(target,value);
        return true;
    }
    bool erase(const QString &target) override {
        items.remove(target);
        return true;
    }
};
