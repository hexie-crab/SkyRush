# SKYRUSH · 裂空飞驰

**Windows 单人离线竞速** · 1 名玩家对阵 7 名电脑对手，或独自挑战个人最佳用时。支持键盘和 Xbox 布局手柄，无联机或本地多人模式。

[下载 Windows 版](https://github.com/hexie-crab/SkyRush/releases/download/v1.0.0/SkyRush.exe) · [下载 Dev-C++ 工程](https://github.com/hexie-crab/SkyRush/releases/download/v1.0.0/SkyRush-DevCpp.zip) · [查看发布说明](https://github.com/hexie-crab/SkyRush/releases/tag/v1.0.0)

| 落日港湾 · 5.4 km | 极光冰峡 · 6.4 km |
| :---: | :---: |
| ![白隼追赶落日港湾高架赛道上的电脑对手](docs/sunset-harbor.png) | ![白隼驶入极光下的冰峡赛道](docs/aurora-canyon.png) |

第一次开，试试「白隼」和「落日港湾」。跟在前船身后积攒氮气，入弯时按住空格漂移，出弯松手加速。看到金色跳台就对准它，离地后再按一次空格，完成翻滚落地就能接上 1.8 秒加速。

## 这款游戏是怎么做出来的

[hexie-crab](https://github.com/hexie-crab) 发起这个项目时，想要一款能在 Dev-C++ 里打开、亲手驾驶的 3D 游戏。最终选定了反重力竞速，初版保留了贴近船尾的跟随镜头，还可以按 **C** 切换远近。

- **OpenAI GPT** 参与玩法设计和代码编写，把漂移蓄能、尾流充能、跳台翻滚等想法写成 C++ 游戏逻辑。
- **OpenAI Codex** 在 Windows 上编辑工程，用 Dev-C++ 配套的编译器构建游戏，检查渲染效果并跑模拟赛。
- **OpenAI ImageGen** 生成两张天空远景。[生成记录](art/sky-art.md) 保留了提示词。飞船、赛道和城市的三维网格由 C++ 生成，通过 Direct3D 11 实时绘制。

游戏不调用 GPT，也不需要账号或 API 密钥。电脑对手在本机根据弯道、前方飞船和加速带调整速度与路线，具体逻辑见 [`Race::ai`](race.hpp)。

## 开玩

在 64 位 Windows 上双击 `SkyRush.exe`。图片、图标和着色器都已嵌入。车库中用 **↑ ↓** 选择赛道、飞船或模式，用 **← →** 切换选项，按 **Enter** 开赛。

- **对阵电脑** — 初版菜单中的「八人竞速」指 8 艘飞船同场，只有你控制的 1 艘由真人驾驶。
- **个人计时** — 赛道上只有你的飞船，适合练习弯道、跳台和冲刺路线。

白隼性能均衡，电鳐转向灵敏，赤焰直线速度最快。切换飞船后，可以在同一条赛道比较自己的成绩。

| 动作 | 键盘 | Xbox 布局手柄 |
| --- | --- | --- |
| 加速 / 刹车 | W / S 或 ↑ / ↓ | RT / LT |
| 转向 | A / D 或 ← / → | 左摇杆或十字键 |
| 氮气 | 按住 Shift | 按住 A |
| 漂移 / 空中翻滚 | 空格 | X |
| 远近视角 | C | Y |
| 暂停 / 继续 | Esc 或 P | Start |
| 重开 / 全屏 / 声音 | R / F11 / M | — |

碾过蓝色加速带可补 15 点氮气，完整翻滚落地可补 30 点。各赛道与模式的最佳用时、声音和视角设置保存在 `%LOCALAPPDATA%\SkyRush\profile.ini`。

## 从源码编译

1. 完整解压源码包，用 Embarcadero Dev-C++ 6.3 打开 [`SkyRush.dev`](SkyRush.dev)。
2. 选择 TDM-GCC 9.2.0 64-bit Release，按 **F11** 编译并运行。工程会通过 Makefile 编译并嵌入资源。
3. 重新编译前先退出游戏。游戏窗口里的 **F11** 用来切换全屏。

也可以在包含 `g++.exe`、`windres.exe` 和 `mingw32-make.exe` 的终端中，从工程根目录执行以下命令。

```powershell
mingw32-make.exe -f Makefile
.\SkyRush.exe
```

游戏采用 C++17，每秒执行 120 次固定步长的物理更新。Direct3D 11 负责三维画面，Direct2D 和 DirectWrite 绘制中文界面，XInput 读取手柄，WinMM 播放程序合成的电子乐和音效。

| 源码 | 功能 |
| --- | --- |
| [main.cpp](main.cpp)、[race.hpp](race.hpp) | 输入、存档、物理、赛道曲线和电脑对手 |
| [world.hpp](world.hpp)、[ships.hpp](ships.hpp) | 城市、赛道、飞船网格与跟随镜头 |
| [render.hpp](render.hpp)、[racing.hlsl](racing.hlsl) | 光照、反射、辉光和速度效果 |
| [hud.hpp](hud.hpp)、[audio.hpp](audio.hpp) | 中文界面、音乐与音效 |
| [content.rc](content.rc)、[art](art) | 供编译器嵌入的资源 |
