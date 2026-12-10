<!-- Keep it short. The "why" matters more than a blow-by-blow of the diff. -->

## What & why

<!-- What changes, and what problem it solves. -->

## Related issues

<!-- e.g. Fixes #123 - or "none" -->

## Type of change

- [ ] Bug fix
- [ ] New feature
- [ ] Refactor / internal only
- [ ] Docs
- [ ] Breaking change (setup protocol, stored settings, or a server contract change)

## Tested on the board

<!-- What you checked on the screen itself, and photos for any visual change. The CI cannot see
the hardware. Delete this section for a change that does not touch the firmware's behavior. -->

## Checklist

- [ ] Branch is `<type>/...` (`feature/`, `fix/`, `chore/`, `docs/`, ...), rebased on the latest `main`
- [ ] Green: `pio run`, `pio test -e native`, `clang-format --dry-run -Werror $(git ls-files '*.cpp' '*.h')`
- [ ] Tests added or updated for the change (`src/model/` logic is host-tested)
- [ ] `CHANGELOG.md` bullet under `## [Unreleased]` (required for `feature/` and `fix/` branches) and `docs/` updated for any user-facing change
- [ ] Server API unchanged, or the change agreed in MyAstroBoard's `docs/MYASTRODISPLAY_API.md` first
- [ ] All code and comments in English; logging through `MAD_LOG*` only, never a token or password
