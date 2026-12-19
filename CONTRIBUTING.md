# Contributing to QCodexHub

English and Chinese issues and pull requests are welcome. 欢迎使用中文或英文提交反馈和改进。

## Build and test

Follow the [English build instructions](README.en.md#build) or [中文构建说明](README.md#构建与测试). Keep changes focused and include a regression test when fixing a bug.

```sh
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
git diff --check
```

## Where to make changes

| Area | Files | Check |
| --- | --- | --- |
| Profile settings and launch arguments | `src/profiles.*` | `tests/core_tests.cpp` |
| Manager, editor and tray icons | `src/hub.*`, `src/profiledialog.*`, `src/icons.*` | `tests/ui_tests.cpp` |
| Language menu and translations | `src/language.*`, `i18n/qcodexhub_zh_CN.ts` | `tests/ui_tests.cpp` |
| Native process and window operations | `src/platform_win.cpp`, `src/platform_mac.mm` | Test on the affected OS with a disposable profile |

Keep directory keys stable across renames. The UI tests replace the native process functions with test doubles. Keep new tests independent of active clients and real credentials.

For interface changes, check text clipping at normal and high display scaling. Set `QCODEXHUB_TEST_PREVIEW` to an existing local folder to capture the test windows. On Windows, run `ui_tests.exe -platform minimal:enable_fonts` with Qt on PATH to render system fonts.

## Updating translations

Use English source strings with `tr()` in widgets and `QCoreApplication::translate()` in non-widget code. Use numbered placeholders for variable text so translations can reorder the words. Leave user-defined profile names and file paths unchanged.

Run the following from the project root, then complete the Chinese entries in Qt Linguist. Include the Objective-C++ file explicitly because directory scanning can skip it.

```sh
lupdate src src/platform_mac.mm -locations none -source-language en -target-language zh_CN -ts i18n/qcodexhub_zh_CN.ts
```

Commit the edited `.ts` file. The build compiles and embeds the `.qm` file. Check the main window, editor and menu in both languages after rebuilding.

## Before opening a pull request

Describe the behavior before and after the change and the platforms tested. Mention any untested platform. Review screenshots and diffs for account details, absolute paths, or secrets. See [SECURITY.md](SECURITY.md) for sensitive reports.
