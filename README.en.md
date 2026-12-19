<p align="center"><img src="docs/images/icon.png" width="84" alt=""></p>
<h1 align="center">QCodexHub</h1>
<p align="center">Manage multiple Codex profiles on one desktop.</p>
<p align="center">
  <a href="README.md">简体中文</a> · English ·
  <a href="#build">Build</a> · <a href="CONTRIBUTING.md">Contribute</a> ·
  <a href="LICENSE">MIT</a>
</p>

QCodexHub is an independent Qt 6 and C++17 desktop manager. Run personal and work accounts side by side, switch windows from the system tray, and start, hide, restart or quit one instance at a time. It uses your installed Codex desktop app without patching it.

<p align="center"><img src="docs/images/overview-en.png" width="710" alt="Two sample profiles with separate icons and simulated process IDs"></p>

The interface is available in English and Simplified Chinese. Windows builds and process detection have been tested with MSVC 2022 and Qt 6.12. The macOS implementation uses AppKit and still needs validation on a Mac.

## Intended use and disclaimer

Use QCodexHub on your own desktop to manage personal and work accounts you are authorized to use. Install the official client separately and sign in within each window. Follow the applicable [OpenAI Terms of Use](https://openai.com/policies/terms-of-use/), [Services Agreement](https://openai.com/policies/services-agreement/) and your organization's policies. Do not share credentials, pool accounts, rotate accounts to evade limits or bypass access controls. Each account keeps its own subscription and limits.

This independent community project has no affiliation with, sponsorship from or endorsement by OpenAI. OpenAI and Codex are trademarks of their respective owners. The project supplies no client, accounts or subscriptions. This guidance leaves the rights granted by the [MIT license](LICENSE) unchanged.

The software is provided as is. Client updates can affect profile separation and window controls. All profiles share the same OS permissions. On first use and after updates, verify the account, workspace and data location before signing in or submitting work. Back up important data and use an organization-approved isolation environment for sensitive work.

## Getting started

1. Install the Codex desktop app, then [build QCodexHub](#build). On Windows, launch `dist/bin/QCodexHub.exe` and keep the entire `dist` folder together. On macOS, open `dist/QCodexHub.app`.
2. Use the globe in the top right to choose **English**, **简体中文** or **System default**. The change takes effect immediately. QCodexHub remembers your choice in `ui.ini` without changing the Codex client's language. On first launch, it follows the system's preferred languages and falls back to English.
3. Profile A represents your existing default client. Before a profile list is saved, the manager also detects valid existing secondary directories B–Z. On a fresh system you see only A. Choose **Show window** for an existing process or **Launch** to start the client. Sign in within that window.
4. Use **Edit** to change the identifier, display name, icon or tray visibility. **Add profile** selects the first free directory by default. You can also reconnect an existing profile. Incomplete, linked or invalid directories are unavailable. Removing a profile keeps its files and running client.
5. Click a Windows tray icon to show or start the client. Right-click for more actions. On macOS use the menu bar. Closing the manager window hides it when tray icons are available. **Quit manager** leaves clients running.

<img src="docs/images/profile-en.png" width="510" alt="Editing profile B to use the identifier W1 without changing its data directory">

Identifiers accept 1–4 ASCII letters or digits and must be unique after uppercasing. Display names accept up to 40 characters. The default name and badge follow the identifier until customized. PNG, ICO and JPEG icons are referenced by path. If the file becomes unavailable, the default badge returns.

## Personal sign-in and a work gateway

1. If A is already signed in, leave **Edit → Connection → Use existing settings** selected. To explicitly require a ChatGPT login, choose **Sign in with ChatGPT** and complete sign-in inside the official client.
2. Add B for work. Choose **Custom gateway** and enter the approved base URL, model ID and API key. The gateway must accept a bearer key and support the Responses API. For a direct **OpenAI API key** the base URL is fixed at `https://api.openai.com/v1` and the model is optional.
3. Under **Environment**, add any required variables such as `HTTPS_PROXY` and `NO_PROXY`. Save and launch or restart B from QCodexHub. Verify the account and model in each window before opening a work project.

<img src="docs/images/gateway-en.png" width="510" alt="Custom gateway with a base URL, model, masked API key and connection test">

**Test connection** sends the key to `GET /models` under the selected base URL only when clicked. Check the destination first. The test uses the manager’s network settings without the profile variables. It blocks redirects and sends no prompts. A successful list request does not verify inference. Some gateways disable listing, so you can save without testing. Use HTTPS except on loopback. Keep credentials out of URLs, model IDs and variable names.

The manager stores **keys and environment values** in Windows Credential Manager or macOS Keychain. Blank fields keep saved values. Changing the endpoint requires a new key. QCodexHub injects values into the selected client at launch without modifying the system environment or storing them in `.env`. Tools and child processes may inherit the values. Only use trusted clients and projects. There is no plaintext fallback.

Each profile supports up to 32 variables, each value up to 2500 UTF-8 bytes. The launcher clears inherited names managed by any profile, reapplies the secondary profile's proxy settings, then injects the selected profile’s explicit values. Paths, launch controls and managed authentication names are reserved. **Use existing settings** also permits explicit `OPENAI_API_KEY` and `CODEX_GATEWAY_API_KEY` values or other non-reserved names your provider expects.

**Upgrading from v0.1.0** preserves existing profile settings. QCodexHub can detect a custom provider and suggest its URL and model without importing credentials. Switching providers adds marked settings to that profile’s `config.toml` and comments out replaced lines for restoration. A shares the default file with other tools. Back it up and finish active tasks before changing it.

Switching back to **Use existing settings** restores the previous provider and deletes the managed API key. Removing a profile also removes its managed variables. If the managed settings changed externally or conflict with login restrictions, review the file and restore the affected lines. A change may require signing in again. Before downgrading, restore existing settings and remove managed variables from every profile to return to the v1 file format.

## Copying settings to a new profile

Only new folders offer a one-time import from the default `~/.codex` directory. Renaming A does not change the source. Reconnecting an existing folder skips the import.

| Option | Default | Scope |
| --- | --- | --- |
| Network proxies | Selected when available | Simple `HTTP_PROXY`, `HTTPS_PROXY`, `ALL_PROXY` and `NO_PROXY` assignments from `.env`. Duplicates, embedded credentials, queries and variable expansion are skipped. |
| Preferences | Off | Recognized model names, reasoning effort, verbosity and personality. Model access can vary by account. |
| MCP templates | Off | Available local executables or simple HTTPS endpoints. Only a limited single-package argument form for npx or uvx is retained. Every imported server has `enabled = false`. |

When launching a secondary profile, the manager applies the supported proxy entries from its own `.env` to the client process. Skipping import leaves any system proxy in effect. Check that the selected network is approved for the new account.

The MCP count shows eligible and total definitions. No commands run and no dependency is installed during detection. Review commands and endpoints, restore required arguments and credentials in the new profile, then enable each trusted server individually. Install missing programs, plugins and skills separately. They can contain executable code, account bindings or machine-specific paths.

The import excludes login files, API key fields, inline MCP environment values and headers, project trust, sandbox and approval policies, conversations, caches and installed packages. Keep real profiles and environment files out of Git.

## Profile data

| Directory key | Codex home | Desktop data |
| --- | --- | --- |
| A | `~/.codex` | Client default |
| B | `~/.codex-profile-b/home` | `~/.codex-profile-b/desktop` |
| C–Z | Same pattern with a lowercase key | Same pattern with a lowercase key |

Renaming B to W1 keeps the B directory, credentials and running process. The manager stores its own settings in `profiles.json` under Qt's `AppConfigLocation`. The stable `id` selects a directory. The optional `identifier` defaults to that key for older settings. When you manage connections or variables, this file uses version 2 and includes login methods, base URLs, models, variable names and credential references. Keep it private.

Secondary profiles use process-local `CODEX_HOME`, `CODEX_SQLITE_HOME`, `CODEX_ELECTRON_USER_DATA_PATH` and `--user-data-dir`. Windows also overrides `APPDATA` and `LOCALAPPDATA`. All clients share the OS user's file permissions. They can access the same projects and other readable files. Check compatibility after client updates.

Check the client path when prompted for a secondary profile or a launch with managed secrets. The manager checks executable metadata and the macOS bundle declaration without inspecting internal client archives. Confirmation stays in memory and expires if the executable path, size or modification time changes. The `profileCheck` status field reports launch target errors. These checks cannot verify the publisher or guarantee that the client honors profile settings. If two windows unexpectedly use the same account, stop using the secondary profile and check the client version and data directories.

New secondary profiles use file-based storage for the official client's own credentials, separate from QCodexHub’s credential store. If a secondary profile fails validation, check that these settings appear before the first TOML table or multiline string, the file has no `sqlite_home` override, and the directories are not links or junctions.

```toml
cli_auth_credentials_store = "file"
mcp_oauth_credentials_store = "file"
```

For a custom install, set `QCODEXHUB_APP` to the desktop executable on Windows or the application bundle on macOS. Run `QCodexHub --status [new-file.json]` for read-only process detection. A positive PID identifies a running instance, zero indicates no match, and −1 indicates an uncertain result. Quit and restart requests require confirmation and may interrupt work.

## Build

Use CMake 3.22+, Qt 6.5+ with Widgets, Network, Concurrent, LinguistTools and Test, and a C++17 compiler. Translations are embedded at build time. Open `CMakeLists.txt` in Qt Creator or build from a terminal with the Qt tools on PATH. Use an x64 Visual Studio developer shell on Windows and Xcode command line tools on macOS.

```sh
qt-cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix dist
```

The tests use temporary directories and simulated native process controls. They do not launch or quit your Codex clients.

## Packaging

Run `bash scripts/package.sh` from Git Bash on Windows or Bash on macOS. Install CMake, Python 3.9+, curl, a compiler and an unmodified shared Qt kit. Put its `bin` on PATH or set `QT_ROOT_DIR` to its prefix. macOS uses the system zip and lipo tools.

The script builds, tests and stages a fresh install. Distribute the ZIP, both Qt source archives and `SHA256SUMS.txt` together from the platform directory under `artifacts/`. It ignores the development `dist` tree. Reviewed kits are Qt 6.8.3 and 6.12.0. Source archives are downloaded from Qt and verified, or you can prefill `build/qt-sources/` for offline packaging. Custom or patched kits require their own matching sources and build information.

## Community

See [Contributing](CONTRIBUTING.md), [Security](SECURITY.md) and the [MIT license](LICENSE). Packages dynamically link Qt 6 and include the LGPLv3 and GPLv3 texts and third-party notices. Matching Qt Base and Qt SVG source archives are available as assets on the same release. See [third-party notices and source access](THIRD_PARTY_NOTICES.md). Windows users may need the [Microsoft Visual C++ runtime](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist).
