#!/usr/bin/env bash
set -euo pipefail

if (( $# != 2 )) || [[ ! "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+(~(alpha|beta|rc)[0-9]+)?$ ]]; then
    echo "Usage: $0 VERSION OUTPUT_DIRECTORY" >&2
    exit 2
fi

version="$1-1"
mkdir -p "$2"
output=$(realpath "$2")
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT

# Copy the app and the resources it shares with the widget. KCast's
# Debian packaging targets the Plasma widget and stays outside this tree.
source_dir="$stage/lcast"
mkdir -p "$source_dir/package/contents/"{icons,ui,code}
cp -a "$repo/lcast" "$repo/packaging/lcast-deb/debian" "$repo/LICENSE" "$source_dir/"
cp "$repo/package/contents/ui/playlistparser.js" "$source_dir/package/contents/ui/"
cp "$repo/package/contents/code/cast_hls.py" "$source_dir/package/contents/code/"
cp "$repo/package/contents/icons/kcast_icon_128x128.png" "$source_dir/package/contents/icons/"

cd "$source_dir"
if [[ "$(dpkg-parsechangelog --show-field Version)" != "$version" ]]; then
    DEBFULLNAME=Agundur DEBEMAIL=info@agundur.de \
        dch --newversion "$version" --distribution trixie "Build LCast $1."
fi
dpkg-buildpackage -us -uc -b

arch=$(dpkg-architecture -qDEB_HOST_ARCH)
package="$stage/lcast_${version}_${arch}.deb"
[[ "$(dpkg-deb --showformat='${Package} ${Version} ${Architecture}' --show "$package")" == "lcast $version $arch" ]]
cp "$package" "$output/"
