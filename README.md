# Raidpines

Open-World-Survival-Spiel für Android, komplett in C++ (OpenGL ES 3.0, NativeActivity, OpenSL ES).
Zufallswelten aus Seeds (1 / 1,5 / 2 km) mit Straßennetz, Siedlungen, Industriegebieten, Tankstellen, Hütten, Gebirgen, Flüssen, Seen, Brücken und Wäldern. Einzelspieler und WLAN-Mehrspieler.

**Version:** 0.2.0

## APK bauen (vom Handy aus über GitHub)
Einmalig einrichten:
1. Klassischen Zugangsschlüssel (Personal access token, classic) mit den Rechten `repo` und `workflow` erstellen.
2. Im Repository unter *Settings → Secrets and variables → Actions* als Secret `REPO_TOKEN` speichern.
3. Die Datei `.github/workflows/zip-zu-apk.yml` einmal von Hand im Repository anlegen.

Für jede Version:
1. Neues Release erstellen (Tag z. B. `v0.2.0`) und die Projekt-ZIP anhängen, dann veröffentlichen.
2. Der Workflow „ZIP zu APK“ aktualisiert das Repository mit dem ZIP-Inhalt, baut die APK und hängt sie an das Release an.

Die APK ist mit dem Debug-Schlüssel signiert und kann direkt installiert werden („Unbekannte Apps installieren“ erlauben).

## Projektaufbau
- `app/src/main/cpp/` – gesamter Spielcode
  - `world.*` – feste Karte: Gelände, Berge, Flüsse, Seen, Straßen, Brücken, Gebäude, Vegetation, Rohstoffe
  - `scene.*` – Detailstufen (LOD) mit weichem Übergang, Sichtbarkeits-Culling, Instancing, Gras
  - `render.*` – Shader (Licht, Nebel, Detailstruktur, Wasser, Himmel, Wolken), Renderskalierung
  - `models.*` – alle 3D-Modelle prozedural (Bäume, Tiere, Waffen, Werkzeuge, Bauteile, Airboat)
  - `game*.cpp` – Spielablauf, Tiere-KI, Kampf, Abbau, Crafting, Bauen, Speichern, Oberfläche
  - `net.*`, `game_net.cpp` – WLAN-Mehrspieler (Spielsuche per UDP-Broadcast, Spiel per TCP)
  - `audio.*` – Klänge werden beim Start synthetisiert, Mixer mit Lautstärke-Kategorien
  - `perf.*` – Leistungsanzeige (FPS, CPU-/GPU-Zeit, RAM, Engpass-Erkennung)
  - `android_main.cpp` – Android-Anbindung (EGL, Touch, Zurück-Taste, Audio, Vollbild)
- `tools/` – Entwicklungswerkzeuge (Schrift- und Symbol-Generator, Desktop-Testumgebung für Screenshots). Nicht Teil der APK.

## Steuerung
- Linke Bildschirmhälfte: Joystick (ganz nach vorne = Sprinten)
- Rechte Bildschirmhälfte: Umsehen
- Großer Knopf: Hauptaktion (Schlagen/Abbauen/Schießen/Bauen/Essen …), bei Waffen halten = Dauerfeuer
- Laden, Springen, Benutzen, Inventar, Karte, Pause als eigene Knöpfe
- Zurück-Taste des Handys: Pause / zurück

Alle Spielmechaniken stehen im **Handbuch** im Hauptmenü.

## Schriften
Fira Sans und Anton (SIL Open Font License, Lizenztexte in `tools/fonts`).
