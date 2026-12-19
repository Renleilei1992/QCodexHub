<p align="center"><img src="docs/images/icon.png" width="84" alt=""></p>
<h1 align="center">QCodexHub</h1>
<p align="center">在同一个桌面上管理多个 Codex 实例</p>
<p align="center">
  简体中文 · <a href="README.en.md">English</a> ·
  <a href="#构建与测试">构建</a> · <a href="CONTRIBUTING.md">参与贡献</a> ·
  <a href="LICENSE">MIT</a>
</p>

QCodexHub 是使用 Qt 6 和 C++17 开发的第三方桌面工具。你可以同时打开工作账号和个人账号，通过不同的托盘图标切换窗口，单独启动、隐藏、重启或退出一个实例。管理器使用已安装的 Codex 客户端，不修改客户端程序。

<p align="center"><img src="docs/images/overview.png" width="710" alt="QCodexHub 的实例列表，展示模拟的 A、B 进程"></p>

| 平台 | 集成方式 | 验证状态 |
| --- | --- | --- |
| Windows | Win32、WMI、系统托盘 | 已用 MSVC 2022 和 Qt 6.12 构建并实测双实例识别 |
| macOS | AppKit、菜单栏 | 已实现，待 Mac 实机验证 |

## 用途与免责声明

QCodexHub 供同一用户在本机分别管理自己有权使用的工作账号和个人账号。请从官方渠道安装客户端，在各自窗口内登录，并遵守适用的 [OpenAI 使用条款](https://openai.com/policies/terms-of-use/)、[企业服务协议](https://openai.com/policies/services-agreement/)和所在组织的规则。请勿用它共享凭据、运营号池、轮换账号规避额度或绕过访问控制。各账号的订阅和额度相互独立。

这是独立的社区项目，与 OpenAI 无隶属关系，未经其赞助或背书。OpenAI 和 Codex 商标归各自权利人所有。项目不提供官方客户端、账号或订阅。上述使用说明不改变 [MIT 许可证](LICENSE) 授予的源码权利。

软件按现状提供。客户端更新可能影响目录分离和窗口操作。所有实例共享当前系统用户的文件权限。首次使用和客户端更新后，请在登录或提交工作内容前核对窗口中的账号、工作区和数据位置。重要数据请先备份，涉及保密要求时请使用组织批准的隔离环境。

## 使用

**切换语言**　点击主窗口右上角的地球图标，选择「简体中文」「English」或「跟随系统」。切换即时生效，下次启动会保留选择。初次启动默认跟随系统语言偏好，没有匹配项时使用英文。语言偏好保存在管理器配置目录的 `ui.ini`，不会修改实例名称、账号数据或 Codex 客户端语言。

1. 安装 Codex 桌面客户端，按下方说明[构建管理器](#构建与测试)。Windows 启动 `dist/bin/QCodexHub.exe`，保留同级 DLL、`qt.conf` 和 `dist/plugins`。macOS 构建产物为 `dist/QCodexHub.app`。
2. 首次打开时，A 对应已有的默认客户端。未保存实例列表时，管理器还会识别 B 到 Z 中配置有效的已有目录。没有这些目录时只显示 A。点击「显示窗口」切换到已识别的进程，或点击「启动」后在客户端内登录。
3. 点击「配置」修改标识、显示名称、图标和托盘开关。「添加实例」优先选择第一个未占用的目录。也可明确选择已有目录重新关联。目录不完整、存在链接或配置无效时会标记为不可用。
4. 「从列表移除」会保留本地数据和正在运行的客户端。再次添加时选择原数据目录即可恢复关联。默认目录 A 始终保留。

Windows 单击托盘图标可显示或启动实例，右键打开菜单。macOS 使用菜单栏图标。启用了可用的托盘图标时，关窗会隐藏管理器。选择「退出管理器」会让 Codex 继续运行。客户端自己的托盘图标仍可能存在。

### 个人账号和工作网关同时使用

1. 个人实例 A 已经登录时，保持「配置 → 连接 → 沿用现有配置」。需要明确使用官方登录时，选择「使用 ChatGPT 登录」，保存后在官方客户端内完成登录。
2. 为工作用途添加 B，在「连接」中选择「自定义网关」。填写单位批准的基础地址、模型 ID 和 API 密钥。网关需支持 Bearer 密钥和 Responses API。使用 OpenAI 的 API 密钥时，选择「OpenAI API 密钥」，服务地址固定为 `https://api.openai.com/v1`，模型可选。
3. 在「环境变量」内按需添加本实例的 `HTTPS_PROXY`、`NO_PROXY` 或工具所需变量。保存后从管理器启动或重启 B。确认两个窗口的账号和模型，再打开工作项目。

<img src="docs/images/gateway.png" width="510" alt="自定义网关的地址、模型、遮挡的密钥和测试连接按钮">

**测试连接**　请先核对目的地址。仅在点击测试时，管理器才会携带密钥向基础地址下的 `GET /models` 请求模型列表。它使用管理器自身的网络设置，不读取待注入变量，不跟随重定向，不调用模型。有些网关关闭了列表接口，测试失败仍可保存。测试成功也仅代表列表可读。请使用 HTTPS，HTTP 仅限本机回环地址。不要在地址、模型 ID 或变量名中填入密钥。

**凭据与环境**　管理器将 API 密钥和自定义变量值保存在 Windows 凭据管理器或 macOS 钥匙串。重新编辑时留空可保留已保存的值，更换地址需重新输入密钥。管理器仅在启动对应实例时向进程环境注入值，不修改系统环境或把这些值写入 `.env`。子进程和工具可能继承它们，请使用可信客户端和项目。系统凭据库不可用时不会回退到明文存储。

每个实例最多 32 个变量，单个值最多 2500 个 UTF-8 字节。程序会清除继承环境中由各实例管理的同名变量，再应用副实例的代理配置，最后应用本实例显式设置的值。路径、启动控制和托管认证变量受保护。「沿用现有配置」允许为已有服务显式提供 `OPENAI_API_KEY` 或 `CODEX_GATEWAY_API_KEY`，也可使用该服务配置的其他非保留变量名。

**升级和恢复**　v0.1.0 配置默认保持原样。管理器可识别现有自定义服务，供你检查可用的地址和模型，不导入已有密钥。明确切换服务后，管理器会在该实例的 `config.toml` 中标记托管部分，注释保存被替换的原始行。A 使用真实的默认配置，其他使用同一目录的工具也会受到影响。请先备份并结束进行中的任务。

切回「沿用现有配置」会恢复原服务并删除管理器保存的服务密钥。移除实例还会清理其托管变量。若托管内容被外部修改或与登录约束冲突，请检查配置并恢复被改动的部分。切换登录方式可能需要在客户端重新登录。降级前请为所有实例恢复原服务、移除托管变量并保存，使管理器回到 v1 文件格式。

### 新实例从默认实例复制什么

只有选择**新目录**才会显示以下选项。来源始终是默认目录 `~/.codex`，即使你改过 A 的显示标识。点击「添加」后一次性写入，后续互不同步。已有目录重新关联时不写入这些内容。

| 选项 | 默认 | 复制范围 |
| --- | --- | --- |
| 网络代理 | 检测到时勾选 | 从 `.env` 提取简单的 `HTTP_PROXY`、`HTTPS_PROXY`、`ALL_PROXY` 和 `NO_PROXY`。跳过重复项、带账号密码或查询参数的代理和变量展开。 |
| 基础偏好 | 关闭 | 从 `config.toml` 提取可识别的模型名、推理强度、回答详略和个性。不同账号可能支持不同模型。 |
| MCP 模板 | 关闭 | 只保留可定位的本机可执行命令或简单的 HTTPS 服务地址。仅限部分 npx / uvx 单包参数。所有模板都写入 `enabled = false`。 |

管理器启动副实例时会将其 `.env` 中符合上述规则的代理应用到子进程。取消复制不会清除系统环境中已有的代理。若本机代理仅供工作网络使用，请先确认个人账号也可以使用它。

MCP 选项显示可导入数和检测总数。管理器检查本地命令是否可用，不会运行命令、安装软件或测试服务连接。启用前请检查目标实例的 `config.toml`，补回所需参数、授权和环境变量。未发现的程序需要单独安装。插件和技能可能包含可执行代码、账号绑定或本机路径，请在目标实例中按需重新安装。

复制过程排除登录文件、API 密钥字段、MCP 内联环境变量和请求头、项目授权、沙箱及审批策略、聊天、缓存和依赖目录。请勿在仓库中上传真实的 `.env` 或实例配置。

### 修改标识和名称

<img src="docs/images/profile.png" width="510" alt="把 B 的标识改成 W1，名称设为工作账号，仍使用原来的 B 目录">

- **实例标识**使用 1–4 位英文字母或数字，自动转为大写且不能重复。默认图标随标识更新。
- **显示名称**最多 40 个字符，支持中文。默认名称会跟随标识更新，手动命名后可独立修改。
- **自定义图标**支持 PNG、ICO、JPEG，按原路径引用，文件失效时回退到默认图标。图标只在管理器及其托盘中生效。

例如，把 B 改成 `W1` 并命名为「工作账号」后，数据仍在 `~/.codex-profile-b`。改名不需要重启客户端。

## 数据位置

| 目录代号 | Codex 数据 | 桌面端数据 |
| --- | --- | --- |
| A | `~/.codex` | 客户端默认目录 |
| B | `~/.codex-profile-b/home` | `~/.codex-profile-b/desktop` |
| C 到 Z | 按字母使用相同规则 | 按字母使用相同规则 |

管理器在 Qt 的 `AppConfigLocation` 中保存 `profiles.json`，可从「管理器配置目录」打开。启用连接管理或变量时，文件格式升级到 v2，除基本信息外还会记录登录方式、网关地址、模型、变量名和凭据引用。请勿公开此文件。

旧版设置可直接使用。`id` 是固定的目录代号，`identifier` 是可编辑的实例标识，缺省时沿用目录代号。`--status` 同时返回两者。

副实例通过进程级的 `CODEX_HOME`、`CODEX_SQLITE_HOME`、`CODEX_ELECTRON_USER_DATA_PATH` 和 `--user-data-dir` 指定独立目录。在 Windows 上还会分别指定 `APPDATA` 和 `LOCALAPPDATA`。客户端可能忽略这些设置。

首次启动副实例或传入托管凭据时，请核对提示中的客户端路径。管理器只检查启动文件和 macOS 应用声明的可执行文件，不解析客户端内部资源包。确认仅在内存中保留，启动文件的路径、大小或修改时间有变化时需要再次确认。检查无法验证发布者身份或实际的数据隔离效果。若不同窗口意外进入同一账号，请停止使用副实例，检查客户端版本和数据目录。

添加全新的副实例时，管理器创建独立目录及 `home/config.toml`。旧版已保存但未初始化的实例会在首次启动时创建。文件开头包含以下两项。

```toml
cli_auth_credentials_store = "file"
mcp_oauth_credentials_store = "file"
```

已有副实例目录需要保留可读的配置文件。上述两项控制官方客户端自身的凭据存储，与管理器的系统凭据库分开。检查不通过时，请核对选项是否位于首个表头和多行字符串之前，是否指定了额外的 `sqlite_home`，以及目录是否为链接或 Windows 联接点。

**隔离范围**  各实例仍使用同一操作系统用户的文件权限，能访问相同项目和其他可读目录。文件形式的凭据也受这些权限约束。请勿把实例数据目录提交到仓库。管理器无法隔离系统剪贴板、浏览器、云端同步或外部服务。

## 进程识别与故障排查

- Windows 自动定位当前用户安装的 OpenAI.Codex 包。macOS 查找 `/Applications/Codex.app` 和 `~/Applications/Codex.app`。自定义安装可在启动管理器前设置 `QCODEXHUB_APP`，指向桌面端的 `ChatGPT.exe`、`Codex.exe` 或 `Codex.app`。
- 管理器按安装路径和启动参数匹配主进程。A 对应没有 `--user-data-dir` 的默认进程，B 到 Z 按完整目录匹配。其他启动器只修改环境变量时，管理器可能无法正确区分实例。
- 若状态不确定、匹配到多个主进程，或操作前复查发现进程已变化，管理器会暂停或取消操作。Windows 通过 WMI 查询同一登录会话的进程，macOS 通过 NSWorkspace 和进程参数查询。
- 退出和重启需要确认，可能中断进行中的任务。Windows 确认目标窗口获得焦点后请求 Ctrl+Q，macOS 请求应用正常退出。重启会等待旧进程退出，超时后取消，不会强杀进程。若客户端拒绝退出，请在相应窗口手动退出。
- `QCodexHub --status [新文件路径]` 可只读检查状态。未提供路径时输出 JSON 到标准输出。Windows 图形程序建议指定未被占用的新文件名。正数表示进程号，0 表示未运行，-1 表示未确认。`error` 为查询或设置错误，`profileCheck` 为客户端启动文件检查结果。

## 构建与测试

需要 CMake 3.22+、Qt 6.5+（Widgets、Network、Concurrent、LinguistTools、Test）和支持 C++17 的编译器。可用 Qt Creator 打开 `CMakeLists.txt`，也可在配置好相应 Qt 工具链的终端中构建。译文随程序一起打包。

### Windows

在 VS 2022 x64 开发者 PowerShell 中运行。先将 CMake 和所选 Qt 套件的 `bin` 目录加入 PATH。

```powershell
qt-cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

### macOS

使用 Xcode 命令行工具，将 Qt 的 `bin` 目录加入 PATH 后运行。

```sh
qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix dist
```

核心测试使用临时目录。界面测试使用模拟进程和离屏 Qt 平台，覆盖实例配置、图标、进程变更、取消退出和重启流程。它们不会控制本机正在运行的 Codex。

## 打包

在 Windows 的 Git Bash 或 macOS 的 Bash 中运行 `bash scripts/package.sh`。需要 CMake、Python 3.9+、curl、编译器和官方 Qt 动态库套件。将 Qt 的 `bin` 加入 PATH，或用 `QT_ROOT_DIR` 指定套件根目录。macOS 还使用系统自带的 zip 和 lipo。

脚本会编译、运行测试、安装到新临时目录，再生成 `artifacts/QCodexHub-v版本-平台-架构/`。分发时请一起上传其中的 ZIP、两个 Qt 源码包及 `SHA256SUMS.txt`。开发用 `dist` 不参与打包。当前支持打包 Qt 6.8.3 和 6.12.0。首次运行需从 Qt 官方站点下载对应源码，也可预先放入 `build/qt-sources/`，脚本会校验摘要。自编译或打过补丁的 Qt 需要自行准备匹配的源码和构建资料。

## 参与项目

欢迎通过 Issue 或 Pull Request 反馈改进。请先阅读[贡献指南](CONTRIBUTING.md)。涉及凭据、数据混用或误操作其他实例的问题，请参阅[安全报告指南](SECURITY.md)。

QCodexHub 使用 [MIT 许可证](LICENSE)。发行包动态链接 Qt 6，随附 LGPLv3、GPLv3 全文及第三方声明。对应的 Qt Base 和 Qt SVG 源码可在同一 Release 的附件中获取。详见[第三方许可与源码获取说明](THIRD_PARTY_NOTICES.md)。Windows 若缺少运行库，请另行安装 [Microsoft Visual C++ 运行库](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)。
