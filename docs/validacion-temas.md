# Validación local de temas — 2 de diciembre de 2026

Registro histórico de la ampliación de temas en la versión 1.0. Las comprobaciones y hashes siguientes corresponden a esa entrega. Para la versión actual, incluida la regeneración de capturas con títulos regionales, consulta [Validación 1.1](validacion-1.1.md).

Se amplía el proyecto existente a doce opciones. El rediseño y las validaciones se realizaron inicialmente en local y se conservan los cambios anteriores. La publicación del repositorio propio reúne esta versión completa, sin sustituir el mod instalado ni modificar la propuesta de Windhawk.

| Familia | Composición y controles |
| --- | --- |
| Original / claro | Distribución y personalización anteriores, sin rediseño. |
| Google claro / oscuro | Hoy y flechas a la izquierda del título, fila de vistas debajo, tarjetas y agenda con columna horaria. |
| Apple claro / oscuro | Selector segmentado arriba, título con navegación a la derecha, selección circular y agenda agrupada. |
| Acrylic | Título centrado, navegación flotante y cápsula de vistas en filas independientes, superficies tintadas y bordes interiores. Simulación GDI, sin desenfoque nativo. |
| Dock flotante | Utilidades separadas, navegación centrada, selector flotante, fechas en teselas y eventos en tarjetas. |
| Clásico XP | Tahoma, barra de título azul, botones enmarcados, pestañas con relieve, fechas encajadas y agenda con separadores. |
| Rosé Pine | Consolas, título asimétrico, guía de acento, pestañas subrayadas y agenda en dos columnas. |
| Outlook claro / oscuro | Cinta de vistas encima de la navegación y el título, cuadrícula, fines de semana sombreados y reuniones con columna horaria. |

La fila superior conserva tiempo a la izquierda, fecha editable en el centro y reloj a la derecha, con tamaños y colores independientes. Las seis claves existentes conservan sus valores y orden; las nuevas son `acrylic`, `dock`, `classic-xp`, `rose-pine`, `outlook-light` y `outlook-dark`.

## Comprobaciones ejecutadas

- Compilación del mod como DLL con el compilador de Windhawk: `i686-w64-mingw32` y `x86_64-w64-mingw32`, optimización `-O2`, `-Wall -Wextra`, sin errores ni advertencias emitidas. Artefactos de prueba en `preview.tmp/theme-expansion/build`, excluidos del repositorio.
- `tests/run.ps1`: x86/es, x86/en, x64/es y x64/en, todos correctos. Incluye importación y recurrencias, valores predeterminados sin red, ajustes de fecha/reloj/meteorología, contraste, cambios de tema en caliente y conservación de personalización.
- Distribución de las doce opciones en anchos 300, 390, 640 y 1200, con tres configuraciones de fuente; comprobación de controles dentro del panel y sin solaparse con el título ni entre sí. Clics mediante el procedimiento real de ventana a 144/192 DPI, cinco vistas, selección, navegación, paginación, bloqueo y arrastre desde el título.
- Selector YAML: doce claves iguales en español e inglés y coincidentes con el parser. Se conservan las seis claves antiguas y el comportamiento predeterminado para valores desconocidos.
- Comparación textual normalizando saltos de línea: permanecen idénticas las regiones de ajustes, descarga, meteorología, importación iCalendar y actualización, respecto a la referencia anterior al rediseño. No se modifican las URLs ni las suscripciones.
- Original y Original claro: sus diez PNG de referencia (cinco vistas por tema a 390 px/144 DPI) conservan exactamente los mismos SHA-256.
- `git diff --check`: correcto.

## Inventario visual

Se generaron y revisaron capturas con el renderizador GDI del mod, sin ImageGen ni alteración de datos personales:

| Serie | Opciones × vistas | Parámetros |
| --- | --- | --- |
| Documentación | 12 × 5 = 60 | 390 px de ancho, altura solicitada 520, 144 DPI, 100 % de opacidad. |
| Panel estrecho | 12 × 5 = 60 | 300 px, altura solicitada 390 y máxima 540, 192 DPI, tamaños 48/28/28. |
| Panel ancho / alfa de fondo | 12 × 5 = 60 | 1200 px, altura 600, 96 DPI, tamaños 48/28/28, fondo al 65 %. |
| Tarjeta meteorológica / alfa total | 12 × 5 = 60 | 390 px, 120 DPI, tarjeta visible, widget completo al 65 %. |

La prueba del alfa detectó que el degradado de Acrylic se marcaba como contenido opaco. Se corrigió para que sus capas de fondo respeten la opacidad. La serie completa de doce temas pasó después de la corrección. La captura comprueba el alfa de fondo, el alfa global y los canales de color premultiplicados.

Galerías de documentación: [compacta](images/galeria-temas.png), [mes](images/galeria-mes.png), [semana](images/galeria-semana.png), [día](images/galeria-dia.png), [año](images/galeria-ano.png). Las 60 imágenes individuales están en `docs/images/themes`. Las series de comprobación se conservan localmente en `preview.tmp/theme-expansion/{narrow,wide,weather-total}` y no se publican.

Para reproducir:

```powershell
.\tests\run.ps1
.\tests\render-gallery.ps1
# Crear primero las carpetas de salida elegidas para las series adicionales.
.\tests\render-previews.ps1 -AllThemes -OutputDirectory <carpeta> -Width 300 -Height 390 -Dpi 192 -ClockSize 48 -DateSize 28 -WeatherSize 28 -MaximumHeight 540
.\tests\render-previews.ps1 -AllThemes -OutputDirectory <carpeta> -Width 1200 -Height 600 -Dpi 96 -ClockSize 48 -DateSize 28 -WeatherSize 28 -Opacity 65
.\tests\render-previews.ps1 -AllThemes -OutputDirectory <carpeta> -Width 390 -Dpi 120 -Opacity 65 -OpacityMode total -WeatherCard
```

## Límites

Las capturas usan fecha fija (9 de noviembre de 2026), un calendario festivo público y eventos/meteorología de demostración. No verifican las condiciones meteorológicas actuales ni una descarga real de Open-Meteo. Los cambios no se han probado sustituyendo el mod activo del escritorio. Acrylic representa cristal tintado y conserva la transparencia del widget, pero no desenfoca el fondo real. Los textos largos usan ajuste de fuente o puntos suspensivos; la vista anual de Original conserva su tipografía previa y resulta más densa en anchos pequeños. Las referencias primarias y las diferencias de composición se documentan en el README.

Fuente del rediseño que pasó las compilaciones y pruebas completas, SHA-256: `f9e8293fc765016efeef23675416cbb80a819192c75f7c74f82db52c2059c4cb`.

## Ajuste posterior: Tema primero y miniaturas

Tema pasa a ser la primera entrada del bloque de ajustes. La validación YAML confirma que las doce opciones en español/inglés, los valores predeterminados y el resto de ajustes conservan su contenido; solo cambia el orden del selector. El cuerpo C++ después del bloque de ajustes es idéntico al de la versión anterior, por lo que este ajuste no requiere repetir las compilaciones funcionales.

Las capturas del README y del README incrustado se reducen a 260 px de ancho; las galerías a 640 px. Cada miniatura enlaza con la captura completa. Las cinco vistas completas siguen en `images/themes/original`, y las galerías, tarjeta meteorológica y cabecera completas se conservan en `images/full-size`. El visor de Windhawk usa Markdown sin HTML para estos README, por lo que las miniaturas son PNG de tamaño real reducido, generadas con `tests/render-readme-previews.ps1` e integradas en `tests/render-gallery.ps1`. Se comprobaron dimensiones, proporciones, enlaces y apariencia de las miniaturas. Los PNG completos de los temas no se modifican. La entrega del repositorio incluye tanto las miniaturas como las capturas completas enlazadas.

Fuente local tras el ajuste de orden y miniaturas, antes de actualizar los avisos de publicación (`desktop-calendar.wh.cpp`), SHA-256: `dba19a3ed97d2a9c825025234e60772d80296d78f2d5f541a110ab48734dd6ef`.

## Entrega del repositorio propio

La actualización de `SharkIT-sys/calendar_desktop`, rama `main`, reúne los doce temas y las cinco vistas, Tema como primer ajuste, documentación bilingüe y miniaturas con enlaces a los originales. Las capturas completas de temas, las cinco galerías completas y sus miniaturas forman parte de la misma entrega. No incluye temporales, compilados, respaldos ni ajustes personales. No modifica la propuesta de Windhawk, su fork ni la instalación activa.

Se mantienen las pruebas x86/x64 y español/inglés del mismo cuerpo C++. Después solo cambiaron el orden del bloque de ajustes, el README incrustado y la documentación/capturas. La verificación adicional confirma que el cuerpo después del bloque de ajustes es idéntico al probado, que Tema va primero sin cambiar valores y que las doce opciones coinciden en ambos idiomas. Se verifican también enlaces locales, dimensiones de miniaturas y ausencia de errores en `git diff --check`.

Fuente completo preparado para esta entrega, SHA-256: `557ec195aee0076381e21cfb0cce78ca4f1c17bf66d9338c5411c150b458bc79`.
