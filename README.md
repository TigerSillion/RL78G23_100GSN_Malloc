# RL78/G23 内存侦探：5 次 malloc，336 字节的堆究竟去了哪里？

[English](README.en.md) · [实际 C 程序](src/RL78G23_100GSN_Malloc.c) · [历史 MAP](HardwareDebug/RL78G23_100GSN_Malloc.map)

假设你的 MCU 有 48 KiB RAM，却在一次 `malloc(100)` 时返回 NULL。第一反应可能是「内存没了」。但 RAM、堆、堆中剩余可用块，其实是三个不同的概念。

这个 RL78/G23 工程的有趣之处，是把问题缩小到 **336 字节**：连续申请 5、15、30、50、100 字节，给每块内存写上不同的数字，再让调试器带我们去看内存。没有 RTOS、没有串口协议、没有复杂业务逻辑。它很适合第一次弄清楚 CC-RL 的堆是怎么来的、MAP 文件怎么看，以及为什么「指针改了」不等于「内存释放了」。

> 本文以当前主分支源代码和仓库中 2025-10-06 16:07:44 的历史链接 MAP 为证据。没有重新编译、烧录或测量返回的五个指针。图中申请顺序来自程序；堆块的具体排列、元数据长度与返回地址必须实测。历史文档仍保留，但不能把其中未实现的功能当成现有功能。

## 1. 先分清三件事：芯片 RAM、静态堆区、malloc 的有效负载

![历史 MAP 中堆区和变量的位置](docs/heap-map-zh.svg)

硬件选的是 R7F100GSNxFB（RL78/G23、128 引脚）；瑞萨 [数据手册](https://www.renesas.com/en/document/dst/rl78g23-datasheet-rev140#page=3) 给出的 GSN 容量是 768 KiB Code Flash、8 KiB Data Flash、48 KiB RAM。这不意味着 C 库的 malloc 能申请 48 KiB。

从 [应用源代码第 38–42 行](src/RL78G23_100GSN_Malloc.c#L38-L42) 看，真正给分配器的空间由这两个符号提供：

```c
#define SIZEOF_HEAP 0x150
char _REL_sysheap[SIZEOF_HEAP];
size_t _REL_sizeof_sysheap = SIZEOF_HEAP;
```

0x150 = 1×256 + 5×16 = 336 B。旁边旧注释里「0x100 = 256 字节」是过时的，不是实际宏。CC-RL [malloc 参考](https://tool-support.renesas.com/autoupdate/support/onlinehelp/csp/V6.00.00/CS%2B.chm/Compiler-CCRL.chm/Output/cd_Lib_func102.html) 描述默认堆为 0x100 字节，应用可用上述符号另行设置，堆数组要位于偶数地址。库函数只在这段指定的堆内管理空间，而不是看到整个 RAM 都空闲就自动扩大堆。

### 用 MAP 证明它真的被链接进去了

历史 [MAP 段表](HardwareDebug/RL78G23_100GSN_Malloc.map#L41-L83) 显示：

| 段 / 符号 | 地址范围（含末地址） | 大小 | 意义 |
|---|---|---:|---|
| .bss / __REL_sysheap | 0xF3F00–0xF404F | 0x150 = 336 B | 库要管理的堆区 |
| .dataR | 0xF4050–0xF4083 | 0x34 = 52 B | 已初始化的全局变量和库数据 |
| __REL_sizeof_sysheap | 0xF4050–0xF4051 | 2 B | 运行时堆大小参数 |
| g_addr1 … g_addr5 | 0xF405C–0xF4065 | 10 B | 五个 uint16_t 观察值 |
| g_done_sig | 0xF4076–0xF4079 | 4 B | 流程结束标志 |
| _REL_mdata | 0xF407A–0xF4083 | 10 B | 库的全局管理数据；不是每个分配块的头部大小 |

MAP 的 RAMDATA = 0x184 = 388 B，正好 336 + 52；不等于 CPU 全部 RAM 已用 388 B，更不包含本实验运行时最大栈深度。符号和数值来自 [MAP 233–295 行](HardwareDebug/RL78G23_100GSN_Malloc.map#L233-L295)。`_REL_sysheap` 在 C 里的名字前面被汇编/链接器再加一个下划线，不是两个不同的堆。

启动代码也值得看：[cstart.asm 中的 BSS 清零及 ROM 数据拷贝分支](src/smc_gen/r_bsp/mcu/all/cstart.asm#L198-L250)。默认未初始化的静态数组属于 BSS，初始化数据从 ROM 到 RAM。堆底层存储启动时可能为零，但这不意味着每次 malloc 返回的用户区都会自动清零。malloc 的接口本身不负责初始化。

## 2. 五次分配，到底做了什么？

![申请顺序、内存负载与指针寿命](docs/allocation-flow-zh.svg)

看 [main 函数](src/RL78G23_100GSN_Malloc.c#L68-L118) 和 [参数定义](src/RL78G23_100GSN_Malloc.c#L44-L65)。默认序列不是五次相同大小的申请，而是：

| 次序 | 请求 B | 写入单字节 | 累计请求 B | 如果该次返回 NULL |
|---:|---:|---|---:|---:|
| 1 | 5 | 0x01 | 5 | 101 |
| 2 | 15 | 0x02 | 20 | 201 |
| 3 | 30 | 0x03 | 50 | 301 |
| 4 | 50 | 0x04 | 100 | 401 |
| 5 | 100 | 0x05 | 200 | 501 |

五个请求全部成功，总有效负载 200 B，理论上的「堆区减去有效负载」为 136 B。请不要直接把它当剩余可 malloc 的 136 B。这还没扣除块管理信息、对齐及可能的不可用尾巴；库的具体算法没有源码或实测依据，不应猜出实际地址或精确开销。

实际代码的节奏是 malloc → 判空 → 保存指针的观察值 → memset → NOP。第一次与第二次的 `free(p)` 都被注释掉了，后面也没有 free。p 被新的返回地址覆盖，但此前申请的对象仍处于 allocated 状态。它是一次故意留下五块对象的观察实验，不是可重复执行的动态内存管理模块。

**三个容易被骗的变量：**

- `g_done_sig == 0x00A55A23`：只说明到达 END，失败分支也会设置它。
- `g_write_ok` / `g_mis_cnt` / `g_sum_w` / `g_sum_r`：现有程序没有读回比较，也没赋测试结果，默认值不是 PASS。
- `g_reused`：现有程序没有 free 后再申请相同大小，也没有计算地址复用。因此它不验证 free/reuse。

真正完成五次申请的最低判据是 END 标志出现、`g_fail_code == 0`、五个返回值均非空，并用 Memory 窗口独立检查五段数据是否是应有图案。仍然不是长时间内存可靠性测试。

### RL78 的 16 位指针为什么显示不出 0xF3F00？

官方 malloc 原型返回 near 数据指针；本项目 MAP 链接的是 `malloc_n.lib` 。RL78 的 near 数据访问位于最高 64 KiB 地址窗（注意 [CC-RL near 区段定义](https://tool-support.renesas.com/autoupdate/support/onlinehelp/csp/V4.01.00/CS%2B.chm/Compiler-CCRL.chm/Output/cd_FUNCTION3.html) 中 0xF0000–0xFFE1F 是普通 near 区，SADDR 和保留区域不能都当作可用 RAM；另见 [CC-RL 编程技术，内存模型](https://www.renesas.com/en/document/apn/rl78-family-c-compiler-cc-rl-programming-techniques-rev110#page=13)）。例如假设观察到的 16 位值为 0x3F10，在 near RAM 上对应物理地址 0xF3F10。这只是演算，不是本工程真实返回值。

在调试器里首先观察带类型的 p，再核对 MAP 的堆区边界；不要把 uint16_t 转换用于任意 far 指针或把低 16 位直接当绝对地址。若更改内存模型和库，重新核查指针类型和链接布局。

## 3. 复现环境：不要被旧模板带偏

| 项目 | 当前仓库的证据 |
|---|---|
| IDE / 工程 | e² studio CDT managed build；HardwareDebug / Debug 两配置，历史 MAP 路径含 202307（不能证明当前 IDE 版本） |
| MCU | R7F100GSNxFB，RL78-S3；128-pin G23；实际 PCB、供电电压无记录 |
| CC-RL | .cproject 两配置 v1.12.01；C99；历史 linker V3.05.00 |
| 时钟 | Smart Configurator: HOCO → fMAIN → fCLK = 32 MHz，子时钟不启用 |
| 堆 | 0x150 B，实际宏为准；HardwareDebug MAP 包含 malloc_n.lib |
| HardwareDebug | 历史 .abs、.x、.map；保存的 launch 是 RL78 serial debug，指定 COM21（不是所有电脑都相同） |
| Debug | 保存的 launch 是 RL78 simulator；需本机有相应模拟器与工具链，未做本次验证 |

证据见 [.cproject](.cproject#L14-L71)、[链接设置](.cproject#L108-L127)、[时钟配置](RL78G23_100GSN_Malloc.scfg#L96-L138)、[HardwareDebug launch](RL78G23_100GSN_Malloc%20HardwareDebug.launch)、[Simulator launch](RL78G23_100GSN_Malloc%20Debug.launch) 和 [历史 linker 选项与库](HardwareDebug/RL78G23_100GSN_Malloc.map#L25-L40)。

1. 安装可用的 e² studio 和 CC-RL，导入 Existing Projects into Workspace，选择目标器件、工具链、HardwareDebug 或 Debug。检查 device file 与库的路径是否适合本机。
2. 保留原工程，先在原配置下 clean/build。不要直接重新生成 SMC 把原始配置覆盖掉；不要把旧二进制当作本次编译成功。
3. 硬件调试时使用与实物板匹配的连接和电压，按真实环境重新选串口或支持的调试器；模拟器不需要实际板。不能把历史 COM21 当作你的电脑端口。
4. 停在 main 入口（不要在 malloc 内任意改元数据），Watch 添加参数、地址、失败码、结束标志。源程序的 NOP 可用作观察点。
5. 单步完成每次申请和 memset 后，记录 p、g_addrN 和对应物理地址，Memory 窗口显示 n 字节。同一对象区间不得与此前仍存活的对象重叠，也不能超出实际 MAP 的堆边界。最后停在 END 后循环，检查五次数据。

旧 [E2S_Debug_Setup.md](E2S_Debug_Setup.md)、[malloc_test.h](src/malloc_test.h)、[malloc_test_config.h](src/malloc_test_config.h) 和 [malloc_test.mk](malloc_test.mk) 是有用的早期规划，但包含 8 KiB RAM/128 KiB Flash、20 MHz、约 6 KiB 堆和九项测试、串口输出等建议。当前入口只包含三个标准库头，而未包含这两个测试头；历史 MAP 不含九项测试接口，也不是用该 makefile fragment 的 6144 B 堆。保留旧设计资料作为扩展参考，不把规划与实现混在一起。若要的确运行九项测试，需要补齐实现、配置和验证。当前 .cproject 与当前源/MAP 是第一证据。

历史 [trash](trash) 中有 2025-10-06 四份生成代码快照，120 个文件中 119 个内容与当前对应文件相同。仅最早的 BSP 配置头中软件延时 API 和副时钟选项不同；不是四种 malloc 实现。这些自动生成历史文件保留不动。

## 4. 自己动手的实验：让每一步都能被观察

第一轮先不改代码，记录以下表格。这里故意不填猜出来的地址。

| 次序 | 请求大小 | p（调试器实际读数） | 实际物理区间 | 图案匹配 | 备注 |
|---|---:|---|---|---|---|
| 1 | 5 | 待记录 | 待记录 | 待验证 | |
| 2 | 15 | 待记录 | 待记录 | 待验证 | |
| 3 | 30 | 待记录 | 待记录 | 待验证 | |
| 4 | 50 | 待记录 | 待记录 | 待验证 | |
| 5 | 100 | 待记录 | 待记录 | 待验证 | |
| END | - | - | - | 待验证 | g_fail_code / g_done_sig |

在实验副本中再尝试：

- **堆不足：** 在 main 之前把某次请求改成大于 336 B（例如 337），或者修改宏重新构建，并观察是哪一项首先为 NULL。预期失败码与上表对应；结束标志仍然会设置。不可访问 NULL 指针。
- **复用：** 改成两次相同的 30 B 请求，保留第一块的指针，写入并验证后 free，再重新 malloc 30 B。只比较新指针与历史地址记录；不允许读写已经释放的对象。地址不相同不代表 free 失败，库可选择不同块。
- **碎片：** 在独立实验中持有 A/B/C，再释放 B；观察理论总空闲量并不等于最大连续空闲块。若要定量验证，检测返回的块边界、最大可成功请求大小、对齐和对象是否仍存活。当前代码没有统计碎片率或分配耗时。
- **可靠性：** 分配后自行写入和逐字节比较，失败时保留返回码、请求大小、MAP 和工具版本。长期/中断场景不能直接照搬本实验：需要确定库可重入性、分配策略、失败恢复、是否应静态分配以及最坏执行时间。

### 常见排查

| 看到的现象 | 优先核对什么 |
|---|---|
| malloc 第一次就 NULL | `_REL_sizeof_sysheap` 的实际值、库是否正确链接、堆首地址对齐、请求是否为零 |
| MAP 的堆不是 336 字节 | 源中的宏、所选构建配置、实际加载的二进制和 MAP 时间是否对应 |
| 两个地址相差超过请求 B 数 | 对齐和元数据可能增加距离；不要认为多出的字节可任意改写 |
| 地址不断变小/变大 | 先记录实际返回地址和库版本；不能凭方向推断具体分配器实现 |
| 五项值都不变 | 是否停在 main 前、旧符号或未执行；用断点确认执行路径 |
| g_done_sig 正确，但数据错误 | 失败码、实际内存窗口、分配范围及写入长度；不是读回自检通过 |
| free 后数据还在 | 释放只是把对象归还给 allocator，不是保证擦除；更不能继续用它 |

这个小工程的价值正是把 malloc 抽象拆成可观察的芯片行为：**配置决定堆在哪里，库决定哪个块能用，C 代码决定谁拥有它，调试器告诉你到底发生了什么。** 保持这些边界清楚，再去扩展更复杂的测试，会省下很多排查时间。

---

当前文档依据源码基线 `bd7b26596d47f2e6336dac899232d71a112ebdc1`、历史 MAP 以及上述瑞萨官方技术文档。保留原工程、原始资料和版权声明；本文仅增加说明与原创 SVG，不改变固件、库或授权条件。
