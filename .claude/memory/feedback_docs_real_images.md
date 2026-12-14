---
name: feedback-docs-real-images
description: "Manual screenshots must come from the real machine and real App, not simulation; the user prepares parts and lets Claude drive the App"
metadata:
  node_type: memory
  type: feedback
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-11-02T02:21:12.508Z
---

Illustrations in operating manuals must be real: the real App on the machine with real camera images, not the simulation or `--shot` build.

**Why:** on 2026-11-02 the user stopped a simulation capture run and said they want real images and will do whatever is needed on the machine. They then placed a housing with can at assy cell 1-1 and told Claude to operate the App itself.

**How to apply:** tell the user what physical setup is needed, then drive the real App through UI Automation with an explicit safe-list of controls. Never press Save Hand-eye or answer Yes to Auto Calib / Run Calib unless asked. Back up the model and `system.json` first, log out and restore the window afterwards. For clicks use real mouse moves (`mouse_event` with the MOVE flag); `SetCursorPos` alone does not deliver a drag to WinUI, which looks like an App bug but is not. Related: [[reference-manual-slide-decks]]
