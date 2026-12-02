# Desktop Calendar for Windhawk

A Windows 11 desktop calendar with five views, configurable weather, twelve visual themes and automatic refresh of read-only iCalendar subscriptions. It runs in a dedicated Windhawk tool process, independent of File Explorer. English is the fallback UI language, with Spanish controls on Spanish Windows installations. Month and weekday names follow the user's regional settings.

## Screenshots

These previews use the current source's GDI renderer at 150% scale, with a fixed demonstration date/time (9 November 2026, 10:24), demonstration events and synthetic weather, and the public Madrid 2026 holiday fixture. They do not show verified live weather or private subscriptions.

| Compact | Month | Week |
| --- | --- | --- |
| [![Compact view](docs/images/vista-compacta.png)](docs/images/themes/original/vista-compacta.png) | [![Month view](docs/images/vista-mes.png)](docs/images/themes/original/vista-mes.png) | [![Week view](docs/images/vista-semana.png)](docs/images/themes/original/vista-semana.png) |

| Day | Year |
| --- | --- |
| [![Day view](docs/images/vista-dia.png)](docs/images/themes/original/vista-dia.png) | [![Year view](docs/images/vista-ano.png)](docs/images/themes/original/vista-ano.png) |

Previews are 260 px wide (640 px for galleries); click an image to open its full-size capture. Theme is the first option in Settings.

### Twelve themes

[![Compact view in all twelve themes](docs/images/galeria-temas.png)](docs/images/full-size/galeria-temas.png)

[Browse all 60 theme/view previews](docs/images/themes).

### Weather details and custom header

The hover card below uses synthetic readings. The custom header demonstrates independent clock/date colors and sizes; both are rendered by the application.

| Weather details | Custom clock and date colors |
| --- | --- |
| [![Weather details with demonstration data](docs/images/detalle-tiempo.png)](docs/images/full-size/detalle-tiempo.png) | [![Custom header colors and sizes](docs/images/cabecera-personalizada.png)](docs/images/full-size/cabecera-personalizada.png) |

## Installation

1. Open Windhawk and choose **Create a new mod**.
2. Replace the sample code with the contents of `desktop-calendar.wh.cpp`.
3. Select **Compile Mod** or press **Ctrl+B**, then enable the mod. The panel initially appears near the top-right corner of the primary monitor.
4. In **Settings → Calendars**, enter a name, subscription URL and color. Add one row per calendar and save.

To update an existing local calendar, open that mod's code editor, replace the complete source with `desktop-calendar.wh.cpp`, save and compile. Editing the same mod preserves its identity and saved settings. **Theme** is the first entry in Settings.

Disable the mod in Windhawk to remove the widget. The tool launcher follows the [official Windhawk tool-mod pattern](https://github.com/ramensoftware/windhawk/wiki/Mods-as-tools:-Running-mods-in-a-dedicated-process), including the single-instance mutex. No specific architecture is required; local checks cover both x86 and x64.

## Calendar subscriptions

| Source | URL to enter |
| --- | --- |
| Google Calendar | The **Secret address in iCal format** from **Settings → Integrate calendar**. [Google help](https://support.google.com/calendar/answer/37648) |
| iCloud | The **Public Calendar** link in the calendar's sharing options. Anyone with this link can read the events. [Apple help](https://support.apple.com/en-gb/guide/icloud/mm6b1a9479/icloud) |
| Other subscriptions | An HTTPS or webcal URL that returns iCalendar data. webcal is requested over HTTPS. |

URLs are stored in Windhawk's local settings. Keep private calendar links secret, including when exporting or sharing settings.

## Use and appearance

- Use the tabs to choose **Compact**, **Month**, **Week**, **Day** or **Year**. **Initial view** selects the view opened when the mod loads. Narrow panels use shorter tab labels.
- The header keeps **weather on the left, today's date in the middle and local time on the right, all in the same row**. **Show clock in the header** controls the clock; **Clock size** (12–48 px at 96 DPI) changes it independently of the date and weather.
- **Date format** controls today's date, including its weekday and day number by default. Use Windows date tokens and quote literal text with single quotes; see the examples below. **Date size** (10–28 px) is independent. **Clock color** and **Date color** each accept `auto` or `#RRGGBB`: automatic clock color follows the theme accent, and automatic date color follows the theme text. Custom colors adapt their contrast without changing the saved values. The viewed month, week, day or year stays on a separate line, so navigation does not change today's date or weather.
- **Weather** occupies the upper-left corner. Configure latitude and longitude to show the current temperature, condition and icon. Hover for feels-like temperature, today's high/low, humidity, wind and reading age; click to refresh (when unlocked). Location name, Celsius/km/h or Fahrenheit/mph, update interval (5–60 minutes), font, size (10–28 px) and color are editable. `auto` follows the calendar theme; `#RRGGBB` selects a custom weather color whose display contrast adapts to each theme. Custom fonts and sizes may shrink to fit; long labels use an ellipsis. With no coordinates, the header shows a setup hint; disable **Show today's weather** to hide it.
- The header reserves separate columns for weather, date and time; the viewed period stays below them. Text shrinks or uses an ellipsis to stay within its column. In narrow panels, weather shows the icon and temperature; its full condition remains in the hover card and also appears in the header when it fits. A short date format such as `dd/MM/yyyy` leaves more room. The panel grows vertically when necessary to preserve space for calendar cells and the agenda, within the monitor's work area. Each theme retains its typography, controls and saved colors; changing these sizes never enlarges the calendar's event text.
- **First day of the week** follows Windows regional settings by default, or accepts any weekday explicitly. This applies to compact/month/week/year grids and weekend shading. Subscription recurrence `WKST` remains independent. Period headings use Windows regional date formats, including native month/year and day/month order.
- Enable **Lock** to prevent dragging, clicks and wheel navigation. The unlock control stays available and the state is remembered across restarts. Clock and automatic refresh continue while locked.
- **Compact** shows colored event dots and the selected day's agenda. **Month** shows colored event labels. Both display `+N` when more events exist than fit in a cell.
- **Week** shows seven days starting on the configured first weekday, with the selected date's agenda below. **Day** shows events in time order. **Year** shows twelve months; select a date to open its month.
- Use the upper arrows to move by the current view's period and **Today** to return to the current date. Scroll the agenda or use its arrows to see more events. Drag the header to move the panel. Its position is saved after dragging and when the mod stops; restart restores it on the nearest available monitor and keeps it within the work area.
- Select **↻** to refresh. The icon rotates during manual and automatic refreshes. Failed downloads keep the last valid result for that subscription in memory while the mod remains active. Download failures and import issues are logged in Windhawk.
- **Settings → Theme** offers twelve saved choices: **Original**, **Original light**, **Google Calendar light/dark**, **Apple Calendar light/dark**, **Acrylic (simulated glass)**, **Floating Dock**, **Classic XP**, **Rosé Pine** and **Outlook light/dark**. Original is the default and retains its existing layout and custom colors; Original light keeps that layout on a light background. All five views remain available in every theme.
- **Google layouts** place Today and the arrows at the left of the period title, with a separate pill-tab strip and utilities below. Calendar and mini-month surfaces are rounded cards; month/week dates align to the right, and the agenda has a time rail and tinted event cards.
- **Apple layouts** use a segmented view selector above the large period title, with date navigation on the title's right. Circular selected dates, larger numbers, shaded weekends and a grouped agenda with time badges follow a distinct composition. Light/dark variants share the family layout.
- **Acrylic** separates a centered title, floating navigation, a view capsule and layered calendar/agenda surfaces with fine highlights. It is a GDI simulation of tinted glass: it does **not** enable native Acrylic blur. Saved background/whole-widget opacity still works.
- **Floating Dock** separates utilities, centered navigation and a floating view dock; dates become individual tiles and agenda items become inset cards.
- **Classic XP** uses Tahoma, a blue title bar, framed navigation buttons, raised tabs, boxed dates and a compact ruled agenda.
- **Rosé Pine** uses Consolas (no extra font download), an asymmetric period title, an accent rail, underlined tabs and a ruled two-column agenda. Its composition adapts the Windhawk reference rather than copying taskbar controls.
- **Outlook light/dark** place the view ribbon above Today/arrows and the period title. Grid lines, shaded weekends, a selected-day wash and meeting rows with a separate time column establish an office-calendar style. These are visual adaptations, not account integrations or exact replicas.
- The weather/date/clock row remains at the top in all families, with independent saved sizes, formats and colors. Effective panel height can grow to keep the redesigned calendar and agenda usable; the requested size remains saved. Year views reserve extra height within the monitor work area and use four month columns on wide panels; restricted heights reduce mini-calendar typography to keep every date within its cell. Switching themes does not overwrite subscriptions or customization.
- Switching themes leaves your custom colors, calendar colors, subscriptions, dimensions, clock and opacity settings saved. Background and text settings apply to Original; the accent also applies to Original light. Holiday and event colors remain configurable, with display contrast adjusted in the new themes. Return to Original to restore your custom appearance. Google and Apple styles are visual inspirations, not exact replicas or additional account connections.
- Configure opacity (0–100%), width (300–1200 px at 96 DPI), height (390–1100 px at 96 DPI), background, text, selection and calendar colors. The panel is limited to the monitor's work area. Colors use `#RRGGBB`.
- **Apply transparency → Background only** keeps text and indicators opaque; **Entire widget** fades the whole panel. Entire widget uses a minimum display opacity of 10%, even when the saved setting is 0%; background-only retains the full 0–100% range.

## Date format examples

| Format | Example (Spanish regional settings, 1 December 2026) |
| --- | --- |
| `dddd, d MMMM yyyy` (default) | martes, 1 diciembre 2026 |
| `dddd, d 'de' MMMM 'de' yyyy` | martes, 1 de diciembre de 2026 |
| `dd/MM/yyyy` | 01/12/2026 |
| `dddd d` | martes 1 |
| `MMMM yyyy` | diciembre 2026 |
| `'Today: 'dd/MM` | Today: 01/12 |

`d`/`dd` show the day number; `ddd`/`dddd` the abbreviated/full weekday; `M`/`MM` the month number; `MMM`/`MMMM` its abbreviated/full name; `yy`/`yyyy` the year. Names follow Windows regional settings. An empty or oversized format restores the default. Windows format details: [GetDateFormatEx](https://learn.microsoft.com/en-us/windows/win32/api/datetimeapi/nf-datetimeapi-getdateformatex).

## Weather setup and data

Under **Settings → Weather**, enter decimal coordinates with a dot. Both must be valid: latitude −90…90, longitude −180…180. Coordinates are rounded to three decimal places before sending them. The optional place name remains local. The weather always describes the current day at the configured location, including when you browse a different month. Daily high/low use that location's time zone.

Data comes from [Open-Meteo](https://open-meteo.com/en/docs), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), without an API key or another installed mod. The feature is inspired by [Taskbar Weather by DavidHiFi](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/taskbar-weather.wh.cpp), integrated into this calendar's renderer and themes.

If a weather request fails, the last successful reading for those coordinates and units remains in memory. An asterisk marks a failed refresh or a reading older than 30 minutes or twice the update interval, whichever is longer; the hover card explains it. Changing coordinates or units hides the old reading immediately. Readings are not persisted across restarts. Clearing either coordinate or disabling weather stops subsequent weather requests.

## Holidays

In **Settings → Holidays**, enter the five-digit Spanish INE municipality code, such as `28079` for Madrid. This is a municipality identifier, not a postal code. The widget requests the previous, current and next year and highlights the published holidays. Select a holiday to see its name at the start of the agenda.

An **Alternative holiday URL** replaces the municipality source and can be used for other locations. Leave both fields empty to disable holiday subscriptions. **Highlight Sundays** works without a subscription and uses the holiday color.

Municipal calendars come from [festivos.io](https://festivos.io/api), with data licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Local holiday coverage depends on the municipality and the published year; see [coverage](https://festivos.io/cobertura).

## Network access

Network access is **off by default**: calendar URLs, the alternative holiday URL, the municipality code and weather coordinates are empty. Calendar downloads send HTTPS GET requests to each configured calendar URL and, if present, the alternative holiday URL. Otherwise, a valid municipality code enables **three requests per refresh** to `https://festivos.io/v1/<year>/municipio/<INE-code>.ics`, for the previous, current and next year. The code and year reveal the approximate location. Calendar URLs include any private access token. Calendar requests occur on load, settings changes, manual refresh and every **15 minutes** by default (minimum **5**). Each calendar response is limited to **8 MiB**.

Enabled weather with two valid coordinates sends HTTPS GET requests to `https://api.open-meteo.com/v1/forecast`. Its query includes rounded latitude/longitude, selected units and the requested current/daily variables. Open-Meteo also receives the connection's IP address; place name and calendar information are never sent to it. Weather requests occur on load, settings changes, at their own interval (default **10 minutes**, range **5–60**), after one minute on failure, on weather/refresh clicks, resume, time changes and local date changes. Weather responses are limited to **64 KiB** of JSON. Downloads run outside the UI thread, retain the previous valid result on failure and reject results for changed coordinates or units.

Both services use WinHTTP with automatic proxy detection, no cookies or authentication, and user agent `desktop-calendar/1.1`. Downloaded text is only parsed, never executed. **To stop all subsequent requests, clear subscription URLs and the municipality code, and clear either weather coordinate or disable weather.**

## Import support and limits

Supports up to 16 read-only calendar subscriptions plus holidays. Events may be all-day, timed or span multiple days. UTC and a limited set of common time zones, including Europe/Madrid, are supported. Simple daily, weekly, monthly and yearly recurrence rules expand from about one year before today to two years after today. Each TZID is resolved once per import, and imports and recurrence expansion check for shutdown requests.

Exceptions identified by `UID` and `RECURRENCE-ID` replace or cancel their original occurrence, even when they appear before the series. The newest revision is selected using `SEQUENCE` and `DTSTAMP`. `RANGE=THISANDFUTURE` is supported when dates use the same time-zone and time representation; wall-time shifts happen before conversion to preserve daylight-saving behavior.

Date-based rules support `DAILY`, `WEEKLY`, `MONTHLY` and `YEARLY`, with `INTERVAL`, `COUNT`, `UNTIL`, `BYDAY`, `BYMONTHDAY`, `BYMONTH`, `BYSETPOS` and `WKST`. Ordinal weekdays, negative month days and set positions are supported. Invalid dates and nonexistent source-zone wall times do not consume `COUNT`. `BYMONTHDAY` with `WEEKLY` and ordinal `BYDAY` outside monthly/yearly rules are rejected. Unsupported parts such as `BYHOUR`, `BYMINUTE`, `BYSECOND`, `BYYEARDAY`, `BYWEEKNO`, `DURATION` values, custom time zones, malformed exceptions and range changes using incompatible date representations can still result in incomplete events. Expansion has a one-million-candidate-day work limit in addition to the existing event limit. Import issues appear in Windhawk's log rather than in the widget.

## Local checks

Run `tests/render-gallery.ps1` to regenerate the complete visual inventory: the five main views, all 60 theme/view combinations, five twelve-theme comparison galleries, the weather hover card and a custom-color header. It uses only fixed demonstration/public fixture data and never modifies the installed mod or opens subscriptions. No image generation service is used; the composition arranges screenshots from the actual GDI renderer.

With Windhawk installed, run `tests/run.ps1` in PowerShell. The suite compiles and runs on x86 and x64, with English and Spanish controls, using synthetic calendars and a public holiday fixture. It covers recurrence exceptions and cancellations, DST transitions, time-zone caching, cancellation during parsing and expansion, locale names, import limits, navigation, header sizing, labels, event counts, locking, refresh animation and the twelve themes (legacy fallback, live changes, contrast and preservation of custom settings). Use `-Architecture x86` or `-Architecture x64` to select one target. Tests do not modify the installed mod or download calendar feeds.

Header tests also cover custom date formats, independent font sizes and scaling from 96 to 192 DPI. Weather tests cover coordinate validation, disabled network access, units, JSON scope and malformed/null data, stale readings, retention after failure and rejection of results for old settings. Default tests use synthetic weather data and make no weather requests.

Family-layout tests check non-overlapping controls at widths 300–1200, large header fonts, and real window-procedure hit-testing at 144/192 DPI. They exercise all five views, navigation, date targets, agenda paging and locking in all twelve themes, including a constrained-height scenario. The gallery preserves each theme's effective aspect ratio rather than stretching every panel to the same height.

Run `tests/render-previews.ps1` to regenerate the five documentation images using the current GDI renderer, demonstration events and the checked-in holiday fixture. This does not load personal settings or access the network. The PNG files are written to `docs/images`; an existing alternative directory can be selected with `-OutputDirectory`.

Add `-AllThemes` to render all 60 theme/view combinations into one subdirectory per theme. `-Width`, `-Height` and `-Dpi` select the preview dimensions and scaling (defaults: 390 × 520 at 144 DPI). `-Opacity` and `-OpacityMode background|total` exercise transparency (default: 100%, background only), including alpha-channel checks. The preview clock and date are fixed for repeatable comparisons. Use a separate output directory to keep the original documentation screenshots.

`-ClockSize`, `-DateSize` and `-WeatherSize` exercise the independent sizes; `-ClockColor` and `-DateColor` accept `auto` or `#RRGGBB`. `-WeatherCard` renders the details card. The demo weather is synthetic, including its place label, and never fetched. Preview height may grow to preserve calendar space, as in the actual panel.

`-MaximumHeight 540` limits a preview to 540 logical pixels to simulate a restricted monitor work area. For example, combine it with `-AllThemes -Width 300 -Height 390 -Dpi 192 -ClockSize 48 -DateSize 28 -WeatherSize 28` and a separate output directory to inspect large fonts in narrow panels.

## License

The mod code is distributed under the [MIT license](LICENSE).

---

# Español: Calendario de escritorio para Windhawk

Widget para Windows 11 con cinco vistas y actualización automática de suscripciones iCalendar. Se ejecuta en un proceso independiente de Windhawk. Los controles están disponibles en español e inglés; los meses y días siguen la configuración regional de Windows.

## Capturas de pantalla

Estas previsualizaciones usan el renderizador GDI del fuente actual al 150 %, con fecha/hora fija de demostración (9 de noviembre de 2026, 10:24), eventos y tiempo sintéticos y la muestra pública de festivos de Madrid de 2026. No muestran meteorología real verificada ni suscripciones privadas.

### Vista compacta

Mes con indicadores de eventos y la agenda del día seleccionado.

[![Vista compacta del calendario con indicadores de eventos y agenda diaria](docs/images/vista-compacta.png)](docs/images/themes/original/vista-compacta.png)

### Vista mensual

Eventos en etiquetas de color y contadores para las fechas con más citas.

[![Vista mensual con eventos en etiquetas de color](docs/images/vista-mes.png)](docs/images/themes/original/vista-mes.png)

### Vista semanal

Siete columnas con los eventos de la semana y la agenda de la fecha seleccionada.

[![Vista semanal de lunes a domingo con eventos y agenda](docs/images/vista-semana.png)](docs/images/themes/original/vista-semana.png)

### Vista diaria

Agenda del día con el nombre del festivo cuando corresponde.

[![Vista diaria con un festivo en la agenda](docs/images/vista-dia.png)](docs/images/themes/original/vista-dia.png)

### Vista anual

Los doce meses en un solo panel, con festivos y fechas señaladas.

[![Vista anual con los doce meses y los festivos resaltados](docs/images/vista-ano.png)](docs/images/themes/original/vista-ano.png)

Las capturas se muestran a 260 px de ancho (640 px las galerías); pulsa una para abrirla completa. Tema aparece primero en Ajustes.

### Los doce temas

[![Vista compacta en los doce temas](docs/images/galeria-temas.png)](docs/images/full-size/galeria-temas.png)

[Ver las 60 combinaciones de tema y vista](docs/images/themes). Comparativas: [mes](docs/images/galeria-mes.png), [semana](docs/images/galeria-semana.png), [día](docs/images/galeria-dia.png), [año](docs/images/galeria-ano.png).

### Detalles del tiempo

Tarjeta al pasar el ratón, con lecturas meteorológicas sintéticas de demostración.

[![Tarjeta del tiempo con datos de demostración](docs/images/detalle-tiempo.png)](docs/images/full-size/detalle-tiempo.png)

### Cabecera personalizada

Ejemplo de tamaños y colores independientes para la hora y la fecha, sin cambiar la distribución en una fila.

[![Cabecera con hora verde y fecha naranja personalizadas](docs/images/cabecera-personalizada.png)](docs/images/full-size/cabecera-personalizada.png)

## Instalar

1. Abre Windhawk y selecciona **Crear un mod nuevo**.
2. Sustituye todo el contenido del ejemplo por el de `desktop-calendar.wh.cpp`.
3. Pulsa **Compilar mod** o **Ctrl+B** y comprueba que el mod esté habilitado. El panel parte de la esquina superior derecha del monitor principal.
4. En **Configuración → Calendarios**, rellena una fila con nombre, enlace y color. Añade una fila por calendario y guarda.

Para actualizar un calendario local existente, abre el editor de código de ese mod, sustituye el fuente completo por `desktop-calendar.wh.cpp`, guarda y compila. Al editar el mismo mod conservas su identidad y sus ajustes guardados. **Tema** aparece primero en Ajustes.

Si quieres quitar el widget, deshabilita el mod desde Windhawk.

## Calendarios

| Origen | Qué pegar en Windhawk |
| --- | --- |
| Google Calendar | La **Dirección secreta en formato iCal** que aparece en **Configuración → Integrar calendario**. [Ayuda de Google](https://support.google.com/calendar/answer/37648) |
| iCloud | El enlace de **Calendario público** en las opciones de compartir del calendario. Cualquiera con ese enlace puede leer los eventos. [Ayuda de Apple](https://support.apple.com/en-gb/guide/icloud/mm6b1a9479/icloud) |
| Otra suscripción | La URL HTTPS o webcal que devuelve el contenido iCalendar. |

Los enlaces se guardan en los ajustes locales de Windhawk. Conserva en privado los enlaces que den acceso a tus eventos y evita incluirlos al exportar o compartir la configuración.

## Uso y personalización

- Usa las pestañas para cambiar de vista. El ajuste **Vista inicial** indica cuál se abre al cargar el mod.
- La cabecera mantiene **el tiempo a la izquierda, la fecha actual en el centro y la hora local a la derecha, en la misma fila**. **Mostrar reloj en la cabecera** controla el reloj; **Tamaño de la hora** admite 12–48 px a 96 DPI, independientemente de los demás textos.
- **Formato de la fecha** permite decidir qué muestra la fecha actual: día de la semana, número, mes, año, orden y texto adicional. **Tamaño de la fecha** admite 10–28 px. **Color de la hora** y **Color de la fecha** admiten, por separado, `auto` o `#RRGGBB`: el automático de la hora sigue el acento del tema y el de la fecha sigue el texto del tema. El contraste de los colores personalizados se adapta sin modificar el valor guardado. El periodo consultado aparece en otra línea, por lo que navegar no cambia la fecha actual ni el tiempo de hoy.
- **Tiempo meteorológico** ocupa la esquina superior izquierda con icono, temperatura y estado. En sus ajustes puedes cambiar latitud, longitud, nombre del lugar, unidades, intervalo (5–60 minutos), fuente, tamaño (10–28 px) y color. `auto` sigue el tema; `#RRGGBB` permite elegir un color cuyo contraste se adapta sin modificar el valor guardado. Al pasar el ratón aparecen sensación térmica, máxima y mínima de hoy, humedad, viento y antigüedad de la consulta. Pulsa para actualizar cuando esté desbloqueado. Sin coordenadas aparece una indicación de configuración; desactiva **Mostrar el tiempo de hoy** para ocultarlo.
- La cabecera reserva columnas independientes para tiempo, fecha y hora; el periodo se mantiene debajo. Las fuentes se reducen si no caben y los textos muy largos usan puntos suspensivos. En paneles estrechos se muestran el icono y la temperatura; el estado completo permanece en la tarjeta al pasar el ratón y también aparece en la cabecera cuando cabe. Un formato corto, como `dd/MM/yyyy`, deja más espacio. Si hace falta, el panel aumenta de altura para conservar las casillas y la agenda, dentro del área útil del monitor. Los tamaños no modifican las letras de eventos ni los controles de los doce temas.
- Los botones de navegación y **Bloqueo** comparten la fila de las vistas. En paneles estrechos, **Compacta** y **Semana** aparecen abreviadas como **Cmp** y **Sem**.
- Activa el selector junto a **Bloqueo** (**Bloq.** en paneles estrechos) para impedir el arrastre y los cambios mediante clics o rueda. El selector permite desbloquearlo y su estado se conserva al reiniciar. El reloj y la actualización automática siguen funcionando.
- **Compacta** muestra el mes con casillas más altas, un punto de color por evento distribuido en varias filas y la agenda del día seleccionado. Si no caben todos los puntos, `+N` indica los eventos restantes. Los festivos se señalan con el color de la fecha.
- **Mes** muestra fechas y etiquetas de eventos con la distribución del tema elegido. El contador `+N` indica los eventos que no caben; con altura muy limitada puede sustituir las etiquetas. Pulsa el día para ver su agenda completa.
- **Primer día de la semana** permite seguir la configuración regional de Windows o elegir cualquier día. Las reglas `WKST` de las suscripciones se interpretan de forma independiente.
- **Semana** muestra siete columnas desde el primer día configurado. Pulsa una fecha para consultar su agenda debajo de las columnas.
- **Día** muestra la agenda con los eventos ordenados por hora.
- **Año** muestra los doce meses, con indicadores en las fechas con eventos. Pulsa una fecha para abrir su mes.
- Las flechas superiores avanzan o retroceden un periodo según la vista. **Hoy** vuelve a la fecha actual. Usa las flechas de la agenda cuando haya más eventos de los que caben. Arrastra el título para mover el panel. La posición se guarda tras arrastrar y al detener el mod; se restaura en el monitor disponible más próximo, dentro de su área útil.
- Pulsa **↻** para actualizar. El mismo icono gira durante la consulta, tanto manual como automática, y se detiene al terminar. No se muestran mensajes ni contadores de suscripciones en el pie. El intervalo automático predeterminado es de 15 minutos. Si falla una consulta, el widget conserva en memoria la última carga válida de esa suscripción mientras el mod sigue activo; el diagnóstico queda en el registro de Windhawk.
- **Configuración → Tema** ofrece doce opciones guardadas: **Original**, **Original claro**, **Google Calendar claro/oscuro**, **Apple Calendar claro/oscuro**, **Acrylic (cristal simulado)**, **Dock flotante**, **Clásico XP**, **Rosé Pine** y **Outlook claro/oscuro**. Original sigue siendo el predeterminado y conserva su distribución y colores personalizados; Original claro mantiene esa distribución con fondo claro. Todos conservan las cinco vistas.
- **Diseños Google:** Hoy y las flechas a la izquierda del título, con una fila independiente de pestañas en forma de píldora y utilidades debajo. Calendario y minimeses en tarjetas; fechas de mes/semana a la derecha y agenda con columna de horas y tarjetas tintadas.
- **Diseños Apple:** selector segmentado sobre el título grande, con la navegación de fechas a su derecha. Selección circular, números mayores, fines de semana sombreados y agenda agrupada con etiquetas de hora. Las variantes clara y oscura comparten la distribución.
- **Acrylic:** título centrado, navegación flotante, cápsula de vistas y superficies por capas con bordes luminosos. Simula cristal tintado mediante GDI; **no activa desenfoque Acrylic nativo**. Conserva los modos y valores de opacidad.
- **Dock flotante:** utilidades separadas, navegación centrada, selector flotante de vistas, fechas en teselas individuales y eventos en tarjetas interiores.
- **Clásico XP:** Tahoma, barra de título azul, botones enmarcados, pestañas con relieve, fechas encajadas y agenda compacta con separadores.
- **Rosé Pine:** Consolas, sin descargar fuentes, título asimétrico, guía de acento, pestañas subrayadas y agenda en dos columnas con líneas. Adapta la referencia de Windhawk al calendario.
- **Outlook claro/oscuro:** cinta de vistas encima de Hoy/flechas y el título, cuadrícula, fines de semana sombreados, fondo de selección diario y reuniones con una columna horaria propia. Son adaptaciones visuales, no réplicas exactas ni conexiones nuevas de cuentas.
- La fila tiempo/fecha/hora permanece arriba en todas las familias, con sus tamaños, formatos y colores guardados por separado. La altura efectiva puede aumentar para conservar el espacio del calendario y la agenda; el tamaño solicitado queda guardado. La vista anual reserva más altura dentro del área útil del monitor y usa cuatro columnas en paneles anchos; con altura limitada adapta la tipografía de los minicalendarios para mantener cada fecha dentro de su casilla. Cambiar de tema no sobrescribe suscripciones ni personalización.
- Cambiar de tema conserva tus colores personalizados, los colores y suscripciones de los calendarios, el tamaño, el reloj y la opacidad. Fondo y texto se aplican a Original; el acento también se aplica a Original claro. Los colores de festivos y eventos siguen siendo configurables y los temas nuevos adaptan su contraste al mostrarlos. Volver a Original recupera tu aspecto personalizado. Google y Apple son inspiraciones visuales, no réplicas exactas ni nuevas conexiones de cuentas.
- Ajusta la opacidad (0–100 %), el ancho (300–1200 px a 96 DPI), la altura (390–1100 px a 96 DPI), el fondo, el texto, el acento y el color de cada calendario. El panel se limita al área útil del monitor. Las vistas con agenda aprovechan la altura para mostrar más filas. Los colores usan `#RRGGBB`.
- En **Aplicar transparencia**, elige **Solo al fondo** para conservar la intensidad de fechas, textos e indicadores, o **A todo el widget** para atenuar el panel completo. El 100 % es opaco. A todo el widget aplica un mínimo visible del 10 %, incluso si guardas 0 %. Solo al fondo conserva el rango completo de 0–100 %.

## Formato de fecha editable

| Formato | Ejemplo con región española (1 de diciembre de 2026) |
| --- | --- |
| `dddd, d MMMM yyyy` (predeterminado) | martes, 1 diciembre 2026 |
| `dddd, d 'de' MMMM 'de' yyyy` | martes, 1 de diciembre de 2026 |
| `dd/MM/yyyy` | 01/12/2026 |
| `dddd d` | martes 1 |
| `MMMM yyyy` | diciembre 2026 |
| `'Hoy: 'dd/MM` | Hoy: 01/12 |

`d`/`dd`: número de día; `ddd`/`dddd`: día de la semana abreviado/completo; `M`/`MM`: mes numérico; `MMM`/`MMMM`: nombre abreviado/completo del mes; `yy`/`yyyy`: año. El texto literal se escribe entre comillas simples. Los nombres siguen la región de Windows. Un formato vacío o de más de 128 caracteres recupera el predeterminado. [Sintaxis de Windows](https://learn.microsoft.com/en-us/windows/win32/api/datetimeapi/nf-datetimeapi-getdateformatex).

## Configurar el tiempo

En **Configuración → Tiempo meteorológico**, introduce las coordenadas con punto decimal: latitud de −90 a 90 y longitud de −180 a 180. Las dos deben ser válidas. Se envían redondeadas a tres decimales. El nombre del lugar es opcional, solo sirve de etiqueta y permanece en el equipo. El tiempo siempre corresponde al día actual del lugar configurado, aunque consultes otro mes; la máxima y mínima usan la zona horaria de ese lugar.

Se utiliza [Open-Meteo](https://open-meteo.com/en/docs), con datos [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), sin clave API ni otro mod instalado. La función toma como referencia [Taskbar Weather, de DavidHiFi](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/taskbar-weather.wh.cpp), integrada en el dibujado y los temas del calendario.

Si una consulta falla, se conserva en memoria la última lectura válida para esas coordenadas y unidades. Un asterisco avisa de un fallo o de datos de más de 30 minutos, o del doble del intervalo si es mayor; la tarjeta lo explica. Cambiar coordenadas o unidades oculta inmediatamente la lectura anterior. No se conserva entre reinicios. Vaciar cualquiera de las coordenadas o desactivar el tiempo detiene las consultas posteriores.

## Festivos

En **Configuración → Festivos**, introduce los cinco dígitos del código INE de tu municipio. Por ejemplo, Madrid usa `28079`. El widget consulta el año anterior, el actual y el siguiente, y marca en rojo las fechas publicadas. Al pulsar una de ellas, el nombre del festivo aparece al principio de la agenda. El color se puede cambiar en la misma sección.

El código INE identifica el municipio y es distinto del código postal: todos los barrios de Madrid capital usan `28079` para estos calendarios. La suscripción municipal reúne los festivos nacionales, autonómicos y locales publicados. En el calendario de Madrid de 2026 figuran San Isidro, el 15 de mayo, y la Almudena, el 9 de noviembre. [Calendario oficial del Ayuntamiento](https://www.madrid.es/portales/munimadrid/es/Descriptivos2025/Calendario-oficial-laboral-y-de-dias-inhabiles-y-festivos-2026-para-Madrid/?vgnextchannel=bafedcef58fa3910VgnVCM2000001f4a900aRCRD&vgnextoid=b59770d1c3589910VgnVCM100000891ecb1aRCRD).

También puedes introducir un **Enlace alternativo de festivos** en formato iCalendar. Se usa en lugar del código municipal y permite suscribirse a fuentes de otras ubicaciones. Deja ambos campos vacíos para desactivar los festivos.

La opción **Resaltar los domingos** está activada por defecto y funciona aunque los campos de suscripción estén vacíos. Los domingos usan el mismo color que los festivos. Si coincide con un festivo publicado, su nombre se muestra en la agenda.

Los calendarios municipales provienen de [festivos.io](https://festivos.io/api), con datos [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La cobertura de fiestas locales depende del municipio y de lo publicado para cada año. [Consulta la cobertura](https://festivos.io/cobertura).

## Acceso a la red

El acceso a la red está **desactivado por defecto**: los enlaces de calendarios, el enlace alternativo de festivos, el código municipal y las coordenadas del tiempo están vacíos. Los calendarios usan peticiones HTTPS GET a los enlaces configurados, incluidos sus tokens privados. Un código INE válido sin enlace alternativo genera **tres peticiones por actualización** a `https://festivos.io/v1/<año>/municipio/<código-INE>.ics`: año anterior, actual y siguiente. El código y el año revelan la ubicación aproximada. Estas consultas se realizan al cargar, guardar ajustes, pulsar actualizar y cada **15 minutos** por defecto (mínimo **5**). Cada calendario admite hasta **8 MiB**.

Con el tiempo activado y ambas coordenadas válidas, se consulta `https://api.open-meteo.com/v1/forecast` mediante HTTPS GET. Se envían latitud y longitud redondeadas, unidades y variables meteorológicas solicitadas; el servicio también recibe la IP de la conexión. El nombre del lugar y los calendarios no se envían a Open-Meteo. Se consulta al cargar, guardar ajustes, cada **10 minutos** por defecto (rango **5–60**), al minuto si falla, al pulsar el tiempo o actualizar, al reanudar el equipo y al cambiar la hora o el día local. Cada respuesta admite hasta **64 KiB** de JSON. Las descargas se realizan fuera del hilo de la interfaz y se descartan resultados de coordenadas o unidades anteriores.

Ambas funciones usan WinHTTP con detección automática de proxy, sin cookies ni autenticación, y el agente `desktop-calendar/1.1`. El contenido se analiza y nunca se ejecuta. **Para detener todas las consultas posteriores, vacía los enlaces y el código municipal, y desactiva el tiempo o vacía cualquiera de sus coordenadas.**

## Alcance de esta versión

Admite hasta 16 suscripciones de solo lectura, además de los festivos. El importador admite eventos de día completo o con hora, eventos de varios días, UTC y un conjunto de zonas habituales que incluye Europa/Madrid. Expande reglas simples diarias, semanales, mensuales y anuales desde aproximadamente un año antes hasta dos años después del día actual.

Las excepciones `RECURRENCE-ID` se vinculan con su serie mediante `UID`: una modificación sustituye la ocurrencia original y una cancelación la elimina. Funciona aunque la excepción aparezca antes que la serie y conserva la versión más reciente según `SEQUENCE` y `DTSTAMP`. Admite cambios `RANGE=THISANDFUTURE` cuando las fechas usan la misma zona y representación horaria; el desplazamiento se aplica antes de convertir la hora para respetar los cambios de horario de verano.

Las reglas diarias, semanales, mensuales y anuales admiten `INTERVAL`, `COUNT`, `UNTIL`, `BYDAY`, `BYMONTHDAY`, `BYMONTH`, `BYSETPOS` y `WKST`, incluidos días ordinales y valores negativos de día de mes y posición. Las fechas inválidas y las horas inexistentes de la zona de origen no consumen `COUNT`. Se rechazan `BYMONTHDAY` en reglas semanales y ordinales `BYDAY` fuera de reglas mensuales/anuales. Siguen sin admitirse partes como `BYHOUR`, `BYMINUTE`, `BYSECOND`, `BYYEARDAY`, `BYWEEKNO`, valores `DURATION`, zonas personalizadas y excepciones malformadas o cambios de rango con distintas representaciones horarias, que pueden dejar eventos incompletos. Se limita el trabajo a un millón de días candidatos por regla, además del límite existente de eventos. Las incidencias de importación y los errores de descarga se registran en Windhawk sin añadir mensajes al calendario.

## Comprobaciones locales

Ejecuta `tests/render-gallery.ps1` para regenerar el inventario visual completo: las cinco vistas principales, las 60 combinaciones de tema/vista, la galería de los doce temas, la tarjeta meteorológica y la cabecera con colores personalizados. Solo utiliza datos fijos de demostración y la muestra pública; no modifica el mod instalado ni abre suscripciones. No se usa un generador de imágenes: la composición reúne capturas del renderizador GDI real.

Con Windhawk instalado, ejecuta `tests/run.ps1` desde PowerShell. Las pruebas se compilan y ejecutan en x86 y x64, con controles en español e inglés. Usan calendarios sintéticos y una muestra pública de festivos para comprobar excepciones, cancelaciones, cambios de horario de verano, caché de zonas horarias, interrupción del análisis, nombres regionales, límites de importación, navegación, cabecera, contadores de eventos y los doce temas (compatibilidad con ajustes anteriores, cambios en caliente, contraste y conservación de la personalización). No modifican el mod instalado ni descargan calendarios.

La cabecera también se comprueba con formatos personalizados, tamaños independientes y escalas de 96 a 192 DPI. Las pruebas meteorológicas cubren validación de coordenadas, red desactivada, unidades, ámbitos JSON, datos malformados o nulos, antigüedad, conservación tras fallos y descarte de resultados de ajustes anteriores. Usan datos sintéticos sin consultar el tiempo.

Las pruebas de familias comprueban controles sin solapamientos en anchos de 300–1200, fuentes grandes y clics reales en el procedimiento de ventana a 144/192 DPI. Ejercitan las cinco vistas, navegación, selección de fechas, paginación de agenda y bloqueo en los doce temas, también con altura limitada. La galería mantiene la proporción efectiva de cada tema en vez de estirar todos los paneles a una altura común.

Ejecuta `tests/render-previews.ps1` para regenerar las cinco imágenes de la documentación con el renderizador GDI actual, eventos de ejemplo y la muestra de festivos incluida. No carga ajustes personales ni accede a la red. Los PNG se guardan en `docs/images`; puedes elegir otra carpeta existente con `-OutputDirectory`.

Añade `-AllThemes` para generar las 60 combinaciones de tema y vista, con una subcarpeta por tema. `-Width`, `-Height` y `-Dpi` permiten elegir tamaño y escala (por defecto, 390 × 520 a 144 DPI). `-Opacity` y `-OpacityMode background|total` comprueban la transparencia y el canal alfa (por defecto, 100 %, solo al fondo). El reloj y la fecha de las vistas previas son fijos para poder comparar resultados. Usa una carpeta de salida separada para conservar las capturas originales de la documentación.

`-ClockSize`, `-DateSize` y `-WeatherSize` prueban los tamaños independientes; `-ClockColor` y `-DateColor` admiten `auto` o `#RRGGBB`. `-WeatherCard` muestra la tarjeta de detalles. El tiempo y su ubicación son ejemplos sintéticos, sin consultas. La altura de la captura puede aumentar para conservar el espacio del calendario, igual que en el panel real.

`-MaximumHeight 540` limita la captura a 540 píxeles lógicos para simular el área útil de un monitor pequeño. Combínalo, por ejemplo, con `-AllThemes -Width 300 -Height 390 -Dpi 192 -ClockSize 48 -DateSize 28 -WeatherSize 28` y otra carpeta de salida para revisar fuentes grandes en paneles estrechos.

## Licencia

El código del mod se distribuye bajo la licencia [MIT](LICENSE).

## Referencias visuales / Visual references

Ampliación de temas del 2 de diciembre de 2026. Las referencias sirven como inspiración de composición y estilo; no se incluyen recursos gráficos de terceros ni se necesitan otros mods.

Use `tests/render-previews.ps1 -Theme acrylic -OutputDirectory <existing-folder>` for one theme; `-AllThemes` renders all twelve. After changing individual screenshots, `tests/render-gallery.ps1 -ComposeOnly` rebuilds the five comparison sheets without rendering the app again. See the [local validation record](docs/validacion-temas.md).

Usa `tests/render-previews.ps1 -Theme acrylic -OutputDirectory <carpeta-existente>` para un tema; `-AllThemes` genera los doce. Tras regenerar capturas individuales, `tests/render-gallery.ps1 -ComposeOnly` recompone las cinco galerías. Véase el [registro de validación local](docs/validacion-temas.md).

- [Google Calendar: navegación y vistas](https://support.google.com/calendar/answer/6110849?co=GENIE.Platform%3DDesktop) y [presentación oficial](https://workspace.google.com/products/calendar/).
- [Apple Calendar para Mac, con capturas oficiales](https://support.apple.com/guide/calendar/welcome/mac).
- [Outlook: nueva organización del calendario](https://support.microsoft.com/en-us/outlook/outlook-calendar-has-a-new-look) y [cinta de vistas con captura oficial](https://support.microsoft.com/en-us/outlook/calendar/change-how-you-view-your-outlook-calendar).
- [Guía oficial de Windows 11 Taskbar Styler: Acrylic](https://github.com/ramensoftware/windows-11-taskbar-styling-guide#acrylic-effect-as-color), [DockLike](https://github.com/ramensoftware/windows-11-taskbar-styling-guide/blob/main/Themes/DockLike/README.md), [WinXP](https://github.com/ramensoftware/windows-11-taskbar-styling-guide/blob/main/Themes/WinXP/README.md) y [RosePine](https://github.com/ramensoftware/windows-11-taskbar-styling-guide/blob/main/Themes/RosePine/README.md).

Se mantienen las claves de los seis temas anteriores; las seis nuevas se añaden al final: acrylic, dock, classic-xp, rose-pine, outlook-light, outlook-dark. Todos los controles usan los mismos rectángulos para dibujo y clics. El repositorio incluye el fuente completo, las miniaturas y las capturas completas. Las imágenes se generan con el código GDI real y datos de demostración; no acreditan una descarga meteorológica real.

## Versión 1.1 — recurrencias y preferencias

Esta entrega se publica solo en el repositorio propio. La propuesta y las solicitudes de revisión de Windhawk se mantienen intactas. Incluye ampliación de recurrencias, posición persistente con recuperación dentro de la pantalla, mínimo visible de opacidad total, títulos regionales e inicio de semana configurable. Se eliminaron campos sin uso y comprobaciones redundantes, y se simplificó la lectura de ajustes sin cambiar las suscripciones. La descripción del catálogo menciona meteorología y doce temas.

Las pruebas nuevas están en `tests/calendar-improvements.h`, incluidas desde `tests/calendar-import.cpp`. Las capturas siguen usando datos de demostración. `tests/render-previews.ps1 -WeekStart sunday` permite revisar la cuadrícula comenzando en domingo; el valor de demostración predeterminado es lunes para capturas reproducibles.

Resultados, reproducción y límites: [validación de la versión 1.1](docs/validacion-1.1.md).

Referencias de implementación: [reglas de recurrencia de RFC 5545](https://www.rfc-editor.org/rfc/rfc5545#section-3.3.10), [formato regional de fechas de Windows](https://learn.microsoft.com/en-us/windows/win32/api/datetimeapi/nf-datetimeapi-getdateformatex) y [primer día regional de la semana](https://learn.microsoft.com/en-us/windows/win32/intl/locale-ifirstdayofweek).
