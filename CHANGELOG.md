# Changelog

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
