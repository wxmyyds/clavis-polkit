# Maintainer: wxmyyds
pkgname=clavis-polkit
pkgver=2026.12.17
pkgrel=1
pkgdesc='Qt 6 Polkit authentication agent with an MD3 Expressive dialog'
arch=('x86_64')
url='https://github.com/wxmyyds/clavis-polkit'
license=('LGPL-2.1-or-later')
depends=('polkit' 'polkit-qt6' 'qt6-base' 'qt6-wayland')
makedepends=('cmake' 'ninja' 'qt6-tools')
optdepends=('noto-fonts-cjk: Chinese interface font')
options=('!lto' '!debug')
source=("$pkgname::git+https://github.com/wxmyyds/clavis-polkit.git#tag=v$pkgver")
sha256sums=('SKIP')

build() {
  cmake -S "$srcdir/$pkgname" -B "$srcdir/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DBUILD_TESTING=ON \
    -DINSTALL_USER_SERVICE=ON
  cmake --build "$srcdir/build"
}

check() {
  ctest --test-dir "$srcdir/build" --output-on-failure --no-tests=error
}

package() {
  DESTDIR="$pkgdir" cmake --install "$srcdir/build"
}
