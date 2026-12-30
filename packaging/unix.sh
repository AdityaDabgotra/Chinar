#!/usr/bin/env bash
# The install checks below belong on disposable hosted runners only.
set -euo pipefail
[[ "$RUNNER_ENVIRONMENT" == github-hosted ]] || exit 1
mkdir -p build/dist build/portable
sources=(src/lexer.c src/parser.c src/compiler.c src/vm.c cli/main.c)
flags=(-std=c11 -O2 -Wall -Wextra -Werror -Isrc)
case "$(uname -s)" in
  Linux)
    arch=$(dpkg --print-architecture)
    case "$arch" in
      amd64) platform=linux-x64 ;;
      arm64) platform=linux-arm64 ;;
      *) exit 1 ;;
    esac
    musl-gcc "${flags[@]}" -static -s "${sources[@]}" -o build/chinar -lm
    if readelf -d build/chinar | grep -q NEEDED; then
      echo "Expected a static executable" >&2
      exit 1
    fi
    cp -L /usr/share/doc/musl/copyright build/portable/musl-copyright
    ;;
  Darwin)
    platform=macos-universal
    clang "${flags[@]}" -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 "${sources[@]}" -o build/chinar -lm
    lipo build/chinar -verify_arch arm64 x86_64
    codesign --force --sign - build/chinar
    codesign --verify --all-architectures build/chinar
    ;;
  *) exit 1 ;;
esac

version=$(build/chinar --version | cut -d' ' -f2)
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
name="chinar-$version-$platform"
cp build/chinar build/portable/
cp -R examples build/portable/
tar -czf "build/dist/$name.tar.gz" -C build/portable .
mkdir -p 'build/portable test'
tar -xzf "build/dist/$name.tar.gz" -C 'build/portable test'
node test/cli.mjs './build/portable test/chinar'
'build/portable test/chinar' 'build/portable test/examples/chai.chn'

if [[ "$platform" == macos-universal ]]; then
  mkdir -p build/pkg/bin build/pkg/share/chinar
  cp build/chinar build/pkg/bin/
  cp -R examples build/pkg/share/chinar/
  pkgbuild --root build/pkg --identifier io.github.adityadabgotra.chinar \
    --version "$version" --install-location /usr/local --ownership recommended "build/dist/$name.pkg"
  sudo installer -pkg "build/dist/$name.pkg" -target /
  prefix=/usr/local
else
  mkdir -p build/pkg/{DEBIAN,usr/bin,usr/share/chinar,usr/share/doc/chinar}
  cp build/chinar build/pkg/usr/bin/
  cp -R examples build/pkg/usr/share/chinar/
  cp build/portable/musl-copyright build/pkg/usr/share/doc/chinar/
  cat > build/pkg/DEBIAN/control <<EOF
Package: chinar
Version: $version
Architecture: $arch
Maintainer: AdityaDabgotra <166521888+AdityaDabgotra@users.noreply.github.com>
Section: devel
Priority: optional
Homepage: https://github.com/AdityaDabgotra/Chinar
Description: Chinar programming language
 Statically typed Hinglish programs with a native bytecode compiler and VM.
EOF
  dpkg-deb --root-owner-group -Zgzip --build build/pkg "build/dist/$name.deb"
  sudo dpkg -i "build/dist/$name.deb"
  prefix=/usr
fi

[[ "$("$prefix/bin/chinar" --version)" == "Chinar $version" ]]
node test/cli.mjs "$prefix/bin/chinar"
"$prefix/bin/chinar" "$prefix/share/chinar/examples/chai.chn" | grep -Fx 'Total: 45 rupees'
if [[ "$prefix" == /usr ]]; then
  sudo dpkg -r chinar
  test ! -e /usr/bin/chinar
fi
