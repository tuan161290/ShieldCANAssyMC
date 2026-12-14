---
name: project-git-repos-layout
description: Since 2026-10-13 ShieldCANAssyMC and ServoControl are separate bare git repos on SeaDrive; ServoControl is cloned next to the project (C:\PGM\ServoControl) and Core.csproj references ..\..\ServoControl
metadata:
  node_type: memory
  type: project
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-12-14T10:58:34.402Z
---

On 2026-10-13 Tuan created two bare repos, each with one commit "Initial import from ownCloud":
- `ShieldCANAssyMC.git` (now 7e85932, see below) and `ServoControl.git` (5149514), both visible on the assembly machine under
  `C:\Users\Hoyeon\seadrive_root\actro\My Libraries\My Library\`.
- Tuan also named `D:\SeaDrive\tuan161290\My Libraries\My Library\Tuan\2026\Actro\ServoControl.git` as where he keeps
  ServoControl's git. That path is on another machine (the assembly machine has no D: drive).

The layout changed the same day: `ShieldCanAssy.Core.csproj` now has `ProjectReference ..\..\ServoControl\ServoControl.csproj`.
It used to be `..\..\..\..\..\Tuan\Projects\ServoControl`. Working copies are `C:\PGM\ShieldCANAssyMC` and `C:\PGM\ServoControl`.
Both are working copies whose origin is the SeaDrive bare repo. The ShieldCANAssyMC initial commit was redone at Tuan's request
(amend plus force-with-lease) and is now `7e85932`. It includes the new reference, the BAN-GIAO update, the `.claude/workflows` script,
and removal of `*.Backup.tmp`. The old `d37f75f` is gone. Local git config has user Tuan. The previous copy, still in the old layout, is in
`C:\Users\Hoyeon\ownCloud\Actro\ShieldCanAssy\PGM\...`.

On 2026-10-14 the bare repos moved to the shared library
`C:\Users\Hoyeon\seadrive_root\actro\Shared with me\Actro\`. It holds ShieldCANAssyMC, ServoControl, ShieldCanSlitAssyMC and DriverPanasonicController.
At Tuan's request, `origin` of both C:\PGM working copies now points there. The My Library copies are being deleted:
ShieldCanSlitAssyMC.git had already disappeared, so do not point anything back at My Library.

On 2026-10-20 the first WinUI port commits were pushed: ShieldCANAssyMC `137b1be`, ServoControl `930f2a1` (`Cpp/`).
The VisionMaster job (`ShieldCanAssyyJob.solw`, about 120 MB, plus `Calib\*.xml`) is NOT kept in git. It lives in the Seafile folder
`Shared with me\Actro\ShieldCANAssyMC.VisionJob\`. Tuấn chose this: on each job change, overwrite the old copy there, and Seafile
keeps the version history. `VisionJob/README.md` in the repo points to it, and `VisionJob/.gitignore` blocks `*.solw`. The machine
loads the job from `C:\Users\Hoyeon\Desktop\Job\`.

On 2026-12-14 Tuấn asked to "push the current vision job" to back it up. It cannot go to GitHub as plain git:
`ShieldCanAssyyJob.solw` is 127 MB and GitHub rejects files over 100 MB.
- Done instead: robocopy `/E` (no delete) of `Desktop\Job` into the Seafile VisionJob folder, then verified every file by SHA256.
- Two solutions are in use: `ShieldCanAssyyJob.solw` (DEFAULT/NHA/NHANON) and `ShieldCanAssyyJob5.11.solw` (MODEL1). Paths are in `_RunData\Model\*.json`.
- Calib now also has `*BOX.xml` files.

GitHub `tuan161290/ShieldCANAssyMC` is PUBLIC (an anonymous request worked on 2026-12-14). `Core\SysConfig\AppUpdate.cpp` reads
`api.github.com/.../releases/latest` without a token, so making the repo private breaks Setting > Update.
- On 2026-12-14 Tuấn chose to back up this memory into the repo at `.claude/memory/` as a REDACTED copy.
- The copy leaves out email, PC hostname, internal IPs, and anything pointing at where the Master password leaked.
- When memory changes, re-sync the copy with the same redaction. Never put private data into the repo.

**Why:** the old reference pointed outside any repo, so a fresh clone could not build.
**How to apply:** keep ServoControl next to ShieldCANAssyMC. See [[project-assembly-machine-is-this-pc]] and [[reference-git-exe-path]].
