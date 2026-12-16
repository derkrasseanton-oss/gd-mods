# Antons Helfer – Geode-Mod für Geometry Dash

Fünf Features in einer Mod: Save-Erinnerung, Rage-Quit-Zähler, Rekord-Konfetti, Tagesziel und Level-Notizen.

Ziel: **Geode v6** und **Geometry Dash 2.2091 (Windows)**.

## Bauen mit GitHub (ohne etwas zu installieren)

1. Melde dich auf https://github.com an (oder erstelle einen Account).
2. Oben rechts auf **+** → **New repository** klicken, Name z. B. `AntonsHelfer`, auf **Create repository** klicken.
3. Auf der neuen Seite **„uploading an existing file“** anklicken.
4. Den **Inhalt** des entpackten Ordners `AntonsHelfer` hineinziehen (nicht den Ordner selbst).
   Wichtig: Der Ordner `.github` muss mit hochgeladen werden. Er ist unter Windows manchmal versteckt –
   im Explorer unter **Ansicht → Einblenden → Ausgeblendete Elemente** einschalten.
5. Auf **Commit changes** klicken.
6. Oben auf den Reiter **Actions** gehen. Dort läuft jetzt „Build Geode Mod“ (dauert ein paar Minuten).
7. Wenn ein grüner Haken erscheint: auf den Lauf klicken, unten bei **Artifacts** „AntonsHelfer“ herunterladen und entpacken.
   Darin liegt `anton.helfer.geode`.

Wenn ein rotes X erscheint: auf den Lauf klicken, den Fehler kopieren und mir schicken.

## Installieren

Die Datei `anton.helfer.geode` in diesen Ordner kopieren:

`C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\geode\mods`

(In Steam: Rechtsklick auf Geometry Dash → Verwalten → Lokale Dateien durchsuchen.)

Danach Geometry Dash neu starten.

## Was die Features machen

| Feature | Wo | Was |
|---|---|---|
| Save-Erinnerung | Hauptmenü | Popup, wenn du nicht eingeloggt bist oder seit X Tagen nicht gesichert hast. „Jetzt sichern“ öffnet das Account-Menü. Die Mod merkt sich, wann du dort auf Save gedrückt hast. |
| Rage-Quit-Zähler | Pausenmenü + Levelmenü | Zählt, wenn du ein Level über das Pausenmenü verlässt, ohne es geschafft zu haben (nicht bei 0 %). |
| Rekord-Konfetti | Im Level | Konfetti + „NEUER REKORD!“, wenn GD einen neuen Rekord meldet. |
| Tagesziel | Hauptmenü oben | Fortschrittsleiste für heute (Versuche oder geschaffte Level), setzt sich jeden Tag zurück. |
| Level-Notizen | Pausenmenü + Levelmenü | Knopf „Notizen“, eigene Notizen pro Level. |

Einstellungen: im Spiel bei Geode → Antons Helfer → Zahnrad.

## Bekannte Grenzen

- Alt+F4 wird nicht als Rage-Quit gezählt, nur Verlassen übers Pausenmenü.
- Die Save-Erinnerung weiß erst nach dem ersten Speichern mit der Mod, wann du zuletzt gesichert hast.
- Texte im Spiel sind ohne Umlaute, weil die GD-Schriftarten keine haben.
