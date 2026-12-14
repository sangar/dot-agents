---
name: rich-tui-ux
description: Rules for full-screen terminal apps (TUIs) in any language - entering and restoring the terminal, the event loop, rendering, layout, focus, keybindings, colour, resize, suspend and testing. Use when building, changing or reviewing a TUI, terminal dashboard, interactive picker, or log, file or git browser, or when the user mentions a TUI, full-screen terminal app, alternate screen, raw mode, keybindings, Bubble Tea, Ratatui, Textual or Ink. For ordinary command output, progress and prompts, use rich-terminal-ux instead.
---

# Rich TUI UX

If the tool only needs progress, status, or a one-shot prompt, use rich-terminal-ux. Use this skill only when the user needs to navigate persistent state on the full screen.

A full-screen TUI takes over the terminal: alternate screen, raw mode, its own event loop. The rules in `rich-terminal-ux` on stdout, exit codes, `NO_COLOR`, untrusted text and secrets apply here too.

## Scripts come first

- Every action in the TUI also exists as a non-interactive command or flag. The TUI is a front end over the same core.
- A TUI that returns nothing (a dashboard, a browser) starts only when stdin and stdout are terminals. Otherwise it exits 2 and names the non-interactive command.
- A TUI that returns a result (a picker) reads keys from and draws on `/dev/tty`, takes its list from stdin, and prints the choice to stdout after leaving the alternate screen, so `$(tool pick)` and `tool pick | xargs …` work. That's how `fzf` does it.
- `q` exits 0. Ctrl-C exits 130; in a picker so does Esc, printing nothing.

## Enter and restore the terminal

| Mode | Enter | Leave |
|---|---|---|
| Raw input | save termios, clear `ICANON`, `ECHO`, `ISIG`, `IXON` | restore the saved termios |
| Alternate screen | `\e[?1049h` | `\e[?1049l` |
| Hidden cursor | `\e[?25l` | `\e[?25h` |
| Bracketed paste | `\e[?2004h` | `\e[?2004l` |
| Mouse, only if used | `\e[?1002h\e[?1006h` | `\e[?1006l\e[?1002l` |

- Libraries do this; check that yours restores the terminal on every exit path below. Hand-roll it only in C.
- Leave in reverse order on quit, error, panic or uncaught exception, SIGTERM and SIGHUP. Use the language's guaranteed cleanup: `defer` in Go, `try`/`finally` in Python and JS, a panic hook in Rust.
- Print an error after leaving the alternate screen. Printed before, it disappears with the screen.
- In raw mode Ctrl-C and Ctrl-Z arrive as keys, not signals. Ctrl-C cancels a running operation, or quits if none is running. Ctrl-Z restores the terminal and raises `SIGTSTP`; on `SIGCONT` the app re-enters and redraws.
- Run `$EDITOR` or `$PAGER` the same way: leave, run it, re-enter, redraw.
- Capturing the mouse turns off the terminal's own text selection. Enable it only when clicks or the wheel do something, and keep every mouse action on a key too.

## Event loop and rendering

- The screen is a function of state. Key, resize, timer and data events update the state; one render then draws it.
- Render only after an event, never in a busy loop: an idle TUI uses 0% CPU. Cap redraws at 60 a second.
- Send each frame in one write and let the library diff frames.
- Never block the loop. Network, disk and subprocess work run in the background and report back as events; keys keep working meanwhile.
- A keypress shows its effect in the next frame. Quit within 100 ms: cancel background work instead of waiting for it.
- On resize (`SIGWINCH`), lay out and redraw at once, keeping the selection and scroll position.
- Measure text in display columns, not bytes or code points: CJK and most emoji take 2 columns, combining marks 0. Truncate with `…`; text never crosses a pane border.

## Layout

```text
┏ Branches ━━━━━━━━━━┓┌ Log: main ─────────────────────────────────────────────┐
┃> main              ┃│ a1b2c3d Fix login redirect                         2h  │
┃  feature/search    ┃│ 9f8e7d6 Add rate limit                             1d  │
┃  fix/typo          ┃│ 4c5d6e7 Update dependencies                        3d  │
┃                    ┃│ 0b1c2d3 Initial commit                             9d  │
┗━━━━━━━━━━━━━━ 1/3 ━┛└──────────────────────────────────────────────── 1/240 ─┘
 j/k move  enter open  tab pane  / search  d delete  ? help
```

- Design for 80×24. Below the smallest size you support, show `Terminal too small: need 60×15, have 40×10` instead of a broken layout.
- One pane has focus. Mark it with a heavy or bold border and title, not colour alone. Unfocused panes keep their selection, dimmed.
- The selected row is in reverse video (`>` above). Move the terminal cursor to it, even while hidden, so screen magnifiers and readers follow focus.
- The last line is a status bar: the 4 to 6 keys that work in the focused pane, then `? help`.
- Lists keep 2 rows of margin around the selection when scrolling and show the position: `12/340`.
- An empty pane says why and what to do: `No branches match "foo". Esc clears the search.`
- A loading pane shows a spinner and what is loading, never a blank pane.
- Errors appear in the status bar or in the pane that failed, stay until the next keypress, and never crash the app. Info messages clear after 3 s.
- Live data never moves focus. The selection stays on the same item, tracked by ID rather than row number. A followed log sticks to the bottom only while the user is at the bottom.

## Keys

| Key | Action |
|---|---|
| `↑` `↓`, `j` `k` | Move |
| `g` `G`, `Home` `End` | Top, bottom |
| `Ctrl-d` `Ctrl-u`, `PgDn` `PgUp` | Half page, page |
| `Tab` `Shift-Tab` | Next, previous pane |
| `Enter` | Open or confirm |
| `Esc` | Back, close a dialog, clear the search |
| `/` `n` `N` | Search, next match, previous match |
| `?` | Help dialog listing every key for the focused pane |
| `q` | Quit; in a dialog, close it |
| `Ctrl-C` | Cancel the running operation, else quit |

- Arrow keys and vim keys both work. Every action has a key; the mouse is extra.
- A destructive action asks in a dialog that names the target and defaults to No (`Delete branch feature/search? [y/N]`), or runs at once and offers undo.
- Ask before quitting only when there is unsaved work.
- Don't bind keys a terminal can't tell apart: `Ctrl-H` is Backspace, `Ctrl-I` is Tab, `Ctrl-M` is Enter, `Ctrl-[` is Esc, and `Ctrl-Shift-letter` is `Ctrl-letter`. Leave `Ctrl-B` and `Ctrl-A` to tmux and screen. Cmd never reaches the app on macOS.
- Alt arrives as Esc followed by the key. Treat a lone Esc as Esc after 50 ms with no following byte.
- Text fields take the readline keys `Ctrl-A`, `Ctrl-E`, `Ctrl-W` and `Ctrl-U`. Pastes arrive through bracketed paste, so a pasted newline doesn't submit.

## Colour

- Use the 16 ANSI colours for roles, so the user's theme picks the shades and both light and dark themes work. Use 256 colours only when `TERM` contains `256color`, and truecolor only when `COLORTERM` is `truecolor` or `24bit`.
- Keep the terminal's default background; never paint the whole screen.
- With `NO_COLOR`, use only bold, dim, reverse and underline.

## Libraries

Use what the project already uses. Otherwise:

| Language | Default | Test with |
|---|---|---|
| Python | Textual | `App.run_test()` and `Pilot` |
| JS/TS | Ink | `ink-testing-library` |
| Go | Bubble Tea, Bubbles, Lip Gloss | `teatest` |
| Rust | Ratatui with crossterm | `TestBackend` |
| .NET | Terminal.Gui | |
| C | libmc `terminal.h` (see `modern-c`) | |

Check the installed version's API before using it.

## Test

- Unit-test the state update: send key events, assert the resulting state. Don't stub the terminal.
- Snapshot the screen through the library's test backend at 80×24 and at the smallest supported size.
- End to end, drive the real binary in tmux. Poll `capture-pane` until the expected text appears instead of sleeping.

```sh
tmux new-session -d -s t -x 80 -y 24 sh
tmux send-keys -t t 'tool' Enter
tmux send-keys -t t j j Enter
tmux capture-pane -t t -p                 # the screen as text
tmux resize-window -t t -x 40 -y 10       # re-laid out, or "Terminal too small"
tmux send-keys -t t q
tmux display -p -t t '#{alternate_on} #{cursor_flag} #{mouse_any_flag}'  # 0 1 0
tmux send-keys -t t 'stty -a | grep -Eo -- "-?(icanon|echo) "' Enter  # icanon, echo: no minus
tmux kill-session -t t
```

- Repeat the restore checks after Ctrl-C, after Ctrl-Z then `fg`, after `kill -TERM`, and after a forced crash.
- Also check `NO_COLOR=1`, `TERM=xterm` (no 256 colours), a light and a dark theme, and idle CPU: `ps -o %cpu= -p PID` stays at 0.
