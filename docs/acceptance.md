# MazeLab Ultimate 验收记录

最终回归通过全部 38 项测试，其中包含 28 项核心测试。关闭 GUI 独立构建时 28 项也全部通过。存档改为最后提交记录文件并回读核验后，编辑、手动通关、实验、重读与查询联测额外连续通过 5 次。本机启动脚本的窗口冒烟检查通过。

本次 301×301 测试收到 168 次事件循环探针回调，最大间隔 88 ms，双图各扩展 496 个状态。

在 Windows、Qt 6.8.0、MinGW 13.1 上使用 Ninja 构建并由 CTest 运行。表中名称对应 CTest 的测试项。界面测试使用临时数据目录，独立于用户的历史记录。

| 序号 | 验收要求 | 核验方式 |
|---|---|---|
| 1 | 不同尺寸生成 | maze.dfs、maze.prim、maze.kruskal 核对奇偶尺寸、长条、非方形、固定种子、树边数和事件重放 |
| 2 | 三模式运行 | maze.layout、solver.factory、ui.window 切换模式，验证地图及适用算法 |
| 3 | 三模式地图和双面板 | ui.canvas、ui.playback、ui.window 检查图像变化、双图与独立面板 |
| 4 | 实际扩展数和队列、栈 | ui.metrics 逐步核对事件，solver.bfs、solver.dfs 另行核对顺序和深度 |
| 5 | 加权最优 | solver.dijkstra、solver.astar 分别与独立费用计算对照，涵盖短而昂贵和长而便宜的路径 |
| 6 | 钥匙和门 | maze.board、solver.factory、module.manual、ui.tools 检查关门、折返、拾钥和撤销 |
| 7 | 真正搜索 | 五个 solver 独立测试逐格复核相邻、费用和持钥状态，覆盖无解与零步 |
| 8 | 暂停、继续、单步 | ui.playback、ui.window 验证暂停后计数不变、单步加一、续跑及重置 |
| 9 | 算法比较 | ui.reports、ui.integration 验证同图、多尺寸、保存、查询、排序和复验 |
| 10 | 自研结构 | structures 下九项测试，覆盖八种必需结构和并查集；代码位于 src/structures |
| 11 | 交互响应 | ui.window 以 16 ms 探针观察 301×301 生成及双图运行，要求最大间隔低于 500 ms，详细数值见测试日志 |
| 12 | 独立算法及测试 | src/generation、src/solver、src/experiment 下的算法分别由 tests/generation、tests/solver、tests/modules 覆盖 |

## 课堂演示

1. 经典迷宫中打开双图，单步数次，观察 BFS 层数和 DFS 深度。运行后暂停，确认计数停止，再继续。
2. 钥匙与门模式进入手动探索，取得钥匙后按退格撤销，检查持钥状态。完成后保存并进入历史记录查看路线。
3. 加权模式编辑水域和成本，运行实验室的全部算法。按步数和成本分别升序观察。随机布局可能得到相同最优路径，固定差异样例可通过 solver.bfs 和 solver.dijkstra 演示。
4. 从历史记录按编号二分查询，选择记录载入原图。修改默认尺寸，重启检查设置。

性能指标受设备与系统负载影响。搜索的耗时是计算时间，手动探索的耗时从进入探索窗口起计至到达终点。
