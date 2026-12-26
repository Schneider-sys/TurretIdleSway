# Changelog

## v1.2.0 — 2026-12-26

- Config is now read from the `CCINIClass` the engine passes to `TypeClass::LoadFromINI` instead of
  parsing `rulesmd.ini` on disk. Removed all rules-file discovery, `GetPrivateProfile*` and
  `fopen`-based ini reads; Ares `[#include]` and Phobos `[$Include]` are honoured automatically
  because those extensions merge them into the same `CCINIClass`.
- Captured configuration per type via four `LoadFromINI` hooks: Infantry (`0x52473F`, pINI at
  `[esp+0xD0]`), Unit (`0x747E90`, `[esp+0x154]`), Aircraft (`0x41CD82`, `[esp+0x98]`) and
  Building (`0x464A49`, `[esp+0x364]`). All return 0 so Phobos/Ares handlers still run.
- Fixed built-in defaults being erased when a key was absent from both the type section and
  `[General]`: `ReadString` writes the default (empty) value into the buffer, so the fallback
  chain now restores the built-in default explicitly. Defaults documented in the README
  (`TurretTurnRate=360`, `1.0/5.0` s, `-90/90` degrees, ...) now really apply without a
  `[General]` entry.
- Hook compliance: `0x736BCA` no longer returns `0x736BE2` (it only marks the standing branch and
  returns 0, chaining with Kratos). Sway is now applied at the new exclusive hook `0x736BDA`
  (8 bytes, `push eax; mov ecx,ebx; call SetDesired`), reached only from `0x736BCA` or
  `0x736BBB`; it returns `0x736BE2` only when sway owns the standing branch and returns 0
  otherwise. `0x736BBB` still clears state and returns 0. All shared hooks (`0x736BBB`,
  `0x736BCA`, `0x43FE69`, the four `LoadFromINI` hooks) return 0.
- Reorganized the single source file into modules: `src/Core` (CCINIClass readers, text helpers,
  diagnostic log), `src/Features/IdleSway` (config, state machine, hooks) and `src/Entry.cpp`.
- `build.bat`: locates MSVC via `vswhere.exe` (no hard-coded installation path), builds
  `dist\TurretIdleSway.dll`, writes objects and `build\build.log` under `build\`. `.gitignore`
  now excludes DLLs, objects, import libraries, PDBs and logs.
- Docs (README EN/zh-CN, `settings.example.ini`) synced with the implementation, including the
  hook table and configuration source mapping. No machine-specific absolute paths are documented.
- `[ini]` log lines are still written for each loaded type, now sourced from `pINI`.

## v1.1.0 — 2026-12-04

- Added idle turret scanning for turreted buildings (`BuildingClass`). Off by default; enable with
  `BuildingIdleTurretSway=yes` in the building section (or `[General]`). Buildings rotate via
  `PrimaryFacing`, and the scan base is always the current turret facing.
- Added `IdleScanDelay` (seconds to wait after going idle before the first scan, default `0`).
- Default scan range is now `-90 ~ 90` (both sides).
- README (EN/中文) and `settings.example.ini` brought up to date with the code.

## v1.0.0 — 2026-12-04

- First release: idle turret scanning for units with a turret (RA3 `TurretAIUpdate` style).
- Keys: `IdleTurretSway`, `TurretTurnRate`, `MinIdleScanTime`, `MaxIdleScanTime`,
  `MinIdleScanAngle`, `MaxIdleScanAngle`, `IdleScanAngleReference`.
