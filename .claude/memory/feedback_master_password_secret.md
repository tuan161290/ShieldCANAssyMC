---
name: feedback-master-password-secret
description: "Only Tuấn knows the Master password — never write, mention or hint at it in UI, docs, tests, commits or replies"
metadata:
  node_type: memory
  type: feedback
  originSessionId: b452042b-fdc6-4106-b769-ed6a901f786c
  modified: 2026-12-14T10:58:35.717Z
---

The WinUI app's Master password is known only to the user. Do not mention or hint at it anywhere others can read: UI text, tooltips, BAN-GIAO, UI-SPEC, tests, commit messages. Never write the literal into any file or repeat it in a reply or command. Do not suggest it as a way to do something ("log in with the master password to edit the job"); say nothing about it unless the user raises it.

**Why:** the user said so on 2026-11-02. A plaintext test and a refusal message like "that is the master password" both give it away.

**How to apply:** tests use `UserAccess::SetMasterPasswordForTests` with a fake value; UI strings for login stay level-neutral; rotating it means the user computes salt + hash alone and only those go in `UserAccess.cpp`.
