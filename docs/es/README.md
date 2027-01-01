<div align="center">

# ![blooqt](../blooqt.svg)

**Crea interfaces de Qt Quick en Blood sin escribir QML.**

[Probar la galería](#showcase) · [Crear una aplicación](#first-app) · [Verificar en local](#checks) · [Licencia](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [**Español**](README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [日本語](../ja/README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

Crea en [Blood](https://blood-lang.org/) interfaces que se puedan usar con pantalla táctil, teclado y ratón. Qt Quick se encarga de renderizarlas. En Blood defines el estado, las vistas, la disposición de los elementos, la entrada de datos y las transiciones. Un programa anfitrión en C++17 conecta los comandos de dibujo con el grafo de escena de Qt.

**Versión preliminar de la fase 11 para desarrolladores** · Apple silicon · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Para Ubuntu 24.04 x86-64 y macOS, consulta la [guía de compilación con CMake](../phase11.md). Los lanzadores y la galería que se muestran a continuación son para macOS.

[Explora las 20 aplicaciones](../../showcase/README.md) · [Mira el recorrido en vídeo](../../showcase/media/tour.mp4) · [Lee la guía del framework](../../GUIDE.md) · [Consulta las pruebas de rendimiento](../../bench/README.md) · [Hoja de ruta (en inglés)](../../ROADMAP.md) · [Idiomas](../languages.md)

[![Veinte interfaces que incluyen controles de climatización, un osciloscopio, un editor de píxeles, un panel de iluminación y un quiosco de venta de billetes](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## Prueba la galería de aplicaciones

Instala primero las herramientas de línea de comandos de Apple. El script de configuración descarga y verifica las herramientas de desarrollo de Blood y Qt en una caché local. Los lanzadores compilan la aplicación seleccionada la primera vez que la abres.

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

Elige una aplicación y toca **Present**. Desliza el dedo hacia abajo desde el borde superior para mostrar los controles o pulsa Escape para volver a la biblioteca. Para abrir directamente Room lighting, ejecuta `./Run.command --present 12`.

Las aplicaciones usan datos locales. Por ejemplo, puedes ajustar la iluminación de la cocina en un plano, personalizar un pedido en la cafetería o reservar asientos en el cine. La galería simula el hardware y las transacciones. Hasta ahora, las pruebas se han realizado en macOS en equipos con chip de Apple.

<a name="first-app"></a>

## Crea tu primera aplicación

Empieza en la raíz del repositorio. El framework y la galería tienen espacios de trabajo de Blood separados, cada uno con su propia caché de compilación. El espacio de trabajo de la raíz ya usa la versión de la fase 11. Los datos de rendimiento de Cabin incluidos comparan las fases 7 y 8. La galería añade gráficos vectoriales, gestión de gestos y almacenamiento de datos de sesión.

```sh
./bootstrap.sh
./build.sh counter --dev
```

Edita [el contador](../../examples/counter/app.blood) y guarda los cambios para probar la recarga en caliente. Consulta [Cabin](../../cabin/app.blood) para ver cómo vincular controles giratorios, conservar la disposición de los elementos y aplicar transiciones. En [Signal Studio](../../examples/gallery/app.blood) encontrarás formas de onda interactivas.

Ejecuta el ejemplo independiente [Preferences](../../examples/preferences/app.blood) con `./build.sh preferences --dev`. Desplázate por la lista de perfiles o busca **Studio**. Selecciona el perfil, haz clic en el control deslizante de volumen y ajústalo con las flechas del teclado. Haz clic con el botón derecho en el control y elige **Restore defaults**. Usa Tab y Mayús+Tab para pasar de un control a otro.

Las pruebas sin ventana visible comprueban los nombres, valores y acciones de los controles mediante las interfaces de accesibilidad de Qt. Queda pendiente la verificación con un lector de pantalla del sistema como VoiceOver.

<a name="checks"></a>

## Verifica el funcionamiento en tu equipo

Desde la raíz del repositorio, ejecuta las pruebas nativas de Blood y las comprobaciones de Qt sin ventana visible para Cabin y Preferences. Después, reproduce el informe a partir de las muestras incluidas.

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

La [comparación entre las fases 7 y 8](../benchmark/pooled.md) abarca 39 168 fotogramas de animación por compilación en dos sesiones con un Apple M1. La sección sobre [metodología y limitaciones](../../bench/README.md) explica los valores extremos de latencia de la GPU, las comparaciones de píxeles y la variación entre ejecuciones. Para probar todos los flujos de trabajo de la galería, ejecuta `./tests/rehearse.sh` desde `showcase/` después de completar la configuración inicial de la galería. Esta prueba requiere acceso a Metal.

<a name="licensing"></a>

## Licencia

El código y la documentación originales de blooqt están disponibles bajo la [licencia MIT](../../LICENSE). Blood, Qt y los demás componentes de terceros conservan sus respectivas licencias. Consulta los [avisos de terceros](../../notices/).

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
