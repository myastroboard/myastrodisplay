# Privacy

What a MyAstroDisplay screen keeps and sends (organization standards, section 8). The operator of
the MyAstroBoard server is the data controller; the screen itself holds no account.

## Stored on the screen

In NVS flash, erased by a factory reset (BOOT held 10 s) or a full install from the installer page:

| Data | Why |
|---|---|
| Wi-Fi network name and password | To join the home network |
| MyAstroBoard address, device token | To fetch the summary; the token is never logged |
| Cloudflare Access service token, when set | To pass Cloudflare Access in front of the server |
| Last labels, display rotation, language | To show the right texts and orientation at start |
| Update notes (`ota_trying`, `ota_failed`, `ota_failures`) | Not to retry a release that rolled back ([ADR 0007](adr/0007-ota-updates.md)) |

## Sent

| To | What | When | Country |
|---|---|---|---|
| The user's MyAstroBoard server | Device token, firmware version, language, public or local IP address | Every poll ([server contract](https://github.com/myastroboard/myastroboard/blob/main/docs/MYASTRODISPLAY_API.md)) | Where the operator hosts it |
| GitHub Pages (`myastroboard.github.io`) | Public IP address, User-Agent `MyAstroDisplay/<version>`; no token, no server address | Once a day, to look for an update ([ADR 0007](adr/0007-ota-updates.md)) | United States (GitHub, Inc.) |

The screen opens no port, except its Wi-Fi portal while it is open. It sends nothing to any
other third party: its clock comes from the server's `Date` header ([ADR 0005](adr/0005-clock-from-server.md)).
