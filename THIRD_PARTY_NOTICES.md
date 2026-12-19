# QCodexHub · 第三方声明 / Third-party notices

## 简体中文

QCodexHub 的原创代码使用随附的 [MIT 许可证](LICENSE)。本工具由社区独立开发，与 OpenAI 无隶属、赞助或背书关系。OpenAI 和 Codex 商标归各自权利人所有。请单独安装官方客户端，只管理本人获授权使用的个人和工作账号。请勿共享账号、运营号池或规避使用限制。客户端可能忽略独立目录设置，请先核对账号和工作区。

配置解析使用 [toml++ 3.4.0](https://github.com/marzer/tomlplusplus/tree/v3.4.0)，版权和 [MIT 许可全文](licenses/tomlplusplus-MIT.txt) 随包保留。

### Qt 运行库

本项目的开源发行包动态链接 Qt 6，使用 Qt Base 和 Qt SVG 提供的库及插件。Qt 版权所有者包括 The Qt Company Ltd. 和相关贡献者。适用的 Qt 库按 [GNU LGPL 第 3 版](licenses/LGPL-3.0-only.txt) 分发，另附 [GNU GPL 第 3 版](licenses/GPL-3.0-only.txt) 全文。Qt 内含的第三方组件保留各自的版权和许可。发行包内的 `licenses/qt-attributions.txt` 汇集相应源码模块的声明，部分组件可能仅用于其他平台或配置。

从同一 Release 的附件免费下载 `QT-SOURCES.txt` 所列的两个完整 Qt 源码包，版本、校验值和上游备用下载地址见该文件。发布流程使用对应版本的未修改 Qt 开源套件。源码包保留构建脚本和配置说明。GitHub 自动生成的仓库源码包仅包含管理器源码。

你可以修改、重新构建和替换兼容的 Qt 库，也可以为调试这些修改进行逆向工程。退出管理器并备份副本后，在 Windows 的 `bin`、`plugins` 或 macOS 应用包的 `Contents/Frameworks`、`Contents/PlugIns` 中替换相同架构和接口的动态库及匹配插件。macOS 修改后可能需要为自己的本地副本重新签名。请保留许可证、声明和对应源码的获取方式。

Windows 版要求相应架构的 [Microsoft Visual C++ 运行库](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)。正式发布脚本不捆绑其安装程序。OpenAI 客户端、操作系统组件及另行安装的软件适用各自的条款。

## English

Original QCodexHub code is distributed under the included [MIT license](LICENSE). This independent community project is unaffiliated with OpenAI and has no OpenAI sponsorship or endorsement. OpenAI and Codex are trademarks of their respective owners. Install the official client separately. Use only your own authorized personal and work accounts. Do not share credentials, pool accounts or evade limits. Verify the account and workspace because the client may ignore profile settings.

Configuration parsing uses [toml++ 3.4.0](https://github.com/marzer/tomlplusplus/tree/v3.4.0) under the included [MIT license](licenses/tomlplusplus-MIT.txt).

### Qt runtime

The open source packages dynamically link Qt 6 libraries and plugins from Qt Base and Qt SVG. Copyright belongs to The Qt Company Ltd. and other contributors. The applicable Qt libraries are distributed under the [GNU LGPL version 3](licenses/LGPL-3.0-only.txt), together with the full [GNU GPL version 3](licenses/GPL-3.0-only.txt). Third-party components retain their own copyrights and licenses. The packaged `licenses/qt-attributions.txt` collects notices from these modules, including some components used only on other platforms or in other configurations.

Download both complete Qt source archives listed in the package's `QT-SOURCES.txt` at no charge from the same release assets. That file includes the Qt version, checksums and upstream mirrors. Releases use unmodified, matching open source Qt kits. The archives contain the build scripts and configuration instructions. GitHub's automatic source archives contain only the manager source.

You may modify, rebuild and replace compatible Qt libraries and reverse engineer the application to debug those changes. Quit the manager and back up a copy. Replace the shared libraries and corresponding plugins with interface-compatible builds for the same architecture under `bin` and `plugins` on Windows or `Contents/Frameworks` and `Contents/PlugIns` in the macOS app. You may need to re-sign your modified local copy on macOS. Keep the notices, license texts and access to corresponding source with any redistribution.

Windows requires the matching [Microsoft Visual C++ runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist), available separately. The official client, operating system components and separately installed software carry their own terms.

## References

- [Qt licensing](https://doc.qt.io/qt-6/licensing.html)
- [Qt LGPL obligations](https://www.qt.io/development/open-source-lgpl-obligations)
- [Building Qt from source](https://doc.qt.io/qt-6/build-sources.html)
- [Qt source archive](https://download.qt.io/archive/qt/)
