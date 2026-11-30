# QAdwaitaDecorations
Qt Wayland plugin for Adwaita-style client-side window decorations.

[Arch Linux packages](#build-arch-linux-packages) · [Live GTK 4 colors](#live-gtk-4-colors) · [Changelog](CHANGELOG.md)

## How to compile
This library uses private Qt headers and will likely not be forward nor
backward compatible. This library will have to be recompiled with every
Qt update. While it can be build using Qt 5, it is recommended to get
backported changes from Qt 6. You can get these [here](https://src.fedoraproject.org/rpms/qt5-qtwayland/blob/rawhide/f/qtwayland-decoration-support-backports-from-qt6.patch).

Build instructions:

```
mkdir build
cd build
cmake [OPTIONS] [-DUSE_QT6=true] [-HAS_QT6_SUPPORT] ..
make && make install
```

### Build Arch Linux packages

Install the packaging tools first. Both recipes build from a pinned GitHub
commit.

```sh
sudo pacman -S --needed base-devel git
```

#### Qt 6 only

The standalone recipe uses only Qt 6 dependencies. Run this from the
repository root. [Qt 6 PKGBUILD](packaging/arch/qt6/PKGBUILD)

```sh
qt6_pkgwork=$(mktemp -d)
makepkg --dir packaging/arch/qt6 --syncdeps \
  BUILDDIR="$qt6_pkgwork" SRCDEST="$qt6_pkgwork" PKGDEST="$qt6_pkgwork"
sudo pacman -U "$qt6_pkgwork"/qadwaitadecorations-qt6-[0-9]*.pkg.tar.zst
```

#### Qt 5 and Qt 6 split packages

The root recipe builds `qadwaitadecorations-qt5` and `qadwaitadecorations-qt6`
in one run. Its Qt 5 build enables shadows and tiled-window margin support
through the Qt 6 decoration backports. For a CMake build with stock
`qt5-wayland`, set `-DUSE_QT6=OFF -DHAS_QT6_SUPPORT=OFF`. [Split PKGBUILD](PKGBUILD)

The split recipe requires `qt5-wayland-decorations`. If it is missing, build
and install it from the AUR. It provides `qt5-wayland`, so pacman may prompt
you to replace the stock package. [AUR package](https://aur.archlinux.org/packages/qt5-wayland-decorations)

```sh
qt5_dependency=$(mktemp -d)
git clone https://aur.archlinux.org/qt5-wayland-decorations.git "$qt5_dependency"
(cd "$qt5_dependency" && makepkg -si)
```

From this repository's root, run the split build as a regular user.
`--syncdeps` installs the remaining dependencies from your configured
repositories. The temporary build directory keeps makepkg's files outside
the repository's `src/` directory.

```sh
pkgwork=$(mktemp -d)
makepkg --syncdeps BUILDDIR="$pkgwork" SRCDEST="$pkgwork" PKGDEST="$pkgwork"
```

Install either or both packages from the same shell.

```sh
# Qt 5
sudo pacman -U "$pkgwork"/qadwaitadecorations-qt5-[0-9]*.pkg.tar.zst

# Qt 6
sudo pacman -U "$pkgwork"/qadwaitadecorations-qt6-[0-9]*.pkg.tar.zst
```

## Usage
It can be used by setting the QT_WAYLAND_DECORATION environment variable:

```
export QT_WAYLAND_DECORATION=adwaita
```

Newer version of Qt6 includes an implementation of this plugin. To force decorations from this plugin, set the QT_WAYLAND_DECORATION environment variable to the following value:
```
export QT_WAYLAND_DECORATION=qadwaitadecorations
```

### Live GTK 4 colors

Qt window decorations follow GTK 4 color overrides automatically. Editing or
replacing a stylesheet refreshes open windows without restarting the app or
rebuilding the plugin.

The plugin reads `$XDG_CONFIG_HOME/gtk-4.0/gtk.css` (normally
`~/.config/gtk-4.0/gtk.css`) and follows local CSS imports. Set libadwaita
color variables in a `:root` rule.

```css
:root {
  --headerbar-bg-color: #2a273f;
  --headerbar-backdrop-color: #232136;
  --headerbar-fg-color: #e0def4;
}
```

The plugin also reads `--window-bg-color` and `--headerbar-border-color`.
It supports the corresponding GTK `@define-color` names, `var()` references,
hex and RGB(A) colors, and light/dark `prefers-color-scheme` blocks. Missing
or unsupported colors use the built-in libadwaita palette. The desktop portal
selects light or dark. If it has no preference, the plugin uses
`gtk-application-prefer-dark-theme` from GTK's `settings.ini`.

## License
The code is under [LGPL 2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.en.html) with the "or any later version" clause.

