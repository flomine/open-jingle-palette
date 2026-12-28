<!-- Traducción de 15-show-safety.md: mantener los archivos al día en el mismo commit. -->

# 15. Seguridad del espectáculo

[English](15-show-safety.md) | [Français](15-show-safety.fr.md) | Español | [Português (Brasil)](15-show-safety.pt.md) · [Contenido](README.es.md) · Anterior: [La lista de cues](14-cue-list.es.md)

Nada debe fallar durante una función. Este capítulo reúne lo que hace el programa para
proteger un espectáculo.

## Guardado automático, deshacer y copias de seguridad

Cada cambio se guarda al instante (en el archivo del proyecto si hay uno abierto). Además:

- **Deshacer** y **Rehacer** (botones de la pestaña *Paletas*, **Ctrl+Z** y
  **Ctrl+Mayús+Z**) retroceden y avanzan por los cambios de la sesión: asignaciones,
  movimientos, volúmenes, grupos, cues… Los cambios que se suceden con rapidez, como
  arrastrar un deslizador, forman un solo paso. Abrir o cerrar un proyecto inicia un
  historial nuevo. Deshacer está bloqueado en el modo show.
- **Copias de seguridad**: más o menos cada cinco minutos, mientras trabajas, se guarda una
  copia fechada de las paletas (las últimas 40). **Copias de seguridad…** abre su carpeta;
  para recuperar una, usa **Importar…** en la pestaña *Paletas* y elige el archivo.

## Sonidos en memoria

Con **Cargar en memoria los sonidos del proyecto** (ajustes, activado por defecto), el
programa decodifica en segundo plano todos los sonidos del proyecto en cuanto se abre,
empezando por la paleta que se muestra; la barra de estado indica el avance. Reproducido
desde la memoria, un sonido no toca ni el disco ni el decodificador, así que un disco lento
o dormido, una carpeta de red o un ordenador ocupado no pueden retrasar un jingle. Usa unos
23 MB por minuto de sonido; el **límite de memoria** (1 GB por defecto) lo detiene ahí, y
los sonidos que no caben se reproducen desde el disco como antes. Los streams no se pueden
cargar. Un sonido modificado en el disco se vuelve a leer.

## Comprobación previa al show

En la pestaña *Proyecto*, **Comprobación previa al show…** abre todos los sonidos del
proyecto, lee el principio de cada uno e informa de lo que falla: un archivo ausente o
dañado, una posición de inicio más allá del final del sonido, un grupo o un cue que apunta a
un botón que ya no existe, y una salida de audio que no responde. También nombra las salidas que
usa el proyecto y que no están configuradas en este ordenador o cuya tarjeta de sonido no está
conectada. Los streams no se pueden
comprobar de antemano. Pásala antes de salir al aire.

Si aun así un sonido no se puede reproducir durante el show (lo inicia un grupo o un cue),
un mensaje en la barra de estado dice cuál es, se anota en el registro y los demás sonidos
continúan.

## Si la tarjeta de sonido desaparece

Si una tarjeta de sonido USB se desconecta (o se afloja su cable) durante un show, la barra
de estado lo indica y el programa intenta cada pocos segundos abrir de nuevo la salida. En
cuanto la tarjeta vuelve, la reproducción se reanuda en ella **sin reiniciar el programa**;
los sonidos que sonaban se conservan. Ocurre lo mismo cuando la tarjeta elegida se conecta
después de que el programa arrancara en otra. Cada evento se anota en el registro.

Mientras tanto, el sonido no tiene por qué pararse: elija un **Respaldo de la salida principal** en
la pestaña *Salidas* de los [ajustes](08-settings.es.md#salidas) y tomará el relevo; deje marcado
**Respaldo** para que los sonidos de otra salida vayan a la principal mientras falte su tarjeta.

## Después de un fallo

Mientras funciona, el programa mantiene un archivo marcador. Si el programa se cierra a la
fuerza, el ordenador se queda sin corriente o hay un fallo, el marcador sigue ahí en el
siguiente arranque, y el programa:

- reabre el proyecto que estaba abierto, en la paleta que se mostraba, con el cursor de la
  lista de cues donde estaba y el modo show aún activado si lo estaba;
- guarda una copia de tus archivos tal como los dejó el fallo (carpeta de **Copias de
  seguridad…**, archivos llamados *after-crash-…*);
- te cuenta lo ocurrido, con los últimos eventos del **registro**. El registro es el archivo
  de texto `openjp.log` de la carpeta de datos del programa; adjúntalo a un informe de error.

## Modo show

El **modo show** (botón de la barra inferior) bloquea toda acción de edición: asignar
sonidos, borrar, mover y pegar botones, editar las paletas, los grupos y los cues, los
ajustes y los comandos del proyecto. Solo queda posible reproducir: los botones, las
paletas, GO, *Todo en fundido*, *Parar todo*, MIDI. Los deslizadores de volumen de los botones
siguen bloqueados.

- Haz clic en el botón para entrar en el modo show. Se pone rojo.
- Para salir, **mantén pulsado el botón dos segundos** o, si definiste un **código de
  desbloqueo** en los ajustes, haz clic y escribe el código.
- El modo show se recuerda: si el programa se reinicia en pleno show, vuelve bloqueado.
