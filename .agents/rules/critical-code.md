---
description: Critical code - propose designs and APIs for approval, and keep changes small enough to review line by line
alwaysApply: true
---

# Critical Code

Critical code is architecture, public APIs, and code where a bug costs money, data or security (auth, payments, migrations).

- Propose the design or API and wait for approval before writing it.
- Keep each change small enough to review line by line; stop after each step.

Non-critical code (dashboards, debugging tools, one-off scripts): work freely.
