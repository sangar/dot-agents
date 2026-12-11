---
description: CLI and terminal UX standards using the rich-terminal-ux skill
alwaysApply: true
---

# CLI UX rule

Whenever creating, modifying, or reviewing a CLI or terminal-based workflow, apply the `rich-terminal-ux` skill if available. Rich Terminal UX is the default for human-facing commands, not an optional polish pass.

- Provide immediate, meaningful execution feedback for long-running work using semantic status indicators, spinners for indeterminate work, determinate progress where measurable, and task lists for multi-stage work. Prefer concise results for instant commands.
- Use restrained semantic colors, accessible text labels, consistent symbols, clear errors and useful completion summaries. Never fabricate progress or add unnecessary animation.
- Preserve automation: keep machine-readable stdout clean, send human progress to stderr where compatible, detect TTY capability, honor NO_COLOR, and use stable plain output in noninteractive environments. Provide noninteractive equivalents for prompts.
- Reuse existing dependencies and conventions. Choose the simplest appropriate renderer; do not impose a full TUI or break existing flags, output formats, or exit codes.
- Handle concurrent output, failures, cancellation, and terminal cleanup. Test interactive and redirected execution, structured output, and failure paths. Report untested behavior.

A CLI change is not complete until its human feedback and scripting compatibility have both been considered.
