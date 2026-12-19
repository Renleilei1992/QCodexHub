#include "profiles.h"
#include <QCoreApplication>
#import <AppKit/AppKit.h>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <sys/sysctl.h>
#include <cstring>

namespace {
bool bundleMatches(NSRunningApplication *app, const QString &program) {
    return app.bundleURL && QFileInfo(QString::fromNSString(app.bundleURL.path)).canonicalFilePath()
        == QFileInfo(program).canonicalFilePath();
}

// KERN_PROCARGS2 starts with argc, the executable path, padding and argv.
// Stop at argc; environment variables are never parsed or retained.
bool arguments(pid_t pid, QStringList &args) {
    int mib[] = {CTL_KERN,KERN_PROCARGS2,pid};
    int maxSize = 0;
    size_t size = sizeof(maxSize);
    if (sysctlbyname("kern.argmax",&maxSize,&size,nullptr,0) != 0 || maxSize < 1) return false;
    QByteArray bytes(maxSize,Qt::Uninitialized);
    size = size_t(maxSize);
    if (sysctl(mib,3,bytes.data(),&size,nullptr,0) || size <= sizeof(int)) return false;
    int argc = 0;
    memcpy(&argc,bytes.constData(),sizeof(argc));
    const char *pos = bytes.constData()+sizeof(argc), *end = bytes.constData()+size;
    while (pos < end && *pos) ++pos;
    while (pos < end && !*pos) ++pos;
    for (int i=0;i<argc;++i) {
        const auto *stop = static_cast<const char *>(memchr(pos,0,end-pos));
        if (!stop) return false;
        if (i) args.append(QString::fromUtf8(pos,stop-pos));
        pos = stop+1;
    }
    return argc>0;
}
}

QString Platform::executable() {
    auto overridePath = qEnvironmentVariable("QCODEXHUB_APP");
    if (!overridePath.isEmpty()) return QFileInfo(overridePath).absoluteFilePath();
    for (const auto &dir : QStringList{"/Applications",QDir::homePath()+"/Applications"}) {
        const auto path = dir + "/Codex.app";
        if (QFileInfo(path).isDir()) return path;
    }
    return {};
}

Snapshot Platform::scan(const QString &program) {
    @autoreleasepool {
        Snapshot result;
        if (!program.endsWith(".app") || !QFileInfo(program).isDir())
            return {{}, QCoreApplication::translate("Platform","Codex.app was not found. Set QCODEXHUB_APP to the app path.")};
        for (NSRunningApplication *app in NSWorkspace.sharedWorkspace.runningApplications) {
            if (!bundleMatches(app,program) || app.terminated) continue;
            QStringList args;
            if (!arguments(app.processIdentifier,args)) return {{}, QCoreApplication::translate("Platform","Could not verify launch arguments for the running client.")};
            result.instances.append(Instance{app.processIdentifier,args});
        }
        return result;
    }
}

QString Platform::launch(const Launch &spec) {
    NSWorkspaceOpenConfiguration *cfg = [NSWorkspaceOpenConfiguration configuration];
    cfg.createsNewApplicationInstance = YES;
    cfg.activates = YES;
    NSMutableArray *arguments = [NSMutableArray array];
    for (const auto &arg : spec.args) [arguments addObject:arg.toNSString()];
    cfg.arguments = arguments;
    NSMutableDictionary *env = [NSMutableDictionary dictionary];
    for (const auto &key : spec.env.keys()) env[key.toNSString()] = spec.env.value(key).toNSString();
    cfg.environment = env;
    NSURL *url = [NSURL fileURLWithPath:spec.program.toNSString() isDirectory:YES];
    [NSWorkspace.sharedWorkspace openApplicationAtURL:url configuration:cfg
                                  completionHandler:^(NSRunningApplication *,NSError *err) {
        if (err) NSLog(@"QCodexHub: launch failed (%ld)",(long)err.code);
    }];
    return {};
}

QString Platform::control(const QString &program, qint64 pid, Operation op) {
    NSRunningApplication *app = [NSRunningApplication runningApplicationWithProcessIdentifier:pid_t(pid)];
    if (!app || !bundleMatches(app,program)) return QCoreApplication::translate("Platform","The process exited or the app path changed.");
    BOOL ok = NO;
    switch (op) {
    case Operation::Hide: ok = [app hide]; break;
    case Operation::Show: [app unhide]; ok = [app activateWithOptions:NSApplicationActivateAllWindows]; break;
    case Operation::Quit: ok = [app terminate]; break;
    }
    return ok ? QString{} : QCoreApplication::translate("Platform","macOS declined the window operation.");
}
