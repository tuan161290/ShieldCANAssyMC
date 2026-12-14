---
name: feedback-preview-tool-spawns-vserver
description: Rendering MainView XAML to PNG in a separate process (XamlReader + App theme) still spawned vServerApp — never run such a preview while the real App is running on the assembly machine
metadata:
  node_type: memory
  type: feedback
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-10-13T07:05:27.100Z
---

On 2026-10-13 Claude built a small preview tool in the scratchpad (OpSnap).
- How it worked: `new ShieldCanAssy.Wpf.App().InitializeComponent()`, then `TryFindResource` to force the theme to load,
  then XamlReader on the UserControl.Resources plus the Operation card cut out of MainView.xaml, with a fake anonymous
  DataContext, rendered with RenderTargetBitmap.
- It had no McControl and no VisionMaster code, yet the run still started a `vServerApp.exe` child and then hung on exit.
- The real App had closed at 13:02:23 and 13:12:56. Tuan confirmed he closed it himself, so the tool was not the cause.
- He tends to close the App while Claude works, so check whether it is running instead of assuming.

- Later runs (13:57–14:03) hung at the very first RenderTargetBitmap/Dispatcher pump, with both the old and the new theme.
  No VM assembly was loaded; an earlier OpSnap stuck as a zombie (1 thread, ~1000 handles, could not be killed).
- A minimal WPF test in a separate process (text render, DispatcherTimer pump, window show) worked fine at the same time.
  So the hang was specific to the tool, not the machine.
- Conclusion: the tool is unreliable. Prefer asking Tuan for a screenshot of the real App over sinking time into it.

**Why:** on the assembly machine the live App runs VisionMaster against real cameras.
A second VM server from a preview process is an unknown interaction with production.
**How to apply:**
- Run XAML preview/render tools only while `ShieldCanAssy.Wpf.exe` is closed.
- Afterwards, kill the tool's own `vServerApp`/`AwakenGpuTool` children (match on ParentProcessId).
- If the App is running, ask Tuan before rendering.

See [[project-assembly-machine-is-this-pc]] and [[reference-offscreen-render-harness]] (BanGiao/memory).
