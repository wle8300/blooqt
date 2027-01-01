# blooqt documentation

[English home](../README.md) · [Roadmap](../ROADMAP.md) · [Platform checks](platforms.md)

| Language | Quickstart |
| --- | --- |
| English | [Getting started](../README.md) |
| العربية | [البدء باستخدام blooqt](ar/README.md) |
| বাংলা | [শুরু করুন](bn/README.md) |
| Deutsch | [Erste Schritte](de/README.md) |
| Español | [Primeros pasos](es/README.md) |
| Français | [Premiers pas](fr/README.md) |
| हिन्दी | [शुरुआत करें](hi/README.md) |
| Bahasa Indonesia | [Memulai](id/README.md) |
| 日本語 | [はじめに](ja/README.md) |
| 한국어 | [시작하기](ko/README.md) |
| Português do Brasil | [Primeiros passos](pt-BR/README.md) |
| Русский | [Начало работы](ru/README.md) |
| 简体中文 | [快速入门](zh-Hans/README.md) |

## Coverage

Each translation covers the complete root README, including setup, the showcase, Counter, local checks and licensing. The translations are drafts awaiting review by fluent readers. App labels such as **Present** stay in English so readers can find them on screen.

The [framework guide](../GUIDE.md) is next. The [showcase workflows](../showcase/README.md), [benchmark notes](../bench/README.md), [roadmap](../ROADMAP.md) and platform checks are currently in English. The [license](../LICENSE) and [third-party notices](../notices/) remain the original texts.

## Updating translations

Use the [English README](../README.md) as the source. Keep each translation at `docs/<language-tag>/README.md` with links to this index and English. Translate the tagline, contents links, headings, prose, link labels and image descriptions. Keep the section anchors consistent across languages. Link directly to every README using its native language name, with the current language in bold. Keep project names, identifiers, commands and visible app labels intact. Use the same term for a control throughout a language. In right-to-left text, keep command blocks left-to-right and check that copied commands work.

Run `python3 tools/check-docs.py` from the repository root. It checks the language switcher, section links, other link destinations, code examples, pinned versions and the English source fingerprint. When English changes, review each translation against the change before updating its final fingerprint comment with the value printed by the checker. This check cannot assess translation quality. Record fluent review separately when available.
