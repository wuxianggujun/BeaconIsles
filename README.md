# 浮灯群岛 · Beacon Isles

![用游戏素材合成的封面插画](BeaconIsles.jpg)

云海起雾了。守灯人要走过十五座浮岛，重新点亮航道，让最后一艘夜船回家。

这是一款使用 [Tina Game SDK 0.6.0](https://github.com/wuxianggujun/Tina/tree/502e477c4d7d03bb23aa7d530587f7996ce01a26) 的单机解谜游戏。Windows x64、Android ARM64 和 WebAssembly 共享关卡、规则、音效与渲染代码，通过等距投影、图集精灵和动态光照表现 2.5D 场景。上图为程序生成的封面插画。

**Beacon Isles** is an isometric puzzle game built with Tina and C++23. Push lanterns onto their pedestals, collect a star and reach the lighthouse. The same 15 islands run on Windows, Android and WebAssembly. The repository includes the game, level solver, artwork generators and platform build scripts.

## 开始航行

源码仓库包含构建所需的游戏素材。按下文构建后，分发文件位于以下路径。

| 平台 | 本地构建产物 | 使用方法 |
| --- | --- | --- |
| Windows 10 / 11 x64 | `game/Release/BeaconIsles.exe` | 只需发送这个文件。双击后按 Enter 选择「启程」。建议本地应用数据所在盘保留 100 MB 空间。 |
| Android 7.0 及以上、ARM64、OpenGL ES 3.0 | `game/Release/BeaconIsles-arm64.apk` | 安装 APK，横屏点击「启程」。点地面寻路，紧邻时点灯笼推动，点左下方位键逐步移动。系统返回键用于暂停、继续或返回上页。 |
| WebGL 2、WebAssembly SIMD、DecompressionStream | `game/Web/BeaconIsles.html` | 用新版 Chrome 或 Edge 打开，点击「进入群岛」以启用音频。使用键鼠或触屏，手机建议横屏。退出后点「再次启航」即可在同一页重新进入。 |

三端均可离线游玩。Windows 与 Android 文件校验值见 `game/Release/SHA256SUMS.txt`。Windows 单文件包包含游戏、资源、依赖、VC++ 运行库及许可，每次运行使用独立临时目录，游戏正常退出后清理。需要查看许可或替换动态库时，在可写目录中执行 `.\BeaconIsles.exe --extract`，输出到新建的 `BeaconIsles-files` 目录。

第一关里，走向右上方的灯笼，把它推上金色灯座。灯笼变青色时，绕开它走到亮起的塔门。收集星芒需要守灯人亲自经过星芒所在的格子。灯笼可以推，不能拉，也不能推着另一盏灯走。灯笼离开灯座时会熄灭。

![Web 版实机截图，第一关「初见」点灯后](docs/gameplay.png)

| 操作 | 键盘 | 鼠标或标准手柄 |
| --- | --- | --- |
| 移动 | W / ↑ 右上，D / → 右下，S / ↓ 左下，A / ← 左上 | 点击地面自动行走，点击左下角方位键逐格移动，或用手柄十字键 |
| 推灯 | 从紧邻的位置朝灯走一步 | 站在灯旁点击灯笼 |
| 确认 | Enter 或空格 | 点击按钮，或按手柄南侧面键 |
| 暂停或返回 | Esc | 暂停按钮、手柄 Start 或东侧面键 |
| 撤销 | Z 或 Backspace | 右键或手柄西侧面键 |
| 重来 | R | 重来按钮或手柄左肩键 |
| 下一步提示 | H | 提示按钮或手柄北侧面键 |
| 声音开关 | M | 暂停菜单或手柄右肩键 |
| 减少动态效果 | F2 | 暂停菜单中的动态效果开关 |
| 引擎信息 | F3 | 显示帧率、绘制本信息条之前的精灵提交数量与点光源数量 |

点击地面会绕开灯笼，避免自动寻路时误推。单步移动可中断自动行走。鼠标悬停时，地面的菱形高亮标出点击目标。可以直接点击浮动的星芒，守灯人会尝试走到它所在的格子。点击紫色星门会寻路到该门并传送。没有可用音频设备时游戏会显示说明并静音。

## 关卡与计分

- **初见至归巢**。在秋色群岛学习推灯、绕行和双灯配合。
- **冰河至浮冰港**。灯笼进入冰面后会滑行到下一块非冰地面或障碍物前。守灯人可以在冰上正常行走。任意一盏灯归位就能架起云桥。
- **星隙至长明之巅**。紫色星门连接两端，仅传送守灯人。末关需要协调星门、冰面、云桥和两盏灯。

每关走进灯塔获得一枚星章，带着星芒抵达再得一枚，收星且步数不超过画面中的目标再得一枚。目标等于收星最短步数加两步。十五关共 45 枚星章，集齐后再完成最终关可见满星结语。撤销会退回步数，提示不扣星。

提示从**当前局面**开始查找，优先给出能收星的路线。当前只能通关时会明确提示。如果已经无解，按 Z 连续回退，或按 R 回到起点。

Windows 存档位于 `%LOCALAPPDATA%\BeaconIsles\saves`，Android 存档位于应用私有目录 `no_backup/saves`。两端分别保存，卸载 Android 应用会删除本机存档。存档记录已解锁的岛、最佳步数、最佳收星步数、声音与动态效果设置，以及当前一关的行动序列。暂停会保存位置，失焦自动暂停。选择不同关卡会替换进行中的局面，最佳记录保留。

Tina SaveStore 维护主档和恢复副本。主档损坏时，游戏会读取可用副本，下次成功保存时写回主档。如果存档版本不支持，或其中的动作无法回放，游戏会保留原文件，本次进度只保存在内存中。请勿把存档副本当作构建缓存清理。

正常读档后若写入暂时失败，游戏会保留最新进度，在窗口有焦点且没有新动作时约每 3 秒重试。暂停、返回首页和退出也会尝试补存。请等画面底部的写入警告消失再退出。如果退出时仍无法写入，本次未保存的进度会丢失。

## 构建与修改

先准备 Tina 的 Windows x64 SDK。下列 PowerShell 命令在游戏仓库根目录执行，使用独立的 Tina 工作目录。首次配置请按照 [Tina 构建指南](https://github.com/wuxianggujun/Tina/blob/502e477c4d7d03bb23aa7d530587f7996ce01a26/docs/building.md) 的 `windows-msvc-vnext-sdk` 说明编译并安装 SDK。Web 使用其中的宿主工具。已有对应 SDK 时可以直接构建 Windows 游戏。

```powershell
git clone --branch dev https://github.com/wuxianggujun/Tina.git ../Tina-Beacon
$env:TINA_SOURCE = (Resolve-Path ../Tina-Beacon).Path
git -C $env:TINA_SOURCE checkout --detach 502e477c4d7d03bb23aa7d530587f7996ce01a26
git -C $env:TINA_SOURCE submodule update --init --recursive
```

### Windows 开发版

开发环境使用 Visual Studio 2026、MSVC 19.50、CMake 4.5 和 Windows x64 Release SDK。工程通过 `find_package(Tina 0.6.0 EXACT CONFIG REQUIRED)` 定位安装包，链接 `Tina::GameSDK`。默认安装目录是 `D:/ProgramData/Tina`，换机器可在配置命令后增加 `-DTINA_SDK_ROOT=<安装路径>`。

```powershell
cmake --preset release
cmake --build --preset release
```

开发构建输出在 `.work/game/Release/`。普通编译直接使用现有资源，SDK 的 `tina_assetc` 将两张 PNG 发布成 `content/catalog.pck`。构建开发版不会覆盖分发目录。

### Web 单文件构建

使用 Git、Python 3.13、Emscripten 6.0.9、Ninja、vcpkg 的 wasm32-emscripten triplet 和 Windows SDK 中的 shaderc、tina_assetc。根据本机路径设置 `EMSDK`、`VCPKG_ROOT` 和 `TINA_SDK_ROOT`。首次使用上面检出的公开版 Tina 时，给这个独立目录应用一次 [Web 补丁](web/tina-0.6.0.patch)，它解决 Threads 目标可见范围、SIMD 头文件引入顺序、画布尺寸与焦点恢复问题。

```powershell
git -C $env:TINA_SOURCE apply (Resolve-Path ./web/tina-0.6.0.patch).Path
py -B tools/web.py D:/TinaBuild/BeaconIsles-web
```

后续增量构建只需执行最后一行。脚本只构建 `BeaconIslesWeb`，发布仅需 `game/Web/BeaconIsles.html`。CMake 在构建目录内为 miniaudio 0.11.25 应用[音频补丁](web/miniaudio-0.11.25.patch)，保留 vcpkg 和原生 SDK 的头文件。退出时先断开音频回调，等暂停请求完成后再关闭音频设备。新一轮航行由下一次点击启动。

浏览器页面内嵌 Wasm、封面、图标、许可和压缩的 Tina 资源包。页面把资源恢复到内存文件系统，点击入口后运行游戏。HTML5 平台提供键鼠、触控与画布尺寸，requestAnimationFrame 驱动 EngineHost，bgfx 使用 WebGL 2，音频由 Tina 混音后经 miniaudio 输出。Web 版不绑定手柄。

存档保存在当前浏览器的 localStorage，包含 Tina 主档和备份。直接打开本地文件时，浏览器可能按文件路径隔离存档。移动文件、使用隐私窗口或清除站点数据可能使旧存档不可用。需要固定来源时，将这个 HTML 放在同一站点的固定地址，以 UTF-8 提供。

用 Node.js 22 和已安装的 Chrome 可回归测试进入、移动、存档、退出和再次进入。测试使用临时浏览器上下文。设置 `BEACON_BROWSER=msedge` 可改用 Edge。

```powershell
npm install --no-save --package-lock=false --ignore-scripts playwright-core@1.58.2
node tests/WebExit.cjs
```

### 双端打包与签名

在本机工程根目录运行 `py -B tools/release.py D:/TinaBuild/BeaconIsles-release`。选择独立空目录作为工作区，目录名以 `BeaconIsles-` 开头。脚本完成 ARM64 SDK、图集、Windows 和 Android 的构建，再集中核验两个安装包并替换 `game/Release/` 下的对应文件。验证通过后可删除指定工作区。

- Windows 使用本机 7-Zip 的 Deflate 压缩、Visual Studio 的 x64 CRT 和 Tina 源码中随 bimg 分发的 miniz。静态链接的启动器把文件释放到独立目录，供 Tina 按真实路径打开资源。第三方说明和 FriBidi 对应源码在内嵌的 `licenses/` 中。
- Android 使用本机 JDK 17、Android SDK 36、Build Tools 36.0.0、NDK 28.2.13676358。脚本从 `TINA_SOURCE` 指向的 Tina 0.6.0 源码构建 ARM64 SDK，默认源目录为同级的 `CMakeProjects/Tina`。仅从 `BEACON_ANDROID_DEPS` 读取第三方音频编解码库和头文件。Android 使用同一个资源包，首次打开时核对 SHA-256 后原子写入私有目录，更新时替换变化的资源。许可放在 APK 的 `assets/licenses/`。
- Android 应用 ID 为 `dev.tina.beaconisles`，版本 1.0.0，versionCode 为 1。升级需递增 versionCode，保持包名与证书一致。证书公开指纹保存在 `android/release-cert.sha256`。私钥在 `%LOCALAPPDATA%\BeaconIslesSigning`，口令使用当前 Windows 用户的 DPAPI 保护。请勿分享这个目录或将它作为缓存清理。
- 自行构建独立签名的 APK 时，在自己的新副本中移除 `android/release-cert.sha256`，使用没有原版签名材料的独立 Windows 账户。脚本首次签名时会创建自己的密钥，校验成功后写入新指纹。不同签名无法覆盖安装，卸载前请留意本地进度。
- **首次分发前备份密钥**。在当前 Windows 账户下运行 `py -B tools/signing.py E:/BeaconIsles-backup.p12`，将路径换成自己的离线存储位置并按提示设置备份密码。请单独保管密码。换电脑时只复制 DPAPI 文件无法恢复签名。
- 可在构建工作区仍存在时执行 `py -B tools/release.py D:/TinaBuild/BeaconIsles-release check-win check-apk`。检查包含存档、选格、触控流程、单文件解包与逐文件校验、APK 签名、权限、JNI 入口、资源一致性及 16 KB 对齐。检查不会启动游戏、安装 APK 或访问玩家存档。

| 文件 | 职责 |
| --- | --- |
| [Desktop.cpp](src/Desktop.cpp) | 创建 Desktop 引擎、配置主窗口、输入绑定和首个状态 |
| [WebMain.cpp](web/WebMain.cpp) 与 [shell.html](web/shell.html) | 驱动 Web 帧循环，管理浏览器存档、音频关闭和重新进入 |
| [WebExit.cjs](tests/WebExit.cjs) | 检查实际音频输出、关停时序、恢复进度和连续三次进入游戏 |
| [Game.cpp](src/Game.cpp) | 状态切换、连续移动、回退、事件和胜利结算 |
| [Puzzle.hpp](src/Puzzle.hpp) | 纯规则、逐帧预算内的广度优先提示、自动寻路和编译期路线回放 |
| [Canvas.hpp](src/Canvas.hpp) | 资源包、Texture2D 上传与帧引用、等距坐标和指针逆投影 |
| [World.cpp](src/World.cpp) | 绘制地表、崖壁、动态遮挡、灯光、运动插值和三种天气 |
| [Menu.cpp](src/Menu.cpp) | 使用 Sprite2D 图集绘制中文菜单、航图和 HUD |
| [Journal.hpp](src/Journal.hpp) | 版本化存档、恢复与动作序列校验 |
| [Sound.hpp](src/Sound.hpp) | 合成原创风声、旋律和交互音效，使用 Tina Audio 的 Music 和 Sfx 总线 |

### 鼠标选格与寻路测试

配置后执行 `cmake --build --preset release --target check-picking`。[PickingTests.cpp](tests/PickingTests.cpp) 模拟不同窗口比例和像素密度下的点击坐标，沿 15 关的收星路线逐步点击，检查移动、推灯、星门传送和结算。还会检查星芒浮动、收集后移除点击区域，以及灯笼在冰上滑动时的选取。测试直接调用游戏的点击处理与帧动画逻辑，不启动窗口，不连接鼠标设备，不访问存档。

### 存档专项测试

配置完成后，单独执行 `cmake --build --preset release --target check-saves`。这个目标运行 [SaveTests.cpp](tests/SaveTests.cpp)，与游戏共用同一份编译后的玩法代码。它在 `.work/` 下创建独立的中文目录，验证 15 关中途保存、恢复、撤销与结算，以及主档被占用、主档损坏、版本不支持和动作无效时的处理。测试不启动桌面窗口或音频设备，不读写玩家存档，普通 Release 构建也不会运行它。

### 再生成素材

使用 Python 3.13、Pillow、NumPy 和 Noto 字体。在项目根目录按需执行下列步骤。关卡文字或界面中文变动后要重做图集。封面同时用于文档和 Web 入口。

```powershell
py -B tools/chart.py
py -B tools/sky.py
py -B tools/paint.py
py -B tools/cover.py
cmake --preset release
cmake --build --preset release
```

[chart.py](tools/chart.py) 里每行最多 9 格、每岛最多 9 行。地块符号包括 `_` 云海、`.` 陆地、`#` 障碍、`@` 出生点、`o` 灯笼、`+` 灯座、`*` 星芒、`E` 灯塔、`~` 冰、`b` 桥、`p` 成对星门。每关支持一或两盏灯。生成器会显示每关的最短路线，含解谜剧透。游戏编译时会用实际 C++ 移动规则回放全部收星路线。此检查覆盖规则与关卡数据，不覆盖显卡、窗口输入、音频设备或存档介质。

### 素材与许可

游戏源码、关卡、生成工具及随项目分发的原创素材采用 [MIT 许可](LICENSE)。使用或分发时请保留版权与许可声明。项目名称和图标不代表作者对衍生作品的背书。Tina 补丁包含 [Tina 的 MIT 许可](https://github.com/wuxianggujun/Tina/blob/502e477c4d7d03bb23aa7d530587f7996ce01a26/LICENSE) 所覆盖的代码，原作者为无相孤君，版权年份 2024。miniaudio 补丁中的上游代码由 David Reid 提供，采用 [MIT No Attribution](https://github.com/mackron/miniaudio/blob/0.11.25/LICENSE) 许可。其余依赖各自遵循上游许可。

地形、角色、建筑、云海、界面图案和程序图标均由本项目生成脚本绘制。标题和界面文字用 Noto Serif SC、Noto Sans SC 栅格化，封面英文使用 Noto Sans。字体采用 SIL Open Font License 1.1，游戏不附带字体文件。游戏图标由同一套灯笼绘制代码生成 [512 像素 PNG](art/Beacon.png)、[多尺寸 ICO](art/Beacon.ico) 和 Android 自适应图标。
