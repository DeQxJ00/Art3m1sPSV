# Art3m1sPSV

[简体中文](readme.md) | [English](README.en.md)

[![main 构建状态](https://github.com/DeQxJ00/Art3m1sPSV/actions/workflows/build-vpk.yml/badge.svg?branch=main&event=push)](https://github.com/DeQxJ00/Art3m1sPSV/actions/workflows/build-vpk.yml?query=branch%3Amain+event%3Apush)
[![Release 下载总量](https://img.shields.io/github/downloads/DeQxJ00/Art3m1sPSV/total)](https://github.com/DeQxJ00/Art3m1sPSV/releases)

> [!IMPORTANT]
> **请先用配套的转换工具 [Art3m1sPsvPortTool](https://github.com/DeQxJ00/Art3m1sPsvPortTool) 缩放、转换图片和视频资源**，然后将处理好的资源放进 `ux0:/data/art3m1s-gxm/games/`，一个子文件夹对应一个游戏。
>
> 简略步骤：填写**输入目录**和**输出目录** → 点击**自动扫描分辨率** → 如需转换为 PSV 专用纹理，再点击**扫描图片分类**（按需求勾选） → 完成后点击**开始转换**。
>
> 详细解释请看下文的[资源适配](#资源适配)。

面向 PlayStation Vita 的 Artemis 游戏运行器，基于第三方实现 Art3m1s 开发。解析与运行时以 **Alphaly2K/art3m1s-core** 为基础，为 PSV 补充了部分较新引擎的脚本行为，并调整了渲染、资源缓存、音视频和输入处理。

当前使用 Rust 核心与原生 **GXM** 宿主。不同引擎版本、脚本和资源格式的兼容性仍在完善，不能保证所有游戏都能正常运行。

各版本的功能、修复和性能改动见 [更新日志（CHANGELOG）](CHANGELOG.md)。

## 功能概览

- **内置原创 Demo**：星风观测站完整演示（STARWIND_DEMO），支持中文／日文／英文开篇选择、日语配音、差分表情、E-mote、Shader、OGV、存读档与 Backlog。
- **原生 GXM 渲染**：支持常用 Shader、遮罩、转场及可复用特效缓存。
- **E-mote 动态立绘**：支持动作、表情、嘴型、遮罩和 DXT5 纹理，提供模型预载、预解析缓存及网格精度设置。
- **图片缓存**：支持预载、闲置纹理复用，以及可选的 ZeroSpan32 CPU 图片缓存压缩。
- **音视频**：支持 MP4 硬解与 OGV 特效动画；OGV 可连同配套遮罩预载，按组数和容量限制缓存。
- **按游戏设置**：支持平台入口、独立字号、Dialogue／Subtitle 偏移、隐藏 Subtitle、工具栏与对话音量栏等选项。
- **性能与诊断**：可分别设置全局、OGV、特效平移和 E-mote 的 CPU／ES4 频率，提供独立的 Debug 自检、缓存浮窗与日志开关。

## 安装与使用

1. 安装 VPK，可直接在游戏列表进入内置的“星风观测站”Demo。
   每次启动进入游戏选择界面时，程序会在后台检查一次 GitHub 正式 Release；有更新且 VPK 已上传时，仅在游戏选择界面右上角静默显示版本号，不自动消失。进入游戏后隐藏，返回游戏选择界面时恢复显示；安装到对应版本或更新版本后不再显示。断网或查询失败不影响使用，也不会自动下载或安装。
2. 将处理好的资源放进 `ux0:/data/art3m1s-gxm/games/`，一个子文件夹对应一个游戏。
3. 启动程序，在游戏选择界面进入对应项目。

```text
ux0:/data/art3m1s-gxm/
└─ games/
   ├─ game_01/
   │  ├─ root.pfs       # 示例：保留实际资源包名称及必要分卷
   │  ├─ title.txt      # 可选：显示标题
   │  ├─ icon.png       # 可选：列表视图的小图标
   │  ├─ cover.png      # 可选：封面视图的横向封面，推荐 640×360
   │  └─ platform.txt   # 可选：平台入口
   └─ game_02/
      └─ …
```

- 游戏文件夹名称支持中文、日文、空格和括号等常见符号，最多 100 个 UTF-8 字节（纯中文通常最多 33 字）。不可包含 `/ \ : * ? " < > |` 或控制字符，也不能以空格或句点结尾。改名会改变存档及独立设置的对应目录，已有游戏建议保持目录名不变。
- **可选：自定义显示标题。** 标题无需额外创建 `title.txt`；如需自定义标题，可在该游戏目录中新建 `title.txt`，使用 **UTF-8 无 BOM** 编码写入显示标题。
- 游戏库按 **△** 切换列表／封面视图，默认列表并记住上次选择。封面每页 **3 列 × 2 排**；方向键选择，**L/R** 翻页，**○** 启动。触摸先选择，再点选中项启动；底部也可切换视图。封面文件的准备方式见下方说明。
- 游戏选择界面可读取游戏目录中的 `icon.png`（也兼容 `icon0.png`、`sce_sys/icon0.png`、`saveicon.png`）。建议准备方形 PNG；图片会按比例缩放到 48 × 48。若没有可用图标，但游戏目录里有与 `.pfs` 同名的 `.exe`，第一次进入该游戏、开始加载后会从 EXE 提取图标，缓存在 `ux0:/data/art3m1s-gxm/icon-cache/`；若不存在同名 EXE，则在目录内恰好只有一个 EXE 能提取出图标时使用它。返回选择界面或下次启动时显示；多个 EXE 都有可用图标时不自动选择。其余游戏按标题生成图标。此过程不修改 PFS。
- 保持资源包及解包资源的相对路径关系；不要把调试时解出的第二套资源混进正在运行的游戏目录。
- 启动方式默认使用 **Vita**；可以在游戏选择界面选中游戏，按 **□** 打开该游戏的设置，切换 Vita／Windows／Switch／Android／iOS／PS4 入口。设置按游戏保存，下次启动生效。`platform.txt` 可选，无需手工创建才能运行。
- 游戏选择界面按 **SELECT** 或点击右上角“关于”，可查看开发者、项目 GitHub 地址和 Credits。

### 可选的 DMR 主内存扩容

插件下载见 [DMR 官方发布页](https://github.com/GrapheneCt/DMR/releases/latest)。

在已启用 [DMR](https://github.com/GrapheneCt/DMR) 的 PSV 上，从游戏列表按 **START**，在启动器设置中切换 **DMR 主内存扩容**，然后完全退出并重启 GXM。开启时，GXM 启动会申请 16 MiB 主内存，按实际增量将应用堆从 320 MiB 最多增至 336 MiB。扩容或大堆分配失败时使用 320 MiB。开关读取并更新 `ux0:/data/art3m1s-gxm/dmr.on`，之前手动创建的启用文件也会在设置里显示为开启。开启日志时，`host.log` 的 `[dmr]` 行会记录结果。

### 可选：游戏封面（cover.png）

将封面放在**对应游戏目录的根目录**，例如 `ux0:/data/art3m1s-gxm/games/game_01/cover.png`，不要放进资源包。`icon.png` 用于列表中的小图标，`cover.png` 用于封面视图，两者可以同时保留。

- **格式与优先级**：依次尝试 `cover.png`、`cover.jpg`、`cover.jpeg`。
- **推荐尺寸**：横向 **16:9、640×360**；也支持 1280×720。界面等比缩放至 288×162，比例不同时留边，不裁剪。标题显示在封面下方；无有效封面时显示小图标占位。
- **大小限制**：单文件不超过 **8 MiB**，解码缓冲不超过 **32 MiB**。
- **加载与缓存**：后台读取、解码并生成缩略图，缓存位于 `ux0:/data/art3m1s-gxm/cover-cache/`。缩略图使用 DXT1 缓存，再次显示无需解码原图，纹理排列转换也在后台完成。透明区域合成到封面卡片底色；旧 RGBA 缓存不再使用。源文件大小或修改时间变化后自动重建。无需手工转换封面或删除缓存。

## 资源适配

### 图片与界面

先确认原始画布尺寸，通常可以参考完整背景图的尺寸。常见 16:9 资源的缩放比例为：

| 原始尺寸 | 缩放比例 | 目标尺寸 |
| --- | --- | --- |
| 1280 × 720 | 0.75 | 960 × 540 |
| 1920 × 1080 | 0.5 | 960 × 540 |

PSV 屏幕为 `960 × 544`。非 16:9 资源应按实际画布再按对应ratio处理，避免直接拉伸；立绘、表情、UI 和相关坐标也需要按同一套规则缩放。

可使用以下自动化处理工具，~~二选一即可~~：

- ~~**VisualNovelUpscaler**：先解出游戏内容，再缩放图片和支持的配套资源；movie下视频类文件单独处理，看下面的ffmpeg命令。~~
  VisualNovelUpscaler 已不支持部分所需特性，建议使用下面的 Art3m1sPsvPortTool。
- **[Art3m1sPsvPortTool](https://github.com/DeQxJ00/Art3m1sPsvPortTool)** 本项目提供的对应的资源适配工具，支持按文件夹转换，并提供电影转码、E-Mote PSB 缩放和字体子集化功能，增加了movie下视频类文件的对应psv需求格式的自动转换。基本照着VisualNovelUpscaler的逻辑写的，但不需要解pfs文件，选好文件夹基本实现了一键转换了。

### E-mote 动态立绘

已支持 PSV 端 **E-mote 动态立绘**，包括模型显示、动作、表情、嘴型和遮罩合成。支持 PSB 模型预载与预解析缓存，以及 **DXT5（BC3）纹理**直接上传，减少重复解析和纹理展开的开销。

`ASTC_8BPP`（4×4 块）图集提供软件解码兼容路径：新旧 E-mote 后端均可解码为 RGBA 后上传；新后端在共享纹理创建时解码，延迟上传重试不会重复解码。此路径比 DXT5 占用更多内存，仍建议提前用转换工具处理。其他 ASTC 块尺寸暂不支持。

模型资源仍需按目标画布缩放，可使用上面的资源适配工具处理 PSB 并转换为 DXT5 纹理。在游戏选择界面选中游戏，按 **□** 打开该游戏的设置，可调整 **E-mote 精度**，新 E-mote 引擎默认 `4×4`；降低网格精度可减少计算量，但可能影响变形细节。

游戏脚本还可以为每个人物设置 `(0, 1]` 范围的网格比例。新后端以菜单网格档位为预算，乘以比例后取整、至少保留一个区间，再向上匹配 `1/2/4/6/8` 中可用的档位；恢复 `1.0` 时回到菜单档位，不会反复累乘。此设置改变变形网格，不改变人物位置、纹理尺寸或动画速度。

E-mote 场景默认请求 **CPU 444 MHz／ES4 222 MHz**，两项频率可在启动器的超频菜单中分别调整。复杂模型或多人同屏的帧率仍取决于模型规模、资源尺寸与设备实际频率。

游戏设置中按 **L/R** 翻页，可切换新／旧 E-mote 引擎，并进入 PSB 模型缓存设置。缓存默认最多 **4 个，容量自动计算（32～64 MiB）**，数量和容量同时限制；容量包含 PSB 数据与解析模型，不包含 GPU 纹理。

自动模式在载入阶段统计游戏内所有 PSB 文件大小（同路径覆盖只计一次），取“去掉一个最大值与一个最小值的平均数”和“全部文件的中位数”中的较大值，乘 4 加 2 MiB，向上取整到 MiB 后限制为 32～64 MiB，并保存计算结果。不足三个文件时平均数不去极值；没有 PSB 时使用 32 MiB。仅扫描元数据，不解码模型。每次启动重新统计，资源变化后自动更新。手动调整容量会切换为手动模式，不受自动范围约束；已有手动配置保留。实际缓存仍受共享内存预算限制。

<img src="assets/emote-settings-vita3k.png" alt="E-mote 后端、模型缓存与分辨率兼容选项" width="720">

<img src="assets/psb-cache-settings-vita3k.png" alt="PSB 模型缓存设置" width="720">

### 音频与电影

音频通常可先保留原样；遇到格式或播放问题时再单独处理。

~~电影类文件需参考 ffmpeg 命令单独转换。~~

**推荐直接使用 [Art3m1sPsvPortTool](https://github.com/DeQxJ00/Art3m1sPsvPortTool) 转换视频**，无需另外手动执行 ffmpeg 命令。按顶部简略步骤扫描并开始转换即可。

**OGV 特效动画与 MP4 电影不同。** OGV 当前走软件解码，并使用 GXM 进行颜色处理；部分效果还有配套的透明度动画。不要把它们直接替换成普通不透明 MP4，否则可能破坏合成效果。高分辨率或复杂 OGV 仍可能低帧。[Art3m1sPsvPortTool](https://github.com/DeQxJ00/Art3m1sPsvPortTool) 可以自动处理 OGV，无需单独手动转换。

## 设置与附加功能

首次启动会显示双语语言选择页，选择 **简体中文 / English** 后保存并进入游戏列表，以后直接使用已保存的语言。游戏选择界面按 **START → 语言 / Language** 可随时切换，即时生效并自动保存；覆盖启动器、设置、加载提示、关于页和宿主游戏菜单，不改变游戏自身的台词语言。

以下配图使用独立示例展示设置。新增游戏设置、E-mote 与图片压缩截图直接采集自 Vita3K（960 × 544），仅展示界面，不代表实机性能；字体设置图由菜单代码、字体与字图渲染。

在游戏选择界面选中游戏，按 **□** 打开该游戏的设置。字体、启动方式、E-mote 精度、背景透明度和缓存选项按游戏保存。

<img src="assets/game-settings-vita3k.png" alt="游戏设置：字体、平台入口、E-mote 精度、图片压缩与 OGV 缓存" width="720">

### 游戏菜单与字号

游戏内按 **□** 呼出菜单：有可用原生菜单时使用游戏菜单，否则提供宿主菜单，可进行存读档、查看历史记录、调整字号及退出当前游戏。

**L＋□** 可直接打开宿主菜单，其中的“隐藏顶部工具栏”支持游戏中切换、立即生效，并按游戏保存；默认关闭。该选项仅在游戏内菜单提供。

“隐藏对话音量栏”可独立隐藏对话画面的音量滑条及其触摸区域，默认关闭，按游戏保存并立即生效。它不改变实际音量，也不隐藏游戏设置页面的音量调节；目前识别脚本 `btn.adv.p.sl_vol` 声明的滑条。

<img src="assets/host-menu.png" alt="宿主游戏菜单：游戏声明的操作、字体设置、隐藏顶部工具栏、隐藏对话音量栏及退出游戏" width="720">

菜单中由游戏脚本提供的操作，在当前游戏未声明时会显示为灰色。

字体设置可分别调整**姓名**、**Dialogue 主台词**与**Subtitle 副台词**的字号。打开“覆盖游戏字号”后生效；关闭时沿用游戏自身设置，`100%` 表示游戏原字号。

“字体设置”中还可以开启文字偏移，分别调整 `Dialogue X/Y`、`Subtitle X/Y`，或单独开启“隐藏 Subtitle”。偏移和隐藏默认关闭，偏移默认为 `0`，仅按当前游戏保存；正值向右或向下。`dialogue` 和 `subtitle` 按游戏脚本声明的主／副台词层识别，不根据文本语言判断；不改姓名与历史记录。偏移单位是游戏逻辑画布像素。

<img src="assets/font-settings.png" alt="字体设置：姓名、Dialogue 与 Subtitle 字号，独立偏移和隐藏 Subtitle" width="720">

### 大图材质压缩

入口：**游戏选择 → □ 游戏设置 → 图片压缩 → 大图材质压缩**。默认开启，按游戏保存，下次启动生效。

<img src="assets/image-compression-vita3k.png" alt="图片压缩二级菜单：大图材质压缩与透明区域压缩" width="720">

<img src="assets/large-image-settings-vita3k.png" alt="大图材质压缩：30 MiB 门槛、检测范围与超 4096 预生成开关" width="720">

按 ○ 进入设置，可切换压缩开关、调整门槛（1–64 MiB，默认 30 MiB）和选择检测范围。大小按解码后的 RGBA 计算，不是图片文件大小。手动模式使用图片/PFS 目录列表，默认勾选 `image/bg`，包含子目录；取消所有目录则不预生成或主动压缩图片。

符合条件的静态图片，没有透明像素时使用 DXT1（BC1），存在透明像素时使用 DXT5（BC3）。尺寸在 4096×4096 以内时保持原尺寸。**任一边超过 4096** 的图片，在原尺寸上传尝试失败后，按比例缩小到两边都不超过 4096，再保持原显示尺寸与脚本坐标绘制；只缩小实际纹理，不改写原始资源。此兼容回退不限于 PNG/JPEG，也适用于已有 CPU 解码支持的其他图片和 DDS/PVR 压缩纹理。DXT1/DXT5 原生纹理先尝试直接上传，失败且超尺寸时才解码缩小；未支持的格式、超出解码安全上限或内存不足仍可能加载失败。

“超 4096 图片加入预生成”选项默认开启。手动预生成时，在勾选范围内，**解码后达到内存门槛，或任一边超过 4096**，满足任一条件就处理；关闭该选项后只按内存门槛筛选。这是缓存预生成条件，未命中缓存时的超尺寸兼容回退仍保留。

缓存位于 `<游戏目录>/texture-cache/`（应用内置游戏使用可写的 `ux0:data/art3m1s-gxm/texture-cache/<游戏 ID>/`）。加载时先按规范化资源路径查找索引，结合源文件或资源包的文件信息检查有效性；命中后直接读取压缩纹理，不先解码原图再计算像素指纹。缓存同时记录原显示尺寸与实际纹理尺寸，并检查版本和数据完整性；检测到源资源变化或缓存损坏时重新生成。若手工替换资源且保留了原文件信息，可删除对应 `texture-cache` 后重建。

仅“手动选择文件夹预生成”会在启动加载进度条中扫描勾选目录（包含子目录与 PFS 资源）并生成缓存。“自动运行时生成”不进行启动预生成，在图片使用时复用或生成缓存；“手动选择文件夹运行时生成”仅处理勾选范围。预生成模式剧情中不主动压缩缺失缓存，仍可走原图加载及必要的超尺寸回退。两种手动模式共用勾选目录，旧版手动设置保留为预生成。运行时解码、缩小或重压会显示进度及文件名；缓存命中不显示重压进度。首次生成、磁盘读取和纹理上传仍可能产生等待，预取不能保证完全消除卡顿。

BC1/BC3 是有损压缩，缩小超大纹理也会损失细节；发现画质问题可对该游戏关闭主动压缩。视频、模型和字形上传不使用此大图缓存路径，名称带 mask/rule 等标记的数据纹理也跳过主动压缩。实际显存节省受纹理对齐影响，CPU 原始像素缓存是独立设置。

### CPU 图片缓存压缩

入口：**游戏选择 → □ 游戏设置 → 图片压缩 → 透明区域压缩**。默认关闭，按游戏保存，下次进入该游戏生效。

主要用于 `image/fg` 下的立绘、头像等：部分资源以整张大图保存和绘制，大部分区域完全透明，没有裁成小图再通过 PNG meta 偏移定位。解码后的透明区域也会占用内存，大量此类图片可能挤占缓存，导致切换时重新解码。

开启后，按需勾选图片目录，勾选范围包含子目录。符合条件的解码像素使用 **ZeroSpan32 无损压缩**，减少 CPU 缓存占用；它不改写原始 PNG，也不改变 PSB、OGV 或 GPU 原生压缩纹理的格式。

| 选项 | 默认值 | 用途 |
| --- | --- | --- |
| CPU 图片缓存压缩 | 关闭 | 总开关；目录需要按需勾选，建议先选择 `image/fg` |
| RGBA 最小体积判断 | 开启，至少 512 KiB | 按宽 × 高 × 4 计算，跳过较小图片 |
| 全零透明比例判断 | 开启，大于 60% | 统计 RGBA 四通道全为零的像素，不是只看 Alpha 为零 |
| 连续全零平均长度判断 | 关闭，门槛 256 B | 可选条件，用于筛选透明区域更连续的图片 |

各条件可独立开启，启用的条件需要全部满足。比例与连续长度在解码输出时统计，先判断，再决定是否压缩。小图或透明区域较少时通常不需要开启；菜单中按 **△** 可查看使用说明。

<img src="assets/cpu-cache-settings.png" alt="CPU 图片缓存压缩：默认关闭，可设置 RGBA 大小、全零比例、连续长度及图片目录" width="720">

### 剧情前瞻预载

入口：**游戏选择 → □ 游戏设置 → 剧情前瞻预载**。默认关闭，按游戏保存，下次启动生效。

开启后，在可识别的脚本结构中只读分析当前及后续最多 **4 个剧情块、32 张图片**，使用后台线程提前读取图片或已有纹理缓存；遇到可识别的分支、动态执行或不支持的结构时停止，不提前执行游戏逻辑。读档或剧情跳转后重新规划，不再需要的前瞻缓存会回收；游戏仍持有的图片保留。它与游戏 Lua 发出的预载请求相互独立，共用现有缓存预算，不增加内存上限。图片解码、上传及脚本、存档仍可能造成等待，此选项不保证消除所有快进卡顿。

调试浮窗中的 `LUA LOAD` 是脚本绑定图片的完成数／计划数，**不是 Lua 文件数量，也不代表全部图片常驻内存**；`LUA PIX / ZIP` 表示其中当前保留解码／源文件数据的资源数量。独立的前瞻预载不计入 Lua 绑定数量，其内存仍计入 `READY` 和共享总量。

### OGV 预载与缓存

入口：**游戏选择 → □ 游戏设置 → OGV 预载与缓存**。默认开启，按游戏保存，下次进入该游戏生效。

| 选项 | 默认值 | 可调范围 |
| --- | --- | --- |
| 缓存组数上限 | 4 组 | 1～16 组 |
| 缓存容量上限 | 16 MiB | 4～64 MiB，每次调整 4 MiB |

彩色 OGV 与配套遮罩作为 **一组**，容量按两者合计；没有遮罩的视频也算一组。组数与容量上限同时生效，占用计入现有共享缓存总量。后台按可识别的后续脚本预载，缓存命中后可复用源数据；内存不足时回收闲置组，正在使用的组受到保护，超过上限的组沿用流式播放。

**缓存的是压缩文件数据，不是整段解码后的画面。** 这可以减少重复读取和部分切换等待，播放时仍需解码，不能保证所有动画都达到满帧。

<img src="assets/ogv-cache-settings.png" alt="OGV 预载与缓存：默认开启，最多 4 组、16 MiB，彩色视频与遮罩合算一组" width="720">

### 忽略背景透明度

入口：**游戏选择 → □ 游戏设置 → 忽略背景透明度**，默认关闭。开启后将背景按不透明内容处理，部分场景可减少透明合成开销，但带透明区域或需要分层合成的背景可能显示错误。通常保持关闭，仅在确认对应资源适合时使用。

### 启动器设置与插件

游戏选择界面按 **START** 打开启动器设置，可调整 CapUnlocker、超频、Shader 开关、Debug 调试、Debug 缓存浮窗、性能浮窗和日志。

<img src="assets/launcher-settings.png" alt="启动器设置：超频、Shader、Debug 缓存浮窗、Debug 调试和日志开关" width="720">

| 功能 | 需要的组件 | 说明 |
| --- | --- | --- |
| 第四个 CPU 核心 | CapUnlocker | 允许后台任务使用第四核心；插件须已安装并启用，菜单开关修改后重启应用生效 |
| PSV 端 Shader 编译 | `vitaShaRK` | 需要在设备上编译外置 Cg 时使用；仅运行内置效果不需要实时编译 |

当前默认**全局超频关闭**，OGV 动画、E-mote、密集粒子动画与图片遮罩动画场景默认请求 **CPU 444 MHz／ES4 222 MHz**。全局、OGV、特效平移、E-mote、粒子动画和图片遮罩动画的 CPU／ES4 频率可分别设置；对应场景结束且没有其他频率覆盖时，恢复程序接管前的频率。设置值不代表设备一定已成功切换，可结合日志或性能浮窗确认。 风雪等粒子场景根据可见图片层的循环位移动画自动识别；“粒子动画”两项默认 444／222，也可独立关闭。图片遮罩动画按可见遮罩图片或显式蒙版所在分支的位移、缩放等动画识别；也识别普通缩放图片配合多块移动边框的组合遮罩。静止遮罩不触发，结束后恢复频率。

<img src="assets/clock-settings.png" alt="超频设置：全局、OGV 动画、特效平移和 E-mote 的 CPU 与 ES4 频率独立设置" width="720">

**Debug 调试**默认关闭，已保存的开启状态会保留。开启时执行并显示开篇 Shader 自检，修改后重启应用生效；**关闭时跳过启动自检**，保留正常渲染路径与缓存优化，不再隐藏自检画面后继续黑屏等待。

**日志**默认开启，写入 `ux0:/data/art3m1s-gxm/host.log`。在启动器设置中关闭并重启应用后，不再生成或轮换日志；重新开启也需重启应用生效。关闭日志不影响 Debug 缓存浮窗和游戏内 Backlog。

### 性能浮窗

左侧 **性能浮窗**是独立开关，默认关闭，可在启动器设置或游戏内 **方块菜单 → 性能浮窗**切换并自动保存。每 0.5 秒更新 FPS、平均／最长帧时间、平均／峰值 Draw Call、三角形数、渲染 Pass 数、媒体／逻辑／呈现耗时及 CPU／GPU 当前频率。绘制统计覆盖视频转换、E-mote 和离屏效果，不计左右浮窗自身；耗时包含等待，并非纯 GPU 时间或 CPU 占用率。打开方块菜单时暂时隐藏，关闭浮窗或退出游戏后释放其字形纹理。

扩展统计同样每半秒刷新：

- **GPU WAIT／DISP WAIT**：每帧平均的 GXM 完成等待／显示队列调用耗时，仅测量已有同步调用，不额外等待；不代表 GPU 的全部执行时间。
- **UPLOAD**：主线程成功上传的平均次数、源数据量和上传 API 耗时，覆盖普通、压缩、单通道纹理及区域更新。数据量不含显存对齐填充；耗时包含该 API 内的分配、转换和等待，因此不能与 GPU WAIT 相加。
- **SHARED**：每帧共享纹理／视频帧的交接次数，不重复计为像素上传。后台直接写映射内存的耗时、字节数，以及共享纹理发布时的行重排不计入 UPLOAD。
- **HEAP**：堆内存已用／已分配容量；**RAM FREE** 为系统报告的剩余用户内存。**VRAM／PK** 为引擎记录的 CDRAM 当前占用／进程运行以来峰值，包含固定渲染资源，不能当作系统总显存用量；**VRAM FREE** 为系统报告的剩余 CDRAM。容量单位均为 MiB；查询失败显示 N/A。

### Debug 缓存浮窗

右侧 **Debug 缓存浮窗**默认关闭，可在启动器设置或游戏内方块菜单中切换，两处共用同一设置并自动保存，与 Debug 调试、日志相互独立。开启后在游戏画面显示统计，每 **0.5 秒**刷新；容量单位为 **MiB**。E-mote、OGV 部分在有对应缓存或活动记录时显示。

| 字段 | 含义 |
| --- | --- |
| `TOTAL` | 图片、E-mote 和 OGV 的共享缓存占用／总上限，不是整个程序的内存占用 |
| `READY`、`PIX / ZIP` | 图片预载缓存总量、解码数据／源文件数据占用；ZeroSpan32 计入解码数据一侧 |
| `LUA LOAD`、`LUA PIX / ZIP` | 脚本预载的完成数／计划数，以及当前就绪的解码／源文件资源数量 |
| `IDLE`、`CPU / GPU`、`IDLE ZIP` | 闲置缓存及其中的 CPU 数据、GPU 纹理、源文件数据占用 |
| `HIT GPU`、`CPU / ZIP`、`MISS / EVICT` | 图片缓存各层命中、未命中和回收次数 |
| `PSB MEMORY` / `PSB CACHED` | `PSB MEMORY` 为已用 / 当前生效总额度（MiB）；`PSB CACHED` 为当前可复用的源文件条目数；文件数为 0 时，仍可能有正在使用的模型占用内存 |
| `FILE REUSE / READ` | 源文件缓存复用次数 / 未命中、需要读取的次数（不表示读取成功次数） |
| `PRELOAD READY` | 预载计划中当前已缓存的文件数 / 计划文件数；没有计划时显示 `PRELOAD: NO PLAN`，不影响按需加载和缓存 |
| `PARSED LIVE` / `PARSE REUSE / RUN` | 当前存活的解析数据估算占用 / 解析结果复用次数 / 未命中、需要解析的次数；占用包含正在使用的数据，不等于全部已保留供后续复用 |
| `COUNTS SINCE GAME START` | 上述复用和读取／解析次数为本次游戏运行累计值，不是当前这一帧的次数，也不是失败次数 |
| `OGV`、`OGV GROUP` | OGV 容量／上限、占用组数／上限，视频和配套遮罩合算一组 |
| OGV 下的 `READY / LOAD`、`HIT / MISS` | 已就绪／待加载组数，以及 OGV 源缓存命中／未命中次数，与上方图片统计独立 |

### Shader

程序已内置多种常用效果，包括灰度、马赛克、模糊及转场等。已覆盖的效果可直接使用，**Shader 自动转换、自动编译默认均关闭**，一般无需开启。

当前内置效果统一放在 `shaders/psv/`，只保留 PC 方案的 33 份实现，使用原效果名称；39 个等价源码版本通过精确哈希共享这些实现。加载顺序为 **精确匹配内置 → 游戏／共享 shader-cache → 已验证等价映射 → 可选实时转换／编译 → PSV 同功能后备**。统一参数描述见 `shaders/psv/parameters.json`，等价表见 `equivalences.json`；代码与参数布局都一致才复用。启动器开启 Shader 自动转换及自动编译后，不同效果可生成独立缓存；默认关闭，首次编译可能暂停加载。其他平台的不同公式不会冒充精确内置匹配，使用 PC 方案后备时会记录近似替代。完整清单见 `shaders/psv/manifest.json`。

| 内置文件 | 效果 |
| --- | --- |
| `reset.cg` | 原图拷贝，不施加颜色特效 |
| `gray.cg` | 灰度 |
| `nega.cg` | 颜色反相 |
| `sepia.cg`、`sepia2.cg` | 褐色调及其变体 |
| `rgb.cg` | 分别调整红、绿、蓝通道 |
| `cadd.cg`、`cmul.cg` | 颜色通道加算、乘算 |
| `add.cg`、`mul.cg`、`screen.cg` | 双纹理加算、乘算、滤色混合 |
| `compbr.cg`、`compbrc.cg` | 取亮混合及其变体 |
| `compdk.cg`、`compdkc.cg` | 取暗混合及其变体 |
| `blend.cg`、`blend2.cg` | 根据图像亮度生成透明度；后者使用阈值规则 |
| `blur_h.cg`、`blur_v.cg` | 水平、垂直高斯模糊 |
| `blur_k.cg`、`blur_kx.cg`、`blur_ky.cg` | 对角双向、水平、垂直 Kawase 模糊 |
| `radial.cg` 及其兼容变体 | 径向模糊的两个源码版本 |
| `mosaic.cg` | 马赛克像素化 |
| `noise.cg` | 噪声位移 |
| `raster.cg` | 波浪位移 |
| `dimhole.cg`、`dimover.cg`、`dimring.cg` | 圆形挖空与扭曲、圆形暗化、圆环高亮 |
| `trapezoid_up.cg`、`trapezoid_dw.cg`、`trapezoid_lt.cg`、`trapezoid_rt.cg` | 向上、下、左、右的梯形变换 |

- **自动转换**：将支持的 HLSL 子集转换成 PSV 使用的 Cg，并非任意 HLSL 都能转换。
- **自动编译**：在 PSV 上将 Cg 编译成 GXP，需要 `ur0:/data/libshacccg.suprx`。
- 外置效果需要原始 Shader 与配套参数、缓存校验信息匹配。**不是单独放入一个任意 `.cg` 或 `.gxp` 就能使用。**
- 缓存保留原始 Shader 的相对目录结构；来源在 `system/shader/pc/`，缓存仍可以位于对应的 `pc/` 路径，不必因为选择 Vita 入口而手工改名。

具体文件结构与开关组合见 [Shader 放置说明](host-direct/SHADER_PLACEMENT.zh-CN.md)。VPK 附带原创“星风观测站”PFS 演示资源；其他测试生成工具仅输出到本地临时目录。

## 操作说明

| 按键 | 功能 |
| --- | --- |
| 十字键 ↑ | Backlog |
| 十字键 ↓ | 继续 |
| 十字键 ← | Quick Save 写入 |
| 十字键 → | Quick Save 读取 |
| SELECT | 自动播放 |
| □ 方块 | 游戏菜单 |
| ○ 圈圈 | 下一页 / 确认 |
| × 叉叉 | 取消 |
| △ 三角 | Backlog |
| L + START | 鼠标右键（功能由游戏设置决定） |

## 已知限制与反馈

- 部分场景切换、资源加载和复杂特效仍有卡顿，持续优化中。
- 不同引擎版本及自定义脚本可能存在兼容性差异。
- Vita3K 与实机的性能表现不同，帧率问题以实机测试为准。

反馈问题时请提供：

1. VPK 的完整版本或对应提交。
2. 实机或模拟器、使用的 CPU／ES4 频率及相关插件。
3. 资源是否缩放、原始与处理后的尺寸，以及视频是否转码。
4. 复现步骤、可复现的存档位置，以及截图或录像中的时间点。
5. 本次运行的 `ux0:/data/art3m1s-gxm/host.log`，请在重新启动程序前复制保存。

## 构建

### GitHub Actions

推送到 `main`、推送 `v*`／`beta*` 标签或向 `main` 提交 Pull Request 时，自动构建 VPK。也可以在 **Actions → Build VPK → Run workflow** 手动触发。

构建完成后，在该次运行的 **Artifacts** 下载 `Art3m1sPSV-VPK-版本号-运行编号`，其中包含带版本号的 VPK、版本记录和 `SHA256SUMS`；保留 30 天。附件与 VPK 使用同一版本号，开发包还包含提交标识。构建日志保留 7 天。流程使用固定的核心子模块提交、VitaSDK 和 Rust nightly，不自动发布 Release，也不增加版本号。

`main` 分支的构建还会提供 `Art3m1sPSV-Release-No-Demo-版本号-运行编号`，包含不带内置 demo 的 VPK、对应的版本记录和 `SHA256SUMS`，也保留 30 天。

`vMAJOR.MINOR.PATCH` 和 `betaMAJOR.MINOR.PATCH` 标签的 GitHub Release 会同时提供标准 VPK 和 `-no-demo.vpk`。Release 中的 `SHA256SUMS` 包含两个 VPK 的校验和。

Linux 环境可使用相同构建入口（需要 `build-essential`、CMake、Python 3、curl、Git、bzip2 和 rustup）：

```sh
git submodule update --init --recursive
export VITASDK="$PWD/build/vitasdk"
bash scripts/ci/install-vitasdk.sh
rustup toolchain install nightly-2026-08-28 --profile minimal --component rust-src
bash scripts/build-linux.sh
```

### 本地 Windows 构建

当前构建流程使用 **Windows PowerShell＋WSL Ubuntu 24.04**，需要 VitaSDK、支持 Vita 目标的 Rust nightly、CMake 和媒体依赖。Shader 源码重新编译还需要相应编译工具。

**构建脚本目前保留了本地工具链路径，并不是下载仓库后即可直接运行。** 请先检查 `scripts/build-native-commands-core.ps1` 中的 VitaSDK／Rust 路径，以及 `scripts/build-native-commands-host.sh` 中的 WSL VitaSDK 路径，并准备 `build/media-sdk/`、`build/tremor/` 等依赖。

先初始化固定版本的核心子模块（更新主项目后也执行一次）：

```sh
git submodule update --init --recursive
```

完整构建入口：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1
```

成功后在 `build/releases/` 生成独立 VPK 与 JSON 校验清单，`latest.json` 指向本次产物。版本跟随当前分支最近的正式 `vMAJOR.MINOR.PATCH` tag；标签后的提交会标记为开发包，构建不会自动增加版本号或创建 tag。

核心回归测试入口：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check-direct-effects-core.ps1
```

测试编译缓存保存在 `build/`，运行日志和汇总保存在 `temp/test-results/core/`。停止相关任务后可删除 `temp/`；备份、唯一资源原件和正式源码不要放进去。

## Credits

感谢以下开源项目。

- [Art3m1s](https://github.com/Alphaly2K/art3m1s) 与 [art3m1s-core](https://github.com/Alphaly2K/art3m1s-core)：本项目的上游宿主与引擎核心。
- 应用图标：基于 [Alphaly2K/art3m1s 的原始 Logo](https://github.com/Alphaly2K/art3m1s/blob/main/assets/branding/art3m1s-logo-v1.png) 调整构图并缩放，适配 PSV 气泡图标。
- [VitaSDK](https://github.com/vitasdk)：PS Vita 开发工具链及平台库。
- [vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK)：PS Vita 运行时 Shader 编译封装。
- [FFmpeg](https://ffmpeg.org/)：音视频解封装、解码及格式转换。
- [Tremor](https://xiph.org/tremor/)：定点 Ogg Vorbis 音频解码。
- [Lua](https://www.lua.org/) 与 [mlua](https://github.com/mlua-rs/mlua)：脚本运行时及 Rust 绑定。
- [asb-decrypt](https://github.com/Alphaly2K/asb-decrypt)：ASB 脚本解密支持。
- [pfs-rs](https://github.com/sakarie9/pfs-rs)：PFS 资源归档处理的基础实现。
- [image](https://github.com/image-rs/image)：图像解码与处理。
- [ab_glyph](https://github.com/alexheretic/ab-glyph)：字体字形解析与光栅化。
- [stb](https://github.com/nothings/stb)：宿主使用的图像及字体工具。
- [cJSON](https://github.com/DaveGamble/cJSON)：JSON 解析。
- [curl](https://curl.se/) / [Mbed TLS](https://www.trustedfirmware.org/projects/mbed-tls/)：后台版本检查的 HTTPS 客户端与 TLS；[Mozilla CA bundle](https://curl.se/docs/caextract.html) 用于证书校验。
- [VOICEVOX:ナースロボ＿タイプＴ](https://voicevox.hiroshiba.jp/product/nurserobo_typet/)：内置 Demo 的日语合成语音。
- [VitaCompanion](https://github.com/devnoname120/vitacompanion) 与 [Vita3K](https://github.com/Vita3K/Vita3K)：实机部署、调试及模拟器测试。

也感谢这些项目的作者、维护者和贡献者。核心沿用的许可证见 [core/LICENSE](https://github.com/DeQxJ00/art3m1s-core-psv/blob/codex/psv/LICENSE)，第三方组件的许可证保留在各自目录中。

### 自动补表

游戏设置中的“自动补表”按游戏保存，默认开启，下次启动生效。开启时允许补齐缺失的平台入口配置和平台表；关闭时不再生成或更新补表。已经生成的文件仍按普通资源读取，不会删除。默认使用所选平台配置的启动宽高；需要覆盖尺寸时，可单独开启下述 INI 或 TBL 开关。

进入游戏前会检查 `system.ini` 当前平台的宽高，以及对应 `system/table/list_<platform>.tbl` 中可静态确认的 `game_width/game_height`。任一处声明的尺寸不是 960×540 或 960×544 时，先提示资源可能尚未适配压缩，确认后才启动游戏，也可返回。TBL 的 `game_scale`、注释和字符串不参与判断；动态表达式、缺失字段或冲突赋值标为无法静态确认，不单独触发提示。检查遵循普通资源读取顺序和自动补表开关，不执行脚本。

游戏设置在“自动补表”后提供“强制 INI 分辨率”和“强制 TBL 分辨率”，均按游戏保存、默认否，下次启动生效。INI 开关仅在启动缓冲中将当前平台 WIDTH/HEIGHT 设为 960×540；TBL 开关仅在读取当前平台主表时附加 game_width/game_height 覆盖，保留 game_scale，不改写原文件。关闭后恢复资源原值。自动补表不再附加强制尺寸，并迁移经过字节验证的旧生成尾段；用户修改过的表不会自动改写。菜单分为两页，使用 L/R 或顶部箭头翻页。
