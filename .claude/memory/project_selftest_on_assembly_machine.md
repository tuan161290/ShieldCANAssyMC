---
name: project-selftest-on-assembly-machine
description: "How to run --selftest on the assembly machine without touching production — scratch-copy build with its own _RunData (SimulationMode default true); needs the App closed; ~63 s, 773 checks (2026-10-15)"
metadata:
  node_type: memory
  type: project
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-10-15T01:56:57.543Z
---

On the assembly machine (no D: drive), `AppPaths.Root` is `_RunData` next to the exe.
- So `BanGiao/tools/run_selftest.py`, which targets `C:\PGM\...\bin`, would run inside the PRODUCTION data folder.
- That data has SimulationMode=false. The script flips it temporarily, but the self-test also writes models and running.json there.

The safe way, used 2026-10-15:
1. Robocopy the source to `scratchpad\src\ShieldCANAssyMC`.
2. Delete that copy's `ShieldCanAssy.Wpf\obj`, then build with `-p:BaseOutputPath=bin\\`.
3. Run that copy's exe with `--selftest`. Its `_RunData` has no system.json, so it defaults to SimulationMode=true, and production data and hardware are never touched.
4. The script is `scratchpad\run_selftest_scratch.ps1`. Any .ps1 containing Vietnamese text must be saved as **UTF-8 with BOM**; Windows PowerShell 5.1 reads BOM-less files as ANSI and fails to parse them.

- The App must be closed first: there is a single-instance mutex, and running two copies would pull up VisionMaster twice.
- Never close the App yourself. Tuấn closes it when asked, and sometimes does so on his own; check with `Get-Process`.
- Baseline on 2026-10-15: **773 pass / 0 fail, ~63 s**, including `TestTwoInputTrays`. It is much faster than the 316 s on the dev machine because `FakeAxis.SpeedFactor` is now 1000.
- No vServerApp child was left behind.

**Why:** production data and real servos live on this PC. See [[project-assembly-machine-is-this-pc]].
**How to apply:**
- Rebuild the scratch copy before each self-test.
- Deploy to the real bin as a separate step: back up the bin, delete obj, build.
