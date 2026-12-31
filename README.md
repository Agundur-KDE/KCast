
<div align="center">

<img src="/package/contents/icons/Logo.png" width="80" alt="KCast Logo" />
  <h1>KCast</h1>
  <a href="https://kde.org/de/">
  <img src="https://img.shields.io/badge/KDE_Plasma-6.1+-blue?style=flat&logo=kde" alt="KCast">
</a>
 <a href="https://www.gnu.org/licenses/gpl-3.0.html">
  <img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPLv3">
</a>
  <a href="https://paypal.me/agundur">
  <img src="https://img.shields.io/badge/donate-PayPal-%2337a556" alt="PayPal">
</a>
  <a href="https://store.kde.org/p/2290729">
  <img src="https://img.shields.io/badge/KDE%20Plasma-1D99F3?logo=kdeplasma&logoColor=fff" alt="kdeplasma">
</a>

</div>

## Video

[![Cast or Stream KDE Plasma to a Big Screen: 4 Ways Compared](https://i.ytimg.com/vi/CU3DDhRTpgw/maxresdefault.jpg)](https://www.youtube.com/watch?v=CU3DDhRTpgw)

A practical comparison of Chromium casting, KCast, Miracast, and Sunshine + Moonlight.


## Description
**KCast** is a KDE Plasma 6 widget that lets you cast video files or YouTube URLs to a Chromecast device in your local network.
It supports device discovery, local media playback (served via `catt`'s own temporary HTTP server), and drag-and-drop integration with browsers and file managers like Dolphin.

If KCast is useful to you, [support continued KDE/Linux development through GitHub Sponsors](https://github.com/sponsors/Agundur-KDE).

**Caution!** starting with version 0.0.2 we need [catt](https://github.com/skorokithakis/catt) installed.

## Homepage

 [https://www.agundur.de/](https://www.agundur.de/projects/kde_cast_video-files_to_a_chromecast-device.html)

**Related article:** [Sunshine/Moonlight on Linux — Stream Your KDE Desktop to a TV with Low Latency](https://www.agundur.de/projects/sunshine-moonlight-linux-kde-desktop-streaming.html)

## LCast desktop app

LCast is a standalone Qt app for casting files, playlists and media links to a
Chromecast on Linux. Drop in a folder, open an M3U playlist, or paste a link.
Pick your Chromecast and control playback from one window.

[openSUSE RPMs on OBS](https://build.opensuse.org/package/show/home:Agundur/lcast)
are available for Tumbleweed and Slowroll on x86_64, and for Leap 16.0 and
16.1 on x86_64 and ARM64.
[Debian 13 (amd64) installation](https://github.com/Agundur-KDE/KCast/tree/LCast/lcast#debian-13-trixie)
uses the `.deb` from GitHub Releases and `catt` installed through `pipx`.
[LCast source and build instructions](https://github.com/Agundur-KDE/KCast/tree/LCast/lcast)

## Sharing your whole desktop?

KCast casts video files and YouTube URLs — for the whole **desktop**, there's [Moonbeam](https://github.com/Agundur-KDE/Moonbeam), our companion app for exactly that: share your whole KDE Plasma desktop wirelessly with any Moonlight device, one click and a PIN.

##  Features

-  **Chromecast discovery** using Avahi (mDNS)
-  **Media playback controls**: Play, Pause, Resume, Stop, seek
   (-10s/+10s buttons plus a draggable position slider)
-  **Playlist**: search (supports regex), shuffle, repeat (off/all/one),
   drop a folder or an `.m3u`/`.m3u8` file to queue up multiple tracks
-  **Local media files**, served to the Chromecast via `catt`'s own
   temporary local HTTP server
-  **YouTube and thousands of other sites**, plus direct HLS (`.m3u8`)
   stream URLs. Website URLs use `yt-dlp` through `catt`; direct HLS manifests
   use the CATT API with the HLS MIME type.
   Live-tested and confirmed working end to end. If a
   site stops working, update yt-dlp (`pipx inject catt yt-dlp --force`
   for a pipx install, or just update your `catt` package on RPM-based
   distros — it depends on your system `yt-dlp`, which stays current
   through normal updates)
-  **Drag & Drop** from Firefox, Chrome, or Dolphin

Paste a direct HLS URL into the same field used for files and YouTube links.
Both `master.m3u8` and a variant such as `index-v1-a1.m3u8` are supported,
including signed URLs with query parameters. The field identifies these as an
HLS stream. Prefer the master playlist when available, since it describes the
available quality variants; a variant playlist selects one specific stream.
Remote HLS URLs are sent to the default Cast receiver through the CATT API.
Fragmented MP4 (CMAF) playlists use the matching HLS segment format.
If copied player parameters contain a URL-encoded HLS address in `mu=`, KCast
extracts that address. A fully URL-encoded HLS address is accepted as well.
The field shows the extracted address when editing finishes or Play is pressed;
direct signed HLS URLs retain their query parameters and percent escapes.

### CastLink browser integration (development)

CastLink can hand an inspected HLS stream directly to KCast through Chrome
Native Messaging. With the development applet installed, allow the unpacked
extension ID displayed at `chrome://extensions`:

```bash
/usr/share/plasma/plasmoids/de.agundur.kcast/contents/code/castlink_host.py --register chromium EXTENSION_ID
```

Use `chrome` instead of `chromium` for Google Chrome, or the corresponding
path under `~/.local/share/plasma/plasmoids/` for a user-installed applet.
Keep the KCast widget active. In CastLink, select an HLS stream and KCast,
then click the handoff button. KCast opens its controls and fills in the media
URL. Choose a receiver and start playback in KCast.
Temporary stream URLs may expire and may require the source site's access context.

A literal `blob:https://…` address only refers to an object inside its originating
browser. KCast displays a hint to use the video's HTTPS stream URL instead and
does not try to cast the object URL. Automatic browser-source extraction is not
part of this change.


## Visuals
![KCast playlist](Kcast_playlist.png) ![KCast seek bar](Kcast_seekbar.png)

## 🛠️ Installation

**KCast is pure QML** — no C++ plugin, no compiler needed to install it.

### Quick install (no build required)

Download the `.plasmoid` file from the [latest
release](https://github.com/Agundur-KDE/KCast/releases/latest), then either
drag it onto your desktop / drop it in Plasma's "Add Widgets" → "Install
Widget From Local File", or from a terminal:

```bash
kpackagetool6 --type Plasma/Applet --install kcast-*.plasmoid
# already installed, upgrading to a newer version:
kpackagetool6 --type Plasma/Applet --upgrade kcast-*.plasmoid
```

KCast is officially packaged and maintained for openSUSE (RPM) and
Debian (.deb) only. COPR (Fedora) and AUR (Arch) are no longer
maintained — both were more than we could keep up to date alongside
the two supported channels. If you'd like to take over maintaining
either one, please [open an issue](https://github.com/Agundur-KDE/KCast/issues).

### Build from source (optional)

Only needed if you want the Dolphin service menu integration, translations,
or a proper distro-tracked install — functionally identical to the
`.plasmoid` above otherwise, still no compiler involved:

```bash
git clone https://github.com/Agundur-KDE/KCast.git

mkdir build && cd build

cmake ..

make

make install (as root) 
```

###  Installing KCast via the openSUSE Build Service Repository

[![build result](https://build.opensuse.org/projects/home:Agundur/packages/kcast/badge.svg?type=default)](https://build.opensuse.org/package/show/home:Agundur/kcast)

Choose the repository for your installed distribution. Add it only once; the same repository provides the other Agundur packages too.

**openSUSE Tumbleweed:**

```bash
sudo zypper ar -f https://download.opensuse.org/repositories/home:/Agundur/openSUSE_Tumbleweed/home:Agundur.repo
sudo zypper --gpg-auto-import-keys ref
sudo zypper in kcast
```

**openSUSE Leap 16.1:**

```bash
sudo zypper ar -f https://download.opensuse.org/repositories/home:/Agundur/16.1/home:Agundur.repo
sudo zypper --gpg-auto-import-keys ref
sudo zypper in kcast
```

**openSUSE Leap 16.0:**

```bash
sudo zypper ar -f https://download.opensuse.org/repositories/home:/Agundur/16.0/home:Agundur.repo
sudo zypper --gpg-auto-import-keys ref
sudo zypper in kcast
```

**openSUSE Slowroll (x86_64):**

```bash
sudo zypper ar -f https://download.opensuse.org/repositories/home:/Agundur/openSUSE_Slowroll/home:Agundur.repo
sudo zypper --gpg-auto-import-keys ref
sudo zypper in kcast
```

`catt` is packaged in the same `home:Agundur` repository and pulled in
automatically as a dependency — no extra step needed.

Maintainers: [OBS dependency RPM maintenance](docs/obs-dependencies.md) describes
the automated catt refresh and release-based PyChromecast updates for Leap 16.0 and 16.1.

Firewall (firewalld, default on openSUSE):

```bash
sudo firewall-cmd --permanent --add-service=mdns
sudo firewall-cmd --permanent --add-port=8009/tcp
sudo firewall-cmd --permanent --add-port=45000-47000/tcp
sudo firewall-cmd --reload
```

### Install on Debian (Trixie)

Prerequisites

 - You’re running KDE Plasma 6 on Debian 13 (Trixie) — e.g. on plasma-desktop / plasma-workspace.

 - Architecture: KCast is packaged as `all` because the plasmoid is architecture-independent.
 
```bash
sudo apt update
sudo apt install -y pipx
pipx ensurepath   # add ~/.local/bin to PATH (log out/in if prompted)
pipx install catt
catt --version
```
Download the .deb from the [latest release](https://github.com/Agundur-KDE/KCast/releases/latest), then:

```bash
sudo apt install ./kcast_*.deb
```


## Dependencies

To run KCast successfully, the following software must be installed:

### Required

KCast is based on:

- [catt](https://github.com/skorokithakis/catt) — on openSUSE this comes
  automatically as an RPM dependency from the same repo. On Debian
  there's no distro package for it, install via `pipx install catt`.

- [Python 3](https://www.python.org/)

- Avahi Daemon – for local network device discovery (mDNS) (systemctl status avahi-daemon)



Networking & Firewall:


- Your PC and the Chromecast must be on the same LAN

- mDNS must be allowed through the firewall

- Local files aren't served by KCast itself — `catt` spins up its own
  temporary local HTTP server on a random port to serve them, see below.

To allow via firewalld:
_______________________

- sudo firewall-cmd --permanent --add-service=mdns
- sudo firewall-cmd --permanent --add-port=8009/tcp
- sudo firewall-cmd --reload

- For the casting of local files to work you need to allow the port range 45000-47000 over tcp (catt's local file server picks a port in this range).

## Usage

- Switch on a chromecast enabled device in your locale network.
- drop a video file from Dolphin and/or Web-Browser on it an hit "play"


## Tested Hardware

KCast has been tested successfully with the JMGO N1S Pro 4K Triple Laser
Projector (supports high-quality Chromecast streaming) and a Samsung
HW-Q935GD 9.1.4-channel Q-Soundbar.


## Troubleshooting

Before filing a bug, run the included diagnostic script — it checks catt,
firewalld rules (mDNS service, Cast-Control port 8009, and the
45000-47000/tcp range used for casting local files), and device discovery
against your network directly, independent of the widget. No need to clone
the whole repo, download it directly:

```bash
curl -O https://raw.githubusercontent.com/Agundur-KDE/KCast/main/setup_test.sh
chmod +x setup_test.sh   # a plain download doesn't carry the executable bit

./setup_test.sh
# or with a device IP, to also check the Cast-Control port directly:
./setup_test.sh <chromecast-ip>
```

## Support


- Open an issue in git, and please paste the output of `./setup_test.sh`
  ([see Troubleshooting](#troubleshooting)) — it rules out most
  network/firewall causes in one step.

[KCast Issues](https://github.com/Agundur-KDE/KCast/issues)


## UPnP/DLNA (Kodi etc.)

Under consideration for a future release, tracked in
[#8](https://github.com/Agundur-KDE/KCast/issues/8) — not started yet.


## Contributing
accepting contributions ...

[KCast](https://github.com/Agundur-KDE/KCast)


## Authors and acknowledgment
Alec

## License
GPL-3.0-or-later


## Project status
active
