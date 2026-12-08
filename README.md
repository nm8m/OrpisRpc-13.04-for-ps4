# G7eem - PS4 activity on Discord

Based on [orbisRPC](https://github.com/SirHumza/orbisRPC) by SirHumza and CyberMask367. The code is theirs; this copy adds the changes listed below.

Shows the game running on a jailbroken PS4 on your Discord profile: name, cover art and a play timer, posted from the console itself with no PC running.

## What this copy changes

- **Its own name, icon and look.** The package installs as **G7eem**, with a new home-screen icon and background drawn by `scripts/gen_brand.py`, and its own Discord application, so the card is titled G7eem rather than someone else's app name.
- **Card text.** The second line is the game's own name, cleaned of trademark marks and platform suffixes. The third line is the session, like `PS4 - 45 min - 13.04`, instead of repeating "Playing on PlayStation 4" above a firmware version.
- **On-console title pack.** `orbisrpc/localpack.c` reads `/data/orbisRPC/titles.json` and resolves names and covers before any network source, so a retail game still gets its real name when Sony's metadata path is unreachable.
- **Test token, from the console.** A row on the Settings page asks Discord whether the saved token still works and says what came back, so a dead token reads as a dead token instead of a silent payload.
- **Copy logs to USB.** One row writes the daemon log, install log and network trace into a single file at the root of the USB stick, for a bug report.
- **Log redaction.** `orbisrpc/redact.h` strips Discord token-shaped strings and credential JSON values from every daemon and setup log line, so a log attached to a bug report cannot leak a full account credential.
- **On-demand build.** `.github/workflows/build.yml` builds the payload and the setup PKG from the Actions tab and uploads them as artifacts, with no release tag needed.

## Build

Actions, **build**, **Run workflow**, then download the `orbisrpc-build` artifact. It holds `orbisRPC.elf` and the setup `.pkg`, built with the OpenOrbis toolchain on a GitHub runner.

## Install

1. Copy the setup `.pkg` to the root of a FAT32 or exFAT USB stick, stick in before boot.
2. Install it on the console, then open **G7eem** and choose INSTALL / UPDATE.
3. Enter your Discord token when asked. The setup app stores it at `/data/orbisRPC/config.json`.
4. Accept the auto-run offer so the daemon starts with every jailbreak.

## What the package needs from the console

- A jailbroken console with an enabler that can install fake-signed packages (GoldHEN, or another build that ships the package installer). Without that the installer never sees the file.
- Write access to `/data`, where the config, token, titles pack and logs live.
- Outbound HTTPS to Discord. Nothing else: names and art fall back to the on-console pack when Sony's servers are unreachable.

## Titles pack

`/data/orbisRPC/titles.json` is a JSON array of `{"id": "CUSA12345", "name": "Game Name", "cover": "https://..."}`. Any title listed there skips the network entirely. `cover` may be omitted.

## Warning

The daemon and setup app talk to Discord with a **user session token**, which is full access to the account, and doing so breaks Discord's Terms of Service. Keep `config.json` private and never paste a token anywhere.

Upstream declares no license, so treat this as a personal copy rather than a redistribution.
