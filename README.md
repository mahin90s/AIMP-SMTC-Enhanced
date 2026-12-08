# AIMP SMTC Sync

> **停止维护：目前的 AIMP 测试版本已原生支持相关功能，因此本项目不再更新。**

将 AIMP 的播放信息和控制能力同步到 Windows System Media Transport Controls（SMTC）。

## 功能

- 显示标题、艺术家、专辑、专辑艺术家、流派和曲目编号
- 显示专辑封面、播放状态、播放进度和总时长
- 从 Windows 控制播放、暂停、停止、上一首、下一首和播放位置
- 双向同步随机播放、单曲重复和播放速率
- 根据 AIMP 实际状态启用或禁用媒体控制按钮
- 播放结束后自动清理 SMTC 会话
- 向 SMTC 传输应用媒体标识 `AIMP SMTC Sync`

## 安装

将 `AimpSmtcSync.dll` 安装到 AIMP，并在插件设置中启用。

## 构建

需要 Visual Studio 2022、Windows SDK 10.0.17763.0+ 和 AIMP SDK v5.40+。

Release x64 输出：`bin\x64\Release\AimpSmtcSync.dll`
