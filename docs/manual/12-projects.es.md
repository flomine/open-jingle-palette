<!-- Traducción de 12-projects.md: mantener los archivos al día en el mismo commit. -->

# 12. Proyectos

[English](12-projects.md) | [Français](12-projects.fr.md) | Español | [Português (Brasil)](12-projects.pt.md) · [Contenido](README.es.md) · Anterior: [Resolución de problemas](11-troubleshooting.es.md) · Siguiente: [Sonidos enlazados](13-linked-sounds.es.md)

Un proyecto guarda todo un espectáculo en un archivo: sus paletas, sus jingles fijos, la carpeta de
sus sonidos y unos pocos ajustes. Puede tener un proyecto por programa, obra o gira, y
llevar un proyecto a otro ordenador con sus sonidos.

## La pestaña Proyecto

La pestaña **Proyecto** del panel lateral muestra el proyecto abierto y tiene los
comandos:

- **Nuevo…** crea un proyecto vacío en un archivo que usted elige. La carpeta de ese archivo
  pasa a ser la carpeta de sonidos del proyecto.
- **Abrir…** abre un archivo de proyecto (`.ojp`). Los proyectos recientes se listan debajo;
  haga doble clic en uno para abrirlo.
- **Guardar como…** guarda las paletas que ve en un archivo de proyecto. Así es como se convierten sus
  paletas actuales en un primer proyecto: no se pierde nada y las paletas predeterminadas se quedan
  como estaban.
- **Cerrar** vuelve a las paletas predeterminadas, las que tenía antes de usar proyectos.

El programa abre el proyecto que estaba abierto la última vez que se ejecutó. Cada cambio se guarda
en el archivo de proyecto mientras trabaja, igual que ocurría con las paletas predeterminadas. No se puede
abrir, crear ni cerrar un proyecto mientras suena un sonido.

## La carpeta de sonidos

La **Carpeta de sonidos** de un proyecto es la carpeta donde viven sus sonidos. Los sonidos que contiene se
guardan con una ruta relativa a ella, y la propia carpeta se guarda de forma relativa al archivo de proyecto.
Así, si copia toda la carpeta (archivo de proyecto y sonidos) a una memoria USB, a
otro ordenador, incluso bajo otro sistema operativo, el proyecto vuelve a encontrar sus sonidos.

Los sonidos que están fuera de la carpeta de sonidos conservan su ruta completa, igual que los streams web. Elija
otra carpeta con **Elegir…**, o **Ninguna** para guardar todas las rutas completas.

## Sonidos que faltan

Cuando un archivo de sonido se ha movido, renombrado o eliminado, su botón muestra un error. El botón
**Sonidos que faltan…** de la pestaña Proyecto lista todos los sonidos que no se encuentran,
una sola vez, con los botones que los usan. El programa también se lo indica cuando abre un proyecto
con sonidos que faltan.

- **Buscar en una carpeta…** busca los sonidos en una carpeta y sus subcarpetas. Compara
  primero el nombre del archivo (no importan las mayúsculas, de modo que también funciona cuando un proyecto
  viene de Windows). Si varios archivos tienen el mismo nombre, se queda con el que tiene el mismo tamaño
  y contenido que el original, usando la huella guardada con el proyecto. Si un archivo
  se ha renombrado, lo encuentra por su tamaño y su contenido.
- **Localizar…** (o un doble clic en una línea) le permite elegir el archivo de un sonido. Si el
  archivo tiene el mismo nombre, el programa entiende que toda la carpeta se movió y vuelve a enlazar los
  demás sonidos que estaban en esa carpeta, siempre que estén allí.

Si varios archivos tienen el mismo nombre y nada los distingue, el programa no
adivina: use **Localizar…**. No cambia nada hasta que haga clic en **Reenlazar**.

## Reunir los sonidos

Para llevar un espectáculo completo en una sola carpeta, use **Reunir los sonidos…** en la pestaña Proyecto. El
proyecto debe haberse guardado antes. El programa copia todos los archivos de sonido que usa
el proyecto en una carpeta **Sounds** junto al archivo de proyecto y después convierte esa carpeta en la carpeta de
sonidos del proyecto. A partir de entonces, la carpeta del proyecto por sí sola (el archivo `.ojp` y
`Sounds`) es todo el espectáculo: cópiela a una memoria USB o a otro ordenador y ábrala.

- Cada archivo se copia una sola vez, aunque lo usen varios botones. Dos archivos distintos con el
  mismo nombre reciben «(2)», «(3)»… en la copia.
- Un sonido que ya está en la carpeta **Sounds**, o que tiene allí una copia idéntica, no
  se vuelve a copiar.
- Los archivos originales no se tocan y no se sobrescribe nada.
- El programa muestra el tamaño que se va a copiar antes de empezar, comprueba el espacio libre y se puede
  cancelar; en ese caso, o si no se puede copiar un archivo, el proyecto se deja sin cambios.
- Los sonidos que no se encuentran se quedan como están (vea *Sonidos que faltan* más arriba); los streams web
  no se copian.

Los sonidos de la señal horaria (la señal y el jingle que suena después) son ajustes del
programa, no forman parte del proyecto, así que no se reúnen.

## Todo en una memoria USB

A partir de la versión 1.8, el programa puede guardar sus ajustes en una memoria en lugar de
en el ordenador, y la versión portátil de Windows y el AppImage de Linux los comparten. Cree
una carpeta vacía llamada **`openjp-data`** junto a los programas:

```
Memoria USB
├── openjp-data/            los ajustes, comunes a los dos
├── Windows/
│   └── OpenJinglePalette/  la versión portátil descomprimida (openjp.exe)
├── Linux/
│   └── OpenJinglePalette-….AppImage
└── MiEspectaculo/
    ├── MiEspectaculo.ojp
    └── Sounds/
```

El programa busca esta carpeta a su lado y hasta dos carpetas más arriba. Si la encuentra,
los ajustes, las paletas predeterminadas, las copias de seguridad automáticas y los
registros se guardan en ella. Si no, todo queda en el ordenador, como antes. Para comprobar
que la carpeta se tiene en cuenta, abra **Ajustes**, pestaña **Pantalla**: muestra **Ajustes guardados en:** y la carpeta.

- La primera vez, la carpeta recibe los ajustes y las paletas predeterminadas del ordenador
  que esté usando, que quedan como estaban.
- Los archivos de la memoria se recuerdan respecto a ella: la letra de la unidad no importa.
- Las salidas de audio y el dispositivo MIDI se recuerdan para cada sistema, porque sus
  nombres son distintos: elíjalos una vez en Windows y otra en Linux.
- Los sonidos que solo están en un ordenador no viajan: use un proyecto y
  **Reunir los sonidos…**.
- Use una memoria formateada en exFAT y expúlsela correctamente. Si Linux se niega a
  ejecutar el AppImage desde la memoria, cópielo al ordenador junto con la carpeta `openjp-data` y,
  cuando termine, vuelva a copiar esa carpeta en la memoria.

## Qué contiene un proyecto

- todas las paletas, con el tamaño de su cuadrícula, y los jingles fijos;
- los ajustes de los botones: sonido, etiqueta, color, volumen, efectos, posiciones, modo de reproducción;
- la paleta que se mostraba, **Mezcla auto**, **Repetición auto**, **Reproducción al pulsar** y el
  número de filas de jingles fijos.

El programa también anota el tamaño y una huella de cada archivo de sonido cuando guarda
el proyecto. La huella no cambia si el archivo se copia o se renombra; sirve para
volver a encontrar un sonido cuando se ha movido.
