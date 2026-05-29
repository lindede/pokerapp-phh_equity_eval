# pokerapp-phh_equity_eval 概要设计

## 1. 项目概述

### 1.1 背景与目标

`pokerapp-phh_equity_eval` 是一个命令行工具，用于计算 **2–9 人** 德州扑克（No-Limit Texas Hold'em）手牌权益（Equity）。工具面向 pokerapp 生态中的手牌分析、复盘与批量评估场景，提供精确、可脚本化的权益计算能力。

### 1.2 核心能力

| 能力 | 说明 |
|------|------|
| 原始权益 | 所有玩家手牌已知时，计算各玩家在当前公共牌下的胜率 |
| 平均权益 | 部分玩家手牌未知（`*`）时，对其所有合法组合取平均 |
| 范围权益 | 手牌以范围表达式给出时，对范围内各组合加权或均匀平均 |
| 单次 / 批量 | 支持命令行单次计算与文件批量输入 |
| 多格式输出 | 支持终端打印与人类可读的 JSON |

### 1.3 非目标（首版不做）

- 不支持 Omaha、Short Deck 等其他扑克变体
- 不提供 GUI 或 Web 服务 （后续可扩展）
- 不实现 GTO 求解或策略建议
- 不解析完整 PHH 手牌历史文件（后续可扩展）

---

## 2. 功能需求

### 2.1 权益计算模式

#### 2.1.1 原始权益（Exact Equity）

所有玩家手牌均为具体两张牌（如 `AcAs`、`KkKd`），公共牌可选。

- 若公共牌不足 5 张：对剩余牌堆枚举，计算 **showdown 权益**（含分池/平局）
- 若公共牌为 5 张：直接比牌，无需枚举

#### 2.1.2 平均权益（Wildcard Equity）

未知手牌用 `*` 表示，表示从剩余牌堆中均匀抽取合法两张牌的所有组合，再对结果取平均。

示例：`AcAs,*,*,*,*,*` → Hero 固定 `AcAs`，其余 5 个席位各从未发牌中随机配对手牌，求 Hero 的平均权益。

#### 2.1.3 范围权益（Range Equity）

手牌以 `{...}` 范围列表或范围表达式给出，对范围内各组合计算权益后聚合。

- **均匀权重**：范围内每个组合等权平均（默认）
- 后续可扩展：组合频率权重（如 `{AA:2,KK:1}`）

示例：

```text
AcAs,{AA,KK,QQ,AK},*,*,*,*
```

表示 Hero 为 `AcAs`，对手 1 从 `{AA,KK,QQ,AK}` 中均匀取一组合，其余席位未知。

### 2.2 玩家数量

- 最少 **2 人**，最多 **9 人**
- 手牌列表与 `-h` 参数中的席位一一对应，逗号分隔
- 超出范围或席位与手牌数量不匹配时报错

### 2.3 公共牌（Board）

- 通过 `-b` 指定，0–5 张，格式为连续牌面字符串（如 `5c8s9h` 或 `5c8s9h2dKh`）
- 未指定 `-b` 时视为翻前（0 张公共牌）
- 公共牌与所有已知手牌不得重复

### 2.4 单次与批量

| 模式 | 触发方式 | 说明 |
|------|----------|------|
| 单次 | 命令行直接传参 | 适合交互与脚本单条调用 |
| 批量 | `-f <file>` 或 stdin | 每行一条计算任务，字段以 TAB/空格/逗号分隔（格式见 §4.3） |

批量模式下支持 `--parallel N`（可选，后续实现）控制并发。

### 2.5 输出

| 格式 | 开关 | 说明 |
|------|------|------|
| 文本 | 默认 | 表格化打印各席位权益，含耗时 |
| JSON | `--json` | 结构化输出，便于下游程序消费 |

输出字段（JSON）示例结构：

```json
{
  "mode": "exact",
  "players": 2,
  "board": "5c8s9h",
  "hands": ["AcAs", "KkKd"],
  "equities": [0.872, 0.128],
  "elapsed_ms": 12
}
```

---

## 3. 命令行接口

### 3.1 基本用法

```text
pokerapp-phh_equity_eval.exe <command> [options]
```

首版仅实现 `equity` 子命令。

### 3.2 equity 子命令

```text
pokerapp-phh_equity_eval.exe equity [options]
```

| 选项 | 必填 | 说明 |
|------|------|------|
| `-h, --hands <list>` | 是* | 逗号分隔的手牌/范围/`*`，2–9 项 |
| `-b, --board <cards>` | 否 | 0–5 张公共牌 |
| `-f, --file <path>` | 否 | 批量输入文件；与 `-h` 二选一 |
| `--json` | 否 | JSON 输出 |
| `-q, --quiet` | 否 | 仅输出结果，不打印 banner/进度 |
| `--help` | 否 | 帮助信息 |

\* 使用 `-f` 时可省略 `-h`。

### 3.3 使用示例

```bash
# 原始权益：2 人，翻牌 5c8s9h
pokerapp-phh_equity_eval.exe equity -h AcAs,KsKd -b 5c8s9h

# 平均权益：Hero + 5 个未知对手（翻前）
pokerapp-phh_equity_eval.exe equity -h AcAs,*,*,*,*,*

# 范围权益
pokerapp-phh_equity_eval.exe equity -h AcAs,{AA,KK,QQ,AK},*,*,*,*

# JSON 输出
pokerapp-phh_equity_eval.exe equity -h AcAs,KkKd -b 5c8s9h --json

# 批量文件
pokerapp-phh_equity_eval.exe equity -f tasks.txt --json
```

### 3.4 退出码

| 码 | 含义 |
|----|------|
| 0 | 成功 |
| 1 | 参数错误 / 用法错误 |
| 2 | 输入解析错误（非法牌面、重复牌、范围为空等） |
| 3 | 运行时错误（内存不足等） |

---

## 4. 输入规范

### 4.1 牌面编码

- 点数：`2–9`, `T`, `J`, `Q`, `K`, `A`（大小写不敏感，内部统一为大写）
- 花色：`c`(clubs), `d`(diamonds), `h`(hearts), `s`(spades)（大小写不敏感）
- 一张牌 = 点数 + 花色，如 `Ac`, `Td`, `2h`
- 一手牌 = 连续两张牌，如 `AcAs`, `KdQh`（顺序无关，解析时规范化）

### 4.2 范围表达式

范围语法在 pokerapp 生态内保持一致，首版支持如下：

| 语法 | 含义 | 示例展开 |
|------|------|----------|
| `*` / `all` | 全部合法手牌（排除与已知牌冲突者） | — |
| `{A,B,C}` | 显式枚举 | `{AA,KK}` → AA, KK |
| `KQo+` | 同类型牌型及更强 | KQo, KJo, KTo, … |
| `K5s` … `KAs` | 同花连张区间 | K5s, K6s, …, KAs |
| `A2s+` | 同花连张从 A2s 到 AKs | A2s, A3s, …, AKs |
| `-22` | 排除 22，等价于 `33+` | 33, 44, …, AA |
| `33+` | 对子 33 及以上 | 33, 44, …, AA |
| `AKo` | 特定非同花 | AKo |
| `AKs` | 特定同花 | AKs |
| `AK` | 同花 + 非同花 | AKs, AKo |

**解析规则：**

1. 范围展开后不得与已知手牌、公共牌冲突；冲突组合自动剔除
2. 空范围 → 报错
3. `{...}` 内可嵌套范围表达式（如 `{AA,KQo+}`）
4. 多个范围项以逗号分隔，展开后合并去重

### 4.3 批量输入格式

每行一条任务，支持两种格式：

**格式 A（推荐）：**

```text
<hands> [<board>]
```

示例：

```text
AcAs,KkKd 5c8s9h
AcAs,*,*,*,*,*
AcAs,{AA,KK,QQ,AK},*,*,*,* 2c3d4h
```

**格式 B（CSV）：**

```text
hands,board
AcAs,KkKd,5c8s9h
```

- 以 `#` 开头的行为注释
- 空行跳过

---

## 5. 系统架构

### 5.1 模块划分

```text
pokerapp-phh_equity_eval/
├── src/
│   ├── main.cpp              # 入口、子命令分发
│   ├── cli/
│   │   ├── parser.cpp        # 命令行与批量文件解析
│   │   └── output.cpp        # 文本 / JSON 格式化输出
│   ├── card/
│   │   ├── card.h            # 牌面表示（bit / enum）
│   │   └── deck.cpp          # 牌堆、发牌、冲突检测
│   ├── range/
│   │   ├── range_parser.cpp  # 范围语法解析与展开
│   │   └── range.h
│   ├── eval/
│   │   ├── hand_evaluator.cpp # 7 张牌选最优 5 张、比牌
│   │   └── equity_calc.cpp    # 权益枚举 / 聚合
│   └── util/
│       └── timer.h
├── tests/
├── CMakeLists.txt
└── PD.md
```

### 5.2 数据流

```mermaid
flowchart LR
    CLI[CLI 解析] --> Parse[手牌/范围解析]
    Parse --> Expand[范围展开]
    Expand --> Validate[合法性校验]
    Validate --> Calc[权益计算引擎]
    Calc --> Out[输出格式化]
```

### 5.3 核心算法

#### 5.3.1 比牌评估

- 使用查表或 bitboard 方式评估 7 选 5 最优牌型
- 牌型等级：高牌 < 一对 < 两对 < 三条 < 顺子 < 同花 < 葫芦 < 四条 < 同花顺
- 平局按踢脚牌逐位比较；完全平局则权益均分

#### 5.3.2 权益计算策略

| 场景 | 策略 |
|------|------|
| 5 张公共牌 + 全部已知手牌 | 直接比牌，O(n) |
| 公共牌 < 5，全部已知手牌 | 枚举剩余牌堆发完公共牌，精确计算 |
| 含 `*` 或范围 | 枚举未知席位的手牌组合（剪枝：对称性、冲突牌剔除） |

**性能目标（参考）：**

- 2 人翻前精确枚举：< 50 ms
- 6 人含 1 个范围（~50 组合）翻前：< 500 ms
- 9 人全 `*` 翻前：组合爆炸，首版允许较慢或提示用户缩小范围

#### 5.3.3 范围聚合

对范围模式：

```text
Equity(Hero) = Σ (weight_i × Equity(Hero vs combo_i)) / Σ weight_i
```

默认 `weight_i = 1`（均匀）。

---

## 6. 技术要求

### 6.1 构建与语言

| 项 | 要求 |
|----|------|
| 构建系统 | CMake ≥ 3.20 |
| 语言标准 | C++20 |
| 编译器 | GCC / G++（MinGW 或 Linux 均可） |
| 依赖 | 首版零第三方运行时依赖；测试可用 GoogleTest（FetchContent） |

### 6.2 CMake 目标

```cmake
cmake_minimum_required(VERSION 3.20)
project(pokerapp-phh_equity_eval VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
```

产出物：

- `pokerapp-phh_equity_eval`（Windows 下为 `.exe`）
- 可选静态链接，便于单文件分发

### 6.3 编码规范

- 源文件 UTF-8
- 命名：类型 `PascalCase`，函数/变量 `snake_case`
- 错误信息输出到 `stderr`，结果输出到 `stdout`（便于管道）

### 6.4 平台

- 首版目标：**Windows x64**
- 架构上保持跨平台（无 WinAPI 硬依赖）

---

## 7. 错误处理

| 类型 | 示例 | 处理 |
|------|------|------|
| 参数缺失 | 未提供 `-h` 且无 `-f` | 打印用法，exit 1 |
| 非法牌面 | `Ax`, `1c` | 明确报错位置，exit 2 |
| 重复牌 | Hero `AcAs` + board `Ah` | exit 2 |
| 玩家数越界 | 1 人或 10 人 | exit 2 |
| 范围为空 | `{22}` 且 22 已被占用 | exit 2 |
| 批量行格式错误 | 列数不对 | 报告行号，跳过或整体失败（可配置 `--strict`） |

---

## 8. 测试计划

| 类别 | 内容 |
|------|------|
| 单元测试 | 牌面解析、范围展开、比牌评估（已知牌型对照） |
| 回归测试 | 与现有 poker 权益计算器对照（如 Equilab / PPT 抽样点） |
| CLI 测试 | 示例命令端到端，对比 golden JSON |
| 边界测试 | 2 人/9 人、0/5 张公共牌、全 `*`、空范围、重复牌 |

---

## 9. 版本规划

### v0.1.0（MVP）

- [ ] `equity` 子命令：原始权益、`*` 平均权益、显式 `{...}` 范围
- [ ] 范围语法：`+` 后缀、`-` 排除、同花/非同花缩写
- [ ] 文本 + JSON 输出
- [ ] 批量文件 `-f`
- [ ] Windows 构建与基本测试

### v0.2.0（增强）

- [ ] 范围权重
- [ ] `--parallel` 批量并发
- [ ] PHH 文件输入适配
- [ ] 性能优化（位运算查表、组合剪枝）

---

## 10. 术语表

| 术语 | 英文 | 说明 |
|------|------|------|
| 权益 | Equity | 玩家在摊牌时赢得底池的期望比例（含平局分池） |
| 原始权益 | Exact Equity | 所有手牌已知时的精确权益 |
| 平均权益 | Average / Wildcard Equity | 未知手牌对所有合法组合取平均 |
| 范围 | Range | 一手或多手牌的集合表示 |
| 公共牌 | Board / Community Cards | 翻牌、转牌、河牌共最多 5 张 |

---

## 附录 A：CLI 帮助草案

```text
Usage: pokerapp-phh_equity_eval equity [options]

Calculate Texas Hold'em hand equities for 2-9 players.

Options:
  -h, --hands <list>    Comma-separated hands/ranges/wildcards (2-9 seats)
  -b, --board <cards>   Community cards (0-5), e.g. 5c8s9h
  -f, --file <path>     Batch input file (one task per line)
      --json            Output in JSON format
  -q, --quiet           Suppress non-result messages
      --help            Show this help

Examples:
  equity -h AcAs,KkKd -b 5c8s9h
  equity -h AcAs,*,*,*,*,*
  equity -h AcAs,{AA,KK,QQ,AK},*,*,*,*
```
