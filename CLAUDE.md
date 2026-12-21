# Project instructions

This project designs a battery-powered door sensor. It's iterative exploration, so the docs are working notes.

## Decisions

All decisions live in [docs/decisions.md](docs/decisions.md). Read it at the start of every session.

- **Don't revisit settled decisions.** Treat anything under Decided as fixed. Don't re-argue it, re-research it, or re-ask the user about it.
- **Don't push on deferred topics** until their "decide when" trigger is met.
- **Record every new decision right away**, with the date, the decision, the reason, and a link to the doc that has the details. A decision is anything the user settles: a requirement, a choice between options, or something ruled out or deferred.
- **Keep the other docs consistent.** When a decision is recorded, update the README or the relevant doc in `docs/` to match, and remove any open questions it answers.
- **If new information conflicts with a decision**, tell the user and ask before changing anything. Never change a decision silently. When one is reversed, mark the old entry superseded and link to the new one.

## Docs layout

- [README.md](README.md): overview, requirements, battery budget, observability, and general open questions.
- [docs/decisions.md](docs/decisions.md): the decision log.
- [docs/radio-options.md](docs/radio-options.md): radio and network choices, including the home network (eero Pro 7, Thread 1.3 border router).
- [docs/battery-options.md](docs/battery-options.md): coin cell choices.
- [docs/home-automation-platforms.md](docs/home-automation-platforms.md): what on the LAN could consume the data (Home Assistant and alternatives).
- [docs/waking-a-sleeping-sensor.md](docs/waking-a-sleeping-sensor.md): on-demand pings, polling, and CSL.
- [docs/smoke-test.md](docs/smoke-test.md): the first Zigbee test between the two TinyC6 boards.

When a topic grows large in the README, split it into its own doc under `docs/` and link to it.
