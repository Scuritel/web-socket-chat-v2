The repository is small and uses a prompt-driven development flow (see `.github/prompts/*` and `.specify/*`). These instructions help an AI coding agent be immediately productive in this project.

- Project overview
  - This repository appears to be a WebSocket-based chat app (name: `web-socket-chat-v2`). The workspace contains repository configuration and prompt templates in `.github/prompts/` and runbook/scripts in `.specify/`.

- Where to start
  - Inspect `.github/prompts/` to understand the repo's accepted prompt formats and developer preferences. Files of interest:
    - `.github/prompts/speckit.*.prompt.md` — core prompt templates used for analyze/implement/plan/specify tasks.
  - Check `.specify/` for automation scripts and memory templates. Useful directories:
    - `.specify/scripts/` — automation scripts (both bash and powershell); `.vscode/settings.json` allows the editor to auto-approve scripts in these folders.

- Build & run
  - There are no obvious language-specific build files (no `package.json`, `pyproject.toml`, etc.) in the repository root. Before making code changes, search for language-specific files or ask the maintainer which runtime and commands are expected. If none exist, prefer making low-risk docs, prompts, or CI changes.

- Tests & linting
  - No test framework configuration detected. If adding tests, follow the project's prompt-driven workflow: update `.github/prompts/*` as needed and add `.specify/scripts/` entries for running tests.

- Project-specific conventions
  - Prompt-first development: Use and extend templates in `.github/prompts/` when creating new AI-driven tasks.
  - Scripts in `.specify/scripts/powershell/` and `.specify/scripts/bash/` are allowed to run automatically by editor settings (see `.vscode/settings.json`). Be mindful when generating or editing scripts there.

- Integration points & external dependencies
  - No explicit external services or dependencies were discovered in repository metadata. If editing runtime code, add a top-line comment documenting required runtimes and external services.

- Examples and patterns
  - Example: To add a new feature, create or update a `speckit.*.prompt.md` template under `.github/prompts/` and add a corresponding automation script under `.specify/scripts/` that implements or validates the change.
  - Example: Use `.specify/memory/` to store or update project-specific memory snippets referenced by prompts.

- Safety and scope
  - Avoid creating or executing network-connecting code without explicit instructions. Prefer documentation, prompts, and scripts that operate locally.

- Helpful file references
  - `.github/prompts/` — primary place for AI-agent prompt templates
  - `.specify/` — scripts, templates, and memory used by automation
  - `.vscode/settings.json` — shows that scripts under `.specify/scripts/` are auto-approved by the editor

If any of the above is incorrect or you'd like more detailed guidance (for example: detect project language, add CI workflows, or write an agent-specific `AGENT.md`), tell me what to inspect next and I'll iterate.
