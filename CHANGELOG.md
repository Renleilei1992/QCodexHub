# Changelog / 更新日志

## Unreleased / 尚未发布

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
