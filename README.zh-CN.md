# TurretIdleSway —— 有炮塔单位空闲炮塔扫视（RA3 风格）

[English](README.md) | **简体中文**

独立 Syringe 扩展 DLL。让有炮塔的单位与有炮塔的建筑在**无目标、未移动**时，炮塔在基准朝向
附近缓慢、随机地扫视；目标出现后引擎立即按原版逻辑瞄准，不干扰战斗。

## 启用方式（全局开关 + 单位微观覆盖）

- `[General]` 段写 `IdleTurretSway=yes` 全局启用；单位段 `IdleTurretSway=yes/no` 单独覆盖（微观定义）。
- 两处都不写 = 不启用。
- 有炮塔的建筑单独控制、默认关闭：建筑段或 `[General]` 写 `BuildingIdleTurretSway=yes` 才启用。
- 插件读取的规则文件：主规则文件（`rulesmd.ini` / `ra2md.ini` / `rules.ini`）以及它通过 `[$Include]` / `[#include]` 引入的全部 ini（如 `rules_china.ini`、`rules_types.ini`），所有键按「单位段 → `[General]`」顺序查找，再回退内置默认。

## INI 键（与 RA3 TurretAIUpdate 的 XML 字段同名）

| 键 | 含义 | 默认值 |
|---|---|---|
| `IdleTurretSway` | 单位段启用开关，写 `yes` 才启用 | no（不启用） |
| `TurretTurnRate` | 炮塔转速，度/秒 | 360 |
| `MinIdleScanTime` | 两次扫视间隔下限，秒（只写数字，不要带单位） | 1.0 |
| `MaxIdleScanTime` | 两次扫视间隔上限，秒 | 5.0 |
| `MinIdleScanAngle` | 相对基准的偏角下限，度 | -90.0 |
| `MaxIdleScanAngle` | 相对基准的偏角上限，度 | 90.0 |
| `IdleScanAngleReference` | 偏角基准：`Unit`=单位当前朝向（默认），`Turret`=接管时炮塔固定基准（RA3 语义近似） | Unit |
| `IdleScanDelay` | 进入空闲后延迟多久开始第一次扫视，秒 | 0（立即） |
| `BuildingIdleTurretSway` | 有炮塔建筑是否空闲扫视（建筑段或 `[General]`），默认 `no` | no |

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
- 单位转速会换算成每帧转动量：ROT = `TurretTurnRate × 256 / (360 × 15)`，360°/s ≈ ROT 17。
- 等待帧数 = 秒 × 15；随机取 [Min, Max] 之间的整数帧。
- `IdleScanDelay` 控制「进入空闲状态后多久开始扫视」：等满该时间才开始第一次扫视，
  默认 `0` 表示进入空闲后立即开始。
- 有原版 `TurretSpins=yes` 的单位不接管（保持原版常转）。
- **与 Kratos 的 `TurretSpin` 已适配，TurretSpin 优先**：单位启用了 TurretSpin 时本插件自动让位、
  不抢炮塔朝向，由 Kratos 接管。启用判定：单位段写了 `TurretSpin.Speed`（非 0），或
  `AttachEffectTypes` 里引用了 `TurretSpin`。
- `TurretTurnRate<=0` 视为禁用。
- 建筑：只要有目标就立即交还引擎；空闲时按同一套参数扫视，**偏角基准固定为炮塔当前朝向**
  （`IdleScanAngleReference` 只对单位生效）。
- `IdleScanAngleReference=Unit`（默认）：每轮以车体当前朝向为基准，车体转向后扫视范围跟着转。
  `Turret`：接管瞬间把炮塔朝向记为固定基准，扫视围绕它，不会随机游走；引擎里没有 RA3 的
  `NaturalTurretAngle` 数据，这是对 RA3 语义的近似。

## 建筑

有炮塔的建筑（`BuildingClass`）同样支持，但**默认关闭、按建筑开启**：在建筑段（或 `[General]`
全局）写 `BuildingIdleTurretSway=yes`。建筑只要有目标就立即交还引擎；空闲时使用与单位相同的
`TurretTurnRate` / `MinIdleScanTime` / `MaxIdleScanTime` / `MinIdleScanAngle` / `MaxIdleScanAngle` /
`IdleScanDelay`，偏角基准固定取炮塔当前朝向。

## 安装

1. 只把 `TurretIdleSway.dll` 放到游戏根目录（与 `gamemd.exe` / `Syringe.exe` 同级，和 `Ares.dll`、`Phobos.dll`、`Kratos.dll` 放一起）；不需要单独的 ini 文件。
2. Syringe 启动游戏时会自动加载该目录下的 DLL（与 Ares/Phobos/Kratos 相同机制）。
3. 默认不启用；给需要扫视的单位段写 `IdleTurretSway=yes` 即可单独开启。

## 编译

```
build.bat
```

需要：MSVC v143 (x86) + Windows SDK 10；YRpp 头。脚本默认使用相对路径 `../_tmp/gh/Phobos-YRpp`，
如果你的头文件在别处，设置环境变量 `YRPP_DIR` 指向包含 `Syringe.h` 的目录即可。
关键编译宏（build.bat 已带）：`SYR_VER=2`（不定义时 `DEFINE_HOOK` 会被展开成空宏）、
`HAS_EXCEPTIONS=0`、`NOMINMAX`、`_CRT_SECURE_NO_WARNINGS`、`_WIN32_WINNT=0x0601`。

## 实现

- 钩子：`0x736BCA`（`UnitClass::Rotation` 的「无目标且站立」分支）。启用时跳过引擎的
  炮塔回正，按状态机每帧用 `SecondaryFacing.SetCurrent` 平滑转动炮塔；有目标即让行。
- 随机数：`ScenarioClass::Instance->Random.RandomRanged`（引擎同步随机，联机确定性）。
- 判定：`Turret=yes`、非 `TurretSpins`、单位段 `IdleTurretSway=yes`、存活且不在 Limbo 才接管。
- 建筑分支：hook `0x43FE69`（`BuildingClass::AI`）。建筑炮塔动画帧由 `PrimaryFacing` 驱动
  （`BuildingClass::Set_Turret_Frame`），所以建筑转 `PrimaryFacing`、单位转 `SecondaryFacing`。
- 已知限制：
  - 不序列化状态：读档后单位从当前角度重新开始扫视（不影响正确性）。
  - 不做多炮塔：每单位只处理一个炮塔朝向。
  - 状态表按指针缓存、单位销毁后条目不回收（每单位几十字节，可忽略）。
  - 每单位配置首次读入后缓存，改 ini 需重开游戏。

## 维护约定

改动 `TurretIdleSway.cpp` 的配置键、默认值或行为时，必须同步更新本 README 与
`settings.example.ini`；发布前用 `settings.example.ini` 逐项对照 `LoadCfg()` 的键名。

写任何 DLL 都默认内置排查日志：本 DLL 在启动时写 `[init] loaded`、hook 命中时写 `[hook]`、
状态变化时写 `[单位ID] cur/target/diff/delay/wait/active` 到同目录 `TurretIdleSway.log`。

## 验证状态

- 已编译通过（MSVC 14.44，x86，/MT 静态 CRT），DLL 143872 字节，`.syhks00` hook 段
  与 hook 名已确认在 DLL 内。
- 最新构建已在游戏内实测：单位与有炮塔建筑空闲扫视正常，移动会清掉扫视状态，接战后立即交还引擎瞄准。
