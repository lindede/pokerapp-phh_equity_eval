# pokerapp-phh_equity_eval

德州扑克（Texas Hold'em）手牌权益计算命令行工具，支持 **2–9 人**、精确枚举与蒙特卡洛（MC）两种算法，适用于手牌分析、脚本调用与批量评估。

## 功能

- **原始权益**：所有玩家手牌已知时的精确胜率
- **平均权益**：对手手牌为 `*` / `ALL` 时，对合法组合取平均
- **范围权益**：支持 `{AA,KK,AK}`、`A2s+`、`33+`、`-22` 等范围语法
- **精确枚举**：基于 [PokerStove](https://github.com/andrewprock/pokerstove) `peval` + `penum`，小局面毫秒级完成
- **蒙特卡洛**：`-m N` 采样，适合 `ALL` / 多 wildcard 等大局面
- **多种输出**：文本、JSON、脚本友好 `-c` 模式

## 构建

### 环境要求

- CMake ≥ 3.20
- C++20 编译器（推荐 MSYS2 UCRT64 + GCC）
- Windows x64（亦可在 MSYS2 环境下交叉使用）

### MSYS2 构建（推荐）

```bash
cmake --preset msys2-ucrt64
cmake --build --preset msys2-ucrt64 -j4
```

产物：`build/pokerapp-phh_equity_eval.exe`

### Visual Studio Code / Cursor

按 `Ctrl+Shift+B`，选择 **build (MSYS2 UCRT64 Release)**。

### 可选：单元测试

```bash
cmake --preset msys2-ucrt64 -DBUILD_TESTS=ON
cmake --build --preset msys2-ucrt64 -j4
ctest --test-dir build
```

## 快速开始

```bash
# 原始权益：2 人，翻牌 5c8s9h
pokerapp-phh_equity_eval.exe equity -h AcAs,KcKd -b 5c8s9h

# 脚本调用：仅输出权益百分比
pokerapp-phh_equity_eval.exe equity -h AcAs,KcKd -c
# 81.946% 18.054%

# 脚本调用：权益 + 玩家1牌型分布 + 被击败时对手牌型分布
pokerapp-phh_equity_eval.exe equity -h Ts9d,ALL,ALL,ALL --hd-bhd -m 100000
# 权益1 权益2 权益3 权益4  玩家1十类牌型%...  击败玩家1时对手十类牌型%...

# 当前成牌（解说/防幻觉）：确定性牌型，不是 runout 分布
pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h
# 一对
pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h --with-draws
# 一对 听花
pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h --json --with-draws

# wildcard 大局面：蒙特卡洛 10 万次
pokerapp-phh_equity_eval.exe equity -h AcAs,ALL -m 100000

# JSON 输出
pokerapp-phh_equity_eval.exe equity -h AcAs,KcKd --json
```

## 命令行

### `equity`

```text
pokerapp-phh_equity_eval.exe equity [options]
```

| 选项 | 说明 |
|------|------|
| `-h, --hands <list>` | 逗号分隔的手牌/范围/wildcard，2–9 个席位 |
| `-b, --board <cards>` | 公共牌 0–5 张，如 `5c8s9h` |
| `-f, --file <path>` | 批量输入文件（每行一条任务） |
| `-m, --mc <N>` | 蒙特卡洛采样 N 次（不加则精确枚举） |
| `-c, --call` | 仅输出权益，如 `81.946% 18.054%` |
| `--hd-bhd` | 脚本输出：各席位权益 + 玩家1牌型分布 + 击败玩家1时的对手牌型分布 |
| `--json` | JSON 格式输出 |
| `-q, --quiet` | 精简文本输出（不打印 method/board 等元信息） |
| `--help` | 显示帮助 |

### `hd-names`

返回德州扑克牌型名称列表（从弱到强），空格分隔：

```bash
pokerapp-phh_equity_eval.exe hd-names
# 高牌 一对 两对 三条 顺子 同花 葫芦 四条 同花顺 皇家同花顺
```

### `hand-type`

对**单一**具体底牌 + 当前公共牌，输出**确定性当前成牌**（可选听牌标签）。  
用于解说 facts 注入与「明明没同花却说有」类幻觉校验。  
与 `equity --hd-bhd` 不同：后者是剩余街道跑完后的**最终成牌分布**，不能当「此刻成牌」。

```bash
pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h
# 一对

pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h --with-draws
# 一对 听花

pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h -c
# 1

pokerapp-phh_equity_eval.exe hand-type -h AsKh -b Ah2h9h --json --with-draws
# {"made":"一对","made_index":1,"hole":"AsKh","board":"Ah2h9h","board_len":3,"draws":["听花"],"draw_codes":["flush_draw"]}
```

| 选项 | 说明 |
|------|------|
| `-h, --hole` | 底牌 2 张，如 `AsKh`（亦接受 `--hands`） |
| `-b, --board` | 公共牌 0–5 张 |
| `-c, --call` | 仅输出 `made_index`（0–9） |
| `--with-draws` | 附加听牌：听花 / 后门花 / 两头顺 / 卡顺 / 后门顺 |
| `--json` | JSON 对象 |

### 计算模式

| 模式 | 触发 | 适用场景 |
|------|------|----------|
| **精确枚举** | 不加 `-m` | `AcAs,KcKd` 等局面，结果完全精确 |
| **蒙特卡洛** | `-m N` | `AcAs,ALL`、`AcAs,ALL,ALL` 等组合爆炸局面 |

> `AcAs,ALL` 精确枚举约需百秒级；`-m 100000` 通常 <100ms，精度足够日常使用。

## 手牌与范围语法

### 牌面编码

- 点数：`2–9`, `T`, `J`, `Q`, `K`, `A`（大小写不敏感）
- 花色：`c` 梅花, `d` 方片, `h` 红桃, `s` 黑桃
- 一手牌：连续 4 字符，如 `AcAs`、`KdQh`

### 席位类型

| 写法 | 含义 |
|------|------|
| `AcAs` | 固定手牌 |
| `*` / `ALL` | 从剩余牌堆均匀随机一手 |
| `{AA,KK,AK}` | 范围内均匀取一组合 |
| `A2s+` | A2s 至 AKs 同花连张 |
| `KQo+` | KQo 及更强非同花（KJo, KTo, …） |
| `33+` | 对子 33 及以上 |
| `-22` | 排除 22，等价于 `33+` |
| `AK` | AKs + AKo |
| `AKs` / `AKo` | 同花 / 非同花 |

PowerShell 下含 `{}` 或 `*` 的参数请加引号：

```powershell
pokerapp-phh_equity_eval.exe equity -h "AcAs,{AA,KK,QQ,AK},*,*,*,*"
```

## 输出格式

### 默认文本

```text
method: exact
mode: exact
players: 2
board: 5c8s9h
seat 1 [AcAs]: 90.808%
seat 2 [KcKd]: 9.192%
elapsed_ms: 0
```

### `-c` 脚本模式

仅一行，空格分隔，保留 3 位小数：

```text
81.946% 18.054%
```

错误信息输出到 **stderr**，便于管道解析。

### `--json`

```json
{
  "method": "exact",
  "mode": "exact",
  "players": 2,
  "board": "5c8s9h",
  "hands": ["AcAs", "KcKd"],
  "equities": [0.908084, 0.091916],
  "elapsed_ms": 0
}
```

MC 模式额外包含 `"samples": 100000`。

## 批量输入

`-f tasks.txt`，每行一条任务：

```text
# 格式：<hands> [<board>]
AcAs,KcKd 5c8s9h
AcAs,ALL
AcAs,{AA,KK,QQ,AK},*,*,*,* 2c3d4h
```

以 `#` 开头为注释，空行跳过。

## 项目结构

```text
pokerapp-phh_equity_eval/
├── src/
│   ├── main.cpp
│   ├── card/           # 牌面解析
│   ├── range/          # 范围表达式
│   ├── eval/           # 权益计算（exact + MC）
│   ├── cli/            # 命令行与输出
│   └── lib/pokerstove/ # peval + penum（LUT 比牌与枚举）
├── tests/
├── CMakeLists.txt
├── CMakePresets.json
└── PD.md               # 概要设计文档
```

## 退出码

| 码 | 含义 |
|----|------|
| 0 | 成功 |
| 1 | 参数错误 |
| 2 | 输入解析错误或计算失败 |

## 致谢

手牌评估与枚举核心基于 [PokerStove](https://github.com/andrewprock/pokerstove)（Andrew Prock），包含 `CardSet::evaluateHigh()` 查表评估与 `ShowdownEnumerator` 枚举引擎。

## 相关文档

- [PD.md](PD.md) — 概要设计与版本规划
