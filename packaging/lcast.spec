Name:           lcast
Version:        0.1.0~alpha5
Release:        0
Summary:        Standalone Linux app for casting media to a Chromecast
License:        GPL-3.0-or-later
URL:            https://github.com/Agundur-KDE/KCast/tree/LCast
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.21
BuildRequires:  gcc-c++
BuildRequires:  make
BuildRequires:  desktop-file-utils
BuildRequires:  hicolor-icon-theme
BuildRequires:  python3
BuildRequires:  cmake(Qt6Network) >= 6.5
BuildRequires:  cmake(Qt6Quick) >= 6.5
BuildRequires:  cmake(Qt6QuickControls2) >= 6.5

Requires:       catt
Requires:       python3
# All supported repositories provide the hicolor 0.18 theme.
Requires:       hicolor-icon-theme >= 0.18
Requires:       qt6-declarative-imports >= 6.5
Recommends:     qt6-wayland

%description
LCast sends local files, playlists and media links to Chromecast receivers.
The standalone Qt Quick interface includes a playback queue, device discovery
and a connection check.

# Generate separate debug packages even when OBS disables automatic generation.
%undefine _enable_debug_packages
%debug_package

%prep
%autosetup

%build
export CXXFLAGS="%{optflags}"
cmake -S lcast -B build \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_SKIP_INSTALL_RPATH=ON \
    -DCMAKE_INSTALL_PREFIX=%{_prefix} \
    -DCMAKE_INSTALL_BINDIR=%{_bindir} \
    -DCMAKE_INSTALL_DATADIR=%{_datadir}
cmake --build build --parallel %{?_smp_build_ncpus}

%install
DESTDIR="%{buildroot}" cmake --install build

%check
desktop-file-validate "%{buildroot}%{_datadir}/applications/de.agundur.lcast.desktop"
ctest --test-dir build --output-on-failure

%files
%license LICENSE
%doc lcast/README.md
%{_bindir}/lcast
%{_bindir}/lcast-native-host
%{_datadir}/applications/de.agundur.lcast.desktop
%{_datadir}/icons/hicolor/128x128/apps/de.agundur.lcast.png

%changelog
* Wed Dec 30 2026 Alec <info@agundur.de> - 0.1.0~alpha5-0
- Improve HLS and CMAF playback using the shared direct CATT API helper.
- Include the Python runtime dependency.

* Sat Dec 26 2026 Alec <info@agundur.de> - 0.1.0~alpha4-0
- Generate separate debug symbol packages and require the hicolor theme data.

* Tue Dec 15 2026 Alec <info@agundur.de> - 0.1.0~alpha4-0
- Find catt installed with pipx when launched from the desktop menu.

* Tue Dec 15 2026 Alec <info@agundur.de> - 0.1.0~alpha3-0
- Build release RPMs for Slowroll and Leap 16.0 and 16.1.

* Tue Dec 15 2026 Alec <info@agundur.de> - 0.1.0~alpha2-0
- Require the package that owns the shared hicolor icon directories.
