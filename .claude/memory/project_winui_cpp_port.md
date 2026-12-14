---
name: project-winui-cpp-port
description: "Since 2026-10-18 ShieldCanAssy is being ported to C++20/WinUI 3 in ShieldCanAssy.WinUI\\ (Slit layout) plus ServoControl\\Cpp; English UI, buttons max 2 words"
metadata:
  node_type: memory
  type: project
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-10-19T01:31:59.472Z
---

On 2026-10-18 Tuấn asked to port the WPF/C# app to WinUI 3 C++ with modern controls, port ServoControl to C++ too, and take the VisionMaster
integration from ShieldCanSlitAssyMC.git (its ShieldCanSlitAssy.WinUI is an already-ported C++/WinUI 3 app of a sibling machine, same skeleton).
- Layout (Tuấn chose "theo mẫu Slit"): `C:\PGM\ShieldCANAssyMC\ShieldCanAssy.WinUI\` (Core static lib, App, Tests\CoreTests, tools) and
  `C:\PGM\ServoControl\Cpp\` (servo:: lib + Tests). Conventions in `ShieldCanAssy.WinUI\PORTING.md`. Namespace `sca`.
- UI text: industrial English, short, buttons max 2 words. Core strings via `Loc::T/F` with the same keys as StringsEn.resx (`Core\Lang\StringsEn.inc`).
- The WPF app stays the production app and the behaviour spec until the port is proven on the machine.
- Toolchain: MSVC 14.51 (v145) + Windows SDK 26100/28000 installed 2026-10-18 (Tuấn cancelled my installer run, then installed it himself).
- Open hardware question: the Fastech agent found the C# EziAxisStatus bit table shifted vs the vendor Ezi-SERVO II header (e.g. Motioning);
  values kept, TODO(port) in Core\Fastech\EziAxisStatus.h — needs confirmation on the machine.
- Windows PowerShell 5.1 parses BOM-less .ps1 as ANSI: keep tool scripts ASCII-only (or UTF-8 with BOM).
- 2026-10-19: Tuấn asked to put the WPF settings next to the WinUI exe like WPF does → `build\x64\Release\App\_RunData` is now a
  COPY of the WPF production data (SimulationMode=false): running that exe WITHOUT `--root` drives the real machine. Tests/screenshots
  must always pass `--root <scratch>` (+ `--shot`). WinUI was first run on hardware 2026-10-18 (Origin, Step check OK).

**Why:** long multi-phase job (agents per layer: servo, fastech, data, vision, motion/IO, controller, tests, UI pages).
**How to apply:** follow PORTING.md; never touch the WPF projects/bin or hardware from the port; see [[project-assembly-machine-is-this-pc]], [[project-git-repos-layout]].
