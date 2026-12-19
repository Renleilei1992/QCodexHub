<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="en">
<context>
    <name>Connection</name>
    <message>
        <source>Could not access the system credential store. Check permissions or re-enter the affected values.</source>
        <translation>无法访问系统凭据库。请检查权限或重新输入相关值。</translation>
    </message>
    <message>
        <source>Use an HTTPS base URL without credentials, query or fragment. HTTP is allowed only on localhost.</source>
        <translation>请输入不含凭据、查询参数和片段的 HTTPS 基础地址。仅本机回环地址可用 HTTP。</translation>
    </message>
    <message>
        <source>Enter a valid model ID. A gateway requires a model.</source>
        <translation>请输入有效的模型 ID。使用网关时必须指定模型。</translation>
    </message>
    <message>
        <source>Enter an API key for this provider.</source>
        <translation>请输入该服务的 API 密钥。</translation>
    </message>
    <message>
        <source>Use up to 32 unique variable names. System paths, launch controls and managed authentication variables are reserved.</source>
        <translation>最多可设置 32 个名称互不重复的变量。系统路径、启动控制和托管认证变量为保留项。</translation>
    </message>
    <message>
        <source>Check config.toml. The file is invalid, linked, changed externally or conflicts with the selected login method. No automatic overwrite.</source>
        <translation>请检查 config.toml。文件格式有误、是链接、被外部修改或与登录方式冲突，程序不会自动覆盖。</translation>
    </message>
    <message>
        <source>Settings could not be saved. Review config.toml before restarting.</source>
        <translation>设置保存失败。请在重启前检查 config.toml。</translation>
    </message>
    <message>
        <source>Settings saved. An old credential could not be removed. Check the system credential store.</source>
        <translation>设置已保存，但有旧凭据未能删除。请检查系统凭据库。</translation>
    </message>
</context>
<context>
    <name>ConnectionEditor</name>
    <message>
        <source>Connection</source>
        <translation>连接</translation>
    </message>
    <message>
        <source>Use existing settings</source>
        <translation>沿用现有配置</translation>
    </message>
    <message>
        <source>Sign in with ChatGPT</source>
        <translation>使用 ChatGPT 登录</translation>
    </message>
    <message>
        <source>OpenAI API key</source>
        <translation>OpenAI API 密钥</translation>
    </message>
    <message>
        <source>Custom gateway</source>
        <translation>自定义网关</translation>
    </message>
    <message>
        <source>Login method</source>
        <translation>登录方式</translation>
    </message>
    <message>
        <source>Base URL</source>
        <translation>基础地址</translation>
    </message>
    <message>
        <source>Model</source>
        <translation>模型</translation>
    </message>
    <message>
        <source>API key</source>
        <translation>API 密钥</translation>
    </message>
    <message>
        <source>Test connection</source>
        <translation>测试连接</translation>
    </message>
    <message>
        <source>Changes to the provider update this profile&apos;s config.toml. Restart the client to apply them.</source>
        <translation>更换服务会更新该实例的 config.toml。请重启客户端使更改生效。</translation>
    </message>
    <message>
        <source>Environment</source>
        <translation>环境变量</translation>
    </message>
    <message>
        <source>Values are stored in the system credential store. Only this profile receives them at launch. Child processes may inherit them.</source>
        <translation>变量值保存在系统凭据库，仅在启动本实例时注入。子进程可能继承这些值。</translation>
    </message>
    <message>
        <source>Add variable</source>
        <translation>添加变量</translation>
    </message>
    <message>
        <source>Variable name</source>
        <translation>变量名</translation>
    </message>
    <message>
        <source>Value</source>
        <translation>变量值</translation>
    </message>
    <message>
        <source>Saved · blank keeps it</source>
        <translation>已保存，留空可保留</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <source>Enter a valid API key. Changing the endpoint requires a new key.</source>
        <translation>请输入有效的 API 密钥。更换地址后需重新输入密钥。</translation>
    </message>
    <message>
        <source>Each environment variable needs a unique name.</source>
        <translation>环境变量名不能重复。</translation>
    </message>
    <message>
        <source>Enter a value of up to 2500 UTF-8 bytes for each new variable.</source>
        <translation>请为每个新变量输入值，每个值最多 2500 个 UTF-8 字节。</translation>
    </message>
    <message>
        <source>Model ID from your gateway</source>
        <translation>网关提供的模型 ID</translation>
    </message>
    <message>
        <source>Optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <source>Enter a key</source>
        <translation>请输入密钥</translation>
    </message>
    <message>
        <source>Restore the previous provider and remove the key saved by QCodexHub.</source>
        <translation>恢复原有服务配置并删除 QCodexHub 保存的 API 密钥。</translation>
    </message>
    <message>
        <source>A custom provider was detected. Keep its current configuration or select Custom gateway to review it.</source>
        <translation>检测到现有的自定义服务。可保留原配置，或选择“自定义网关”查看地址和模型。</translation>
    </message>
    <message>
        <source>Keep the client&apos;s current provider and sign-in settings.</source>
        <translation>保留客户端当前的服务和登录设置。</translation>
    </message>
    <message>
        <source>Sign in inside the official client. Changing the login method may require signing in again.</source>
        <translation>请在官方客户端内登录。切换登录方式后可能需要重新登录。</translation>
    </message>
    <message>
        <source>The key is stored in the system credential store. Test connection sends it to the selected endpoint to request the model list. No prompts are sent.</source>
        <translation>密钥保存在系统凭据库。“测试连接”会将密钥发送到所选地址以获取模型列表，不发送提示词。</translation>
    </message>
    <message>
        <source>Key unavailable. Re-enter it to test.</source>
        <translation>无法读取密钥。请重新输入后测试。</translation>
    </message>
    <message>
        <source>Checking the model list…</source>
        <translation>正在获取模型列表…</translation>
    </message>
    <message>
        <source>Redirect blocked. Check the base URL.</source>
        <translation>已阻止重定向。请检查基础地址。</translation>
    </message>
    <message>
        <source>Model list unavailable (HTTP %1). Check the key and endpoint.</source>
        <translation>无法获取模型列表（HTTP %1）。请检查密钥和地址。</translation>
    </message>
    <message>
        <source>Connection failed. Check the network, TLS certificate and endpoint.</source>
        <translation>连接失败。请检查网络、TLS 证书和地址。</translation>
    </message>
    <message>
        <source>The endpoint did not return a model list.</source>
        <translation>服务未返回有效的模型列表。</translation>
    </message>
    <message>
        <source>Connected. The selected model was not listed.</source>
        <translation>连接成功，但未找到指定模型。</translation>
    </message>
    <message>
        <source>Model list received. Inference was not tested.</source>
        <translation>已获取模型列表，尚未测试推理。</translation>
    </message>
</context>
<context>
    <name>Hub</name>
    <message>
        <source>Checking profiles…</source>
        <translation>正在查找实例…</translation>
    </message>
    <message>
        <source>Could not save the language preference.</source>
        <translation>无法保存语言偏好。</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <source>System default</source>
        <translation>跟随系统</translation>
    </message>
    <message>
        <source>＋  Add profile</source>
        <translation>＋  添加实例</translation>
    </message>
    <message>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <source>Settings folder</source>
        <translation>管理器配置目录</translation>
    </message>
    <message>
        <source>Quit manager</source>
        <translation>退出管理器</translation>
    </message>
    <message>
        <source>Leave all Codex clients running</source>
        <translation>保持所有 Codex 实例运行</translation>
    </message>
    <message>
        <source>%1  ·  Default</source>
        <translation>%1  ·  默认</translation>
    </message>
    <message>
        <source>Launch or show %1</source>
        <translation>%1 启动或显示</translation>
    </message>
    <message>
        <source>Edit</source>
        <translation>配置</translation>
    </message>
    <message>
        <source>Edit %1</source>
        <translation>%1 配置</translation>
    </message>
    <message>
        <source>More actions for %1</source>
        <translation>%1 更多操作</translation>
    </message>
    <message>
        <source>Could not confirm the status of %1. Check the client.</source>
        <translation>%1 的状态变化未确认，请检查客户端。</translation>
    </message>
    <message>
        <source>Waiting for exit…</source>
        <translation>等待退出…</translation>
    </message>
    <message>
        <source>Starting…</source>
        <translation>启动中…</translation>
    </message>
    <message>
        <source>Checking process…</source>
        <translation>正在核对进程…</translation>
    </message>
    <message>
        <source>Multiple matches</source>
        <translation>匹配到多个进程</translation>
    </message>
    <message>
        <source>Unknown</source>
        <translation>未确认</translation>
    </message>
    <message>
        <source>Running  ·  PID %1</source>
        <translation>运行中  ·  PID %1</translation>
    </message>
    <message>
        <source>Not running</source>
        <translation>未运行</translation>
    </message>
    <message>
        <source>Check the client path before sharing any saved keys or environment variables. Verify the account and workspace in each window. The client may ignore separate data folders.

Continue with this client for this session?
%1</source>
        <translation>请先核对客户端路径，再传入保存的密钥或环境变量。客户端可能忽略独立数据目录，请在每个窗口中确认账号和工作区。

本次会话继续使用此客户端吗？
%1</translation>
    </message>
    <message>
        <source>
The manager will restore the previous provider and delete its stored credentials for this profile.</source>
        <translation>
管理器将恢复原有服务配置，并删除它为该实例保存的凭据。</translation>
    </message>
    <message>
        <source>The data folder changed. Reopen Add profile and check your selection.</source>
        <translation>数据目录已变更。请重新打开「添加实例」并核对所选目录。</translation>
    </message>
    <message>
        <source>Show window</source>
        <translation>显示窗口</translation>
    </message>
    <message>
        <source>Launch</source>
        <translation>启动</translation>
    </message>
    <message>
        <source>%1 of %2 running</source>
        <translation>%2 个实例   /   %1 个运行中</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Could not verify the process for %1. Refresh and try again.</source>
        <translation>%1 的进程未确认，请刷新后重试。</translation>
    </message>
    <message>
        <source>Restart profile</source>
        <translation>重启实例</translation>
    </message>
    <message>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
    <message>
        <source>The desktop app changed. Check the installation and try again.</source>
        <translation>桌面客户端已变更。请检查安装位置后重试。</translation>
    </message>
    <message>
        <source>Quit profile</source>
        <translation>退出实例</translation>
    </message>
    <message>
        <source>Restart %1 (profile %2, PID %3)?
This may interrupt active tasks.</source>
        <translation>确定要重启 %1（实例 %2，PID %3）吗？
正在执行的任务可能会中断。</translation>
    </message>
    <message>
        <source>Quit %1 (profile %2, PID %3)?
This may interrupt active tasks.</source>
        <translation>确定要退出 %1（实例 %2，PID %3）吗？
正在执行的任务可能会中断。</translation>
    </message>
    <message>
        <source>Action canceled. The process for %1 changed or could not be verified.</source>
        <translation>%1 的进程状态已变化或无法确认，已取消操作。</translation>
    </message>
    <message>
        <source>Could not restart %1. %2</source>
        <translation>%1 无法重启 · %2</translation>
    </message>
    <message>
        <source>Could not launch %1. %2</source>
        <translation>%1 启动失败 · %2</translation>
    </message>
    <message>
        <source>Launch profile</source>
        <translation>启动实例</translation>
    </message>
    <message>
        <source>Hide window</source>
        <translation>隐藏窗口</translation>
    </message>
    <message>
        <source>Restart profile…</source>
        <translation>重启实例…</translation>
    </message>
    <message>
        <source>Quit profile…</source>
        <translation>退出实例…</translation>
    </message>
    <message>
        <source>Could not open %1</source>
        <translation>无法打开 %1</translation>
    </message>
    <message>
        <source>Open data folder</source>
        <translation>打开数据目录</translation>
    </message>
    <message>
        <source>Open configuration file</source>
        <translation>打开配置文件</translation>
    </message>
    <message>
        <source>Edit profile…</source>
        <translation>配置实例…</translation>
    </message>
    <message>
        <source>Open manager</source>
        <translation>打开管理器</translation>
    </message>
    <message>
        <source>Remove from list…</source>
        <translation>从列表移除…</translation>
    </message>
    <message>
        <source>Remove profile</source>
        <translation>移除实例</translation>
    </message>
    <message>
        <source>Remove %1 (profile %2) from the list?
Your data and running client will be kept. Select folder %3 when adding the profile again.</source>
        <translation>从列表中移除 %1（实例 %2）？
保留所有数据和运行中的客户端。重新添加时选择目录 %3 即可恢复关联。</translation>
    </message>
    <message>
        <source>Could not save manager settings. %1</source>
        <translation>无法保存管理器设置 · %1</translation>
    </message>
    <message>
        <source>All 26 profile folders are in use.</source>
        <translation>已使用全部 26 个实例目录。</translation>
    </message>
</context>
<context>
    <name>Platform</name>
    <message>
        <source>Codex was not found. Check the installation path or QCODEXHUB_APP.</source>
        <translation>未找到 Codex，请检查安装路径或 QCODEXHUB_APP</translation>
    </message>
    <message>
        <source>Could not query Codex processes in this Windows session.</source>
        <translation>无法查询当前会话的 Codex 进程</translation>
    </message>
    <message>
        <source>The process exited or is inaccessible.</source>
        <translation>进程已结束或不可访问</translation>
    </message>
    <message>
        <source>Process identity changed. Action canceled.</source>
        <translation>进程身份已变化，已取消操作</translation>
    </message>
    <message>
        <source>No main window found. Open the client using its original shortcut.</source>
        <translation>没有找到可操作的主窗口，请通过原快捷方式唤起</translation>
    </message>
    <message>
        <source>Could not confirm window focus. Press Ctrl+Q in the target window to quit.</source>
        <translation>窗口焦点未确认。请在目标窗口中按 Ctrl+Q 退出</translation>
    </message>
    <message>
        <source>Release the keys and try again, or press Ctrl+Q in the target window.</source>
        <translation>请松开键盘后重试，或在目标窗口按 Ctrl+Q</translation>
    </message>
    <message>
        <source>Could not request an exit. Press Ctrl+Q in the target window.</source>
        <translation>无法请求退出，请在目标窗口按 Ctrl+Q</translation>
    </message>
    <message>
        <source>Codex.app was not found. Set QCODEXHUB_APP to the app path.</source>
        <translation>未找到 Codex.app，请使用 QCODEXHUB_APP 指定应用路径</translation>
    </message>
    <message>
        <source>Could not verify launch arguments for the running client.</source>
        <translation>无法确认正在运行的实例参数</translation>
    </message>
    <message>
        <source>The process exited or the app path changed.</source>
        <translation>进程已退出或应用路径已变化</translation>
    </message>
    <message>
        <source>macOS declined the window operation.</source>
        <translation>系统未接受窗口操作请求</translation>
    </message>
</context>
<context>
    <name>ProfileDialog</name>
    <message>
        <source>Add profile</source>
        <translation>添加实例</translation>
    </message>
    <message>
        <source>Edit profile</source>
        <translation>配置实例</translation>
    </message>
    <message>
        <source>Existing</source>
        <translation>已有</translation>
    </message>
    <message>
        <source>New</source>
        <translation>新建</translation>
    </message>
    <message>
        <source>Profile</source>
        <translation>基本信息</translation>
    </message>
    <message>
        <source>Unavailable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <source>Data folder</source>
        <translation>数据目录</translation>
    </message>
    <message>
        <source>1–4 letters or digits</source>
        <translation>1–4 位英文字母或数字</translation>
    </message>
    <message>
        <source>Identifier</source>
        <translation>实例标识</translation>
    </message>
    <message>
        <source>Up to 40 characters</source>
        <translation>最多 40 个字符</translation>
    </message>
    <message>
        <source>Display name</source>
        <translation>显示名称</translation>
    </message>
    <message>
        <source>Choose icon…</source>
        <translation>选择图标…</translation>
    </message>
    <message>
        <source>Reset icon</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <source>Icon</source>
        <translation>图标</translation>
    </message>
    <message>
        <source>Show a separate tray icon</source>
        <translation>显示独立托盘图标</translation>
    </message>
    <message>
        <source>Copy from the default profile</source>
        <translation>从默认实例复制</translation>
    </message>
    <message>
        <source>Network proxies from .env (%1)</source>
        <translation>网络代理（.env 中的 %1 项）</translation>
    </message>
    <message>
        <source>Model, reasoning, verbosity and personality</source>
        <translation>模型、推理强度、回答详略和个性偏好</translation>
    </message>
    <message>
        <source>Disabled MCP templates (%1 of %2)</source>
        <translation>MCP 模板（可导入 %1 / %2，默认禁用）</translation>
    </message>
    <message>
        <source>Sign in separately. Review MCP commands and add missing arguments and credentials before enabling. No dependencies are installed.</source>
        <translation>请单独登录。启用 MCP 前请核对命令，补齐参数和凭据。不会自动安装依赖。</translation>
    </message>
    <message>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Choose a profile icon</source>
        <translation>选择实例图标</translation>
    </message>
    <message>
        <source>Images (*.png *.ico *.jpg *.jpeg)</source>
        <translation>图标或图片 (*.png *.ico *.jpg *.jpeg)</translation>
    </message>
    <message>
        <source>Invalid icon</source>
        <translation>图标不可用</translation>
    </message>
    <message>
        <source>Choose a readable image file.</source>
        <translation>请选择可读取的图片文件。</translation>
    </message>
    <message>
        <source>This folder is incomplete, linked or has invalid settings. Choose another folder.</source>
        <translation>目录不完整、使用了链接或配置无效。请选择其他目录。</translation>
    </message>
    <message>
        <source>Enter a display name.</source>
        <translation>请输入显示名称</translation>
    </message>
    <message>
        <source>Use existing settings to keep this folder&apos;s current provider.</source>
        <translation>选择“沿用现有配置”可保留此目录当前的服务设置。</translation>
    </message>
    <message>
        <source>Use 1–4 letters or digits. Renaming keeps the same data folder.</source>
        <translation>标识支持 1–4 位英文字母或数字，修改后数据目录不变。</translation>
    </message>
</context>
<context>
    <name>Profiles</name>
    <message>
        <source>Enter 1–4 letters (A–Z) or digits.</source>
        <translation>请输入 1–4 位英文字母或数字</translation>
    </message>
    <message>
        <source>Another profile already uses this identifier.</source>
        <translation>该标识已被其他实例使用</translation>
    </message>
    <message>
        <source>Invalid settings file format or version.</source>
        <translation>设置文件格式或版本无效</translation>
    </message>
    <message>
        <source>Invalid profile identifier.</source>
        <translation>实例标识无效</translation>
    </message>
    <message>
        <source>Invalid connection settings. Check the profile configuration.</source>
        <translation>连接设置无效，请检查实例配置。</translation>
    </message>
    <message>
        <source>Invalid profile folder or display name.</source>
        <translation>实例目录或名称无效</translation>
    </message>
    <message>
        <source>The default profile folder is missing.</source>
        <translation>缺少默认数据目录</translation>
    </message>
    <message>
        <source>Could not create the settings folder.</source>
        <translation>无法创建设置目录</translation>
    </message>
    <message>
        <source>Check the desktop app installation or QCODEXHUB_APP. Launch canceled.</source>
        <translation>请检查桌面客户端的安装位置或 QCODEXHUB_APP 设置。已取消启动。</translation>
    </message>
    <message>
        <source>The data folder changed. Reopen Add profile and check your selection.</source>
        <translation>数据目录已变更。请重新打开「添加实例」并核对所选目录。</translation>
    </message>
    <message>
        <source>Invalid profile path.</source>
        <translation>实例路径无效</translation>
    </message>
    <message>
        <source>Could not safely create the folder. Check for links or junctions.
%1</source>
        <translation>无法安全创建目录或目录为链接
%1</translation>
    </message>
    <message>
        <source>Could not create the configuration file.
%1</source>
        <translation>无法创建配置文件
%1</translation>
    </message>
    <message>
        <source>This profile needs a readable config.toml.
%1</source>
        <translation>已有实例缺少可读的 config.toml
%1</translation>
    </message>
    <message>
        <source>Set %1 = &quot;file&quot; at the top of the configuration file.
%2</source>
        <translation>请在配置文件开头设置 %1 = &quot;file&quot;
%2</translation>
    </message>
    <message>
        <source>Check the database location. The configuration overrides sqlite_home.
%1</source>
        <translation>配置包含 sqlite_home 覆盖，请先核对数据库位置
%1</translation>
    </message>
</context>
<context>
    <name>Startup</name>
    <message>
        <source>Could not load settings.
%1
%2</source>
        <translation>无法加载设置
%1
%2</translation>
    </message>
    <message>
        <source>QCodexHub is already running. Open it from the tray menu.</source>
        <translation>管理器正在运行，请从托盘菜单打开。</translation>
    </message>
</context>
</TS>
