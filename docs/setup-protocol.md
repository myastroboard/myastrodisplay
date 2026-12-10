# Setup over USB serial

How the installer page ([myastroboard.org/myastrodisplay](https://myastroboard.org/myastrodisplay),
[ADR 0003](adr/0003-setup-flow.md)) sets a screen up once its firmware is flashed. Everything goes
over the USB serial port the page opened for ESP Web Tools, at 115200 baud. The same port carries
the firmware's log output: the page reads only what is described here and ignores the rest.

## 1. Wi-Fi: Improv Serial

Standard [Improv Serial](https://www.improv-wifi.com/serial/) version 1, as ESP Web Tools speaks it.

| RPC | Answer |
|---|---|
| Get current state (`0x02`) | `Authorized` without Wi-Fi, `Provisioned` when connected (then an empty RPC result) |
| Get device info (`0x03`) | `MyAstroDisplay`, firmware version, `ESP32-S3`, device name (`myastrodisplay-xxxx`, also its DHCP hostname) |
| Get Wi-Fi networks (`0x04`) | One result per visible network (SSID, RSSI, `YES`/`NO` secured), strongest first, then an empty result |
| Send Wi-Fi settings (`0x01`) | `Provisioning`, then `Provisioned` and an empty result when connected within 15 s; otherwise error `Unable to connect` and `Authorized` again |

The credentials are kept in NVS only once the connection worked. The device sends no "visit
device" URL: it serves no web page.

## 2. Server address: MAD1 lines

Text lines ended by `\n` (or `\r\n`). The page should send a `\n` first, so its command starts on a
fresh line whatever came before.

| Page sends | Device answers |
|---|---|
| `MAD1 SERVER <address>` | `MAD1 OK SERVER <normalized address> <MyAstroBoard version>`, or `MAD1 ERROR SERVER <code>[ <message>]` |
| `MAD1 LANG <tag>` | `MAD1 OK LANG <tag>`, or `MAD1 ERROR LANG invalid` |
| `MAD1 STATUS` | `MAD1 STATUS firmware=<version> wifi=connected\|disconnected server=set\|unset paired=yes\|no lang=<tag>\|unset` |
| anything else after `MAD1 ` | `MAD1 ERROR UNKNOWN` |

On `SERVER`, the device checks the address, calls `GET /api/myastrodisplay/v1/info` there, and
saves the address only if a compatible MyAstroBoard answers. Error codes:

| Code | Meaning | What the page tells the user |
|---|---|---|
| `invalid_url` | Not an address the screen accepts; an English reason follows | The reason. Plain `http://` is only accepted on the local network (192.168.x.x, 10.x.x.x, 172.16-31.x.x, `.local`). |
| `no_wifi` | Wi-Fi is not connected | Set up Wi-Fi first |
| `unreachable` | No answer (address, port, firewall, or certificate refused) | Check the address in *My screens* |
| `disabled` | 404: the MyAstroDisplay connector is off, or this is not a MyAstroBoard | Ask the administrator to enable it |
| `not_myastroboard` | Something answered, but not MyAstroBoard | Check the address |
| `api_unsupported` | The server does not speak this firmware's API version | Update MyAstroBoard or the screen |
| `http_<status>` | Any other HTTP status | Show the status |

On `LANG`, the device saves the page's language, a BCP 47 tag such as `fr` or `pt-BR` (a 2-3
letter language, then subtags of 1-8 letters or digits, 16 characters at most), and sends it as
`Accept-Language` from then on. The page sends it before `SERVER`, so the pairing texts that
`/info` returns, kept by the screen, are in the user's language
([ADR 0004](adr/0004-translations.md)).

The page waits for the `MAD1` answer to each command, 2 s for `STATUS` and `LANG`, 15 s for `SERVER` (the
device calls the server). Without an answer it sends the command again: the first bytes after the
port opens can be lost on the USB link, as with Improv, which ESP Web Tools also retries.

The protocol name carries its version (`MAD1`): a change that is not backward compatible becomes
`MAD2`, and the firmware keeps answering `MAD1` for at least one release.
