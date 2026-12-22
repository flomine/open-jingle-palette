<!-- Traducción de 06-time-announce-and-streams.md: mantener los archivos al día en el mismo commit. -->

# 6. Señal horaria y streams

[English](06-time-announce-and-streams.md) | [Français](06-time-announce-and-streams.fr.md) | Español | [Português (Brasil)](06-time-announce-and-streams.pt.md) · [Contenido](README.es.md) · Anterior: [Paletas y jingles fijos](05-palettes-and-hot-jingles.es.md) · Siguiente: [Control MIDI](07-midi.es.md)

> Las pestañas **Hora** y **Stream** se pueden ocultar: si falta una, vuelva a marcarla en **Ajustes → Funciones** (vea el [capítulo 8](08-settings.es.md)).

## Señal horaria

La señal horaria reproduce una señal de la hora en un momento preciso, por ejemplo los seis pitidos
antes de las noticias a la hora en punto, seguida opcionalmente de un jingle.

![La pestaña Hora](images/es/tab-time.png)

En la pestaña **Hora**:

1. **Señal en el minuto:segundo**: cuándo empieza la señal, cada hora. Con los pitidos
   integrados, deje *59:55*: el pitido largo cae exactamente en la hora en punto.
2. **Señal horaria**: **Integrada** (seis pitidos) o **Elegir…** cualquier sonido.
3. **Jingle tras la señal** (opcional): haga clic en **Elegir un botón** (tecla **C**) y después en el
   botón del jingle. **Ninguno** lo quita. **Retraso del jingle** fija cuántos segundos
   después del comienzo de la señal empieza.
4. **Repetir cada hora**: si no, la señal suena una sola vez.
5. **Fundido de salida del stream**: atenúa el stream de red cuando empieza la señal.

Después haga clic en **Señal horaria** (tecla **N**): se vuelve azul y muestra *Listo para* la hora
de la próxima señal. La pantalla también la muestra. Haga clic de nuevo para cancelar.

Si el ordenador estaba en suspensión a la hora prevista, la señal no se reproduce con retraso: el
programa espera a la hora siguiente.

## Streams de red

La pestaña **Stream** reproduce una radio por Internet o cualquier flujo de audio (HTTP, HTTPS, Icecast,
Shoutcast…).

![La pestaña Stream](images/es/tab-stream.png)

Escriba o pegue la dirección (la tecla **L** lleva al campo) y haga clic en **Reproducir el stream**.
El estado de debajo muestra *Conectando…*, *Reproduciendo* o el motivo de un fallo. Las últimas
direcciones usadas se guardan en la lista.

**Parar todo** no detiene el stream y la mezcla auto no lo atenúa: está pensado
para funcionar en segundo plano, por ejemplo para retransmitir un programa de red entre sus propios
jingles.
