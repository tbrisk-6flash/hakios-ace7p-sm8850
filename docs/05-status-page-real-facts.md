# k86 交付说明：状态页显示真实运行状态（2026-12-05）

## 交付物

| 文件 | 说明 |
|---|---|
| `C:\hakios-deps\ace7p\Mu-ace7p-k86-facts.img` | **最终镜像**（= 默认 `boot-latest.img`） |
| `src/kernel/hakios.status.c` + `hakios.status.facts.c` | 四页实现 + 从内核日志解析真实结果的解析器 |

## 真机验收结果（用户确认 "1234 满足"）

1. 第 1 屏标题 **BOOT COMPLETE** ✅
2. `userland: running N s`（真实运行秒数）+ `self-tests: all 35 passed` ✅
3. 第 3 屏 **BOOT DETAIL**，`S1 ... ok` ~ `S10 ... ok` 十行 ✅
4. 底部 4 个页码点依次点亮 ✅

QEMU 交叉核对（同一次运行的日志 vs 截图逐字符比对）：

| 日志真值 | 页面显示 |
|---|---|
| `=== 35 checks, 0 failed ===` | `self-tests: all 35 passed` |
| `[S11] alive 17 t=17096 ms` | `userland: running 17 s` |
| 标题按 failed==0 分支 | `BOOT COMPLETE` |

## 四页内容

1. **BOOT**：`BOOT COMPLETE` / `BOOT INCOMPLETE`（失败时橙色 + 列出 `- <失败项>`）、真实 uptime、自检通过数、运行秒数、心跳点
2. **SYSTEM**：kernel 版本、构建时间、CPU 核数、内存、驱动列表、uptime
3. **DETAIL**（新）：S1–S10 各阶段 `ok`/`...`，总检查数与失败数，userland 状态，uptime
4. **LOG**：内核日志最近几十行（长行折行，标注字符数）

## 实现要点

- 新增 `bsd/dev/hakios.status.facts.c`（~4.5 KB）：每 500 ms 扫一遍 8 KB 日志环，解析
  `=== N checks, M failed ===`、`=== init: holding`、`[S11] alive N t=...`、`[Sn] ...`、`[FAIL] ...`；
- **不改用户态 init**：只读内核日志，因此 init 任何现有输出都能被利用；
- 失败时（failed>0）标题变 `BOOT INCOMPLETE` 并列出失败项名；未跑完时显示 `not run yet` / `starting`。

## 已知测试方法坑（写给下一个人）

QEMU 验证时必须先 `kill_qemu.sh` 清掉残留实例再起新的，否则 `screendump` 会抓到旧实例的画面，
导致"页面文字与日志对不上"的假象（本次踩过，误显示 `33/34 passed`）。
