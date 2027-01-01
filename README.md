<div align="center">

# ![blooqt](docs/blooqt.svg)

**Build Qt Quick apps in Blood without QML.**

[Showcase](#showcase) · [Build an app](#first-app) · [Local checks](#checks) · [License](#licensing)

[**English**](README.md) | [العربية](docs/ar/README.md) | [বাংলা](docs/bn/README.md) | [Deutsch](docs/de/README.md) | [Español](docs/es/README.md) | [Français](docs/fr/README.md) | [हिन्दी](docs/hi/README.md)<br>
[Bahasa&nbsp;Indonesia](docs/id/README.md) | [日本語](docs/ja/README.md) | [한국어](docs/ko/README.md) | [Português&nbsp;do&nbsp;Brasil](docs/pt-BR/README.md) | [Русский](docs/ru/README.md) | [简体中文](docs/zh-Hans/README.md)

</div>

---

[Blood](https://blood-lang.org/) defines state, views, layout, input and transitions for touch, keyboard and mouse interfaces. A C++17 host connects the drawing commands to the Qt scene graph.

**Phase 11 developer preview** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

For Ubuntu 24.04 x86-64 and macOS, use the [CMake build guide](docs/phase11.md). The launchers and showcase below are for macOS.

[20 applications](showcase/README.md) · [Walkthrough](showcase/media/tour.mp4) · [Framework guide](GUIDE.md) · [Benchmarks](bench/README.md) · [Roadmap](ROADMAP.md) · [Languages](docs/languages.md)

[![Twenty interfaces including climate controls, an oscilloscope, a pixel editor, a lighting panel and a ticket kiosk](showcase/media/showcase-overview.png)](showcase/README.md)

<a name="showcase"></a>

## Try the showcase

Install the Apple command line tools first. Bootstrap downloads and verifies the Blood and Qt toolchains in a local cache. The launchers build the selected app on first use.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Choose an app and tap **Present**. Swipe down from the top edge to reveal the controls, or press Escape to return to the library. To open directly into Room lighting, run `./Run.command --present 12`.

The apps use local data. For example, you can adjust kitchen lighting on a floor plan, customize an order at the café, or reserve seats at the cinema. The showcase simulates hardware and transactions. Testing so far covers macOS on Apple silicon.

<a name="first-app"></a>

## Build a first app

Start in the repository root. The framework and showcase are separate Blood workspaces with independent build caches. The root workspace now uses Phase 11. The included Cabin measurements compare Phases 7 and 8. The showcase adds vector artwork, gesture handling and session storage.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Edit [the counter](examples/counter/app.blood) and save to try hot reload. See [Cabin](cabin/app.blood) for linked dials, retained layout and transitions, or [Signal Studio](examples/gallery/app.blood) for interactive waveforms.

Run the standalone [Preferences](examples/preferences/app.blood) example with `./build.sh preferences --dev`. Scroll through the profiles or search for **Studio**. Select it, click the volume slider and adjust it with the arrow keys. Right-click the slider and choose **Restore defaults**. Move between controls with Tab and Shift+Tab.

Offscreen tests check control names, values and actions through Qt’s accessibility interfaces. Testing with a native screen reader such as VoiceOver is still pending.

<a name="checks"></a>

## Verify locally

From the repository root, run the native Blood tests and offscreen Qt checks for Cabin and Preferences, then reproduce the report from the included samples.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

The [Phase 7 and Phase 8 comparison](docs/benchmark/pooled.md) covers 39,168 animated frames per build over two sessions on an Apple M1. The [method and limitations](bench/README.md) cover GPU tail latency, pixel comparisons and run-to-run variation. To exercise every showcase workflow, run `./tests/rehearse.sh` from `showcase/` after its bootstrap. That rehearsal requires Metal access.

<a name="licensing"></a>

## License

The original blooqt code and documentation are available under the [MIT License](LICENSE). Blood, Qt and other third-party components retain their respective licenses. See the [third-party notices](notices/).
