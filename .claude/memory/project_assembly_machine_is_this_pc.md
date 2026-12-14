---
name: project-assembly-machine-is-this-pc
description: "The PC running C:\\PGM IS the assembly machine with real servo/Fastech/IO; the Debug bin is run live with SimulationMode=false"
metadata:
  node_type: memory
  type: project
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-10-13T06:20:53.223Z
---

Tuan confirmed on 2026-10-13 that the PC running C:\PGM is the assembly machine. Its Wi-Fi address differs from the one in BAN-GIAO/old memories.
The hardware is all on this PC: Panasonic A6SF on COM3–COM7, Fastech and remote IO on the machine Ethernet networks.

The app that actually runs the machine is the Debug bin, not `C:\Users\Public\App`. Evidence on 2026-10-13:
- `C:\Users\Public\App` was last used on 09/25.
- The Desktop shortcut "ShieldCanAssy.Wpf" runs the ownCloud copy's `ShieldCanAssy.Wpf\bin\Debug\net48\ShieldCanAssy.Wpf.exe`.
  Its `_RunData` has `SimulationMode=false` and logs up to 2026-10-13.
- `C:\PGM\ShieldCANAssyMC\ShieldCanAssy.Wpf\bin\Debug\net48` is a copy of that bin, including `_RunData` with `SimulationMode=false`.
  Launching its exe drives the real axes.
- At 2026-10-13 12:27, at Tuan's request, Claude launched the app from the C:\PGM bin. All 5 Panasonic axes, A1/A2,
  Ezi-IO in/out and the VM solution `C:\Users\Hoyeon\Desktop\Job\ShieldCanAssyyJob.solw` connected. From then on the live
  teach data is C:\PGM's `_RunData`.
- Same day, at Tuan's request, the Desktop shortcut "ShieldCanAssy.Wpf - Shortcut.lnk" was repointed to the C:\PGM exe
  (target and working dir). The ownCloud copy is no longer used.

**Why:** BAN-GIAO's rule "a test build never touches hardware" assumed a separate production App folder.
Here the build output IS the live app.
**How to apply:**
- Never launch the exe or run self-test without Tuan's explicit OK.
- A build overwrites the live exe, so say so before building.
- Build with `dotnet build ShieldCanAssy.sln -c Debug "-p:BaseOutputPath=bin\\"`.
  Core.csproj hard-codes a `BaseOutputPath` on a network share that is unreachable from here.
