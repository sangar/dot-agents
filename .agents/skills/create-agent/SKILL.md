---
name: create-agent
description: >-
  Create Claude Code subagents as single Markdown files in .agents/agents/.
  Use when creating, changing or reviewing a subagent, or when the user
  mentions agents, subagents, .agents/agents or ~/.claude/agents.
---

# Creating Agents

A subagent is one Markdown file: YAML frontmatter for its settings, and a body that becomes its system prompt. Use `.agents/agents/planner.md` as the reference.

## Where Agents Live

| Scope | Path | Loaded through |
|-------|------|----------------|
| Global | `.agents/agents/<name>.md` in this repository | `~/.claude/agents`, a symlink to that directory made by `install.sh` |
| One project | `.claude/agents/<name>.md` in that project | Claude Code directly |

The whole directory is linked, so a new agent needs no symlink of its own. Claude Code reads agents at session start.

## Before Creating

1. Check the built-in agents (`Explore`, `Plan`, `general-purpose`) and the existing files in `.agents/agents/`. Don't add an agent that duplicates one.
2. Settle with the user:
   - **Job**: the one thing it does
   - **When**: the situations the main agent should hand it work
   - **Tools**: what it needs, and whether it must be read-only
   - **Output**: what it returns

When the job is close to a built-in agent, start from that agent's prompt, as `planner` does from `Plan`.

## File Format

```markdown
---
name: reviewer
description: Read-only reviewer for the current diff. Use it after a change and before committing. Returns bugs ranked by severity, each with file, line and a failing scenario.
disallowedTools: Agent, Edit, Write, NotebookEdit
model: inherit
---

You review code changes for bugs. You never modify files.

## Process

1. Read `git diff` and the code around each change.
2. ...

## Output

End with the findings, most severe first. Say "No bugs found" when there are none.
```

## Frontmatter Fields

| Field | Required | Use |
|-------|----------|-----|
| `name` | yes | Lowercase with hyphens; no `:` |
| `description` | yes | What it does, when to use it, what it returns. The main agent reads only this to decide when to delegate |
| `tools` | no | Comma-separated allowlist. Leave it out to inherit every tool |
| `disallowedTools` | no | Comma-separated denylist taken from the inherited tools. Prefer this for read-only agents |
| `model` | no | `inherit` (default), `sonnet`, `opus`, `haiku` or a full model ID |
| `effort` | no | `low`, `medium`, `high`, `xhigh` or `max` |
| `skills` | no | Skills to load into the agent at startup |
| `maxTurns` | no | Upper bound on the agent's turns |
| `isolation` | no | `worktree` to run it in its own git worktree |
| `omitClaudeMd` | no | `true` to leave out CLAUDE.md |

Claude Code also accepts `permissionMode`, `mcpServers`, `hooks`, `memory` and `background`. Add a field only when the agent needs it.

## Writing the Prompt

- Open with the role in one sentence.
- Give it one job. Split an agent that needs "and" to describe it.
- State limits plainly, and back them with `tools` or `disallowedTools`: a prompt alone doesn't stop a tool call.
- List the steps it follows, short and in order.
- Define the end of its reply. The main agent sees only the final message, so say what that message holds.
- Keep it short. CLAUDE.md already loads into the agent unless `omitClaudeMd` is set; don't repeat it.
- Leave out settings no runtime reads: retry policies, telemetry, timeouts, memory schemas, handoff contracts.

## Verify

1. From a directory outside the repository, list the agents a fresh session sees:

   ```bash
   claude -p --model haiku "Without using any tools, reply with only the comma-separated names of the subagent types the Agent tool offers."
   ```

2. Run the agent once on a real task and check its reply against the output you defined.

## Checklist

- [ ] No built-in or existing agent already does this
- [ ] `name` and `description` set; the description says when to use it
- [ ] Tool access matches the job; read-only agents block the editing tools
- [ ] The prompt defines the final output
- [ ] A fresh session lists the agent
