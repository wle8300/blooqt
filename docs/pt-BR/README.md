<div align="center">

# ![blooqt](../blooqt.svg)

**Crie interfaces do Qt Quick em Blood sem escrever QML.**

[Explorar a galeria](#showcase) · [Criar um aplicativo](#first-app) · [Verificar localmente](#checks) · [Licença](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [**Português&nbsp;do&nbsp;Brasil**](README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

Crie interfaces com suporte a toque, teclado e mouse em [Blood](https://blood-lang.org/) e renderize-as com o Qt Quick. Em Blood, você define o estado, as visualizações, o layout, o tratamento de entradas e as transições. Um programa hospedeiro em C++17 conecta os comandos de desenho ao grafo de cena do Qt.

**Prévia da fase 11 para desenvolvedores** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Para Ubuntu 24.04 x86-64 e macOS, consulte o [guia de compilação com CMake](../phase11.md). Os inicializadores e a galeria a seguir são para macOS.

[Explore os 20 aplicativos](../../showcase/README.md) · [Assista à apresentação em vídeo](../../showcase/media/tour.mp4) · [Leia o guia do framework](../../GUIDE.md) · [Confira os testes de desempenho](../../bench/README.md) · [Plano de desenvolvimento (em inglês)](../../ROADMAP.md) · [Idiomas](../languages.md)

[![Vinte interfaces, incluindo controles de climatização, um osciloscópio, um editor de pixels, um painel de iluminação e um terminal de venda de passagens](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## Experimente a galeria de aplicativos

Primeiro, instale as ferramentas de linha de comando da Apple. O script de configuração baixa e verifica os conjuntos de ferramentas do Blood e do Qt em um cache local. Os scripts de inicialização compilam o aplicativo selecionado no primeiro uso.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Escolha um aplicativo e toque em **Present**. Deslize o dedo para baixo a partir da borda superior para exibir os controles ou pressione Esc para voltar à biblioteca. Para abrir o Room lighting diretamente, execute `./Run.command --present 12`.

Os aplicativos usam dados locais. Por exemplo, você pode ajustar a iluminação da cozinha em uma planta baixa, personalizar um pedido na cafeteria ou reservar assentos no cinema. A galeria simula o hardware e as transações. Até agora, os testes foram realizados no macOS em Macs com chip da Apple.

<a name="first-app"></a>

## Crie seu primeiro aplicativo

Comece na raiz do repositório. O framework e a galeria têm espaços de trabalho separados no Blood, cada um com seu próprio cache de compilação. O espaço de trabalho na raiz agora usa a versão da fase 11. Os dados de desempenho do Cabin incluídos no repositório comparam as fases 7 e 8. A galeria acrescenta ilustrações vetoriais, suporte a gestos e armazenamento de dados da sessão.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Edite [o contador](../../examples/counter/app.blood) e salve as alterações para testar o recarregamento a quente. Veja no [Cabin](../../cabin/app.blood) como sincronizar controles giratórios, reutilizar o layout e aplicar transições. O [Signal Studio](../../examples/gallery/app.blood) mostra como usar formas de onda interativas.

Execute o exemplo independente [Preferences](../../examples/preferences/app.blood) com `./build.sh preferences --dev`. Role a lista de perfis ou pesquise por **Studio**. Selecione o perfil, clique no controle deslizante de volume e use as setas do teclado para ajustá-lo. Clique com o botão direito no controle e escolha **Restore defaults**. Use Tab e Shift+Tab para navegar entre os controles.

Os testes sem exibição na tela verificam os nomes, valores e ações dos controles por meio das interfaces de acessibilidade do Qt. Ainda falta testar com um leitor de tela nativo, como o VoiceOver.

<a name="checks"></a>

## Faça as verificações locais

Na raiz do repositório, execute os testes nativos do Blood e as verificações do Qt com renderização fora da tela para o Cabin e o Preferences. Em seguida, reproduza o relatório com as amostras incluídas.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

A [comparação entre as fases 7 e 8](../benchmark/pooled.md) abrange 39.168 quadros de animação por compilação ao longo de duas sessões com um Apple M1. A seção sobre [metodologia e limitações](../../bench/README.md) aborda os valores mais altos de latência da GPU, as comparações de pixels e a variação entre execuções. Para testar todos os fluxos de trabalho da galeria, execute `./tests/rehearse.sh` no diretório `showcase/` após concluir a configuração inicial da galeria. Esse teste exige acesso ao Metal.

<a name="licensing"></a>

## Licença

O código e a documentação originais do blooqt estão disponíveis sob a [licença MIT](../../LICENSE). O Blood, o Qt e os demais componentes de terceiros mantêm suas respectivas licenças. Consulte os [avisos de terceiros](../../notices/).

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
