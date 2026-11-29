# Maintainer: Gunnar Bretthauer <taijian@posteo.de>
# Contributor: coolingtool <coolingtool-backup@outlook.com>

pkgname=qadwaitadecorations-qt6
pkgver=0.1.7
pkgrel=7
pkgdesc='Qt 6 Wayland decoration plugin with Adwaita styling and live GTK 4 colors'
arch=('x86_64')
url='https://github.com/FedoraQt/QAdwaitaDecorations'
license=('LGPL-2.1-or-later')
depends=('qt6-base' 'qt6-svg' 'qt6-wayland')
makedepends=('cmake')

# Keep makepkg's scratch src/ separate from the checkout's src/ directory.
if [[ $BUILDDIR -ef $startdir ]]; then
  BUILDDIR="$startdir/.makepkg"
fi

build() {
  cmake -S "$startdir" -B "$srcdir/build" \
    -DCMAKE_BUILD_TYPE=None \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DQT_PLUGINS_DIR=/usr/lib/qt6/plugins \
    -DUSE_QT6=ON
  cmake --build "$srcdir/build"
}

package() {
  DESTDIR="$pkgdir" cmake --install "$srcdir/build"
}
