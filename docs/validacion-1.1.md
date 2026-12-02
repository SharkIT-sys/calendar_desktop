# Validación 1.1 — 2 de diciembre de 2026

La entrega aplica las mejoras de recurrencias, preferencias y textos al proyecto local y al repositorio propio `SharkIT-sys/calendar_desktop`. No actualiza el fork, la propuesta ni las solicitudes de revisión de Windhawk, y no sustituye el mod instalado.

## Cambios comprobados

- Reglas `DAILY`, `WEEKLY`, `MONTHLY` y `YEARLY` con `INTERVAL`, `COUNT`, `UNTIL`, `BYDAY`, `BYMONTHDAY`, `BYMONTH`, `BYSETPOS` y `WKST`. Incluye varios días semanales, semanas alternas, segundo lunes, último viernes, último día laborable, días negativos del mes y años bisiestos. No equivale a compatibilidad completa con todos los eventos de Google u Outlook.
- Las excepciones `RECURRENCE-ID`, cancelaciones, `EXDATE`, `RDATE` y cambios `THISANDFUTURE` conservan su funcionamiento con las reglas nuevas. Las fechas inválidas y las horas inexistentes de una zona de origen admitida no consumen `COUNT`, incluso si el salto horario ocurrió antes del periodo visible.
- La posición se guarda al acabar el arrastre y al detener el mod. Se restaura en el monitor disponible más próximo y se ajusta al área útil. Las pruebas usan almacenamiento simulado de Windhawk y ventanas de prueba reales; cubren coordenadas negativas y la recuperación de una posición fuera de pantalla.
- La opacidad total tiene un mínimo efectivo del 10 %, sin cambiar el valor solicitado. Solo al fondo conserva el rango completo. Se comprueban alfa global y canales premultiplicados del renderizador.
- Los títulos de mes, semana y día siguen los formatos de Windows. Se comprueban `en-US`, `es-ES` y `ja-JP`, incluidos intervalos semanales que cruzan el año. El formato mes/día se obtiene del patrón regional `LOCALE_SMONTHDAY`.
- Primer día de la semana: región de Windows o cualquiera de los siete días. Se rotan las cuadrículas y el sombreado del fin de semana sin cambiar el `WKST` de los eventos. Se prueban las siete opciones en las vistas con cuadrícula y en los doce temas. Tema sigue siendo el primer ajuste.
- Descripción del catálogo actualizada con meteorología y doce temas; abreviatura inglesa de Month: `Mth`. Eliminados campos sin uso, lectura redundante de ajustes y la llamada de DPI redundante del hilo de interfaz.

## Pruebas y compilación

- `tests/run.ps1`: x86/en, x86/es, x64/en y x64/es. Cada combinación ejecuta los 16 grupos de comprobaciones, incluidos los nuevos casos de `tests/calendar-improvements.h`: 64 resultados PASS.
- Compilación DLL del fuente con el compilador de Windhawk para `i686-w64-mingw32` y `x86_64-w64-mingw32`, `-O2 -Wall -Wextra`, sin errores ni advertencias emitidas. Los binarios quedan solo en `preview.tmp/calendar-improvements/build`.
- Se mantienen las pruebas de navegación, clics, arrastre, bloqueo, cinco vistas, geometría e interacción a distintos DPI, doce temas, conservación de ajustes, importación, límites y meteorología sintética.
- Selector YAML: doce claves de tema y ocho de inicio de semana iguales en inglés y español. Las claves de tema guardadas se conservan; el resto de ajustes anteriores mantiene sus valores predeterminados.
- `git diff --check`, comprobación de enlaces locales y auditoría del inventario de publicación. Los temporales, binarios, respaldos y datos personales quedan fuera de la entrega.

## Capturas

Se regeneran las 60 combinaciones de doce temas y cinco vistas con el renderizador GDI real, las cinco galerías, la tarjeta meteorológica y la cabecera personalizada. El README conserva miniaturas de 260 px y galerías de 640 px, enlazadas a las imágenes completas. Se revisan visualmente las cinco galerías y capturas individuales representativas.

Además se renderizan 60 combinaciones en cada escenario de comprobación:

| Escenario | Parámetros |
| --- | --- |
| Estrecho y fuentes grandes | Ancho 300, altura solicitada 390, máxima 540, 192 DPI, tamaños 48/28/28, semana desde domingo. |
| Opacidad total cero | Ancho 390, 120 DPI, tarjeta meteorológica visible, opacidad solicitada 0 %, semana desde miércoles. El resultado usa el mínimo del 10 %. |

Los escenarios adicionales y logs se conservan en `preview.tmp/calendar-improvements` y no se publican. Las imágenes de documentación están en `docs/images/themes`, `docs/images/full-size` y sus miniaturas en `docs/images`.

```powershell
.\tests\run.ps1
.\tests\render-gallery.ps1
# Crear primero la carpeta elegida para cada escenario.
.\tests\render-previews.ps1 -AllThemes -OutputDirectory <carpeta> -Width 300 -Height 390 -Dpi 192 -ClockSize 48 -DateSize 28 -WeatherSize 28 -MaximumHeight 540 -WeekStart sunday
.\tests\render-previews.ps1 -AllThemes -OutputDirectory <carpeta> -Width 390 -Dpi 120 -Opacity 0 -OpacityMode total -WeatherCard -WeekStart wednesday
```

## Límites

No se ha sustituido la instalación activa ni se han abierto las suscripciones del usuario. La restauración entre monitores se comprueba mediante coordenadas y área útil; no se ha validado moviendo el mod instalado entre monitores físicos. Se mantienen los límites de importación y el conjunto limitado de zonas horarias. Las reglas no admitidas se registran como incidencias; la ampliación no implementa todo RFC 5545.

Las capturas usan fecha fija, datos públicos y eventos/meteorología de demostración. No validan el clima actual ni una descarga real de Open-Meteo. No se añaden servicios ni hosts de red. Acrylic sigue siendo una simulación GDI sin desenfoque nativo.

Fuente completo validado (`desktop-calendar.wh.cpp`), SHA-256 local con saltos CRLF: `0c4a793876f775ab343be6a0c7637cc60caaf1af607e4b72e6e9c77773a87451`. Normalizado a LF, como se almacena en Git: `379d707caa1f5174d0bb630bd978f1e81c6732495693412ece57f93763a0be51`.
