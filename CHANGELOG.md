# Changelog / 更新日志

## 0.2.0

### Added / 新增

- Choose existing settings, ChatGPT sign-in, an OpenAI API key or a custom Responses gateway per profile.
  每个实例可独立选择沿用现有配置、ChatGPT 登录、OpenAI API 密钥或自定义 Responses 网关。
- Check the model list on demand. The check blocks redirects and sends no prompts.
  可手动测试模型列表接口，阻止重定向，不发送提示词。
- Store keys and per-profile environment values in Windows Credential Manager or macOS Keychain.
  API 密钥与实例环境变量值保存在 Windows 凭据管理器或 macOS 钥匙串。

### Upgrading / 升级

- Old settings load without migration. Switching providers edits the selected profile’s `config.toml`. Return to **Use existing settings** and remove added variables before downgrading.
  旧配置可直接使用。切换服务会修改对应实例的 `config.toml`。回退旧版本前，请先为各实例选择「沿用现有配置」并移除新增的环境变量。
- Treat the client, its tools and child processes as trusted. They may receive the injected values.
  客户端、工具及子进程可能获得注入的值，请仅在可信环境使用。

## 0.1.0

### Added / 新增

- Detect the existing default client as A and offer unused folders first when adding profiles.
  首次启动识别默认实例 A，添加实例时优先选择空闲目录。
- Selectively copy proxy settings, preferences and disabled MCP templates into a new profile.
  新建实例时可选择复制代理设置、基础偏好及默认禁用的 MCP 模板。

- Manage personal and work profiles independently from one window and the system tray.
  在同一窗口和系统托盘中分别管理个人与工作实例。
- Edit identifiers, names and icons while keeping each data folder stable.
  自定义实例标识、名称和图标，保留原有数据目录。
- Switch between English, Simplified Chinese and the system language at runtime.
  支持英文、简体中文和跟随系统，切换即时生效。
- Check the launch target and confirm secondary launches without inspecting internal client archives.
  启动副实例前检查客户端并提示确认，无需读取客户端内部资源包。
- Build platform ZIPs with checksums, license notices and corresponding Qt sources.
  跨平台打包，随附校验值、许可声明及对应 Qt 源码。
