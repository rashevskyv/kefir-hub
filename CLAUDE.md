@AGENTS.md

Project rules live in AGENTS.md (imported above). Work queue: plan.md. Shipped history: docs/dev/CHANGELOG.md.
Claude Code specifics: `.claude/settings.json` runs the SpannerCG sync hook at session start.
Skills are canonical in `.agents/skills/*`; `.claude/skills/*`
only point there.
