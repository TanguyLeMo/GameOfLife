# Game-Of-Life

Kurzueberblick und Einstiegspunkte fuer das Projekt.

**Dokumentation**
Die vollstaendige Dokumentation als PDF: [doc/doc.pdf](doc/doc.pdf)

**Build (Windows)**
Voraussetzungen:
- Visual Studio 2022 mit "Desktop development with C++"
- CMake
- MS-MPI
- OpenMP
- CUDA Toolkit + NVIDIA Treiber (nur fuer GPU-Pfade)

Schritte (in einer "Developer Command Prompt for VS" bzw. mit gesetzter VS-Umgebung):
1. In das Projektverzeichnis wechseln:
```powershell
cd GameOfLife
```
2. Konfigurieren:
```powershell
cmake --preset x64-release
```
3. Bauen:
```powershell
cmake --build out\build\x64-release
```
4. Ausfuehren (MPI, Anzahl muss eine Zweierpotenz sein):
```powershell
mpiexec -n 1 out\build\x64-release\GameOfLife.exe
```
