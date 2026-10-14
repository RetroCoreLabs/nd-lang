# Task queue

**Next:** the "Next" line of `PLAN.md`. One card at a time. When a card ends, the next one starts in a NEW agent with an empty context.

## How the queue is run (owner's rule, 2026-10-13)

- One card is one narrow task. One agent takes one card, does it, writes the result, and EXITS.
- A card has a stop rule: about 60 tool calls. At the limit the agent stops and reports what is left. The left-over becomes a new, smaller card. No agent works through a list.
- The agent prompt is short: the card text, the standard rules below, nothing else. It does not read the whole plan, the whole skill file or the whole `BUGS.md`; the card names the exact files.
- The coordinator launches the next card only when the previous one has reported and its result is committed. It never sends a running agent a second instruction.
- XMSG work (`runtime/ndlibxmsg`, `ndxmsgd`, XMP routines) is on hold. No card touches it.
- A card that needs an owner decision does not start. The decision list is in `PLAN.md`.

## Standard rules for every card (put these lines in the prompt, no more)

- **Copy the real compiler** (owner, 2026-10-13): ours always does what the real compiler does, and the
  difference with the manual is documented (manual sentence and source, probe, real behaviour, manual
  behaviour, ours). Only when 100% sure (proved by a probe run on the real compiler). Every case gets new
  unit tests for both sides: a unit case for ours and the probe with its real object and printed output
  for the oracle (byte test and e2e test). Not sure: stay refused by name and open a `BUGS.md` entry.

- Repo is the current folder, in WSL. Verify before stating; a document is a claim. No workaround: fix at the root or write the open problem into `BUGS.md` by name.
- Plain short words. Keep every true comment; add comments. No drive letters or home paths in repo files. No mention of any AI in files or commit messages.
- Never kill by process name, only by PID of a process you started. Never delete a folder without listing it first.
- Scratch output goes under your own folder in the WSL home, never inside the repo. Own build folder, Debug with `-fsanitize=address,undefined`. Run ctest only with stdin from `/dev/null`. A gate that says Skipped was not tested.
- Never commit. Final message: outcome first, short sentences, numbers with gate names, what is left.

## Cards

The cards are the todos of `PLAN.md` (phases A to J), taken in the order of its "Next" line.
