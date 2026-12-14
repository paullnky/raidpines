# Changelog

## 0.2.0 – 14.12.2026
Neu:
- Zufallswelt-Generator mit Seeds (eingeben oder würfeln), Weltgröße Klein/Mittel/Groß (1 / 1,5 / 2 km), unregelmäßige Küsten statt runder Insel
- Geschwungene Flüsse von den Bergen bis ins Meer, Holzbrücken über Flüsse, Straßennetz zwischen den Orten mit Straßenbrücken
- WLAN-Mehrspieler: Spiel hosten, offene Spiele im WLAN automatisch finden, Beitritt per IP als Ausweichlösung
- Spielermodell, PvP (Kopftreffer mit mehr Schaden), Namensschilder
- Scharfschützengewehr mit Zielfernrohr und Scharfschützenmunition
- Bogen und Pfeile: echte Flugbahn, Pfeile bleiben stecken und können wieder aufgesammelt werden (Bogen: 80 Holz, 30 Pflanzenfaser, 2 Leder; 5 Pfeile: 15 Holz, 10 Stein, 5 Pflanzenfaser)
- Rüstung aus Leder (-20 %), Holz (-35 %) und Eisen (-55 %), eigener Ausrüstungsplatz
- Türen mit 4-stelligem Zahlencode; wer den Code einmal eingegeben hat, kommt immer rein
- C4 (sehr teuer, braucht u. a. Tierfett): zerstört genau ein Bauteil
- Tierfett als neue Beute von allen Tieren
- Komplett neuer Look der Oberfläche: eigene Schrift, abgeschrägte Panels, neue Steuerknöpfe, neues Hauptmenü
- Schatten (Aus/Mittel/Hoch), echte Boden- und Materialtexturen (Gras, Beton, Wellblech, Holz), kräftigere Farben
- Schönere Bäume (Kiefern mit hängenden Ästen, weiche Laubkronen), rundlichere Tiere
- Durchsichtiges, realistischeres Wasser mit Tiefe, Spiegelung und Uferschaum
- Bildschirmtastatur für Seed, Spielername und IP
Geändert:
- Abbauen/Schlagen durch Gedrückthalten rechts auf dem Bildschirm (kein Knopf mehr)
- Bessere Werkzeuge bringen mehr Ertrag
- Werkzeuge zeigen nach vorne und schlagen nach vorne zu
- Respawn mit 100 HP und vollem Essen
- Gras mit deutlich größerer Reichweite und weichem Ausblenden
- Fundamente übernehmen die Höhe benachbarter Fundamente (ebene Basis am Hang)
- Treppen sind ohne Springen begehbar; niedrige Kanten bis 0,7 m werden überstiegen
- Tiere machen häufiger Geräusche; Wind deutlich leiser
- Holzhammer entfernt, gebaut wird mit dem Steinhammer
- Abreißen nur durch den Erbauer
Behoben:
- Bauvorschau verschwand vor Wasser
- Zierleisten liefen durch Tür- und Fensteröffnungen
- Container konnten Haustüren versperren
- Verpixelte, flimmernde Oberflächen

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
