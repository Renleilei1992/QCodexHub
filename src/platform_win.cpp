#include "profiles.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <windows.h>
#include <appmodel.h>
#include <shellapi.h>
#include <wbemidl.h>
#include <vector>
#include <memory>

namespace {
template<class T> struct Release { void operator()(T *v) const { v->Release(); } };
template<class T> using Com = std::unique_ptr<T,Release<T>>;
struct ComInit {
    HRESULT result = CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    ~ComInit() { if (SUCCEEDED(result)) CoUninitialize(); }
};
struct Bstr {
    BSTR value;
    explicit Bstr(const wchar_t *s) : value(SysAllocString(s)) {}
    ~Bstr() { SysFreeString(value); }
};

QString field(IWbemClassObject *obj, const wchar_t *key) {
    VARIANT v;
    VariantInit(&v);
    QString text;
    if (SUCCEEDED(obj->Get(key,0,&v,nullptr,nullptr))) {
        if (v.vt == VT_BSTR) text = QString::fromWCharArray(v.bstrVal);
        if (v.vt == VT_I4) text = QString::number(v.lVal);
    }
    VariantClear(&v);
    return text;
}

bool samePath(const QString &a, const QString &b) {
    return QDir::fromNativeSeparators(a).compare(QDir::fromNativeSeparators(b),Qt::CaseInsensitive) == 0;
}

struct Search {
    DWORD pid;
    HWND best = nullptr;
    qint64 score = 0;
};
BOOL CALLBACK findWindow(HWND w, LPARAM param) {
    auto &search = *reinterpret_cast<Search *>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(w,&pid);
    if (pid != search.pid || GetWindow(w,GW_OWNER) || (GetWindowLongPtrW(w,GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) return TRUE;
    wchar_t className[128]{};
    GetClassNameW(w,className,128);
    if (!QString::fromWCharArray(className).startsWith("Chrome_WidgetWin_")) return TRUE;
    RECT area{};
    if (!GetWindowRect(w,&area) || area.right-area.left < 120 || area.bottom-area.top < 80) return TRUE;
    qint64 score = qint64(area.right-area.left) * (area.bottom-area.top);
    if (IsWindowVisible(w)) score += (1LL << 40);
    if (GetForegroundWindow() == w) score += (1LL << 42);
    if (score > search.score) { search.score = score; search.best = w; }
    return TRUE;
}
}

QString Platform::executable() {
    const auto custom = qEnvironmentVariable("QCODEXHUB_APP");
    if (!custom.isEmpty()) return QFileInfo(custom).absoluteFilePath();
    const wchar_t family[] = L"OpenAI.Codex_2p2nqsd0c76g0";
    UINT32 count = 0, length = 0;
    if (GetPackagesByPackageFamily(family,&count,nullptr,&length,nullptr) != ERROR_INSUFFICIENT_BUFFER) return {};
    std::vector<wchar_t *> names(count);
    std::vector<wchar_t> chars(length);
    if (GetPackagesByPackageFamily(family,&count,names.data(),&length,chars.data()) != ERROR_SUCCESS) return {};
    for (UINT32 i=0; i<count; ++i) {
        UINT32 n=0;
        if (GetPackagePathByFullName(names[i],&n,nullptr) != ERROR_INSUFFICIENT_BUFFER) continue;
        std::vector<wchar_t> dir(n);
        if (GetPackagePathByFullName(names[i],&n,dir.data()) != ERROR_SUCCESS) continue;
        for (const QString &name : {"ChatGPT.exe","Codex.exe"}) {
            const auto path = QDir::fromNativeSeparators(QString::fromWCharArray(dir.data())) + "/app/" + name;
            if (QFileInfo(path).isFile()) return path;
        }
    }
    return {};
}

Snapshot Platform::scan(const QString &program) {
    const auto name = QFileInfo(program).fileName();
    if (!QFileInfo(program).isFile() || !name.contains(QRegularExpression("^(ChatGPT|Codex)\\.exe$",QRegularExpression::CaseInsensitiveOption)))
        return {{}, QCoreApplication::translate("Platform","Codex was not found. Check the installation path or QCODEXHUB_APP.")};
    const Snapshot fail{{}, QCoreApplication::translate("Platform","Could not query Codex processes in this Windows session.")};
    ComInit init;
    if (FAILED(init.result) && init.result != RPC_E_CHANGED_MODE) return fail;
    IWbemLocator *locator = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,reinterpret_cast<void **>(&locator)))) return fail;
    Com<IWbemLocator> loc(locator);
    IWbemServices *service = nullptr;
    Bstr ns(L"ROOT\\CIMV2");
    if (FAILED(loc->ConnectServer(ns.value,nullptr,nullptr,nullptr,0,nullptr,nullptr,&service))) return fail;
    Com<IWbemServices> wmi(service);
    if (FAILED(CoSetProxyBlanket(service,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,
                                 RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE))) return fail;
    DWORD session=0;
    if (!ProcessIdToSessionId(GetCurrentProcessId(),&session)) return fail;
    const auto query = QString("SELECT ProcessId,CommandLine,ExecutablePath FROM Win32_Process WHERE Name='%1' AND SessionId=%2")
                       .arg(name).arg(session).toStdWString();
    Bstr lang(L"WQL"), text(query.c_str());
    IEnumWbemClassObject *rows=nullptr;
    if (FAILED(wmi->ExecQuery(lang.value,text.value,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows))) return fail;
    Com<IEnumWbemClassObject> iter(rows);
    Snapshot result;
    while (true) {
        IWbemClassObject *row=nullptr;
        ULONG read=0;
        const auto hr=iter->Next(3000,1,&row,&read);
        if (FAILED(hr) || hr==WBEM_S_TIMEDOUT) return fail;
        if (!read) break;
        Com<IWbemClassObject> holder(row);
        auto path=field(row,L"ExecutablePath");
        if (path.isEmpty()) return fail;
        if (!samePath(path,program)) continue;
        const auto cmd=field(row,L"CommandLine");
        if (cmd.isEmpty()) return fail;
        int argc=0;
        auto argv=CommandLineToArgvW(reinterpret_cast<LPCWSTR>(cmd.utf16()),&argc);
        if (!argv) return fail;
        QStringList args;
        for (int i=1;i<argc;++i) args << QString::fromWCharArray(argv[i]);
        LocalFree(argv);
        if (!args.join(' ').contains("--type="))
            result.instances.append(Instance{field(row,L"ProcessId").toLongLong(),args});
    }
    return result;
}

QString Platform::launch(const Launch &spec) {
    QProcess proc;
    proc.setProgram(spec.program);
    proc.setWorkingDirectory(QFileInfo(spec.program).absolutePath());
    proc.setArguments(spec.args);
    proc.setProcessEnvironment(spec.env);
    if (!proc.startDetached()) return proc.errorString();
    return {};
}

QString Platform::control(const QString &program, qint64 pid, Operation op) {
    const DWORD id=DWORD(pid);
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,id);
    if (!process) return QCoreApplication::translate("Platform","The process exited or is inaccessible.");
    std::unique_ptr<void,decltype(&CloseHandle)> holder(process,CloseHandle);
    wchar_t path[32768];
    DWORD length=32768;
    if (!QueryFullProcessImageNameW(process,0,path,&length) || !samePath(QString::fromWCharArray(path,length),program))
        return QCoreApplication::translate("Platform","Process identity changed. Action canceled.");
    Search search{id};
    EnumWindows(findWindow,reinterpret_cast<LPARAM>(&search));
    HWND w=search.best;
    if (!w) return QCoreApplication::translate("Platform","No main window found. Open the client using its original shortcut.");
    if (op==Operation::Hide) {
        ShowWindowAsync(w,SW_HIDE);
        return {};
    }
    ShowWindowAsync(w, IsIconic(w) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(w);
    if (op==Operation::Show) return {};
    // The client hides on WM_CLOSE. Never kill a process or send keys without focus.
    DWORD foregroundPid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&foregroundPid);
    if (foregroundPid!=id || GetForegroundWindow()!=w || !IsWindowEnabled(w) ||
        WaitForSingleObject(process,0)!=WAIT_TIMEOUT)
        return QCoreApplication::translate("Platform","Could not confirm window focus. Press Ctrl+Q in the target window to quit.");
    for (int vk : {VK_CONTROL,VK_MENU,VK_SHIFT,VK_LWIN,VK_RWIN,int('Q')})
        if (GetAsyncKeyState(vk)&0x8000) return QCoreApplication::translate("Platform","Release the keys and try again, or press Ctrl+Q in the target window.");
    INPUT keys[4]{};
    for (int i=0;i<4;++i) {
        keys[i].type=INPUT_KEYBOARD;
        keys[i].ki.wVk=(i==0 || i==3) ? VK_CONTROL : 'Q';
        if (i>=2) keys[i].ki.dwFlags=KEYEVENTF_KEYUP;
    }
    if (GetForegroundWindow()!=w || SendInput(4,keys,sizeof(INPUT))!=4)
        return QCoreApplication::translate("Platform","Could not request an exit. Press Ctrl+Q in the target window.");
    return {};
}
