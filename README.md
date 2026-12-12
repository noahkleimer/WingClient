# WingClient

Minecraft-Launcher in C++17 / Qt6, in erster Linie für Linux.

## Funktionen (v0.1)
- **Instanzen/Profile**: eigene Minecraft-Version, RAM, Java-Pfad und JVM-Argumente pro Instanz (`~/.local/share/wingclient/instances/<Name>`)
- **Microsoft-Login** per Device-Code (Microsoft → Xbox Live → XSTS → Minecraft); Refresh-Token wird in `account.json` (Rechte 0600) gespeichert
- **Vanilla-Start**: lädt Versions-JSON, Libraries, Assets und Client-Jar (SHA-1 geprüft, parallel), sucht automatisch eine passende Java-Installation unter `/usr/lib/jvm`
- Offline-Modus, wenn nicht angemeldet

## Einrichten des Logins
Für den Microsoft-Login braucht der Launcher eine **Azure-App-Registrierung** (kostenlos):
1. <https://portal.azure.com> → App-Registrierungen → Neu; Kontotypen: *„Nur persönliche Microsoft-Konten“*
2. Authentifizierung → *„Öffentliche Clientflows zulassen“* = Ja
3. Application-(client)-ID im Launcher unter **⚙ Client-ID** eintragen (oder `WING_CLIENT_ID` setzen)
4. Microsoft verlangt für Minecraft-Dienste eine Freigabe der App (siehe Mojang-Doku „Minecraft authentication“); ohne sie schlägt der letzte Schritt mit 403 fehl

## Bauen
```
sudo apt install qt6-base-dev cmake g++ ninja-build unzip
cmake -S . -B build -G Ninja && cmake --build build
./build/wingclient
```
GitHub Actions baut bei jedem Push und stellt die Binary als Artifact `wingclient-linux-x86_64` bereit.

## Roadmap
Fabric-Installation, Mod-Verwaltung (Levora Cosmetics), Quilt/Forge, Java-Download, Skin-Vorschau.
