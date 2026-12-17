# clavis-polkit

面向 Arch Linux / Niri Wayland 的独立 Qt 6 Polkit 图形认证代理，基于
[LXQt PolicyKit](https://github.com/lxqt/lxqt-policykit) 的 `98b1dce` 分支点。
不依赖 LXQt、Quickshell 或其他相邻项目，也不需要以 root 身份运行。

## 使用边界

- 代理用当前登录会话向系统 Polkit 注册。仅当系统要求认证时才显示窗口，
  不修改规则、不主动请求权限、不代替 Polkit 或 PAM 决定授权。
- 弹窗使用 MD3 Expressive 风格的圆角层次、手绘盾牌和随 Qt 切换的亮暗配色。
  UI 支持英文、简体中文；操作原因、认证提示和错误的语言由系统策略与 PAM 决定。
- 确认原因、操作 ID 和验证账户后再输入。多个可用身份时优先当前用户，
  首次提交前可切换；切换会取消原会话并清空输入。Tab / Shift+Tab 切换焦点，
  方向键选择账户，输入后 Enter 提交，Esc 或取消按钮退出。长文本可滚动。
- 只有当前 Polkit 会话能接收本次输入。遵循 PAM 的回显标志；密码提示使用遮蔽模式。
  提交、切换、关闭时清空输入；不写密码日志、不持久化或上报输入，不承诺擦除 Qt/PAM 的所有内存副本。
  登录会话不可用或已有代理时注册失败并退出；并发请求不会覆盖当前窗口。

## 依赖和构建

Arch 运行依赖：`qt6-base`、`polkit`、`polkit-qt6` 和可用的 Qt Wayland 平台插件。
推荐安装 `noto-fonts-cjk` 显示中文。构建还需 `base-devel`、`cmake`、`ninja`、`qt6-tools`
（LinguistTools）。最低 Qt 6.8、CMake 3.22，C++17。

以下为打包示例，仅暂存到构建目录，不会启用服务：

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib -DINSTALL_USER_SERVICE=ON
cmake --build build
DESTDIR="$PWD/build/stage" cmake --install build
```

## Arch package and release

Release `v2026.12.17` builds `clavis-polkit-2026.12.17-1-x86_64.pkg.tar.zst` in GitHub Actions, runs the offline dialog suite, and uploads the package with `SHA256SUMS`. The package installs an optional user session unit but does not enable or start it.


在已安装可执行文件后，以下方式**只选一种**。同一图形会话不要同时启动其他 Polkit 代理。

1. 直接由 Niri 启动：在个人 Niri 配置中使用 `spawn-at-startup "clavis-polkit"`。
2. 使用 systemd 用户会话：构建时开启 `INSTALL_USER_SERVICE`（默认关闭），
   将生成的单元随包安装到用户单元搜索路径。仅当会话管理器已导入 `WAYLAND_DISPLAY`
   且管理 `graphical-session.target` 时，选择 `systemctl --user enable clavis-polkit.service`，
   下次登录生效。无需系统级服务。

Niri 决定窗口焦点及放置。需要强制浮动时可使用可选规则：

```kdl
window-rule {
    match app-id="^clavis-polkit$"
    open-floating true
}
```

## 验证

GitHub Actions 在 Arch 容器构建、运行 CTest 并检查暂存安装。
`dialog-test` 仅链接界面库和 Qt Test，使用 `offscreen` 平台和虚构数据；
不链接认证代理、不注册监听器、不访问真实 PAM 或请求权限。覆盖身份切换、遮蔽输入、
连续提示、重复提交、取消、错误及中文资源。该测试不能证明真实会话、合成器焦点或 PAM 集成正常。

## 许可与归属

LGPL-2.1-or-later。保留 Razor、LXQt 团队和原作者的版权声明，见
[AUTHORS](AUTHORS)、[LICENSE](LICENSE) 和各源文件头。[CHANGELOG](CHANGELOG)
仅记录分叉前的上游历史。本项目独立维护，不是 LXQt 官方发行版。
