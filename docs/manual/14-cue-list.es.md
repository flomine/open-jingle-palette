<!-- Traducción de 14-cue-list.md: mantener los archivos al día en el mismo commit. -->

# 14. La lista de cues

[English](14-cue-list.md) | [Français](14-cue-list.fr.md) | Español | [Português (Brasil)](14-cue-list.pt.md) · [Contenido](README.es.md) · Anterior: [Sonidos enlazados](13-linked-sounds.es.md) · Siguiente: [Seguridad del espectáculo](15-show-safety.es.md)

> La pestaña **Cues**, el botón GO y sus teclas se pueden ocultar: si faltan, vuelva a marcar *Lista de cues* en **Ajustes → Funciones** (vea el [capítulo 8](08-settings.es.md)). Los cues siguen en el proyecto.

En el teatro, el sonido sigue el guion. La pestaña **Cues** del panel lateral contiene la
**lista de cues** del espectáculo: líneas numeradas como *Q12 — entra el cartero*, que se reproducen una
tras otra con un único y gran botón **GO**. La lista de cues se guarda con las paletas
y con el proyecto cuando hay uno.

![La pestaña Cues](images/es/tab-cues.png)

## Escribir la lista

**Añadir** crea un cue después del seleccionado, con el siguiente número. Para cada cue:

- un **número** (texto libre: *12*, *Q12*, *3A*), un **título**, la referencia al **guion** (página
  o línea) y una **nota** para el operador;
- su **pie**: las palabras, o lo que ocurre en escena, que el cue espera. Se muestra en letra
  grande en la vista a pantalla completa;
- lo que **inicia**: o bien **un grupo** (vea [Sonidos enlazados](13-linked-sounds.es.md)) o
  **una lista de acciones sobre botones**. Una acción es *Reproducir*, *Parar*, *Fundir a un nivel*,
  *Fundido de salida y parar*, *Reiniciar* o *Terminar la parte repetida*, con su propio retraso, volumen o nivel y duración del fundido. Se puede usar
  cualquier botón, de cualquier paleta o entre los jingles fijos; un cue sigue encontrando su
  botón cuando este se mueve, pero no cuando se vacía o se sustituye por una copia.
  *Fundir a un nivel* con una duración de fundido de 0 simplemente fija el volumen;
- las **salidas** a las que van sus sonidos, solo para este cue; si no, las del grupo o las de los
  botones (vea [Varias salidas](03-playing.es.md#varias-salidas));
- cuándo **empieza**: *solo cuando pulso GO*, *después de que empiece el cue anterior* o *después de que
  acabe el cue anterior*, con una espera. Un cue que sigue a otro se marca con **↪** en la lista.

**Editar**, **Eliminar**, **Subir** y **Bajar** gestionan la lista.

## Llevar el espectáculo

El panel muestra el cue que sonó en último lugar (*Ahora*) y el que lanzará GO (*Siguiente*) con su
referencia al guion y su nota.

- **GO**, o la **barra espaciadora** (la tecla se puede cambiar en los ajustes; solo se toma
  mientras el proyecto tiene cues), lanza el siguiente cue y avanza.
- **Deshacer GO** (o **Retroceso**, también modificable) retira el último GO: lo que ese cue
  inició se detiene con un fundido breve, lo que aún tenía que iniciar se cancela y el cursor
  vuelve a él, listo para lanzarlo de nuevo. No puede recuperar un sonido que el cue hubiera
  detenido, y solo funciona con el último GO: mover el cursor lo hace definitivo.
- Un cue configurado para seguir a otro empieza por sí solo, y el panel lo indica. Si se pulsa GO
  mientras tanto, se lanza al instante.
- **Atrás** y **Saltar** mueven el cursor sin reproducir nada, y un **doble clic**
  en un cue sitúa el cursor sobre él: úselos en los ensayos o cuando los actores se saltan una página.
  Mover el cursor también cancela un cue que estaba a punto de empezar por sí solo.
- **Todo en fundido** baja todos los sonidos durante la duración fijada en los ajustes (3 s por
  defecto), incluso los sonidos marcados como *No interrumpir*: para un apagón o un intermedio.

*Parar todo* (Escape) también cancela los cues que estaban a punto de empezar.

### A pantalla completa

![La lista de cues a pantalla completa](images/es/cue-screen.png)

**Pantalla completa** (o **F11**) muestra el siguiente cue en letra grande, con su pie, su
referencia al guion y su nota, lo que está sonando y los cues que vienen después. Las teclas
funcionan como siempre; F11 de nuevo, o *Cerrar*, vuelve a la ventana.

### Los ensayos

**Retomar aquí** vuelve a empezar desde el cue seleccionado: todo se detiene, el cursor va a ese
cue y los sonidos sin fin que deberían oírse en ese momento (la lluvia iniciada tres cues antes,
al nivel en que la dejaron los cues siguientes) empiezan al instante. Los sonidos que tienen un
final no se inician.

### Un sonido que lanza los cues

Un [marcador](04-adjusting-a-sound.es.md#el-editor-de-forma-de-onda) en un sonido puede lanzar un
cue cuando el sonido llega a él: un apagón en el último acorde, siempre en el mismo sitio. La
lista de cues sigue entonces después de ese cue, pero nunca hacia atrás. Si antes lanza el cue
con GO, el marcador no lo lanza de nuevo.

Un cue con la acción *Terminar la parte repetida* hace que un sonido salga de la parte que repite:
la música espera a los actores, y GO la lleva a su final.

## Desde y hacia una hoja de cálculo

Muchos regidores preparan la lista en una hoja de cálculo. **Importar CSV…** lee un archivo CSV
(de Excel, LibreOffice o Google Sheets; el separador se detecta solo) con las
columnas *Número; Título; Guion; Nota; Inicio; Espera; Pie*. *Inicio* está vacío, o es `start` o `end`
(después de que empiece o acabe el cue anterior) y *Espera* va en segundos; la línea de encabezado es
opcional. Un cue cuyo número ya está en la lista recibe el texto nuevo pero conserva lo que
hace; los demás se añaden al final. Los botones de un cue se eligen después con
**Editar**. **Exportar CSV…** escribe la misma tabla, de modo que la lista se puede corregir en la
hoja de cálculo e importar de nuevo.

## En papel y a distancia

**PDF…** exporta la lista como una tabla (número, cue, guion, qué hace, cómo empieza,
nota) para el regidor.

En los ajustes MIDI, *Lista de cues: GO*, *Lista de cues: deshacer GO*, *Lista de cues: atrás*, *Lista de cues: adelante* y *Todo en fundido*
se pueden enlazar a un pedal o a un pad.
