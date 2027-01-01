# blooqt

[Sprachen](../languages.md) · [English](../../README.md) · [Roadmap (auf Englisch)](../../ROADMAP.md)

Entwickle Touch-Oberflächen in [Blood](https://blood-lang.org/) und rendere sie mit Qt Quick. In Blood legst du Zustand, Ansichten, Layout, Eingabeverarbeitung und Übergänge fest. Eine Hostanwendung in C++17 verbindet die Zeichenbefehle mit dem Szenengraphen von Qt. Du brauchst dafür kein QML.

**Entwicklervorschau für Phase 8** · Apple silicon · macOS 15+ · Blood 0.0.28 · Qt 6.10.2

[Alle 20 Anwendungen erkunden](../../showcase/README.md) · [Videorundgang ansehen](../../showcase/media/tour.mp4) · [Handbuch zum Framework lesen](../../GUIDE.md) · [Leistungsmessungen ansehen](../../bench/README.md)

[![Zwanzig Benutzeroberflächen, darunter eine Klimasteuerung, ein Oszilloskop, ein Pixeleditor, ein Bedienfeld für die Beleuchtung und ein Fahrkartenautomat](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

## Die Galerie ausprobieren

Installiere zunächst die Befehlszeilenwerkzeuge von Apple. Das Einrichtungsskript lädt die Entwicklungswerkzeuge für Blood und Qt in einen lokalen Cache und überprüft sie. Die Startskripte kompilieren die ausgewählte Anwendung beim ersten Start.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Wähle eine Anwendung aus und tippe auf **Present**. Wische vom oberen Bildschirmrand nach unten, um die Bedienelemente einzublenden, oder drücke die Escape-Taste, um zur Bibliothek zurückzukehren. Mit `./Run.command --present 12` öffnest du direkt die Anwendung Room lighting.

Die Anwendungen nutzen lokale Daten. Du kannst zum Beispiel auf einem Grundriss die Küchenbeleuchtung einstellen, eine Bestellung im Café anpassen oder Sitzplätze im Kino reservieren. Die Galerie simuliert Hardware und Transaktionen. Bisher wurde unter macOS auf Macs mit Apple-Chip getestet.

## Deine erste Anwendung entwickeln

Beginne im Stammverzeichnis des Repositorys. Das Framework und die Galerie nutzen getrennte Blood-Arbeitsbereiche mit jeweils eigenem Build-Cache. Im Stammverzeichnis liegt die Version, die für die Messungen mit Cabin verwendet wurde. Die Galerie ergänzt sie um Vektorgrafiken, Gestensteuerung und die Speicherung von Sitzungsdaten.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Bearbeite [den Zähler](../../examples/counter/app.blood) und speichere die Datei, um Hot Reload auszuprobieren. [Cabin](../../cabin/app.blood) zeigt, wie du Drehregler koppelst, das Layout wiederverwendest und Übergänge gestaltest. In [Signal Studio](../../examples/gallery/app.blood) findest du interaktive Wellenformen.

## Lokal überprüfen

Führe im Stammverzeichnis des Repositorys die nativen Blood-Tests und die Qt-Prüfungen mit Offscreen-Rendering für Cabin aus. Erstelle anschließend den Bericht aus den mitgelieferten Messdaten erneut.

```sh
./build.sh cabin --test
./bench/pooled.sh
```

Der [Vergleich von Phase 7 und Phase 8](../benchmark/pooled.md) umfasst pro Build 39.168 animierte Frames aus zwei Messreihen auf einem Apple M1. Der Abschnitt zu [Methode und Grenzen](../../bench/README.md) behandelt die höchsten GPU-Latenzen, Pixelvergleiche und Unterschiede zwischen den Durchläufen. Um alle Abläufe der Galerie zu testen, führe nach der Ersteinrichtung der Galerie den Befehl `./tests/rehearse.sh` im Verzeichnis `showcase/` aus. Dieser Test erfordert Zugriff auf Metal.

## Lizenz

Der ursprüngliche Quellcode und die ursprüngliche Dokumentation von blooqt stehen unter der [MIT-Lizenz](../../LICENSE). Für Blood, Qt und andere Komponenten von Drittanbietern gelten weiterhin die jeweiligen Lizenzen. Beachte die [Hinweise zu Drittanbietern](../../notices/).

<!-- README.md sha256 0f6c43259f6be8e9ee4af218c0f4a22b5b16837a13dbc5a2c9d94381c83d2856 -->
