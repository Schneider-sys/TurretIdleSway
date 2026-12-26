# TurretIdleSway — Idle Turret Scanning for RA2/YR (RA3-style)

**English** | [简体中文](README.zh-CN.md)

A standalone Syringe extension DLL for Red Alert 2: Yuri's Revenge. Units and turreted
buildings slowly scan around their base facing while **idle (no target, not moving)**; as soon
as a target appears, the engine takes over and aims the turret normally — combat is untouched.

## Enabling

- Write `IdleTurretSway=yes` in the `[General]` section to enable globally; `IdleTurretSway=yes/no`
  in a unit section overrides it per unit.
- If neither is present (or both are invalid), the unit is not handled at all.
- Turreted buildings are handled separately and are opt-in: `BuildingIdleTurretSway=yes`
  (building section or `[General]`), default `no`.
- All configuration is read from the `CCINIClass` the engine passes to each type's
  `TypeClass::LoadFromINI`; the plugin only reads `pINI` there and caches the result. **It no
  longer scans rules files on disk and never calls `GetPrivateProfile*` or `fopen` to read ini.**
  No filename assumptions: the main rules file can have any name or live in a MIX/MMX, and
  **Ares `[#include]` as well as Phobos `[$Include]` are honoured automatically** because those
  extensions merge them into the same `CCINIClass` before the type is read. Every key is resolved
  in order: type section → `[General]` → built-in default.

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
  Only the type section is inspected for this check (case-insensitive substring for `AttachEffectTypes`).
- Any `TurretTurnRate <= 0` disables the unit; `Min* > Max*` values are swapped.
- Rotation always takes the shortest path (normalized to ±180°); it never swings around the back.
- The scan state is cleared when the unit starts moving, so no stale target angle survives a move.
- `IdleScanAngleReference=Unit` (default): every new scan is based on the hull's current facing.
  `Turret`: the turret facing at takeover time is kept as a fixed base; this is an approximation of
  RA3's `NaturalTurretAngle`, which the YR engine does not expose.

## Configuration source mapping

| Keys | Sections read from `pINI` (in order) | Built-in default | Reader |
|---|---|---|---|
| `IdleTurretSway`, `TurretTurnRate`, `MinIdleScanTime`, `MaxIdleScanTime`, `MinIdleScanAngle`, `MaxIdleScanAngle`, `IdleScanDelay`, `IdleScanAngleReference`, `BuildingIdleTurretSway` | type section (INI ID of the infantry / unit / aircraft / building) → `[General]` | see table above | `src/Features/IdleSway/SwayConfig.cpp` |
| `TurretSpin.Speed`, `AttachEffectTypes` (Kratos TurretSpin detection only) | type section only, no `[General]` fallback | none | `src/Features/IdleSway/SwayConfig.cpp` |

- Booleans accept `yes` / `true` / any non-zero number; seconds and angles are plain numbers.
- When a key is absent from both the type section and `[General]` (or has an empty value), the
  built-in default is kept and is no longer overwritten by an empty string.
- Settings are captured when the engine calls each type's `LoadFromINI` and cached per type ID;
  restart the game after changing ini values (same as any rules change).

## Buildings

Turreted buildings (`BuildingClass`) are supported but **opt-in only**: set
`BuildingIdleTurretSway=yes` in the building section (or in `[General]` to enable every turreted
building). Default is `no`. While a building has a target it is handed back to the engine
immediately; when idle it uses the same scan parameters (`TurretTurnRate`, `MinIdleScanTime`,
`MaxIdleScanTime`, `MinIdleScanAngle`, `MaxIdleScanAngle`, `IdleScanDelay`) as units. A building's
scan base is always its current turret facing; `IdleScanAngleReference` applies to units only.

## Implementation and hooks

| Address | Bytes | Handler | Shared with | Return |
|---|---|---|---|---|
| `0x736BBB` | 5 | `UnitClass_Rotation_IdleSway_ClearOnMoving` | Kratos | 0 |
| `0x736BCA` | 5 | `UnitClass_Rotation_IdleSway_MarkStandingBranch` | Kratos | 0 |
| `0x736BDA` | 8 | `UnitClass_Rotation_IdleSway_ApplyOnStanding` | none | 0 normally; `0x736BE2` when sway owns the standing branch |
| `0x43FE69` | 10 | `BuildingClass_AI_IdleTurretSway` | Ares, Phobos | 0 |
| `0x52473F` | 5 | `InfantryTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0; `pINI=[esp+0xD0]` |
| `0x747E90` | 5 | `UnitTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0; `pINI=[esp+0x154]` |
| `0x41CD82` | 7 | `AircraftTypeClass_LoadFromINI_IdleTurretSway` | Phobos | 0; `pINI=[esp+0x98]` |
| `0x464A49` | 10 | `BuildingTypeClass_LoadFromINI_IdleTurretSway` | Ares, Phobos | 0; `pINI=[esp+0x364]` |

- **Every shared-address hook returns 0**, so it chains with Kratos / Ares / Phobos. Only the
  exclusive address `0x736BDA` returns `0x736BE2` to skip the engine recentering while sway is active.
- Two engine paths reach `0x736BDA`: "no target and standing" via `0x736BCA`, and "no target and
  moving" via `0x736BBB`. Both leave the same register state, so `0x736BCA` marks the standing
  branch and `0x736BBB` clears the mark. When Kratos returns `0x736BE2` from `0x736BCA` (TurretSpin
  or scripted turret direction) the code never reaches `0x736BDA`, and this plugin naturally yields.
- Standing branch: the original instructions at `0x736BDA` are
  `SecondaryFacing.SetDesired(PrimaryFacing.Current())` (recentering). When sway is enabled and
  Kratos has not claimed the turret, the handler runs the state machine with `SetCurrent` and jumps
  to `0x736BE2`; otherwise it returns 0 and the original instructions run unchanged.
- `0x736BBB` clears the unit's sway state on movement so no stale target angle survives a move.
- Buildings: hooks `0x43FE69` (`BuildingClass::AI`). Building turret frames are driven by
  `PrimaryFacing` (`BuildingClass::Set_Turret_Frame`), so buildings rotate on `PrimaryFacing`
  while units use `SecondaryFacing`.
- Configuration capture: four `*TypeClass::LoadFromINI` tail hooks read `pINI` and cache per type.
  The `pINI` stack offsets match Phobos and were cross-checked against the `gamemd.exe` epilogues
  (`add esp` + saved registers + return address).
- Randomness uses `ScenarioClass::Instance->Random.RandomRanged` (sync-safe for multiplayer).
- Handles `Turret=yes` units only, and never units with `TurretSpins`.

Known limitations:

- Scan state is not serialized: after loading a save, a unit restarts its scan from the current angle.
- No multiple-turret support (one turret per unit; buildings rotate via `PrimaryFacing`).
- The state map is keyed by pointer; entries of destroyed units are not reclaimed (a few dozen
  bytes per unit, negligible in practice).
- Configuration is cached when type rules load; ini changes need a game restart.
- Kratos TurretSpin detection inspects only the type section, not dynamically attached runtime AEs.

## Installation

1. Copy `dist\TurretIdleSway.dll` into the game root folder (next to `gamemd.exe` / `Syringe.exe`,
   same place as `Ares.dll`, `Phobos.dll`, `Kratos.dll`). No separate ini file is needed.
2. Syringe loads the DLL automatically when the game starts.
3. Disabled by default; enable with `IdleTurretSway=yes` (globally or per unit).

## Build

```bat
build.bat
```

- Requires Visual Studio (or Build Tools) with the MSVC x86 toolchain and Windows SDK 10, plus the
  YRpp / Syringe headers. The script locates `vcvars32.bat` through `vswhere.exe`; no installation
  path is hard-coded.
- Headers default to `_tmp/gh/Phobos-YRpp` two levels above the script. If they live elsewhere, set
  `YRPP_DIR` to the folder containing `Syringe.h` (for example `set YRPP_DIR=<Phobos-YRpp folder>`).
- Output: `dist\TurretIdleSway.dll`. Intermediates and the log go to `build\` (`build\build.log`,
  `build\obj\`, ...). These outputs are excluded by `.gitignore`; do not commit them.
- Key macros (already in `build.bat`): `SYR_VER=2` (without it `DEFINE_HOOK` expands to nothing),
  `HAS_EXCEPTIONS=0`, `NOMINMAX`, `_CRT_SECURE_NO_WARNINGS`, `_WIN32_WINNT=0x0601`.

## Project layout

```text
TurretIdleSway/
├─ build.bat                        One-click build (vswhere -> MSVC; dist\ / build\)
├─ settings.example.ini             INI template
├─ README.md / README.zh-CN.md      English / Chinese docs
├─ CHANGELOG.md
└─ src/
   ├─ Entry.cpp                     DllMain: log init and [init] line
   ├─ Core/
   │  ├─ IniReader.h/.cpp           Read-only CCINIClass helpers: section->[General]->default
   │  ├─ TextUtil.h                 Case-insensitive string helpers
   │  └─ DiagnosticLog.h/.cpp       TurretIdleSway.log next to the DLL
   └─ Features/IdleSway/
      ├─ SwayConfig.h/.cpp          Config model, [ini] log, per-type cache
      ├─ SwayMotion.h/.cpp          Sway state machine, branch marker, Clear/Suspend
      └─ SwayHooks.cpp              All 8 Syringe hooks (address / size declarations)
```

## Maintenance conventions

- When changing keys, defaults or behavior, update `LoadSwayConfig()` in
  `src/Features/IdleSway/SwayConfig.cpp`, both READMEs and `settings.example.ini` together.
- Every DLL ships with debug logging: this one writes `[init] loaded (CCINIClass mode)` at start,
  `[ini] <I|U|A|B> id=...` for each loaded type, a `[hook]` diagnostic line every 300 standing
  branches, and a `[<type ID>] cur/target/diff/...` line every 30 state updates to
  `TurretIdleSway.log` next to the DLL. Logging is diagnostic only and never feeds configuration.

## Status

- Built for real with MSVC 14.44 (x86, /MT): `dist\TurretIdleSway.dll` is 143872 bytes. Reading
  `.syhks00` back with pefile shows 8 hooks whose addresses, sizes and handler names match
  `SwayHooks.cpp` exactly. All 16 DLLs in the mod folder (3412 effective hook records, zero padding
  excluded) were rescanned: shared addresses match the table above and there are no other partial overlaps.
- The in-game test was **not** run for this refactor. The v1.1 unit/building sway behavior was
  verified in game earlier; the v1.2.0 `CCINIClass` capture, the `0x736BDA` takeover and chained
  coexistence with Kratos / Ares / Phobos still need an in-game check.
