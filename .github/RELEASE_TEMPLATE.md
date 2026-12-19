## QCodexHub @TAG@

### Downloads / 下载

- Windows — Extract the entire Windows ZIP and open `bin/QCodexHub.exe`. Install the [Visual C++ runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) if needed.
- macOS — Extract the macOS ZIP and open `QCodexHub.app`. This build has no Developer ID signature or notarization. Native workflow testing on a Mac is pending.
- Windows 请完整解压后打开 `bin/QCodexHub.exe`。macOS 请打开对应架构包内的应用，暂未进行开发者签名、公证或 Mac 实机验证。

### Before use / 使用前

Install the official client separately. Verify each window's account and workspace. Use only your own authorized accounts. QCodexHub is an independent project, unaffiliated with OpenAI.

请另行安装官方客户端，核对各窗口内的账号和工作区。仅用于本人获授权的账号。项目与 OpenAI 无隶属关系。

Existing profiles keep their login settings. For a work gateway, use a separate profile and verify its URL before entering a key. **Test connection** sends a bearer key to the model list endpoint. Restart the profile from QCodexHub after saving.

升级会保留各实例的登录设置。建议为工作网关单独添加实例，核对地址后再输入密钥。「测试连接」会向模型列表接口发送密钥。保存后请从 QCodexHub 重启对应实例。

### Integrity and source / 校验与源码

Check `SHA256SUMS.txt` before installing. The two `.tar.xz` assets provide the matching Qt Base and Qt SVG sources. See `THIRD_PARTY_NOTICES.md` in the ZIP.

请使用 `SHA256SUMS.txt` 核对下载文件。两个 `.tar.xz` 附件分别提供对应的 Qt Base 和 Qt SVG 源码。许可说明见压缩包中的 `THIRD_PARTY_NOTICES.md`。
