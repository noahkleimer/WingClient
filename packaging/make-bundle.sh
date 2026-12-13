#!/usr/bin/env bash
# Baut ein selbst-enthaltenes Linux-Paket: Programm + Qt-Bibliotheken + Qt-Plugins + Startskript.
# Keine Fremdwerkzeuge, kein FUSE: entpacken und ./WingClient/wingclient.sh starten.
# Aufruf: packaging/make-bundle.sh <build-ordner> <ausgabe-ordner>
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=$(cd "$1" && pwd)
mkdir -p "$2"
OUT=$(cd "$2" && pwd)
STAGE=$(mktemp -d)
PKG="$STAGE/WingClient"
mkdir -p "$PKG/bin" "$PKG/lib" "$PKG/plugins"

QTPLUG=$( (qmake6 -query QT_INSTALL_PLUGINS 2>/dev/null) || true)
[ -d "$QTPLUG" ] || QTPLUG=/usr/lib/x86_64-linux-gnu/qt6/plugins
[ -d "$QTPLUG" ] || { echo "Qt-Plugin-Ordner nicht gefunden" >&2; exit 1; }

# Diese Bibliotheken kommen immer vom System des Benutzers (glibc, Grafiktreiber, X-Kern, Schriften, glib, D-Bus, OpenSSL-Aufloesung)
excluded() {
    case "$1" in
        linux-vdso*|ld-linux*|libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*|libresolv.so*|libutil.so*|libnss_*|libmvec.so*|libanl.so*) return 0 ;;
        libstdc++.so*|libgcc_s.so*|libz.so*) return 0 ;;
        libGL.so*|libGLX.so*|libGLdispatch.so*|libOpenGL.so*|libEGL.so*|libgbm.so*|libdrm.so*|libvulkan.so*) return 0 ;;
        libfontconfig.so*|libfreetype.so*|libharfbuzz.so*|libglib-2.0.so*|libgobject-2.0.so*|libgio-2.0.so*|libgmodule-2.0.so*) return 0 ;;
        libdbus-1.so*|libsystemd.so*|libffi.so*|libselinux.so*|libmount.so*|libblkid.so*|libpcre2-8.so*|libuuid.so*) return 0 ;;
        libX11.so*|libX11-xcb.so*|libXau.so*|libXdmcp.so*|libxcb.so*|libexpat.so*|libbsd.so*|libmd.so*) return 0 ;;
    esac
    return 1
}

copy_deps() {   # kopiert alle (nicht ausgeschlossenen) Abhaengigkeiten einer Datei nach lib/
    ldd "$1" 2>/dev/null | awk '/=>/ && $3 ~ /^\// { print $1, $3 }' | while read -r name path; do
        excluded "$name" && continue
        [ -e "$PKG/lib/$name" ] || cp -L "$path" "$PKG/lib/$name"
    done
}

cp "$BUILD/wingclient" "$PKG/bin/wingclient"
strip "$PKG/bin/wingclient" 2>/dev/null || true
copy_deps "$PKG/bin/wingclient"

copy_plugins() {   # <unterordner> [dateimuster]
    local dir="$1" pat="${2:-*.so}"
    [ -d "$QTPLUG/$dir" ] || return 0
    mkdir -p "$PKG/plugins/$dir"
    for f in "$QTPLUG/$dir"/$pat; do
        [ -f "$f" ] || continue
        cp -L "$f" "$PKG/plugins/$dir/"
        copy_deps "$PKG/plugins/$dir/$(basename "$f")"
    done
}
for p in libqxcb.so libqoffscreen.so libqwayland-egl.so libqwayland-generic.so; do copy_plugins platforms "$p"; done
copy_plugins xcbglintegrations
copy_plugins tls
copy_plugins imageformats
copy_plugins platforminputcontexts
for d in wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration; do copy_plugins "$d"; done

# OpenSSL: Qt laedt es erst zur Laufzeit (dlopen) - es wird mitgeliefert, damit HTTPS auf jedem System funktioniert
for lib in libssl.so.3 libcrypto.so.3; do
    path=$(ldconfig -p | awk -v l="$lib" '$1 == l && /x86-64/ { print $NF; exit }')
    [ -n "$path" ] && cp -L "$path" "$PKG/lib/$lib"
done

cat > "$PKG/bin/qt.conf" <<'EOF'
[Paths]
Prefix = ..
Plugins = plugins
Libraries = lib
EOF

cat > "$PKG/wingclient.sh" <<'EOF'
#!/bin/sh
# Startet WingClient mit den mitgelieferten Qt-Bibliotheken.
HERE=$(dirname "$(readlink -f "$0")")
export APPDIR="$HERE"
export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/plugins/platforms"
exec "$HERE/bin/wingclient" "$@"
EOF
cat > "$PKG/install-menu.sh" <<'EOF'
#!/bin/sh
# Traegt WingClient ins Anwendungsmenue ein (nur fuer diesen Benutzer).
HERE=$(dirname "$(readlink -f "$0")")
mkdir -p "$HOME/.local/share/applications" "$HOME/.local/share/icons/hicolor/256x256/apps"
cp "$HERE/wingclient.png" "$HOME/.local/share/icons/hicolor/256x256/apps/wingclient.png"
sed "s|^Exec=.*|Exec=$HERE/wingclient.sh|" "$HERE/wingclient.desktop" > "$HOME/.local/share/applications/wingclient.desktop"
update-desktop-database "$HOME/.local/share/applications" >/dev/null 2>&1 || true
echo "WingClient ist jetzt im Anwendungsmenue."
EOF
cp "$ROOT/packaging/wingclient.desktop" "$ROOT/packaging/wingclient.png" "$PKG/"
chmod +x "$PKG/wingclient.sh" "$PKG/install-menu.sh" "$PKG/bin/wingclient"

for must in plugins/platforms/libqxcb.so plugins/tls/libqopensslbackend.so lib/libssl.so.3 lib/libcrypto.so.3; do
    [ -e "$PKG/$must" ] || { echo "Fehlt im Paket: $must" >&2; exit 1; }
done

# Pruefung: es darf keine fehlende Bibliothek geben, und das Programm muss starten
MISSING=$(LD_LIBRARY_PATH="$PKG/lib" ldd "$PKG/bin/wingclient" | grep "not found" || true)
if [ -n "$MISSING" ]; then echo "Fehlende Bibliotheken:" >&2; echo "$MISSING" >&2; exit 1; fi
"$PKG/wingclient.sh" --version

tar --owner=0 --group=0 -C "$STAGE" -czf "$OUT/WingClient-linux-x86_64.tar.gz" WingClient
du -sh "$PKG" "$OUT/WingClient-linux-x86_64.tar.gz"
rm -rf "$STAGE"
