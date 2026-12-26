# TurretIdleSway —— 有炮塔单位空闲炮塔扫视（RA3 风格）

[English](README.md) | **简体中文**

独立 Syringe 扩展 DLL。让有炮塔的单位与有炮塔的建筑在**无目标、未移动**时，炮塔在基准朝向
附近缓慢、随机地扫视；目标出现后引擎立即按原版逻辑瞄准，不干扰战斗。

## 启用方式

- `[General]` 段写 `IdleTurretSway=yes` 全局启用；单位段 `IdleTurretSway=yes/no` 单独覆盖。
- 两处都不写（或都无效）= 不启用。
- 有炮塔的建筑单独控制、默认关闭：建筑段或 `[General]` 写 `BuildingIdleTurretSway=yes` 才启用。
- 所有配置都由引擎通过 `CCINIClass` 传给各类型的 `TypeClass::LoadFromINI`；插件在这些函数里
  的 hook 中只读取 `pINI` 并缓存结果。**插件不再扫描磁盘上的 rules 文件，也不调用
  `GetPrivateProfile*` 或 `fopen` 读 ini**。主规则文件叫什么名字、放在 MIX/MMX 里都没关系；
  Ares 的 `[#include]`、Phobos 的 `[$Include]` 由它们自己合并进同一个 `CCINIClass`，因此被
  include 的类型段和 `[General]` 段同样生效。所有键按「类型段 → `[General]` → 内置默认」查找。

## INI 键（与 RA3 TurretAIUpdate 的 XML 字段同名）

| 键 | 含义 | 默认值 |
|---|---|---|
| `IdleTurretSway` | 单位段启用开关，写 `yes` 才启用；`[General]` 写 `yes` 则全局启用 | no（不启用） |
| `TurretTurnRate` | 炮塔转速，度/秒 | 360 |
| `MinIdleScanTime` | 两次扫视间隔下限，秒（只写数字，不要带单位） | 1.0 |
| `MaxIdleScanTime` | 两次扫视间隔上限，秒 | 5.0 |
| `MinIdleScanAngle` | 相对基准的偏角下限，度 | -90.0 |
| `MaxIdleScanAngle` | 相对基准的偏角上限，度 | 90.0 |
| `IdleScanAngleReference` | 偏角基准：`Unit`=单位当前朝向（默认），`Turret`=接管时炮塔固定基准（RA3 语义近似） | Unit |
| `IdleScanDelay` | 进入空闲后延迟多久开始第一次扫视，秒 | 0（立即） |
| `BuildingIdleTurretSway` | 有炮塔建筑是否空闲扫视（建筑段或 `[General]`） | no |

例（完整片段见同目录 `settings.example.ini`）：

```ini
[APOC]
IdleTurretSway=yes
TurretTurnRate=360
MinIdleScanTime=1.0
MaxIdleScanTime=5.0
MinIdleScanAngle=-90.0
MaxIdleScanAngle=90.0
IdleScanAngleReference=Unit
IdleScanDelay=0
```

说明：

- 偏角默认 `-90.0 ~ 90.0`，左右两侧扫；写 `0.0 ~ 90.0` 则为单侧扫。
- 转速换算成每帧转动量：ROT = `TurretTurnRate × 256 / (360 × 15)`，360°/s ≈ ROT 17。
- 等待帧数 = 秒 × 15；在 `[MinIdleScanTime, MaxIdleScanTime]` 内随机取整数帧。
- `IdleScanDelay` 控制「进入空闲状态后多久开始扫视」：等满该时间才开始第一次扫视，
  默认 `0` 表示进入空闲后立即开始。
- 有原版 `TurretSpins=yes` 的单位不接管（保持原版常转）。
- **与 Kratos 的 `TurretSpin` 已适配，TurretSpin 优先**：单位启用了 TurretSpin 时本插件自动让位、
  不抢炮塔朝向，由 Kratos 接管。判定只看类型段：`TurretSpin.Speed` 非 0，或
  `AttachEffectTypes` 里引用 `TurretSpin`（不区分大小写）。
- `TurretTurnRate<=0` 视为禁用；`Min* > Max*` 自动对调。
- 建筑：只要有目标就立即交还引擎；空闲时按同一套参数扫视，**偏角基准固定为炮塔当前朝向**
  （`IdleScanAngleReference` 只对单位生效）。
- `IdleScanAngleReference=Unit`（默认）：每轮以车体当前朝向为基准，车体转向后扫视范围跟着转。
  `Turret`：接管瞬间把炮塔朝向记为固定基准，扫视围绕它，不会随机游走；引擎里没有 RA3 的
  `NaturalTurretAngle` 数据，这是对 RA3 语义的近似。

## 配置读取映射

| 键 | 从 `pINI` 读取的段（按顺序） | 内置默认 | 读取位置 |
|---|---|---|---|
| `IdleTurretSway`、`TurretTurnRate`、`MinIdleScanTime`、`MaxIdleScanTime`、`MinIdleScanAngle`、`MaxIdleScanAngle`、`IdleScanDelay`、`IdleScanAngleReference`、`BuildingIdleTurretSway` | 类型段（步兵 / 单位 / 飞机 / 建筑的 INI 段 ID）→ `[General]` | 见上表 | `src/Features/IdleSway/SwayConfig.cpp` |
| `TurretSpin.Speed`、`AttachEffectTypes`（仅用于检测 Kratos TurretSpin） | 只读类型段，不回退 `[General]` | 无 | `src/Features/IdleSway/SwayConfig.cpp` |

- 布尔值接受 `yes` / `true` / 非 0 数字；秒与角度按纯数字解析。
- 某键在类型段和 `[General]` 都缺失（或值为空）时，保留内置默认值，不再被空串覆盖。
- 配置在引擎调用各类型的 `LoadFromINI` 时读取并按类型 ID 缓存；修改 ini 后需重启游戏（与规则加载时机一致）。

## 实现与 hook

| 地址 | 覆盖字节 | Handler | 同址占用 | 返回值 |
|---|---|---|---|---|
| `0x736BBB` | 5 | `UnitClass_Rotation_IdleSway_ClearOnMoving` | Kratos | 0 |
| `0x736BCA` | 5 | `UnitClass_Rotation_IdleSway_MarkStandingBranch` | Kratos | 0 |
| `0x736BDA` | 8 | `UnitClass_Rotation_IdleSway_ApplyOnStanding` | 无 | 通常 0；扫视接管站立分支时返回 `0x736BE2` |
| `0x43FE69` | 10 | `BuildingClass_AI_IdleTurretSway` | Ares、Phobos | 0 |
| `0x52473F` | 5 | `InfantryTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0；`pINI=[esp+0xD0]` |
| `0x747E90` | 5 | `UnitTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0；`pINI=[esp+0x154]` |
| `0x41CD82` | 7 | `AircraftTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0；`pINI=[esp+0x98]` |
| `0x464A49` | 10 | `BuildingTypeClass_LoadFromINI_IdleTurretSway` | Ares、Phobos | 0；`pINI=[esp+0x364]` |

- **同址 hook 全部返回 0**，与 Kratos / Ares / Phobos 链式共存。只有独占地址 `0x736BDA`
  会在扫视接管时返回 `0x736BE2` 跳过原版回正。
- 单位转向函数有两条到达 `0x736BDA` 的路径：`0x736BCA` 的「无目标且站立」与 `0x736BBB`
  的「无目标且移动」。两条路径留下的寄存器状态相同，所以由 `0x736BCA` 记录分支标记、
  `0x736BBB` 清除标记。Kratos 在 `0x736BCA` 返回 `0x736BE2`（接管 TurretSpin / 脚本转向）时
  不会到达 `0x736BDA`，本插件自然让位。
- 站立分支：`0x736BDA` 处原指令是 `SecondaryFacing.SetDesired(PrimaryFacing.Current())`（炮塔回正）。
  启用扫视且 Kratos 未接管时，改为调用状态机并 `SetCurrent` 平滑转动，然后跳到 `0x736BE2`。
  其他情况返回 0，原指令照常执行。
- `0x736BBB`：移动时清掉该单位的扫视状态，避免停下后沿用移动前的旧目标角。
- 建筑：hook `0x43FE69`（`BuildingClass::AI`）。建筑炮塔动画帧由 `PrimaryFacing` 驱动
  （`BuildingClass::Set_Turret_Frame`），所以建筑转 `PrimaryFacing`、单位转 `SecondaryFacing`。
- 配置来源：四个 `*TypeClass::LoadFromINI` 尾部 hook 从 `pINI` 读取并缓存；`pINI` 的栈偏移与
  Phobos 源码一致，并由 `gamemd.exe` 反汇编的栈帧（`add esp` + 保存寄存器 + 返回地址）交叉核对。
- 随机数：`ScenarioClass::Instance->Random.RandomRanged`（引擎同步随机，联机确定性）。
- 判定：`Turret=yes`、非 `TurretSpins`、存活且不在 Limbo，且类型已启用。

已知限制：

- 不序列化状态：读档后单位从当前角度重新开始扫视（不影响正确性）。
- 不做多炮塔：每单位只处理一个炮塔朝向。
- 状态表按指针缓存，单位销毁后条目不回收（每单位几十字节，可忽略）。
- 配置在类型规则加载时缓存，改 ini 需重开游戏。
- Kratos TurretSpin 检测只读类型段，不追踪运行期动态挂载的 AE。

## 安装

1. 只把 `dist\TurretIdleSway.dll` 放到游戏根目录（与 `gamemd.exe`、`Syringe.exe` 同级，和
   `Ares.dll`、`Phobos.dll`、`Kratos.dll` 放一起）；不需要单独的 ini 文件。
2. Syringe 启动游戏时会自动加载该目录下的 DLL（与 Ares/Phobos/Kratos 相同机制）。
3. 默认不启用；给需要扫视的单位段写 `IdleTurretSway=yes`（或在 `[General]` 写）即可开启。

## 编译

```bat
build.bat
```

- 需要 Visual Studio（或 Build Tools）含 MSVC x86 工具链与 Windows SDK 10，外加 YRpp / Syringe 头。
  脚本用 `vswhere.exe` 自动定位 `vcvars32.bat`，不写死安装路径。
- 头文件默认从脚本上两级目录的 `_tmp/gh/Phobos-YRpp` 查找；如你的头文件在别处，设置环境变量
  `YRPP_DIR` 指向包含 `Syringe.h` 的目录（例如 `set YRPP_DIR=<Phobos-YRpp 目录>`）。
- 产物：`dist\TurretIdleSway.dll`；中间文件与日志在 `build\`（`build\build.log`、`build\obj\` 等）。
  这些产物已在 `.gitignore` 中排除，不要提交。
- 关键编译宏（`build.bat` 已带）：`SYR_VER=2`（不定义时 `DEFINE_HOOK` 会被展开成空宏）、
  `HAS_EXCEPTIONS=0`、`NOMINMAX`、`_CRT_SECURE_NO_WARNINGS`、`_WIN32_WINNT=0x0601`。

## 工程结构

```text
TurretIdleSway/
├─ build.bat                        一键构建（vswhere 定位 MSVC，产物进 dist\ / build\）
├─ settings.example.ini             INI 片段模板
├─ README.md / README.zh-CN.md      中英文档
├─ CHANGELOG.md
└─ src/
   ├─ Entry.cpp                     DllMain：初始化日志并打印 [init]
   ├─ Core/
   │  ├─ IniReader.h/.cpp           CCINIClass 只读封装：类型段→[General]→默认、布尔/秒值解析
   │  ├─ TextUtil.h                 大小写不敏感的字符串辅助
   │  └─ DiagnosticLog.h/.cpp       DLL 同目录 TurretIdleSway.log
   └─ Features/IdleSway/
      ├─ SwayConfig.h/.cpp          配置模型、[ini] 日志、类型 ID 缓存
      ├─ SwayMotion.h/.cpp          扫视状态机、分支标记、Clear/Suspend
      └─ SwayHooks.cpp              全部 8 个 Syringe hook 与地址/大小声明
```

## 维护约定

- 改动配置键、默认值或行为时，同步修改 `src/Features/IdleSway/SwayConfig.cpp` 的
  `LoadSwayConfig()`、中英文 README 与 `settings.example.ini`。
- DLL 在启动时写 `[init] loaded (CCINIClass mode)`；每个类型加载时写 `[ini] <I|U|A|B> id=...`；
  每 300 次站立分支写 `[hook]` 诊断行；扫视状态每 30 次写 `[<类型ID>] cur/target/diff/...`。
  日志位于 DLL 同目录的 `TurretIdleSway.log`，仅供排查，不影响配置读取。

## 验证状态

- 本版已用 MSVC 14.44（x86，/MT）真实编译：`dist\TurretIdleSway.dll` 为 143872 字节，PE 回读
  `.syhks00` 共 8 条 hook，地址、大小、handler 名与 `SwayHooks.cpp` 逐条一致；对 mod 目录全部
  16 个 DLL（3412 条有效 hook 记录，已排除填充零）复查占用，同址项与上表一致，无其它部分重叠。
- 本轮整改未启动游戏实测。v1.1 的单位/建筑扫视逻辑曾在游戏内验证；v1.2.0 的
  `CCINIClass` 读取、`0x736BDA` 接管以及与 Kratos / Ares / Phobos 的链式共存仍需在游戏内确认。
