# LCast

LCast is a standalone Qt 6 app for sending media to a Chromecast. Add local
files, a folder, an M3U playlist, a YouTube link or an HTTP(S) media link. Select
a receiver and play the item from the queue. Files, folders and links can also
be dropped onto the queue.

## Run from the checkout

Build dependencies are a C++17 compiler, CMake 3.21 or later, and Qt 6.5 or
later with Qt Network, Qt Quick, Qt Quick Controls and Qt Quick Dialogs.
The installed app also needs `catt` on its PATH. URL resolution for sites like
YouTube uses `yt-dlp` through `catt`.

```sh
cmake -S lcast -B build/lcast
cmake --build build/lcast
./build/lcast/lcast
```

The root CMake project also exposes LCast through `-DBUILD_LCAST=ON`.
The standalone build works without the Plasma development packages.
`cmake --install build/lcast --prefix <prefix>` installs the binary, desktop
entry and icon. The local-file stream stays available while LCast is running.

Use **Check connection** to rerun discovery and check whether the selected
receiver accepts a TCP connection on its Cast port. The check runs with the
user's permissions and does not change firewall settings.

## Releases

Tags such as `lcast-v0.1.0-alpha1` trigger the LCast release workflow. The
workflow submits the tagged sources to [OBS](https://build.opensuse.org/package/show/home:Agundur/lcast)
and attaches the verified RPMs to the matching GitHub release. Choose a package
by its distribution and architecture suffix:

- `tumbleweed.x86_64` or `slowroll.x86_64`
- `leap-16.0.x86_64` or `leap-16.0.aarch64`
- `leap-16.1.x86_64` or `leap-16.1.aarch64`

The [Agundur OBS repositories](https://build.opensuse.org/package/show/home:Agundur/lcast)
also supply `catt`. Alpha, beta and release candidate tags produce GitHub
pre-releases.
