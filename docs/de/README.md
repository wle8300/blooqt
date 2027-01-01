<div align="center">

# ![blooqt](../blooqt.svg)

**Entwickle Qt Quick-Oberflächen in Blood ohne QML.**

[Galerie ausprobieren](#showcase) · [App entwickeln](#first-app) · [Lokal überprüfen](#checks) · [Lizenz](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [**Deutsch**](README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

Entwickle in [Blood](https://blood-lang.org/) Oberflächen für Touchscreen, Tastatur und Maus. Qt Quick übernimmt das Rendering. In Blood legst du Zustand, Ansichten, Layout, Eingabeverarbeitung und Übergänge fest. Eine Hostanwendung in C++17 verbindet die Zeichenbefehle mit dem Szenengraphen von Qt.

**Entwicklervorschau für Phase 11** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Für Ubuntu 24.04 x86-64 und macOS gibt es eine [CMake-Anleitung](../phase11.md). Die folgenden Startskripte und die Galerie sind für macOS gedacht.

[Alle 20 Anwendungen erkunden](../../showcase/README.md) · [Videorundgang ansehen](../../showcase/media/tour.mp4) · [Handbuch zum Framework lesen](../../GUIDE.md) · [Leistungsmessungen ansehen](../../bench/README.md) · [Roadmap (auf Englisch)](../../ROADMAP.md) · [Sprachen](../languages.md)

[![Zwanzig Benutzeroberflächen, darunter eine Klimasteuerung, ein Oszilloskop, ein Pixeleditor, ein Bedienfeld für die Beleuchtung und ein Fahrkartenautomat](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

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

<a name="first-app"></a>

## Deine erste Anwendung entwickeln

Beginne im Stammverzeichnis des Repositorys. Das Framework und die Galerie nutzen getrennte Blood-Arbeitsbereiche mit jeweils eigenem Build-Cache. Der Arbeitsbereich im Stammverzeichnis ist jetzt auf dem Stand von Phase 11. Die beiliegenden Messdaten zu Cabin vergleichen Phase 7 und Phase 8. Die Galerie bietet zusätzlich Vektorgrafiken, Gestensteuerung und die Speicherung von Sitzungsdaten.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Bearbeite [den Zähler](../../examples/counter/app.blood) und speichere die Datei, um Hot Reload auszuprobieren. [Cabin](../../cabin/app.blood) zeigt, wie du Drehregler koppelst, das Layout wiederverwendest und Übergänge gestaltest. In [Signal Studio](../../examples/gallery/app.blood) findest du interaktive Wellenformen.

Starte das eigenständige Beispiel [Preferences](../../examples/preferences/app.blood) mit `./build.sh preferences --dev`. Scrolle durch die Profile oder suche nach **Studio**. Wähle das Profil aus, klicke auf den Lautstärkeregler und ändere die Lautstärke mit den Pfeiltasten. Klicke mit der rechten Maustaste auf den Regler und wähle **Restore defaults**. Mit Tab und Umschalt+Tab wechselst du zwischen den Bedienelementen.

Die Offscreen-Tests prüfen Namen, Werte und Aktionen der Bedienelemente über die Qt-Schnittstellen für Barrierefreiheit. Der Test mit einem systemeigenen Screenreader wie VoiceOver steht noch aus.

<a name="checks"></a>

## Lokal überprüfen

Führe im Stammverzeichnis des Repositorys die nativen Blood-Tests und die Qt-Prüfungen mit Offscreen-Rendering für Cabin und Preferences aus. Erstelle anschließend den Bericht aus den mitgelieferten Messdaten erneut.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

Der [Vergleich von Phase 7 und Phase 8](../benchmark/pooled.md) umfasst pro Build 39.168 animierte Frames aus zwei Messreihen auf einem Apple M1. Der Abschnitt zu [Methode und Grenzen](../../bench/README.md) behandelt die höchsten GPU-Latenzen, Pixelvergleiche und Unterschiede zwischen den Durchläufen. Um alle Abläufe der Galerie zu testen, führe nach der Ersteinrichtung der Galerie den Befehl `./tests/rehearse.sh` im Verzeichnis `showcase/` aus. Dieser Test erfordert Zugriff auf Metal.

<a name="licensing"></a>

## Lizenz

Der ursprüngliche Quellcode und die ursprüngliche Dokumentation von blooqt stehen unter der [MIT-Lizenz](../../LICENSE). Für Blood, Qt und andere Komponenten von Drittanbietern gelten weiterhin die jeweiligen Lizenzen. Beachte die [Hinweise zu Drittanbietern](../../notices/).

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
