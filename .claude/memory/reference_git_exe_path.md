---
name: reference-git-exe-path
description: git is not on PATH on the assembly machine; use the git bundled with Visual Studio 18
metadata:
  node_type: memory
  type: reference
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-10-13T05:03:07.679Z
---

On the assembly machine, `git` is not on PATH. Use:
`C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\TeamFoundation\Team Explorer\Git\cmd\git.exe`
(git 2.55, system config has core.autocrlf=true). The bare repos on SeaDrive may need `-c safe.directory=*`.
Related: [[project-git-repos-layout]].
