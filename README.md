# Raidpines

Open-World-Survival-Spiel für Android, komplett in C++ (OpenGL ES 3.0, NativeActivity, OpenSL ES).
Feste Inselkarte (1 × 1 km) mit Straßen, Siedlung, Industriegebiet, Tankstelle, Hütten, Gebirge, Flüssen, Seen und Wäldern.

**Version:** 0.1.0

## APK bauen (vom Handy aus über GitHub)
1. Neues GitHub-Repository anlegen und den Inhalt dieser ZIP hochladen (Ordnerstruktur beibehalten, auch `.github/`).
2. Unter **Actions** startet „Raidpines APK bauen“ automatisch (oder per **Run workflow**).
3. Nach ca. 5–8 Minuten unter dem Lauf das Artefakt **Raidpines-v0.1.0** herunterladen; darin liegt die APK.
4. Für ein Release mit APK-Anhang: einen Tag `v0.1.0` erstellen – der Workflow hängt die APK automatisch an.

Die APK ist mit dem Debug-Schlüssel signiert und kann direkt installiert werden („Unbekannte Apps installieren“ erlauben).

Alternativ: Projekt in Android Studio öffnen und *Build → Build APK(s)* wählen.

## Projektaufbau
- `app/src/main/cpp/` – gesamter Spielcode
  - `world.*` – feste Karte: Gelände, Berge, Flüsse, Seen, Straßen, Brücken, Gebäude, Vegetation, Rohstoffe
  - `scene.*` – Detailstufen (LOD) mit weichem Übergang, Sichtbarkeits-Culling, Instancing, Gras
  - `render.*` – Shader (Licht, Nebel, Detailstruktur, Wasser, Himmel, Wolken), Renderskalierung
  - `models.*` – alle 3D-Modelle prozedural (Bäume, Tiere, Waffen, Werkzeuge, Bauteile, Airboat)
  - `game*.cpp` – Spielablauf, Tiere-KI, Kampf, Abbau, Crafting, Bauen, Speichern, Oberfläche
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
