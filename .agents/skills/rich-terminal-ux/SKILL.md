---
name: rich-terminal-ux
description: Design, implement, refactor, and review command-line interfaces with modern rich terminal UX and interactive execution feedback. Apply whenever creating or modifying a CLI, developer tool, terminal command, installer, migration, build tool, deployment tool, batch processor, or terminal-based workflow, including when visual feedback is not explicitly requested. Choose proportionate status indicators, live progress, semantic styling, interactive prompts, structured summaries, and accessible fallbacks while preserving scripting, piping, and automation contracts. Use existing language and framework conventions rather than imposing a full-screen TUI.
---
# Rich Terminal UX

## Default rule
Treat terminal feedback as part of the CLI's functional design, not optional decoration. Communicate actual execution state. Apply rich feedback to human-facing commands by default where useful; keep short commands short and machine-facing output stable.

## Implementation workflow
1. Inspect the existing CLI, output contracts, dependencies, supported terminals, and project conventions. Reuse the existing renderer or select a maintained library compatible with the stack. Do not add dependencies for trivial styling.
2. Model operations as pending, running, succeeded, failed, skipped, or cancelled. Separate execution events from rendering so plain, interactive, and structured output can share the same underlying state.
3. Choose the smallest useful feedback pattern:
   - Immediate operations: concise result or error; no spinner.
   - Unknown-duration operations: spinner plus an actionable phase label.
   - Measurable operations: progress bar or counts, percentage only when total is known, ETA only when meaningful.
   - Multi-stage operations: live task list or tree, with final states and optional elapsed time.
   - Streaming logs: readable lines or a bounded live region; preserve important diagnostics.
   - Interactive choices: keyboard-friendly prompts with defaults where safe, cancellation, and noninteractive flag equivalents.
4. Implement capability-aware rendering and output separation as below. Never replace a script-compatible interface with a mandatory interactive experience.
5. Test actual success, failure, cancellation, redirection, and noninteractive behavior; report any untested cases.

## Visual and behavioral conventions
- Use restrained semantic color: green success, yellow warning, red error, cyan/blue active, dim secondary metadata. Never rely on color alone; include text or distinct symbols.
- Use consistent symbols such as checkmark, cross, warning, and pending dot; provide ASCII equivalents where Unicode is unsupported. Align task labels, counters, and durations; adapt to terminal width and wrap safely.
- Prefer concise verb-led labels, meaningful phase names, and clear final summaries. Avoid excessive borders, banners, emojis, animation, or decorative output.
- Render progress from actual events, not fabricated percentages or delays. Throttle redraws to avoid flicker and excessive CPU. Keep completed states visible when useful.
- Coordinate concurrent updates through one renderer. Suspend live rendering around prompts and persistent log output. Restore cursor, terminal modes, and styles on completion, failure, or interruption.
- Errors must identify what failed, why when known, and a useful next action. Keep stack traces behind verbose/debug mode when appropriate; do not swallow diagnostic details or misrepresent partial success.
- Never display secrets, credentials, tokens, or sensitive arguments in feedback. Sanitize untrusted terminal control characters.

## Compatibility contract
- Preserve stdout for primary results and machine-readable data; route human progress and diagnostics to stderr unless the established CLI contract requires otherwise. Detect TTY capability on the stream being rendered.
- In redirected output, CI, dumb terminals, or noninteractive mode, default to stable line-oriented feedback (no cursor movement, spinners, or unsolicited prompts). Permit explicit opt-in where safe.
- Honor NO_COLOR and relevant existing color options. Support plain/no-progress modes where appropriate; honor terminal width and reduced-animation preferences when available. Do not assume all terminals support ANSI or Unicode.
- Preserve existing JSON/CSV schemas, stdout semantics, exit codes, flags, and backward compatibility. Structured output must contain no decoration. Keep diagnostics off machine-readable stdout.
- Provide flags or established configuration for noninteractive execution, quiet output, and verbose diagnostics as appropriate. Never silently approve destructive actions in unattended mode; require explicit authorization.
- Use nonzero exit codes for failures and appropriate cancellation semantics; stop background tasks and close resources cleanly.

## Reference patterns
```text
$ tool build
  [ok] Resolve dependencies             0.4s
  [ok] Validate configuration           0.2s
  [..] Build application                 7/10
  [  ] Publish artifacts
```
Final summary example: `Build complete: 3 artifacts in 4.2s`.
Failure example: `Build failed: configuration file missing. Run tool init or pass --config PATH.`

## Library selection
Prefer the project's current library. Illustrative choices: Python Rich; JavaScript/TypeScript Clack, Ora, Listr2 or Ink; Go Bubble Tea, Lip Gloss or Huh; Rust Indicatif or Ratatui; .NET Spectre.Console. Verify current APIs against installed versions or official docs when implementing. Use a full TUI only if persistent interactive navigation materially benefits the task.

## Acceptance checklist
- Useful feedback appears promptly for long-running operations and reflects real state.
- Success, failure, skipped work, and cancellation are distinguishable without color.
- Piped/redirected and structured output remain parseable and free of animation.
- Quiet, verbose, noninteractive, and no-color behavior respect the CLI contract.
- Narrow terminals, concurrent output, and interrupted operations do not corrupt display.
- Tests cover rendering modes and exit behavior; use a pseudo-terminal for interactive tests where feasible.
