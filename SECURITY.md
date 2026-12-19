# Reporting security issues / 安全问题反馈

If you suspect that one profile can reuse another profile's credentials, that an action targets the wrong client, or that a report could expose private data, keep the details out of public issues.

Use **Security → Report a vulnerability** on GitHub when private reporting is enabled. If the option is unavailable, ask a maintainer to enable private reporting without posting details. Include the operating system, app versions, and minimal steps using disposable profiles.

Never attach credentials, `auth.json`, raw process command lines, chat history, database files, or an entire profile directory. Replace names and user paths in examples.

## Scope

Profiles use separate application data paths within one OS user account. They share that user's file permissions. See the [profile layout](README.en.md#profile-data) for the supported configuration.

## 中文

如果发现凭据混用、窗口操作指向错误实例，或问题细节可能暴露私人数据，请勿在公开 Issue 中描述细节。优先使用仓库 **Security → Report a vulnerability**。如果入口尚未启用，可先请维护者开启私密报告功能。

请使用测试实例提供最短复现步骤、系统和应用版本。请勿上传凭据、原始进程命令行、会话、数据库或完整配置目录。请遮挡截图中的用户名和路径。
