**Download:** `WingClient-linux-x86_64.tar.gz` (unten unter „Assets“)

```
tar -xzf WingClient-linux-x86_64.tar.gz
./WingClient/wingclient.sh
```

- Alles Nötige (Qt, Plugins, OpenSSL) ist im Paket enthalten – es muss nichts installiert werden. Kein FUSE nötig.
- Optional: `./WingClient/install-menu.sh` trägt WingClient ins Anwendungsmenü ein.
- Voraussetzung: ein Linux-Desktop (X11 oder Wayland) mit glibc ≥ 2.35 (z. B. Ubuntu 22.04+, Debian 12+, Fedora, Arch) und für Minecraft selbst ein OpenGL-Treiber.
- Dieses Release wird bei jedem Push auf `main` automatisch neu gebaut.
