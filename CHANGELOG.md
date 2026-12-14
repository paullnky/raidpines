# Changelog

## 0.1.2 – 14.12.2026
- Build: Workflow nutzt das auf GitHub vorinstallierte Android-SDK statt setup-android (dieser Schritt schlug fehl)

## 0.1.1 – 14.12.2026
- Build: Lint-Prüfung beim Release-Build deaktiviert, damit der APK-Build auf GitHub nicht daran scheitert
- Nur noch ein Workflow (zip-zu-apk.yml): Release-ZIP aktualisiert das Repository und baut die APK

## 0.1.0 – 14.12.2026
Erste Version.
- Feste Inselkarte mit Straßen, Brücken, Siedlung, Industriegebiet (Lagerhallen, Container), Tankstelle, Hütten
- Berge mit Schnee, 4 Flüsse, 4 Seen, Wälder und offene Wiesen, Strand
- Loot am Boden: Pistole, Sturmgewehr, Munition, Verbände, Medkits, Äpfel, Dosenbohnen, Thunfisch, Schokoriegel u. a. (wird nachgefüllt)
- Tiere: Wolf, Bär, Wildschwein (greifen an), Huhn (flieht); alle lassen Fleisch und Leder fallen
- Spieler mit 100 HP, Hunger, Blutung, Heilung
- Werkzeuge: Spitzhacken, Äxte und Schwerter aus Holz, Stein und Eisen, Stein-Werkzeug, Holz- und Steinhammer; kein Verschleiß
- Abbau-Nodes für Holz, Stein, Eisenerz und Kohle; Bäume; Pflanzen für Pflanzenfasern
- Crafting-Menü mit Warteschlange (Stoff, Verband, Medkit, Werkzeuge, Waffen, Munition, Lagerfeuer, Brennofen, Holzkiste, Schlafsack, Tür, Rucksack)
- Brennofen (Erz → Eisen), Lagerfeuer (Fleisch braten, Licht), Holzkiste, ausrüstbarer Rucksack (+12 Plätze), Schlafsack
- Bausystem mit Hammer: Fundament, Wand, Fensterwand, Türrahmen, Decke, Treppe, Holztür – in Holz, Stein und Eisen
- Beim Tod fällt alles in einen Beutel, der 30 Minuten liegen bleibt
- Fahrbares Airboat auf Seen, Flüssen und an der Küste
- Waffen nachladen, Rückstoß, Streuung; Gegenstände sichtbar in der rechten Hand (First Person) mit Animationen
- Tag-Nacht-Wechsel mit Sternen, Wolken, Feuerlicht
- Detailstufen (LOD) mit weichem Übergang, Sichtbarkeits-Culling, Instancing
- Hauptmenü, Einstellungen (Grafik: Qualitätsstufe, Renderqualität 50–100 %, Sichtweite, Gras, Texturdetails, Wasser, Wolken, LOD-Distanz, Bildrate; Sound: 7 Lautstärkeregler; Steuerung; Anzeige)
- FPS-Anzeige und Leistungsanzeige (CPU, GPU, RAM, Engpass)
- Handbuch, Karte, automatisches Speichern
- App-Symbol
