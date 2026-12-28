<!-- Traducción de 13-linked-sounds.md: mantener los archivos al día en el mismo commit. -->

# 13. Sonidos enlazados

[English](13-linked-sounds.md) | [Français](13-linked-sounds.fr.md) | Español | [Português (Brasil)](13-linked-sounds.pt.md) · [Contenido](README.es.md) · Anterior: [Proyectos](12-projects.es.md) · Siguiente: [La lista de cues](14-cue-list.es.md)

> La pestaña **Grupos** y el menú *Grupo* de los botones se pueden ocultar: si faltan, vuelva a marcar *Sonidos enlazados* en **Ajustes → Funciones** (vea el [capítulo 8](08-settings.es.md)). Los grupos que ya están en el proyecto siguen funcionando.

Algunos efectos se componen de varios sonidos: un trueno, lluvia dos segundos después, un portazo
a los cinco. Un **grupo** enlaza los botones de una escena así para que una sola pulsación lance todos
ellos, cada uno en el momento justo.

## Crear un grupo

1. Haga clic derecho en un botón y elija **Grupo › Nuevo grupo…**; dé un nombre al grupo.
2. Haga clic derecho en los demás botones de la escena y elija **Grupo** y después el nombre del
   grupo. Los botones de otras paletas y los jingles fijos pueden unirse al mismo grupo.

Cada botón de un grupo muestra el nombre del grupo en su parte inferior izquierda. La pestaña **Grupos**
del panel lateral lista los grupos con su número de botones y tiene *Iniciar*, *Parar*,
*Nuevo*, *Renombrar* y *Eliminar* (eliminar un grupo conserva sus botones y sus sonidos).

**Salidas…** en la misma pestaña envía todos los sonidos del grupo a las
[salidas](03-playing.es.md#varias-salidas) elegidas cuando se inicia el grupo, digan lo que digan
los botones.

## Qué hace cada botón

**Grupo › Papel en el grupo…** fija lo que hace un botón cuando arranca el grupo:

- **Reproducir**: el sonido empieza tras su **retraso** (0 significa al instante). Su volumen se puede subir
  o bajar para este grupo (*volumen añadido al suyo*) sin tocar el botón.
- **Parar**: el sonido se detiene, por ejemplo un ambiente tranquilo.
- **Fundir a un nivel**: el sonido baja (o sube) hasta un nivel, relativo a su propio volumen,
  durante una **duración del fundido**: un ambiente que baja a −12 dB bajo el trueno.
- **Fundido de salida y parar**: el sonido se atenúa y después se detiene.
- **Reiniciar**: el sonido vuelve a empezar desde su principio.
- **Terminar la parte repetida**: un sonido que [repite una parte](04-adjusting-a-sound.es.md#el-editor-de-forma-de-onda)
  la reproduce hasta su final y después continúa.

Cada botón conserva sus propios efectos, posición de inicio y fundidos. Los sonidos que arrancó
un grupo pero cuyo botón está en *No interrumpir* no los detiene el grupo.

## Iniciar y parar

Pulsar cualquier botón cuyo papel sea **Reproducir** lanza todo el grupo. Pulsar uno de nuevo mientras
el grupo está en marcha lo detiene: los sonidos que suenan se paran y los que aún esperan su
retraso se cancelan. El botón *Parar todo* también detiene los grupos. Un botón que hace algo
distinto de reproducir (parar, fundir, reiniciar) no es un disparador: al pulsarlo se comporta como cualquier otro
botón. En el modo *Reproducir mientras se mantiene pulsado* un botón funciona solo.

Con la *Mezcla auto* activada, lanzar un grupo atenúa los sonidos que no forman parte de él.

Copiar un botón, duplicar una paleta o importar paletas no copia la pertenencia a un
grupo: una copia es un botón nuevo, no otro miembro.

## Ducking: una voz sobre un fondo musical

El ducking baja los demás sonidos mientras suena un sonido y después los deja volver. No
necesita un grupo: haga clic derecho en el botón de la **voz** y elija **Ducking…**.

- **Bajar**: cuánto bajan los demás sonidos, en dB (−12 dB por defecto).
- **Bajada** y **Vuelta**: cuánto tardan los demás sonidos en bajar cuando empieza
  la voz y en volver cuando termina.
- **Baja**: todos los demás sonidos (el stream incluido), solo los de la misma
  paleta o solo los miembros de un grupo que usted elija. El grupo es la manera de decir exactamente
  qué sonidos son fondos musicales. Eliminar el grupo quita esa elección.

Pause o haga un fundido de salida de la voz y los demás vuelven. Un sonido que arranca mientras suena la
voz empieza ya bajado. Los sonidos que hacen ducking nunca se bajan a sí mismos, de modo que
dos voces no se bajan mutuamente. El ducking se guarda con el botón, en su paleta o
proyecto, y una pequeña insignia muestra qué botones hacen ducking.
