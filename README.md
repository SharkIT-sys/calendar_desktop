# Calendario de escritorio para Windhawk

Widget para Windows 11 x64 con cinco vistas y actualización automática de suscripciones iCalendar.

## Capturas de pantalla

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
2. Sustituye todo el contenido del ejemplo por el de `calendario-escritorio.wh.cpp`.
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

## Alcance de esta versión

Admite hasta 16 suscripciones de solo lectura, además de los festivos. El importador admite eventos de día completo o con hora, eventos de varios días, UTC y un conjunto de zonas habituales que incluye Europa/Madrid. Expande reglas simples diarias, semanales, mensuales y anuales desde aproximadamente un año antes hasta dos años después del día actual.

Las excepciones `RECURRENCE-ID` se vinculan con su serie mediante `UID`: una modificación sustituye la ocurrencia original y una cancelación la elimina. Funciona aunque la excepción aparezca antes que la serie y conserva la versión más reciente según `SEQUENCE` y `DTSTAMP`. Admite cambios `RANGE=THISANDFUTURE` cuando las fechas usan la misma zona y representación horaria; el desplazamiento se aplica antes de convertir la hora para respetar los cambios de horario de verano.

Reglas con filtros como `BYDAY`, valores `DURATION`, zonas personalizadas y excepciones malformadas o cambios de rango con distintas representaciones horarias pueden dejar eventos incompletos. Las incidencias de importación y los errores de descarga se registran en Windhawk sin añadir mensajes al calendario.

## Comprobaciones locales

Con Windhawk instalado, ejecuta `tests/run.ps1` desde PowerShell. Las pruebas usan calendarios sintéticos y comprueban excepciones, cancelaciones, cambios de horario de verano, límites de importación, navegación, cabecera y contadores de eventos. No modifican el mod instalado.

## Licencia

El código del mod se distribuye bajo la licencia [MIT](LICENSE).
