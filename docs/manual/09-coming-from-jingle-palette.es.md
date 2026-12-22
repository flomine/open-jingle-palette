<!-- Traducción de 09-coming-from-jingle-palette.md: mantener los archivos al día en el mismo commit. -->

# 9. Si viene de Jingle Palette

[English](09-coming-from-jingle-palette.md) | [Français](09-coming-from-jingle-palette.fr.md) | Español | [Português (Brasil)](09-coming-from-jingle-palette.pt.md) · [Contenido](README.es.md) · Anterior: [Ajustes](08-settings.es.md) · Siguiente: [Usarlo en el teatro](10-theatre.es.md)

Open Jingle Palette lee las paletas de Jingle Palette 4.x para Windows.

## Importar sus paletas

1. Copie toda la carpeta de Jingle Palette, con sus sonidos, al ordenador (en Windows puede quedarse
   donde está).
2. En la pestaña **Paletas**, haga clic en **Importar…** y elija el archivo `palette.ini` de esa
   carpeta.
3. Todas las paletas se añaden después de las suyas, con sus botones, volúmenes y bucles. Un mensaje
   indica cuántas se importaron y cuántos sonidos no se pudieron encontrar.

Las rutas se convierten automáticamente:

- las rutas relativas parten de la carpeta de `palette.ini`;
- las rutas de Windows que no existen en este ordenador (otra letra de unidad, otra
  carpeta) se buscan junto a `palette.ini`;
- en Linux, no hace falta que las mayúsculas y las minúsculas coincidan.

Los sonidos que siguen sin encontrarse aparecen en rojo con *archivo no encontrado*: vuelva a asignarlos con
**Asignar** (vea el [capítulo 2](02-filling-a-palette.es.md)).

## Qué cambia

| Jingle Palette | Open Jingle Palette |
|----------------|---------------------|
| Volumen de 0 a 100 | Volumen en decibelios (100 pasa a ser 0 dB, 50 pasa a ser −6 dB) |
| Guardar la paleta | No hace falta: cada cambio se guarda al instante |
| Teclas R, H, M, A, N, C, E, L, Esc | Las mismas teclas |
| Un archivo de señal horaria | Pitidos integrados o cualquier sonido, jingle opcional, cada hora |

Y todo lo que es nuevo: jingles fijos, efectos, modos de reproducción por botón, colores y
etiquetas, MIDI, salida auxiliar, Linux… Vea la
[lista de funciones](../FEATURES.es.md).
