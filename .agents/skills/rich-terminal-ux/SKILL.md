---
name: rich-terminal-ux
description: Terminal output rules for command-line tools in any language - progress, spinners, colour, prompts, errors, summaries, help text and exit codes - that keep piped, redirected and --json output stable for scripts. Use when creating, changing or reviewing a CLI, installer, build, deploy or migration tool, or batch job, or when the user mentions spinners, progress bars, colour, NO_COLOR, TTY detection, prompts, --json, --quiet or exit codes. Skip one-off scripts.
---

# Rich Terminal UX

A CLI has two audiences. A person at a terminal needs to see what it is doing and how it ended. A script needs stdout, exit codes and flags that never change. Give the person a live display on stderr when stderr is a terminal; keep everything else plain.

## Compatibility contract

- stdout carries the result: data, `--json`, file paths. Progress, status, warnings and errors go to stderr.
- `--json` and CSV output contain no colour, symbols or log lines, and keep their schema.
- Keep existing flags, output formats and exit codes. Add; don't change.
- Check `isatty` on the stream you render to (usually stderr), not on stdout.
- Use plain mode when that stream is not a TTY, `TERM=dumb`, or `CI` is set: no colour, no `\r`, no cursor movement, no spinners. Print one line per finished step, and a progress line at least every 30 s during long steps so CI doesn't kill a silent job.
- Colour is off when `NO_COLOR` is non-empty or `--no-color` is passed, and on when `FORCE_COLOR` is set, even in plain mode.
- Unicode symbols only when `LC_ALL`, `LC_CTYPE` or `LANG` contains `UTF-8`; otherwise the ASCII forms below.
- Width comes from the terminal, then `COLUMNS`, then 80. Truncate live lines to fit; a wrapped live line corrupts every redraw.
- Never prompt when stdin is not a TTY or `--yes`/`--no-input` is passed. If an answer is required, exit 2 with a message naming the flag. Destructive actions never default to yes.
- Exit codes: 0 success, 1 failure (including partial failure), 2 usage error, 130 on Ctrl-C.
- Flush after each line. Python and C block-buffer stdout when piped, so progress arrives late or out of order.
- A closed pipe (`tool | head`) ends the program quietly: no traceback, no "Broken pipe" error.

## Pick the feedback

| Operation | Show |
|---|---|
| Finishes in under a second | The result or the error. No spinner. |
| Unknown length | A spinner within 100 ms, naming the current step: `Download index.json`, not `Working…` |
| Known total | A count or bar: `142/500 files`. Percentage only with a real total; ETA only once the rate is steady. |
| Several steps | A task list. Every step ends done, failed or skipped, with its time. |
| Parallel work | One line per worker, or one total. Workers send events; a single renderer writes to the terminal. |
| A choice | A prompt with a safe default, Ctrl-C to cancel, and a flag that answers it without asking. |

- Progress comes from real events: no invented percentages, no sleeps, no spinner after the work has stopped.
- Redraw at most 10 times a second.
- Pause the live display before a prompt or a log line, then resume it below.
- On success, failure, SIGINT and SIGTERM: show the cursor, reset styles, leave raw mode, and leave the final state on screen.
- On Ctrl-C: stop workers, mark unfinished steps skipped, print `Cancelled after 3 of 5 steps`, exit 130. A second Ctrl-C exits at once.

## Style

| State | Unicode | ASCII | Colour |
|---|---|---|---|
| pending | `·` | `[    ]` | dim |
| running | spinner | `[ .. ]` | cyan |
| done | `✓` | `[ ok ]` | green |
| failed | `✗` | `[fail]` | red |
| skipped | `-` | `[skip]` | dim |

- Colour never carries meaning alone; the symbol and words do. Warnings are yellow and start with `warning:`, errors are red and start with `error:`.
- Labels start with a verb (`Resolve dependencies`, `Upload 3 files`) and use the same words in the task list and the summary.
- Right-align times and counts in one column. Times and paths are dim.
- No banners, boxes, emoji or ASCII art.

## Errors and summaries

- An error says what failed, why, and what to do next: `error: no config at ./tool.toml. Run tool init or pass --config PATH.`
- Stack traces only with `--verbose`; without it, still print the underlying error message.
- Mixed results get a count of each outcome, then the failures by name: `Migrated 47 tables: 2 failed, 1 skipped`. Exit 1 if anything failed.
- Escape control characters in untrusted text (file names, server messages, input) so it cannot move the cursor or rewrite the screen.
- Never print secrets, tokens or passwords, including in echoed commands, URLs and `--verbose` output.

## Help and version

- `-h` and `--help` print to stdout and exit 0: one-line summary, usage line, flags with defaults, two or three examples. Plain text within 80 columns.
- A usage error prints the problem and the usage line to stderr and exits 2.
- `--version` prints only the version, to stdout.

## Examples

In a terminal:

```text
$ tool build
✓ Resolve dependencies     0.4s
✓ Validate configuration   0.2s
⠹ Build application        7/10
· Publish artifacts
```

The same run in plain mode, failing:

```text
$ tool build 2>&1 | cat
✓ Resolve dependencies (0.4s)
✓ Validate configuration (0.2s)
  Build application 4/10
✗ Build application (41.0s)
- Publish artifacts (skipped)
error: src/parse.c:42: undefined reference to 'lex'. Run tool build --verbose for the full log.
Build failed: 2 done, 1 failed, 1 skipped in 41.6s
$ echo $?
1
```

## Libraries

Use what the project already uses. Colour and a single `\r`-redrawn line need no library in any language. Otherwise:

| Language | Default | Full-screen TUI only |
|---|---|---|
| Python | Rich | Textual |
| JS/TS | `@clack/prompts`; Listr2 for task lists | Ink |
| Go | Lip Gloss, Huh | Bubble Tea |
| Rust | indicatif, dialoguer | Ratatui |
| .NET | Spectre.Console | Terminal.Gui |
| Ruby | stdlib `IO#tty?`, `io/console`; Thor's `say` and `yes?` on Thor CLIs | none |
| C | libmc `terminal.h` (see `modern-c`) | none |

Check the installed version's API before using it. Build a full-screen TUI only when the user navigates persistent state, such as a log browser or a dashboard, and then follow `rich-tui-ux`.

## Test

Check the output of each, not just the exit code:

```sh
tool build                                  # live display, cursor restored at the end
tool build 2>&1 | cat -v | grep -c '\^\['    # 0: no escape codes when piped
tool build --json 2>/dev/null | jq .        # stdout is valid JSON and nothing else
NO_COLOR=1 tool build                       # no colour
TERM=dumb tool build                        # plain mode
COLUMNS=40 tool build                       # live lines truncated, not wrapped
tool delete </dev/null                      # no prompt; exits 2 naming --yes
tool build | head -1                        # no broken-pipe error
tool build; echo $?                         # press Ctrl-C: 130, terminal intact
```

In automated tests, snapshot the plain output, and run rich mode under a real pseudo-terminal: `script -q /dev/null tool build` on macOS, `script -qec 'tool build' /dev/null` on Linux, or the test framework's pty helper. Don't stub `isatty`.
