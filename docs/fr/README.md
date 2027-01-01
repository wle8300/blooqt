<div align="center">

# ![blooqt](../blooqt.svg)

**Créez des interfaces Qt Quick en Blood sans écrire de QML.**

[Essayer la galerie](#showcase) · [Créer une application](#first-app) · [Vérifier en local](#checks) · [Licence](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [**Français**](README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

Créez en [Blood](https://blood-lang.org/) des interfaces utilisables au toucher, au clavier et à la souris. Qt Quick assure le rendu. En Blood, vous définissez l’état, les vues, la disposition des éléments, les interactions et les transitions. Un programme hôte en C++17 relie les commandes de dessin au graphe de scène de Qt.

**Aperçu de la phase 11 pour les développeurs** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Pour Ubuntu 24.04 x86-64 et macOS, consultez le [guide de compilation avec CMake](../phase11.md). Les lanceurs et la galerie ci-dessous sont destinés à macOS.

[Explorer les 20 applications](../../showcase/README.md) · [Voir la visite guidée](../../showcase/media/tour.mp4) · [Lire le guide du framework](../../GUIDE.md) · [Consulter les mesures de performance](../../bench/README.md) · [Feuille de route (en anglais)](../../ROADMAP.md) · [Langues](../languages.md)

[![Vingt interfaces, dont des commandes de climatisation, un oscilloscope, un éditeur de pixels, un panneau de commande de l’éclairage et une borne de billetterie](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## Essayer la galerie d’applications

Installez d’abord les outils en ligne de commande d’Apple. Le script d’initialisation télécharge et vérifie les chaînes d’outils de Blood et de Qt dans un cache local. Les lanceurs compilent l’application sélectionnée à la première utilisation.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Choisissez une application et touchez **Present**. Balayez l’écran vers le bas depuis le bord supérieur pour afficher les commandes ou appuyez sur Échap pour revenir à la bibliothèque. Pour ouvrir directement Room lighting, exécutez `./Run.command --present 12`.

Les applications utilisent des données locales. Vous pouvez par exemple régler l’éclairage de la cuisine sur un plan, personnaliser une commande au café ou réserver des places de cinéma. La galerie simule le matériel et les transactions. À ce jour, les tests ont été réalisés sous macOS sur des Mac à puce Apple.

<a name="first-app"></a>

## Créer une première application

Placez-vous à la racine du dépôt. Le framework et la galerie disposent chacun de leur propre espace de travail Blood et de leur propre cache de compilation. L’espace de travail à la racine utilise désormais la version de la phase 11. Les mesures de performance de Cabin fournies comparent les phases 7 et 8. La galerie ajoute des illustrations vectorielles, la gestion des gestes tactiles et le stockage des données de session.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Modifiez [le compteur](../../examples/counter/app.blood) et enregistrez le fichier pour essayer le rechargement à chaud. Consultez [Cabin](../../cabin/app.blood) pour voir comment synchroniser les cadrans, réutiliser la disposition des éléments et gérer les transitions. [Signal Studio](../../examples/gallery/app.blood) présente des formes d’onde interactives.

Lancez l’exemple autonome [Preferences](../../examples/preferences/app.blood) avec `./build.sh preferences --dev`. Faites défiler la liste des profils ou recherchez **Studio**. Sélectionnez ce profil, cliquez sur le curseur de volume et réglez le volume avec les touches fléchées. Faites un clic droit sur le curseur et choisissez **Restore defaults**. Utilisez Tab et Maj+Tab pour passer d’une commande à l’autre.

Les tests hors écran vérifient les noms, les valeurs et les actions des commandes via les interfaces d’accessibilité de Qt. Les essais avec un lecteur d’écran intégré au système, comme VoiceOver, restent à faire.

<a name="checks"></a>

## Effectuer les vérifications en local

Depuis la racine du dépôt, exécutez les tests natifs de Blood et les vérifications de Qt avec rendu hors écran pour Cabin et Preferences. Recréez ensuite le rapport à partir des échantillons fournis.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

La [comparaison des phases 7 et 8](../benchmark/pooled.md) porte sur 39 168 images d’animation par version compilée, réparties sur deux sessions avec une puce Apple M1. La section sur la [méthode et ses limites](../../bench/README.md) traite des latences les plus élevées du GPU, de la comparaison des pixels et des variations entre les exécutions. Pour tester tous les parcours de la galerie, exécutez `./tests/rehearse.sh` depuis `showcase/` après avoir initialisé la galerie. Ce test nécessite un accès à Metal.

<a name="licensing"></a>

## Licence

Le code et la documentation d’origine de blooqt sont disponibles sous [licence MIT](../../LICENSE). Blood, Qt et les autres composants tiers conservent leurs licences respectives. Consultez les [mentions légales des composants tiers](../../notices/).

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
