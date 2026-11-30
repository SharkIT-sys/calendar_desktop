# Desktop Calendar for Windhawk

A Windows 11 desktop calendar with five views and automatic refresh of read-only iCalendar subscriptions. It runs in a dedicated Windhawk tool process, independent of File Explorer. English is the fallback UI language, with Spanish controls on Spanish Windows installations. Month and weekday names follow the user's regional settings.

## Screenshots

These screenshots show the current version's Spanish interface, rendered at 150% scale with demonstration events and the public Madrid 2026 holiday fixture.

| Compact | Month | Week |
| --- | --- | --- |
| ![Compact view](docs/images/vista-compacta.png) | ![Month view](docs/images/vista-mes.png) | ![Week view](docs/images/vista-semana.png) |

| Day | Year |
| --- | --- |
| ![Day view](docs/images/vista-dia.png) | ![Year view](docs/images/vista-ano.png) |

## Installation

1. Open Windhawk and choose **Create a new mod**.
2. Replace the sample code with the contents of `desktop-calendar.wh.cpp`.
3. Select **Compile Mod** or press **Ctrl+B**, then enable the mod. The panel initially appears near the top-right corner of the primary monitor.
4. In **Settings → Calendars**, enter a name, subscription URL and color. Add one row per calendar and save.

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
- **Show clock in the header** is enabled by default. It shows local time and the full month and year being viewed, centered in the selection color. The font adapts to the available width. Disable it to show the view title instead.
- Enable **Lock** to prevent dragging, clicks and wheel navigation. The unlock control stays available and the state is remembered across restarts. Clock and automatic refresh continue while locked.
- **Compact** shows colored event dots and the selected day's agenda. **Month** shows colored event labels. Both display `+N` when more events exist than fit in a cell.
- **Week** shows Monday through Sunday with the selected date's agenda below. **Day** shows events in time order. **Year** shows twelve months; select a date to open its month.
- Use the upper arrows to move by the current view's period and **Today** to return to the current date. Scroll the agenda or use its arrows to see more events. Drag the header to move the panel during the session.
- Select **↻** to refresh. The icon rotates during manual and automatic refreshes. Failed downloads keep the last valid result for that subscription in memory while the mod remains active. Download failures and import issues are logged in Windhawk.
- Configure opacity (0–100%), width (300–1200 px at 96 DPI), height (390–1100 px at 96 DPI), background, text, selection and calendar colors. The panel is limited to the monitor's work area. Colors use `#RRGGBB`.
- **Apply transparency → Background only** keeps text and indicators opaque; **Entire widget** fades the whole panel. If 0% makes the panel invisible in the latter mode, change its opacity in Windhawk.

## Holidays

In **Settings → Holidays**, enter the five-digit Spanish INE municipality code, such as `28079` for Madrid. This is a municipality identifier, not a postal code. The widget requests the previous, current and next year and highlights the published holidays. Select a holiday to see its name at the start of the agenda.

An **Alternative holiday URL** replaces the municipality source and can be used for other locations. Leave both fields empty to disable holiday subscriptions. **Highlight Sundays** works without a subscription and uses the holiday color.

Municipal calendars come from [festivos.io](https://festivos.io/api), with data licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Local holiday coverage depends on the municipality and the published year; see [coverage](https://festivos.io/cobertura).

## Network access

Network access is **off by default**: every calendar URL, the alternative holiday URL and the municipality code are empty. When configured, the widget sends HTTPS GET requests to each user-entered calendar URL and, if present, the alternative holiday URL. Otherwise, a valid municipality code enables **three requests per refresh** to `https://festivos.io/v1/<year>/municipio/<INE-code>.ics`, for the previous, current and next year. The code and year are sent to festivos.io, revealing the approximate location. Calendar requests include their URL path and query, including any private access token. Requests occur on load, after settings changes, on manual refresh and every **15 minutes** by default (minimum **5 minutes**). WinHTTP uses automatic proxy detection, disables cookies and authentication, and sends the user agent `desktop-calendar/1.0`. Each response is limited to **8 MiB** of iCalendar text, parsed for display and never executed. **Clear all subscription URLs and the municipality code to stop further network access.**

## Import support and limits

Supports up to 16 read-only calendar subscriptions plus holidays. Events may be all-day, timed or span multiple days. UTC and a limited set of common time zones, including Europe/Madrid, are supported. Simple daily, weekly, monthly and yearly recurrence rules expand from about one year before today to two years after today. Each TZID is resolved once per import, and imports and recurrence expansion check for shutdown requests.

Exceptions identified by `UID` and `RECURRENCE-ID` replace or cancel their original occurrence, even when they appear before the series. The newest revision is selected using `SEQUENCE` and `DTSTAMP`. `RANGE=THISANDFUTURE` is supported when dates use the same time-zone and time representation; wall-time shifts happen before conversion to preserve daylight-saving behavior.

Rules with filters such as `BYDAY`, `DURATION` values, custom time zones, malformed exceptions and range changes using incompatible date representations can result in incomplete events. Import issues appear in Windhawk's log rather than in the widget.

## Local checks

With Windhawk installed, run `tests/run.ps1` in PowerShell. The suite compiles and runs on x86 and x64, with English and Spanish controls, using synthetic calendars and a public holiday fixture. It covers recurrence exceptions and cancellations, DST transitions, time-zone caching, cancellation during parsing and expansion, locale names, import limits, navigation, header sizing, labels, event counts, locking and refresh animation. Use `-Architecture x86` or `-Architecture x64` to select one target. Tests do not modify the installed mod or download calendar feeds.

Run `tests/render-previews.ps1` to regenerate the five documentation images using the current GDI renderer, demonstration events and the checked-in holiday fixture. This does not load personal settings or access the network. The PNG files are written to `docs/images`; an existing alternative directory can be selected with `-OutputDirectory`.

## License

The mod code is distributed under the [MIT license](LICENSE).

---

# Español: Calendario de escritorio para Windhawk

Widget para Windows 11 con cinco vistas y actualización automática de suscripciones iCalendar. Se ejecuta en un proceso independiente de Windhawk. Los controles están disponibles en español e inglés; los meses y días siguen la configuración regional de Windows.

## Capturas de pantalla

Las imágenes corresponden a la versión actual, renderizada al 150 % con eventos de ejemplo y la muestra pública de festivos de Madrid de 2026.

### Vista compacta

Mes con indicadores de eventos y la agenda del día seleccionado.

<img src="docs/images/vista-compacta.png" alt="Vista compacta del calendario con indicadores de eventos y agenda diaria" width="390">

### Vista mensual

Eventos en etiquetas de color y contadores para las fechas con más citas.

<img src="docs/images/vista-mes.png" alt="Vista mensual con eventos en etiquetas de color" width="390">

### Vista semanal

Siete columnas con los eventos de la semana y la agenda de la fecha seleccionada.

<img src="docs/images/vista-semana.png" alt="Vista semanal de lunes a domingo con eventos y agenda" width="390">

### Vista diaria

Agenda del día con el nombre del festivo cuando corresponde.

<img src="docs/images/vista-dia.png" alt="Vista diaria con un festivo en la agenda" width="390">

### Vista anual

Los doce meses en un solo panel, con festivos y fechas señaladas.

<img src="docs/images/vista-ano.png" alt="Vista anual con los doce meses y los festivos resaltados" width="390">

## Instalar

1. Abre Windhawk y selecciona **Crear un mod nuevo**.
2. Sustituye todo el contenido del ejemplo por el de `desktop-calendar.wh.cpp`.
3. Pulsa **Compilar mod** o **Ctrl+B** y comprueba que el mod esté habilitado. El panel parte de la esquina superior derecha del monitor principal.
4. En **Configuración → Calendarios**, rellena una fila con nombre, enlace y color. Añade una fila por calendario y guarda.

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
- **Mostrar reloj en la cabecera** está activado por defecto. Muestra la hora local y el mes completo y año que estás consultando, por ejemplo `22:00 Octubre 2026`, centrados sobre el calendario y con una letra mayor. El reloj y el periodo usan el color de selección; el tamaño del texto se ajusta al ancho disponible. Desactívalo para recuperar el título de la vista.
- Los botones de navegación y **Bloqueo** comparten la fila de las vistas. En paneles estrechos, **Compacta** y **Semana** aparecen abreviadas como **Cmp** y **Sem**.
- Activa el selector junto a **Bloqueo** (**Bloq.** en paneles estrechos) para impedir el arrastre y los cambios mediante clics o rueda. El selector permite desbloquearlo y su estado se conserva al reiniciar. El reloj y la actualización automática siguen funcionando.
- **Compacta** muestra el mes con casillas más altas, un punto de color por evento distribuido en varias filas y la agenda del día seleccionado. Si no caben todos los puntos, `+N` indica los eventos restantes. Los festivos se señalan con el color de la fecha.
- **Mes** centra las fechas, separa las semanas con líneas horizontales y muestra los eventos en etiquetas redondeadas. El contador `+N` indica los eventos que no caben. Pulsa el día para ver su agenda completa.
- **Semana** muestra siete columnas, de lunes a domingo. Pulsa una fecha para consultar su agenda debajo de las columnas.
- **Día** muestra la agenda con los eventos ordenados por hora.
- **Año** muestra los doce meses, con indicadores en las fechas con eventos. Pulsa una fecha para abrir su mes.
- Las flechas superiores avanzan o retroceden un periodo según la vista. **Hoy** vuelve a la fecha actual. Usa las flechas de la agenda cuando haya más eventos de los que caben. Arrastra el título para mover el panel durante la sesión.
- Pulsa **↻** para actualizar. El mismo icono gira durante la consulta, tanto manual como automática, y se detiene al terminar. No se muestran mensajes ni contadores de suscripciones en el pie. El intervalo automático predeterminado es de 15 minutos. Si falla una consulta, el widget conserva en memoria la última carga válida de esa suscripción mientras el mod sigue activo; el diagnóstico queda en el registro de Windhawk.
- Ajusta la opacidad (0–100 %), el ancho (300–1200 px a 96 DPI), la altura (390–1100 px a 96 DPI), el fondo, el texto, el acento y el color de cada calendario. El panel se limita al área útil del monitor. Las vistas con agenda aprovechan la altura para mostrar más filas. Los colores usan `#RRGGBB`.
- En **Aplicar transparencia**, elige **Solo al fondo** para conservar la intensidad de fechas, textos e indicadores, o **A todo el widget** para atenuar el panel completo. El 100 % es opaco. Si el panel queda invisible con el 0 % en modo total, cambia la opacidad en Windhawk.

## Festivos

En **Configuración → Festivos**, introduce los cinco dígitos del código INE de tu municipio. Por ejemplo, Madrid usa `28079`. El widget consulta el año anterior, el actual y el siguiente, y marca en rojo las fechas publicadas. Al pulsar una de ellas, el nombre del festivo aparece al principio de la agenda. El color se puede cambiar en la misma sección.

El código INE identifica el municipio y es distinto del código postal: todos los barrios de Madrid capital usan `28079` para estos calendarios. La suscripción municipal reúne los festivos nacionales, autonómicos y locales publicados. En el calendario de Madrid de 2026 figuran San Isidro, el 15 de mayo, y la Almudena, el 9 de noviembre. [Calendario oficial del Ayuntamiento](https://www.madrid.es/portales/munimadrid/es/Descriptivos2025/Calendario-oficial-laboral-y-de-dias-inhabiles-y-festivos-2026-para-Madrid/?vgnextchannel=bafedcef58fa3910VgnVCM2000001f4a900aRCRD&vgnextoid=b59770d1c3589910VgnVCM100000891ecb1aRCRD).

También puedes introducir un **Enlace alternativo de festivos** en formato iCalendar. Se usa en lugar del código municipal y permite suscribirse a fuentes de otras ubicaciones. Deja ambos campos vacíos para desactivar los festivos.

La opción **Resaltar los domingos** está activada por defecto y funciona aunque los campos de suscripción estén vacíos. Los domingos usan el mismo color que los festivos. Si coincide con un festivo publicado, su nombre se muestra en la agenda.

Los calendarios municipales provienen de [festivos.io](https://festivos.io/api), con datos [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La cobertura de fiestas locales depende del municipio y de lo publicado para cada año. [Consulta la cobertura](https://festivos.io/cobertura).

## Acceso a la red

El acceso a la red está **desactivado por defecto**: los enlaces de calendarios, el enlace alternativo de festivos y el código municipal están vacíos. Al configurarlos, se envían peticiones HTTPS GET a los enlaces introducidos, incluidos los tokens privados de su ruta o consulta. Un código municipal válido sin enlace alternativo genera **tres peticiones por actualización** a `https://festivos.io/v1/<año>/municipio/<código-INE>.ics`: año anterior, actual y siguiente. Se envían el código y el año a festivos.io, lo que revela la ubicación aproximada. Se consulta al cargar, guardar ajustes, pulsar actualizar y cada **15 minutos** por defecto (mínimo **5 minutos**). WinHTTP usa detección automática de proxy, sin cookies ni autenticación, y el agente `desktop-calendar/1.0`. Cada respuesta admite hasta **8 MiB** de texto iCalendar, que solo se analiza para mostrarlo y nunca se ejecuta. **Vacía todos los enlaces y el código municipal para detener el acceso posterior a la red.**

## Alcance de esta versión

Admite hasta 16 suscripciones de solo lectura, además de los festivos. El importador admite eventos de día completo o con hora, eventos de varios días, UTC y un conjunto de zonas habituales que incluye Europa/Madrid. Expande reglas simples diarias, semanales, mensuales y anuales desde aproximadamente un año antes hasta dos años después del día actual.

Las excepciones `RECURRENCE-ID` se vinculan con su serie mediante `UID`: una modificación sustituye la ocurrencia original y una cancelación la elimina. Funciona aunque la excepción aparezca antes que la serie y conserva la versión más reciente según `SEQUENCE` y `DTSTAMP`. Admite cambios `RANGE=THISANDFUTURE` cuando las fechas usan la misma zona y representación horaria; el desplazamiento se aplica antes de convertir la hora para respetar los cambios de horario de verano.

Reglas con filtros como `BYDAY`, valores `DURATION`, zonas personalizadas y excepciones malformadas o cambios de rango con distintas representaciones horarias pueden dejar eventos incompletos. Las incidencias de importación y los errores de descarga se registran en Windhawk sin añadir mensajes al calendario.

## Comprobaciones locales

Con Windhawk instalado, ejecuta `tests/run.ps1` desde PowerShell. Las pruebas se compilan y ejecutan en x86 y x64, con controles en español e inglés. Usan calendarios sintéticos y una muestra pública de festivos para comprobar excepciones, cancelaciones, cambios de horario de verano, caché de zonas horarias, interrupción del análisis, nombres regionales, límites de importación, navegación, cabecera y contadores de eventos. No modifican el mod instalado ni descargan calendarios.

Ejecuta `tests/render-previews.ps1` para regenerar las cinco imágenes de la documentación con el renderizador GDI actual, eventos de ejemplo y la muestra de festivos incluida. No carga ajustes personales ni accede a la red. Los PNG se guardan en `docs/images`; puedes elegir otra carpeta existente con `-OutputDirectory`.

## Licencia

El código del mod se distribuye bajo la licencia [MIT](LICENSE).
