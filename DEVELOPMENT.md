# PvZ-Portable 1600×1200 HD Remaster — 开发者技术说明（DEVELOPMENT）

本文档面向项目作者与二次开发者，完整记录 **架构改造、帧率机制、拆包目录映射、素材生产管线、字体系统、C++ 源码改动、改版模式实现细节、已知问题与后续 TODO**。

> 面向普通玩家的介绍与玩法说明请见：[README.md](./README.md)

---

## 一、核心架构与技术指标

| 项目 | 规格与实现 |
| :--- | :--- |
| **基础引擎** | `wszqkzqk/PvZ-Portable 0.3.3`（C++20 + SDL3 + OpenGL ES 2.0 / OpenGL 2.1+） |
| **逻辑 / 物理分辨率** | 逻辑坐标保持原版 `800×600`（碰撞、网格、存档、`.dmo` 回放 100% 兼容）；GPU 贴图管线支持整数倍 `mScale = 2`（原生 `1600×1200` / 宽场景 `2800×1200`） |
| **帧率与时间步长** | **逻辑固定 `100 TPS`**（`SexyAppBase.cpp`：`mFrameTime = 10` ms，与原版 `100cs = 1s` 一致）+ **OpenGL 垂直同步**（`Window.cpp`：`SDL_GL_SetSwapInterval(1)`）。60 Hz 屏幕稳定 **60 FPS**，高刷屏（120/144 Hz）受逻辑步长与脏绘周期限制最高 **100 FPS** |
| **窗口比例** | `Window.cpp` 启用 `SDL_SetWindowAspectRatio(4/3)`，启动目标 `1600×1200`（小屏按可用高度自动等比收敛并居中） |
| **源码仓** | `../PvZ-Portable-HD-src`（分支 `hd-zh-95`，公开仓，不含任何版权素材） |
| **本地运行与素材仓** | `D:\离线游戏\PvZ-Portable-1600x1200`（分支 `main`，仅本地版本回退用，**严禁推至公开仓库**） |

---

## 二、拆包结构与目录映射

原 Steam GOTY `1.2.0.1096` 的 `main.pak` 已完整拆包为**散文件模式**运行（本地目录不再保留 `main.pak` 打包文件），以便直接检查、增量替换与 Git 追踪：

### 1. 原版 `main.pak` 拆包目录（`1×` 基础层）
| 目录 | 文件数 | 体积 | 作用说明 |
| :--- | ---: | ---: | :--- |
| `images/` | `572` | `18.90 MiB` | 原版 `1×` 场景、UI、卡片、图标（含 `.jpg` + `_.png` 分离遮罩） |
| `reanim/` | `1,963` | `19.21 MiB` | 原版 `1×` 骨骼部件 PNG 与 `146` 个 `.reanim` 动画文件（引擎活跃 `136` 套） |
| `particles/` | `194` | `0.75 MiB` | 原版 `1×` 粒子贴图与 `.xml` 粒子发射器定义 |
| `data/` | `45` | `22.15 MiB` | 当前激活语言的位图艺术字（切英文时零拷贝改名暂存至 `data_zh/`） |
| `properties/` | `9` | `0.21 MiB` | `resources.xml`、`LawnStrings.txt` 与兼容覆盖文件 `pvz-portable.xml` |
| `sounds/` | `171` | `7.62 MiB` | `.ogg` / `.mo3` 原版音效与音乐 |
| `compiled/` | `251` | `1.26 MiB` | 原版预编译骨骼/粒子二进制缓存 |

### 2. 高清与扩展层目录
| 目录 | 文件数 | 体积 | 作用说明 |
| :--- | ---: | ---: | :--- |
| `hd2x/images/` | `314` | `40.35 MiB` | `2×` 场景、UI、精修 SVG 渲染图、独立拆分缩略图（`challenge_thumbs/`、`survival_thumbs/`）与独立拆分卡框（`seeds/00~08`） |
| `hd2x/reanim/` | `1,817` | `46.82 MiB` | **`100%` 全覆盖**（`136 / 136` 套活跃 `.reanim` 骨骼部件全部 `2×` 化，`0` 缺口） |
| `hd2x/particles/` | `81` | `2.56 MiB` | **`100%` 全覆盖**的 `2×` 粒子贴图 |
| `hd2x/data/` | `17` | `37.56 MiB` | `2×` 矢量重绘艺术字图集（切英文时改名暂存至 `hd2x/data_zh/`） |
| `hd2x_mods/beta/` | `15` | `0.65 MiB` | **Beta 模式隔离热切换换皮层**（开启 Beta 模式时由 `GLInterface` 优先拦截加载） |
| `hd2x_mods/expansion/` | `8` | `0.36 MiB` | **扩展关卡包缩略图隔离层**（`thumbs/25..32`） |
| `hd2x_mods/dlc/` | `687` | `23.39 MiB` | **DLC 独立隔离层**（5 张 `2800×1200` 背景、12 张缩略图 `33..44`、5 首独立 OGG 配乐、12 种新植物 + 7 种新僵尸 + 独立电球/等离子彗星弹 `.reanim` 与 `reanim_2x/` 322 张 `2×` 超分覆写） |
| `fonts/` | `5` | `16.43 MiB` | 4 套开源 OFL 中文字体（`ZCOOLKuaiLe-Regular.ttf` 默认、`LXGWMarkerGothic-Regular.ttf` 缺字兜底、`ChillRound-Bold.otf` 同时作为金币/价签数字体、`fusion-pixel-12px-zh_hans.ttf`）+ `pico_num.ttf`（卡片与阳光框像素数字） |
| `lang/en/` & `lang/zh/` | `44` / `2` | `0.86` / `0.14 MiB` | **零重复双语差异包**（`lang/zh/` 仅存 2 个文本文件，不重复拷贝 `data/`） |

---

## 三、高清素材生产管线分类清单

为避免“无脑 AI 超分”带来的文字畸变、线条涂抹和像素光晕，本项目按素材特性分了 **5 条独立管线**：

| 管线类型 | 代表素材 | 具体工艺 |
| :--- | :--- | :--- |
| **1. 纯手写渐变 SVG** | `seeds.png`（9 格卡框）、`coinbank.png`（钱袋）、`Store_PriceTag.png`（价签）、`SelectorScreen_Store*.png`（商店钥匙/挂环/斜二侧透视标签牌） | 手写精确 SVG 路径 + `<linearGradient>` / `<radialGradient>`，通过 `resvg_py` 渲染至精确 `2×` 尺寸 |
| **2. `vtracer` 纯 SVG 矢量化（方案 B / 高色深精描）** | **主界面 4 块木板** `SelectorScreen_WoodSign1~4`（`WoodSign2~3` 含 `_press`，`WoodSign4` 为独立新增 `2×`）；**MENU 面板 7 件套** `options_menuback`、`options_backtogamebutton0/2`、`options_checkbox0/1`、`options_sliderslot`、`options_sliderknob2`；**波浪脑花红旗** `FlagMeterParts.png` | 木板 1~3 与脑花旗从 **真 `1×` 原图** 起步：`2×/6× Lanczos` 加密网格 → `cv2.bilateralFilter` 保边去噪 → 调优 `vtracer`（`mode="spline"`, `corner_threshold=58~60`）→ 叠加手写对齐 SVG 挂杆/弹簧与 `fzse_gbk.ttf`；MENU 大石碑采用 `2× → vtracer(cp=8, ld=2)` + `2×` SSAA，4 个极小控件用 `4×` 网格精描防止尖角发软 |
| **3. 原生 `2×` 场景 + 骨骼拼装（独立单图）** | `hd2x/images/challenge_thumbs/`（含僵王博士的复仇、飞贼闪击战、我是僵尸、坚果保龄球极限、随机传送带等）、`hd2x/images/survival_thumbs/`（全 11 格） | 废弃原版长横条图集硬超分，改用 `2×` 原生场景底图 + `.reanim` 高清骨骼部件 `4×` 超采样合成独立单图，C++ 侧按关卡枚举动态加载覆盖 |
| **4. AI 超分（RGB/Alpha 分离）** | `hd2x/reanim/`（1,817 张）、`hd2x/images/` 常规手绘场景与植物/僵尸 | 迭代边缘延拓 + 16px 边距 → `realesrgan-x4plus` 仅处理 RGB → 独立 `2×` Lanczos Alpha（杜绝半透明黑边），并修复 `Zombie_boss_neck.png`、`Credits_wearetheundead.png`、`Zen_GoldToolReticle.png` 等透明遮罩 |
| **5. 纯数学 `2×` Lanczos** | `hd2x/particles/`（81 张）、软光效与极小颗粒 | 边缘延拓 + 纯 `2×` Lanczos（零 AI 脑补、零硬边光晕） |

---

## 四、字体系统映射

| 字体文件 / 图集 | 用途 | 技术细节 |
| :--- | :--- | :--- |
| `fonts/ZCOOLKuaiLe-Regular.ttf`（默认）等 4 套 OFL 字体 | 全量中文正文、标题、图鉴、成就、木板实时渲染、模式/QoL 控制台（支持控制台一键实时切换，缺字由 `LXGWMarkerGothic-Regular.ttf` 自动兜底） | `ImageFont.cpp` 集成 `stb_truetype.h` 运行时矢量光栅化 + 圆形膨胀实时描边，按 Em 归一化字号；通过 `Sexy::IsChineseTtfModeActive()` 守卫确保英文模式零影响 |
| `fonts/pico_num.ttf`（`13.6 KB`） | 种子卡片阳光消耗（局部 `25/27` 缩放居中）与左上角阳光总数（`31/27` 缩放居中） | 从原版 `Pico129` 位图矢量化精修，中英文通用 |
| `fonts/ChillRound-Bold.otf`（寒蝉圆体，OFL） | 中文 TTF 模式下的 UI 数字与货币符号（`gUiNumFallback`，含金币框 `targetPx2x=30` 与商店价签 `targetPx2x=22`） | 替代原 `ui_num.ttf`，并严格排除 `Outback/Outline` 描边层防错画实心字 |
| `hd2x/data/`（17 套 `2×` 艺术字位图） | 英文模式或非 TTF 回退用位图字集 | 已完成 ASCII 居中校准与 `HouseofTerror20Outline.txt` 图层引用修复 |

---

## 五、C++ 源码核心改造清单（`PvZ-Portable-HD-src`，`src/` 下共 40+ 个文件）

### 1. 渲染与贴图管线
- `src/SexyAppFramework/graphics/GLInterface.h/.cpp`：
  - 新增 `TextureData::mScale = 2`，优先加载 `hd2x/` 精确 `2×` 纹理；
  - 新增 **Mod 纹理热切换拦截层**（Beta 模式激活时优先查询 `hd2x_mods/beta/`，模式切换时主动触发 GPU 纹理重建）；
  - 新增 Linux 大小写无关 `hd2x` 路径索引；修复 `RecoverBits` 在 `mScale != 1` 时的回读安全逻辑。
- `src/SexyAppFramework/graphics/Image.h` & `MemoryImage.cpp`：新增独立 `Image::mHd2xPath` 成员，修复 `FixPixelsOnAlphaEdgeForBlending()` 清空 `mFilePath` 导致 146 张透明骨骼图无法命中 `hd2x/` 的静默 Bug。
- `src/PvzpLib/Reanimator.cpp`：检测到 `hd2x/reanim/` 存在时全量跳过 `1×` `ReanimAtlas` 合图，所有骨骼部件直采 GPU `2×` 纹理。
- `src/Lawn/System/ReanimationLawn.cpp`：修复 `DrawCachedMower` 在 3D 加速模式下仍使用 `90×100` `1×` 软渲染缓存导致待机小推车发糊的问题，改为直接 GPU 绘制 `2×` 骨骼帧（草坪/泳池/屋顶/超级推车全生效）。
- `src/Lawn/Widget/ChallengeScreen.h/.cpp`：新增 `hd2x/images/challenge_thumbs/`、`hd2x_mods/expansion/thumbs/`（独立隔离扩展关卡缩略图目录）与 `survival_thumbs/` 单图缩略图热覆盖加载器，并为 Limbo 附加关卡页新增双页切换按钮 `mLimboSubPageButton`（Page 1 经典 20 关 / Page 2 扩展关卡包）。

### 2. 窗口、字体与 UI 交互
- `src/SexyAppFramework/platform/default/Window.cpp`：启用 `SDL_SetWindowAspectRatio` 强制 `4:3`，默认目标 `1600×1200`。
- `src/SexyAppFramework/graphics/ImageFont.h/.cpp` & `stb_truetype.h` & `SexyAppBase.cpp`：集成 `stb_truetype` 中文矢量回退、`IsChineseTtfModeActive()` 守卫，以及退出前 `ClearTtfFallbackCache()` 防悬空引用。
- `src/Lawn/Widget/GameSelector.h/.cpp`：
  - 左侧第 3 块木板（原 Zombatar 槽位）改造为 **「附加关卡」** 入口并收紧精确命中框；
  - 新增独立第 4 块木板 **`ModeSignWidget`**（复用同画风 `WoodSign4` 贴图，间距 `+45px`，完整实现手掌光标 `mDoFinger = true`、`FOLEY_BLEEP` 悬停音效、`SOUND_GRAVEBUTTON` 点击音效、悬停变绿 + 按压下沉）；
  - 新增全屏 `800×600` 双标签 **`ModeConsoleOverlay`**（Tab 0：原版/95/随机/Beta 切换 + `HardA`–`HardH` 与 `SUN/Lazy/Fast/Value/Worth/Glove/EXmode/HardEX` 共 16 项对称 8×2 开关；Tab 1：现代 QoL 体验套件 + 冒险模式 `1-1`~`5-10` 任意选关 Quick-Play）；
  - 主界面欢迎用户名（动态 `mName + '!'`）改为 `PvzpDrawString` 走 `2×` 矢量 TTF 渲染。
- `src/Lawn/Widget/NewOptionsDialog.h/.cpp`：恢复原生干净的 MENU 菜单布局（仅保留内置原子中英双语切换按钮，不再被模式开关挤占空间）。
- `src/Lawn/SeedPacket.cpp`、`StoreScreen.cpp`、`AchievementsScreen.cpp`、`AwardScreen.cpp`、`ContinueDialog.cpp`、`LawnDialog.cpp`：数字居中校准、商店页码倒序修复、成就与结算全量汉化。

### 3. 改版模式与创意关卡实现
涉及核心文件：`src/ConstEnums.h`、`src/LawnApp.h/.cpp`、`src/Lawn/Board.cpp`、`Challenge.cpp`、`Coin.cpp`、`CutScene.cpp`、`Plant.cpp`、`Projectile.cpp`、`Zombie.cpp`。
- **模式与 QoL 状态持久化**：`LawnApp` 维护互斥模式开关与 `mBetaHardFlags`（`0xFFFFu`，16 位）、`mQolFlags`（`0x0Fu`，含 `QOL_WIDE_HUD`）、`mQolSpeedLevel`（`1..3`），持久化键为 `Rule95Mode` / `RuleRandomMode` / `RuleBetaMode` / `BetaHardFlags` / `QolFlags` / `QolSpeedLevel`。
- **95 版（完整实装 + 独立 QA 通过）**：
  - 经济与掉落：阳光值 `25/50/75`（`Coin.cpp`，已隔离 IZ），非特殊关僵尸 `30%` 掉阳光（掉落中有 `25%` 概率小+中+大三连爆，综合概率 `7.5%`，`Zombie.cpp`）；
  - 植物重构（`Plant.cpp` / `Projectile.h/.cpp`）：土豆雷 `50` 阳光 `10s` 出土 `3×3` 爆、高坚果 `175`（防冰车碾压 + 抗巨人 3 锤且兼容南瓜头套壳 + 被啃死变窝瓜）、墓碑吞噬者 `50`、火炬树桩寒冰豌豆升级冰火弹（`mIs95IceFire` 溅射 + 全命中/溅射目标施加减速）、仙人掌 `200`（直飞尖刺 `mHitZombieIDs[2]` 最多穿透 3 只不同僵尸，隔离香蒲追踪弹）、玉米黄油定身附带减速、三叶草 `200`（吹飞气球/跳起撑杆/海豚/抛投小鬼 + 剥路障 + 20 伤减速）、大嘴花 2 格范围 `20s` 咀嚼（有头盔护甲的橄榄球改为 200 重咬）、窝瓜判定矩形加宽、魅惑菇 `100`（满血加速 + 缓慢回血）、机枪 `450` 六连发、阳光菇 `60s` 长大、大喷整行穿透、寒冰菇（额外伤害 + 450cs 刷怪冻结计时）/火爆辣椒重做（1200 伤害 + 减速 + 清梯）；
  - 僵尸与波次（`Zombie.cpp` / `Board.cpp` / `AlmanacDialog.cpp`）：路障 `550`、铁桶 `1400`、铁门 `1400` 盾 + `1400` 铁桶、梯子盾 `750`、撑杆 `700` + `1.25×` 助跑、旗帜 `1400` 铁桶 + `1.45×` 移速、橄榄球 `2800`（防磁力菇与未破甲大嘴花生吞）、报纸 `1200/720` + 破报挡溢伤 + `4×` 狂暴啃咬；出怪点首轮/生存 `×2.25`、二周目冒险 `×2.5`，冒险波数 `<10` 跳 20 / 其余 `+10`（上限 40，排除 MiniBoss 与首轮 1-1/1-2 教学关）、首波倒计时压至 `650cs`（首轮 1-2 保留原版 50s 教学保护）且冒险模式提前混怪；图鉴实时读取 `Plant::GetCost()` 并在中英双语下追加 95 版改动摘要（全部机制已严格隔离我是僵尸等特殊关卡）。
- **随机版（完整盲盒玩法 + 独立 QA 通过）**：
  - 统一通过 `Board::IsRandomExcludedLevel()` 隔离所有不适配特殊关卡（含看星星、植物僵尸 1/2、冰结关、跳跳派对、胆小菇之梦、传送门、坚不可摧、艺术关、宝石迷阵、水族馆、我是僵尸、砸罐子、全部 DLC 地图等），并在 `StartLevel` 无冲突时弹出双语提示条；
  - 随机种植（`Board.cpp::AddPlant`）：陆地 39 种（含 6 张无基底紫卡，不含玉米炮） / 水面 4 种，白天蘑菇自动唤醒 + 模仿者与坚果同种包扎均保留原样；第 3 列及以后 `10%` 彩蛋出怪（通过 `ZOMBIE_WAVE_DEBUG` 正常触发行走/泳池鸭子/音效且不干扰波次推进）；
  - 随机波次变异（`Board.cpp::AddZombieInRow`）：常规波次 `25%` 同地形安全变异；
  - 随机盲盒掉落（`Zombie.cpp::DropLoot`）：非排除关击杀 `20%` 概率随机掉落阳光/大阳光/银币/金币/钻石；图鉴同步双语提示。
- **Beta 版（对照原版 `游玩前必读.txt` & `betainstall.ini` 对齐 + 独立 QA 通过）**：
  - 僵尸侧：二爷/小丑（`≤35%` 血量提前自爆）/橄榄球/冰车（平衡至 `1750 < 1800`）/梯子（`750`）/投石车（`1200` / 30 球）/矿工（`400`）/舞王（`50cs` 召唤）/伴舞全面重构；
  - 植物侧：坚果墙啃死原地 `300` 伤爆炸（`Zombie.cpp::EatPlant`）+ 被啃反伤 `12`（高坚果 `25`）、三线射手发射寒冰豌豆、火炬树桩寒冰豌豆变冰火溅射弹、火爆辣椒十字爆炸（整行 + 整列，交点双伤）、大喷菇 `125` 阳光整行穿透、大嘴花（`15s` / `120` 伤）、土豆雷（`7s` 出土 + `3×3` 半径 `125` 广域爆）、磁力菇（`9s` 冷却，同步覆盖地上已放梯子）、寒冰射手 `15%` / 冰瓜 `20%` 触发 `1.8s` 冻结、地刺/地刺王（`30` 伤）、窝瓜二连跳（保持 `mPlantCol` 不变并在第二跳标记滞空防撞梯子）；
  - `BetaHardFlags`（`0xFFFFu`，16 位对称 8×2 控制台持久化至 `registry.regemu`）：左栏 `HardA`–`HardH` 8 项危机词条（更多僵尸/波数+10/强力植物涨价/无限制出怪/坟墓/隐形/强制迷雾/大睡天全图蘑菇沉睡）；右栏 `SUN`（`25→50 / 15→25`）、`Lazy`（自动收集）、`Fast`（战斗 `2×`）、`Value`（杀怪 `35%` 掉阳光）、`Worth`（阳光铲返 `50%` 阳光）、`Glove`（悬停按 `G` 键移植物，5s 冷却）、`EXmode`（僵尸血甲 `+25%`/移速 `+15%`/旗帜铁桶/慢冷植物冷却 `-25%`）、`HardEX`（波点 `×1.35` + 早混铁门/橄榄/小丑）；另 8 种植物攻速提升至 `mLaunchRate = 125`；图鉴双语实时展示 Beta 改动说明（已用 `{NORMAL}\n` 复位 `{FLAVOR}` 换行吞并）。
- **现代 QoL 体验套件**：全局 `1×/2×/3×` 变速（局内 `Tab` 键循环 + 右上角标）、全局自动收阳光/金币（`Coin.cpp`）、卡片冷却秒数（`SeedPacket.cpp`）、僵尸血条与护甲条（`Zombie.cpp`）、**宽屏拓展视野 & 顶部独立 HUD 栏（`QOL_WIDE_HUD`，逻辑画幅 `1080×688`：左露 `140px` 房子台阶、右露 `140px` 马路、顶部 `88px` 专供卡槽/铲子/菜单/倍速标，完全不遮挡第 1 排植物与僵尸，控制台实时切换且持久化）**、冒险模式 `1-1`~`5-10` Quick-Play 任意选关（`LawnApp.cpp`，不破坏原冒险进度与中途存档）。
- **新增独立附加关卡与扩展关卡包（独立素材隔离于 `hd2x_mods/expansion/thumbs/`）**：
  - Page 1 创意关：`GAMEMODE_CHALLENGE_BOWLING_ENDLESS`（坚果保龄球极限 40 波，`23_bowling_endless.png`）、`GAMEMODE_CHALLENGE_RANDOM_CONVEYOR`（随机传送带，允许紫卡升级植物直接种植，`24_random_conveyor.png`）；
  - Page 2 扩展与 DLC 关卡包（`mRow = 4..7`，共 20 关，填满第 2 页全部 20 格，隔离于 `hd2x_mods/expansion/thumbs/25..32` 与 `hd2x_mods/dlc/` 并经独立 QA 复核）：
    - `GAMEMODE_CHALLENGE_ZOMBOTANY_ENDLESS`（植物僵尸无尽，接入 `IsSurvivalMode/IsSurvivalEndless` 真无限轮回 + 递进 6 种植物僵尸 + 最高旗数记录，`25_zombotany_endless.png`）；
    - `GAMEMODE_CHALLENGE_NIGHT_ROOF`（黑夜屋顶，20 波，`BACKGROUND_6_BOSS` 月夜屋顶 + 3 列花盆，`26_night_roof.png`）；
    - `GAMEMODE_CHALLENGE_COLUMN_ENDLESS`（排山倒海极限，40 波，屋顶 8 列花盆全列种植传送带 + `MUSIC_TUNE_CONVEYER` + 第 20/30/40 波巨人潮，`27_column_endless.png`）；
    - `GAMEMODE_CHALLENGE_UNSODDED_SURVIVAL`（无草皮无尽，接入 `IsSurvivalMode/IsSurvivalEndless` 真无限轮回 + 中间 3 行草坪 + 5 路推车与出怪，`28_unsodded_survival.png`）；
    - `GAMEMODE_CHALLENGE_LAST_STAND_NIGHT` / `GAMEMODE_CHALLENGE_LAST_STAND_ROOF`（黑夜/屋顶坚不可摧，通过 `LawnApp::IsLastStandLevel()` 统一复用开局 5000 阳光、布阵零冷却与 5 旗流程，屋顶自带 5 列花盆，`29`/`30`）；
    - `GAMEMODE_CHALLENGE_BOBSLED_EXTREME`（冰河雪橇极限，40 波，泳池 4 路永久冰道 + 冰车/雪橇/海豚/巨人，`31_bobsled_extreme.png`）；
    - `GAMEMODE_CHALLENGE_AIR_RAID_EXTREME`（气球大空袭强化，30 波，浓雾 + 气球/蹦极/梯子/小丑，`32_air_raid_extreme.png`）；
    - `GAMEMODE_CHALLENGE_DLC_FOREST` / `DLC_SNOWY_FOREST` / `DLC_HALLOWEEN` / `DLC_ALLPOOL` / `DLC_HIGHGROUND`（5 张隔离于 `hd2x_mods/dlc/` 的 `2800×1200` 2× 地图关，各 30 波，配 5 首独立 OGG 配乐，缩略图 `33..37`；全泳池预放 6 睡莲 + 6 泳池清洁车，夜间高台原生 `GRIDSQUARE_HIGH_GROUND` + 开局提示）；
    - `GAMEMODE_CHALLENGE_DLC_SHOWCASE` / `DLC_ENDLESS` / `DLC_HALLOWEEN_HAVOC` / `DLC_GIGA_GAUNTLET` / `DLC_FROST_FORTRESS` / `DLC_PHANTOM_NIGHT` / `DLC_ALL_STARS`（新植物试炼 30 波、森林极限试炼 40 波、万圣狂欢夜 30 波、暗黑橄榄球试炼 30 波、冰封堡垒 30 波、幽灵惊魂夜 30 波、全明星大决战 40 波，填满 Limbo 第 2 页全部 20 格；实装 **12 种 `2×` 高清 DLC 植物**：火焰豌豆射手 / 寒冰坚果含裂纹与眨眼 / 回血芦荟穿透满血南瓜壳 / 电能豌豆射手穿透整行+邻行金黄电弧 / 寒冰大喷菇穿透减速 / 冰镇辣椒整行冰爆冻结+邻行减速 / 菜问前后高速近战连拳 / 幽灵辣椒免疫一切僵尸攻击与爆炸、持续作祟全范围目标含气球并最终 600 伤自爆 / 飓风甘蓝全行击退减速+吹散浓雾与气球 / **甜菜护卫 3 次强力击退+60 伤** / **等离子豌豆极速穿透+连锁电弧** / **胡椒投手越障高台抛射火焰溅射并双倍熔冰**，均已接入**大图鉴 `DLC 植物 (12)`**与**选卡界面 `DLC 植物` 全图自由选卡标签**；另移植 **7 种 `2×` 高清 DLC 专属僵尸**：骑士僵尸 `2200` 铁盔 / 吸血鬼僵尸吸血回血 / 伐木工僵尸双阶段机制（`600` 原木盾 `anim_logwalk` 挡直线且防磁力菇，破木切换 `anim_axewalk` 提速冲锋 + `2×` 重斧伤害 + `anim_axedeath`） / 骷髅僵尸高速脆骨 `anim_crumble`/`anim_watercrumble` 碎骨死亡且陆地隐藏鸭子圈 / 暗黑橄榄球僵尸 `3200` 漆黑重盔高速冲锋 / **冰块僵尸 `1600` 冰盾免疫冰冻减速但惧火焰双倍熔化** / **幽灵僵尸高速飘浮 `anim_haunt`/`anim_fadeout`**，全部 7 种已接入**大图鉴 `DLC 僵尸 (7)` 翻页**；全部 `.reanim` + `1×` 部件与 `reanim_2x/` 共 322 张 `2×` 超分覆写全量隔离于 `hd2x_mods/dlc/`，缩略图 `38..44`；特殊种子枚举 `SEED_BEGHOULED_BUTTON_SHUFFLE..SEED_ZOMBIE_IMP` 已永久固化至高位独立区间 `100..120` 并配 `SaveGame.cpp` 读档越界净化）。

---

## 六、构建、跨平台与版权规范

### 1. Windows 本地编译（MinGW64 + Ninja）
```powershell
$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH
cmake --build "D:\离线游戏\PvZ-Portable-HD-build" --target pvz-portable -j 8
Copy-Item -Force "D:\离线游戏\PvZ-Portable-HD-build\pvz-portable.exe" "D:\离线游戏\PvZ-Portable-1600x1200\PvZ-Portable-HD.exe"
```

### 2. 跨平台 CI
`.github/workflows/build-portable.yml` 支持自动构建 macOS / Linux 可执行程序（Linux 已配置 `NO_ZLIB=1` 静态 `libopenmpt` 与静态 `libgcc/libstdc++`）；Windows CI 位于上游 `.github/workflows/ci.yml`（`main`/tag 触发），`CMakeLists.txt` 已恢复 `APP_ICON_PATH="${CMAKE_CURRENT_SOURCE_DIR}/icon.ico"` 确保干净目录可复现构建。

### 3. 开源与版权红线
- **公开仓库（`PvZ-Portable-HD-src`）**：仅包含 C++ 源码、CMake/CI 配置与说明文档；**严禁提交 `main.pak`、`hd2x/`、`images/`、`reanim/`、`sounds/`、`fonts/fzse_gbk.ttf` 等任何受版权保护的游戏或商业字体资产**。

---

## 七、已知问题与未完成事项（Known Issues & TODO）

1. **英文模式下的少量中文化贴图未分离**：切换至英文模式后，文本、XML 与字体均已正确切回英文，但少量直接替换在 `hd2x/images/` 的中文按钮贴图（如主界面墓碑、禅境花园商店按钮、`FlagMeterLevelProgress.png`、`Achievements_pedestal*.png`）目前仍显示中文；后续可像 `hd2x/data` 一样建立 `hd2x/images_zh` / `images_en` 差分切换。
2. **仅剩 9 张未超分的 `images/` 活跃图**：8 张手写信黑色文字遮罩（`ZombieNoteBlack1~4` 等，原样比 AI 超分更清晰）+ 1 张基本不使用的 `selector_morewaystoplay_background.png`；其余 233 张为未启用的 `zombatar_*` / `quickplay_*`。
3. **Beta 版与社区原版差异**：当前 Beta 版实现了核心数值/机制体系、16 项对称控制台（`HardA`–`HardH` + `SUN/Lazy/Fast/Value/Worth/Glove/EXmode/HardEX`）与 15 张标志性换皮贴图，但尚未引入社区完整版中的所有专属新植物/新僵尸与特殊地图机制；后续可基于 `hd2x_mods/` 隔离架构继续扩充。
4. **后续可选方向**：
   - 将其他高频小 UI（如主界面花瓶、图鉴底板）按 `vtracer` 方案 B 进一步矢量化统一画风；
   - 视需要基于 `hd2x_mods/dlc/` 独立隔离架构继续扩充其余 DLC 专属植物/僵尸；
   - 补齐 `hd2x/images` 中英双语贴图切换。
