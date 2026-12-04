# TurretIdleSway — Idle Turret Scanning for RA2/YR (RA3-style)

**English** | [简体中文](README.zh-CN.md)

A standalone Syringe extension DLL for Red Alert 2: Yuri's Revenge. Units and turreted
buildings slowly scan around their base facing while **idle (no target, not moving)**; as soon
as a target appears, the engine takes over and aims the turret normally — combat is untouched.

## Enabling (global switch + per-unit override)

- Write `IdleTurretSway=yes` in the `[General]` section to enable globally; `IdleTurretSway=yes/no`
  in a unit section overrides it per unit.
- If neither is present, the unit is not handled at all.
- Turreted buildings are handled separately and are opt-in: `BuildingIdleTurretSway=yes`
  (building section or `[General]`), default `no`.
- The plugin reads the main rules file (`rulesmd.ini` / `ra2md.ini` / `rules.ini`) **and every ini
  pulled in through `[$Include]` / `[#include]`** (e.g. `rules_china.ini`, `rules_types.ini`).
  Every key is resolved in order: unit section → `[General]` → built-in default.

## INI keys (named after RA3 TurretAIUpdate XML fields)

| Key | Meaning | Default |
|---|---|---|
| `IdleTurretSway` | Enable switch (`[General]` global or unit section) | no |
| `TurretTurnRate` | Turret turn rate, degrees/second | 360 |
| `MinIdleScanTime` | Minimum idle pause between scans, seconds | 1.0 |
| `MaxIdleScanTime` | Maximum idle pause between scans, seconds | 5.0 |
| `MinIdleScanAngle` | Lower bound of scan offset, degrees | -90.0 |
| `MaxIdleScanAngle` | Upper bound of scan offset, degrees | 90.0 |
| `IdleScanAngleReference` | Offset base: `Unit` = unit's current facing (default), `Turret` = fixed turret facing captured on takeover (RA3-like) | Unit |
| `IdleScanDelay` | Delay before the first scan after going idle, seconds | 0 (immediate) |
| `BuildingIdleTurretSway` | Whether turreted buildings (BuildingClass) sway when idle; opt-in per building/`[General]` | `no` |

Example (see `settings.example.ini` for a full template):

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

Notes:

- Default scan range is `-90.0 ~ 90.0` (both sides of the base facing); `0.0 ~ 90.0` makes a one-sided scan.
- `TurretTurnRate` is converted to a per-frame step: ROT = `TurretTurnRate × 256 / (360 × 15)`.
  360°/s ≈ ROT 17.
- Pause length = seconds × 15 frames, chosen randomly in `[MinIdleScanTime, MaxIdleScanTime]`.
- `IdleScanDelay` controls "how long after entering idle the first scan begins". Default `0` = start immediately.
- Units with the original `TurretSpins=yes` are never taken over.
- **Kratos `TurretSpin` wins**: if a unit enables `TurretSpin` (non-zero `TurretSpin.Speed` or a
  `TurretSpin` AE in `AttachEffectTypes`), this plugin steps aside and does not fight for the turret.
- Any `TurretTurnRate <= 0` disables the unit.
- Rotation always takes the shortest path (normalized to ±180°); it never swings around the back.
- The scan state is cleared when the unit starts moving, so no stale target angle survives a move.
- `IdleScanAngleReference=Unit` (default): every new scan is based on the hull's current facing.
  `Turret`: the turret facing at takeover time is kept as a fixed base; this is an approximation of
  RA3's `NaturalTurretAngle`, which the YR engine does not expose.

## Buildings

Turreted buildings (`BuildingClass`) are supported but **opt-in only**: set
`BuildingIdleTurretSway=yes` in the building section (or in `[General]` to enable every turreted
building). Default is `no`. While a building has a target it is handed back to the engine
immediately; when idle it uses the same scan parameters (`TurretTurnRate`, `MinIdleScanTime`,
`MaxIdleScanTime`, `MinIdleScanAngle`, `MaxIdleScanAngle`, `IdleScanDelay`) as units. A building's
scan base is always its current turret facing; `IdleScanAngleReference` applies to units only.

## Installation

1. Copy `TurretIdleSway.dll` into the game root folder (next to `gamemd.exe` / `Syringe.exe`, same
   place as `Ares.dll`, `Phobos.dll`, `Kratos.dll`). No separate ini file is needed.
2. Syringe loads the DLL automatically when the game starts.
3. Disabled by default; enable with `IdleTurretSway=yes` (globally or per unit).

## Build

```
build.bat
```

Requires MSVC v143 (x86) + Windows SDK 10 and the YRpp headers. By default the script looks for
`../_tmp/gh/Phobos-YRpp` relative to itself; set `YRPP_DIR` if your headers live elsewhere.
Key macros (already in `build.bat`): `SYR_VER=2` (without it `DEFINE_HOOK` expands to nothing),
`HAS_EXCEPTIONS=0`, `NOMINMAX`, `_CRT_SECURE_NO_WARNINGS`, `_WIN32_WINNT=0x0601`.

## Implementation

- Hooks `0x736BCA` (`UnitClass::Rotation` "no target and standing" branch). While active, the engine's
  recentering is skipped and the turret is stepped with `SecondaryFacing.SetCurrent`. A target
  immediately returns control to the engine.
- Hooks `0x736BBB` ("no target and moving") only to clear the scan state when a unit starts moving.
- Hooks `0x43FE69` (`BuildingClass::AI`) for turreted buildings. Building turret frames are driven by
  `PrimaryFacing` (`BuildingClass::Set_Turret_Frame`), so buildings are rotated on `PrimaryFacing`
  while units use `SecondaryFacing`. A building is handed back to the engine as soon as it has a
  target.
- Randomness uses `ScenarioClass::Instance->Random.RandomRanged` (sync-safe for multiplayer).
- Handles `Turret=yes` units only, and never units with `TurretSpins`.

Known limitations (first release):

- Scan state is not serialized: after loading a save, a unit restarts its scan from the current angle.
- No multiple-turret support (one turret per unit; buildings rotate via `PrimaryFacing`).
- Per-unit config is cached after the first read; ini changes need a game restart.

## Maintenance conventions

- When changing keys, defaults or behavior in `TurretIdleSway.cpp`, update this README,
  `README.zh-CN.md` and `settings.example.ini` in the same commit.
- Every DLL ships with debug logging: this one writes `[init] loaded`, `[hook]` hits and
  `[unit] cur/target/diff/delay/wait/active` lines to `TurretIdleSway.log` next to the DLL.

## Status

- Builds with MSVC 14.44 (x86, /MT), DLL 143872 bytes; `.syhks00` hook section and hook names verified.
- Tested in-game on the latest build: units and turreted buildings scan while idle, movement clears
  the scan state, and combat instantly takes the turret back.
