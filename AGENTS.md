# QAdwaitaDecorations

QAdwaitaDecorations is a CMake-built Qt Wayland client-side decoration plugin.
The plugin factory and decoration rendering code live in `src/`.
`src/gtkcolors.cpp` reads GTK 4 color overrides and watches the configuration
files for changes.

## Build and verify

Build both Qt variants for changes to shared code. Qt 5 uses C++14 and Qt 6
uses C++17. The plugin uses private Qt Wayland APIs and needs to be built
against the Qt version that will load it.

```sh
qt5_build=$(mktemp -d)
cmake -S . -B "$qt5_build"
cmake --build "$qt5_build"

qt6_build=$(mktemp -d)
cmake -S . -B "$qt6_build" -DUSE_QT6=ON
cmake --build "$qt6_build"
```

- Enable `-DHAS_QT6_SUPPORT=ON` for Qt 5 builds that have the Qt 6 decoration
  backports.
- Follow `.clang-format`. The CI formatting check uses clang-format 16.
- Set `QT_WAYLAND_DECORATION=qadwaitadecorations` to test this plugin in a Qt
  Wayland application.
- Document user-visible changes in `CHANGELOG.md` under **Unreleased**.

## Arch packaging

`PKGBUILD` produces the Qt 5 and Qt 6 split packages from a pinned commit
on the GitHub fork. `packaging/arch/qt6/PKGBUILD` builds the same Qt 6
package independently. Keep the source pin and checksum in sync across the
recipes. Refresh the source checksum with `makepkg -g` when changing the
pin.

Use a separate build directory because the repository already has a
`src/` directory containing its C++ sources.

```sh
pkgwork=$(mktemp -d)
makepkg --verifysource BUILDDIR="$pkgwork" SRCDEST="$pkgwork"
makepkg BUILDDIR="$pkgwork" SRCDEST="$pkgwork" PKGDEST="$pkgwork"
```

For a Qt 6-only build, use the same arguments with
`makepkg --dir packaging/arch/qt6`.
