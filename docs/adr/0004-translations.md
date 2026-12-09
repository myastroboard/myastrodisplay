# ADR 0004: Translations on the screen

- Status: accepted
- Date: 2026-12-09
- Specifies: CLAUDE.md, relaxation of the organization standards section 3 (i18n).

## Context

MyAstroBoard is multilingual (de, en, es, fr, it, pt today) and the screen must follow it. The
firmware ships no translations: a language added to MyAstroBoard must reach the screen without a
firmware update. The summary already carries every text the screen shows (`labels`, in the user's
language). Three moments are not covered by it: setup before a server is known, pairing (no token
yet, so no summary), and a server that stops answering after pairing.

## Decision

| When | Where the texts come from |
|---|---|
| After pairing | The summary's `labels`, in the user's language. |
| Server unreachable after pairing | The last `labels` received, kept in NVS. |
| Pairing (code on screen) | `/info` `labels`, in the language the installer page sent (`MAD1 LANG`), passed to the server as `Accept-Language` (MyAstroBoard keeps the primary subtag, then falls back to English). Kept in NVS. |
| Wi-Fi setup, before any server | Built-in English, a few words. The user reads the installer page, which is translated, at that moment. |

- **Numbers** use the decimal separator the server sends as a label (`decimal_separator`), so the
  firmware holds no per-language rule.
- **Times** are sent as 24 h `HH:MM`; the firmware writes them in 12 h when `time_format` says so.
- **Fonts** cover Latin-1, Latin Extended-A (Central European letters such as ł, č, ő), Œ/œ, and
  common typographic punctuation (dashes, curly quotes, ellipsis, bullet): event titles and
  user-typed location names can hold any of them. A script outside these ranges (Greek,
  Cyrillic, CJK) would need new fonts and a new decision.
- Built-in English remains as the last fallback for any missing label. While the connector is
  off, `/info` answers 404 like every other route, so `connector_disabled` only exists in labels
  saved earlier; on a fresh install it is built-in English.

## Consequences

- MyAstroBoard adds `labels` to `/info`, honouring `Accept-Language`, and `decimal_separator` to
  the summary labels (additive to API v1).
- The setup line protocol gains `MAD1 LANG <code>` ([setup-protocol.md](../setup-protocol.md)).
- The fonts grow by about 300 KB; the OTA slots have room for it.
