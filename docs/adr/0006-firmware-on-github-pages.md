# ADR 0006: The firmware is served from this repository's GitHub Pages

- Status: accepted
- Date: 2026-12-10
- Settles: the open point of [ADR 0003](0003-setup-flow.md) on where the installer page fetches
  the firmware.

## Context

The installer page lives on the showcase website, `myastroboard.org/myastrodisplay`
([ADR 0003](0003-setup-flow.md)). ESP Web Tools fetches a manifest and the image it points to
from the browser, so both must be served with CORS headers that allow that origin.

- GitHub Release assets redirect to a storage host that sends no CORS headers: the browser
  refuses them.
- The website is static files on OVH shared hosting, uploaded by hand: putting each release's
  image there would add a manual step to every release, and a forgotten upload would leave the
  page on an old firmware.

## Decision

The `Publish firmware` workflow (`.github/workflows/pages.yml`) runs after every successful
release and publishes, on this repository's GitHub Pages:

- `https://myastroboard.github.io/myastrodisplay/firmware/manifest.json`: the ESP Web Tools
  manifest of the latest release (`new_install_prompt_erase`: a first install erases the flash,
  so no OTA state or old settings survive);
- `https://myastroboard.github.io/myastrodisplay/firmware/myastrodisplay-X.Y.Z-full.bin`: the
  image it points to, checked against the release's `SHA256SUMS` before publishing.

GitHub Pages answers every origin (`Access-Control-Allow-Origin: *`). The installer page only
holds the manifest's address, so a release reaches it without touching the website.

## Consequences

- One manual step less per release; the page always offers the latest release.
- Only the latest image is published there; older ones stay in the GitHub releases.
- The same place can serve the OTA metadata later (M3), with the same CORS-free fetch for
  screens.
- The repository's Pages must be set to "GitHub Actions" as its source, once.
