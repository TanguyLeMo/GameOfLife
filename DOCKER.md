# Docker Run Notes

## Voraussetzungen (WSL, empfohlen)
- Windows 11 mit WSL2 und WSLg aktiviert.
- Docker Desktop mit WSL-Integration für deine Distro eingeschaltet.
- NVIDIA-Treiber mit CUDA-Unterstützung (für GPU im Container).

## Start aus WSL (empfohlen)
```bash
cd /mnt/c/... # Pfad zum Projekt
# Werte zur Kontrolle (sollten existieren)
echo $DISPLAY
ls /tmp/.X11-unix
ls /mnt/wslg
# Build & Run
docker compose up -d --build
# Logs prüfen
docker compose logs
```
Hinweis: `docker-compose.yml` reicht DISPLAY/Wayland/Pulse und die WSLg-Sockets automatisch durch.

## Typische Fehler
- `failed to open display ''`: Compose aus Windows ohne X-Server oder ohne WSLg-Sockets gestartet. Lösung: In WSL starten oder Windows-X-Server + Override nutzen.
- Schwarzes Fenster/Renderprobleme unter Windows-X-Server: `LIBGL_ALWAYS_INDIRECT=1` ist bereits gesetzt; alternativ anderen X-Server testen.

## Clean-up
```bash
# aus WSL oder Windows (gleiche Compose-Dateien nutzen)
docker compose down --rmi all --volumes
```