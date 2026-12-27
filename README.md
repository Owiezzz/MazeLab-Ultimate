# MazeLab Ultimate

C++17 数据结构课程设计 · 第六阶段整合与验收

[十二项验收对照与演示步骤](docs/acceptance.md)

## 使用入口

- 首页提供三种模式入口和最近五条记录。左侧导航可进入实验室、历史记录及设置。
- 手动探索使用方向键移动，退格或撤销按钮退回一步。到达终点后点击保存，历史记录可查看实际路线。
- 在“端点与地形编辑”中选择工具并单击通道。加权模式可修改四类成本。应用修改后重置当前搜索。保存和读取按钮使用 .maze 文件。
- 实验室运行当前地图或加入三种尺寸，批次结束后自动保存地图、统计和路线。选择历史记录后可查看路线或载入原图。二分查询输入完整编号，顺序查询可输入模式或算法名。
- 设置保存默认尺寸、生成算法和动画速度。Windows 默认数据目录为 Qt AppLocalDataLocation，通常在 %LOCALAPPDATA% 下的 mazelab_app 目录，包含 settings.ini 和 history。

## 构建和启动

需要 CMake 3.21 或更新版本、C++17 编译器和与其 ABI 匹配的 Qt 6 Widgets 开发包。以下命令在工程根目录运行，采用 Ninja 单配置构建。在 Windows PowerShell 中，将 Qt 安装的 bin 目录加入 PATH，并将 CMAKE_PREFIX_PATH 指向同一套 Qt 的安装前缀。

```powershell
$qtPrefix = 'C:/Qt/6.8.0/mingw_64'  # 替换为实际路径
$toolBin = 'C:/Qt/Tools/mingw1310_64/bin'  # Qt 配套编译器
$env:PATH = "$toolBin;$qtPrefix/bin;$env:PATH"
cmake -S . -B build -G Ninja "-DCMAKE_PREFIX_PATH=$qtPrefix" "-DCMAKE_CXX_COMPILER=$toolBin/g++.exe"
cmake --build build
ctest --test-dir build --output-on-failure
./build/mazelab_app.exe
```

本次工作区的 Qt 前缀为工程根目录下的相对路径 `../../work/6.8.0/mingw_64`，配套编译器位于 `D:/MazeLab-build-tools/Tools/mingw1310_64/bin`。在本机复用时可令 `$qtPrefix = (Resolve-Path ../../work/6.8.0/mingw_64).Path` 并替换上述工具目录。

独立构建和测试核心库：

```shell
cmake -S . -B build-core -G Ninja -DMAZELAB_BUILD_GUI=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

## 模块与协作接口

| 负责人 | 目录 | 交付约定 |
|---|---|---|
| A | src/maze、src/generation | 一次生成操作返回格子增量；最终地图通过共享只读快照交给搜索与 UI。移动规则统一检查墙、边界和门，计算进入格费用。 |
| B | src/core、src/solver | 搜索输入为快照与算法；step 返回一次扩展的变化与指标；result 区分尚未完成、有解、无解。 |
| C | src/simulation、src/experiment、src/storage、src/ui | 调度控制、实验、记录和 Qt 界面。地图读写由 A 实现存储接口，实验记录由 C 实现。 |
| 三人 | src/structures、tests | [自研数据结构与边界约定](src/structures/README.md)，每项均有独立测试。 |

通过 `createGenerator(config)` 创建生成会话。Qt 界面使用 Widgets 和 Concurrent，测试需要 Qt Test。地图存档仍由核心接口提供。核心库不链接 Qt。

## 实时可视化

选择模式后自动生成地图。宽高可设置为 5 至 301 格，调整后点击“重新生成”。工作线程完成生成与校验，画布按生成事件顺序回放。滚轮缩放，拖动平移，双击适应窗口。加权地图在已搜索的非普通地形格右下角保留原色标记，放大可见。

选择算法并点击“开始”，或从就绪状态点击“单步”。暂停后可以继续或逐步推进。滑块调节目标搜索速度，每秒 1 至 640 步。高速时合并绘制，每次计时器回调按 7 毫秒预算检查是否继续下一步。重置保留原图，切换算法或双图视图会重建搜索会话。

双图模式左侧 BFS、右侧 DFS 共享地图，各自保留搜索现场和统计。单步同时推进所有尚未结束的会话。算法耗时仅统计核心搜索计算，界面刷新和等待时间不计入。通过 `ctest --test-dir build -R "ui[.]" -V` 复测画布、面板、控制器、窗口交互、事件循环响应和启动。

## 单步寻路

用 `auto session = createSearch({snapshot, Algorithm::AStar});` 绑定有效快照。每次调用 `session->step()` 扩展一个有效状态。暂停调用即可保留现场，继续时复用同一对象，重置时重新创建会话。多个会话可共享快照。

- 首次事件包括起始入队。按顺序应用 frontierChanges，使用方向、坐标和持钥标记作为键。expanded 是当前扩展状态，depth 是从本侧根节点到它的父链长度。
- metrics 包含累计扩展数、有效前沿数、峰值和累计计算耗时。计时覆盖单步内部搜索和路径重建，排除构造、两次调用间隔和绘制。双向 BFS 另提供反向扩展数与前沿数，正向值由总数减去反向值得到。
- BFS 和经典模式的双向 BFS 保证步数最少。DFS 用栈优先深入，返回实际发现的路径。Dijkstra 按 g 出堆，A* 按 f = g + h 出堆，h 为曼哈顿距离乘以最低地形单价。两者在正权四邻接地图上保证最低成本。堆中的过期项会被跳过。
- 运行中 result() 为空。Solved 后路径包含两端，起点免费，步数等于路径节点数减一。Exhausted 表示无解，路径为空，步数和费用无值。终态继续调用 step() 不再增加计数。

运行 `ctest --test-dir build-core -R "solver[.]" --output-on-failure` 可复测五个算法及公开接口联测。

## 生成与存档

地图宽高为实际格数，均须为正。生成与读档限制为 100 万格，防止错误尺寸导致过量分配。默认端点为左上角与右下角，可指定界内坐标。偶数尺寸会保留末端墙格，并为端点接入通道。相同工具链下使用相同配置和种子可复现布局。

从全墙画布开始按顺序应用每次 `step()` 的 changes。DFS 用自研栈保留递归回溯现场，Prim 随机取边界边，Kruskal 打乱候选边并用并查集排除环。每次接入一条树边。最后一步接入端点，设置钥匙、门或地形，补开通道并验证。complete 为真后用 result() 取得只读快照。大图的收尾验证和地形批次在第五阶段应交给工作线程。

extraPassages 表示额外开墙数量上限。钥匙模式只允许关门时能到钥匙且不能到终点的布局。若当前骨架和端点无法布置独立的钥匙与必经门，生成抛出 invalid_argument。经典与加权模式支持起终点相同。

`MapFile::save(path, *snapshot)` 校验后在同一父目录写临时文件并重命名提交。load(path) 返回已验证的只读地图。MAZELAB 1 文本格式保存地图版本、模式、尺寸、端点、四项成本和逐行格子，每格三位数字依次表示墙、地形、特殊元素。版本号在生成进程内递增，跨进程记录需结合地图 ID。存档保存实际布局，生成参数由调用方另行保留。

运行 `ctest --test-dir build-core -R "maze[.]" --output-on-failure` 可复测本阶段六个模块。

坐标原点在左上，二维索引顺序为 y、x。搜索按完整状态区分是否持钥，距离和路径成本从零开始；双向搜索事件带有方向。暂停和继续保留会话，重置绑定原地图。实时数据显示由后续真实搜索事件驱动。

## 验收入口

- `core.contract` 检查 15 种模式与算法组合，以及四种地形的默认费用。
- `ctest --test-dir build-core -R structures --output-on-failure` 单独运行九项数据结构测试。
- `ui.startup` 运行 `mazelab_app --smoke-test`，进入事件循环，检测窗口可见且原生窗口已暴露，随后自动退出。桌面启动验证需要可用的图形会话。
