<!-- Traducción de 01-getting-started.md: mantener los archivos al día en el mismo commit. -->

# 1. Primeros pasos

[English](01-getting-started.md) | [Français](01-getting-started.fr.md) | Español | [Português (Brasil)](01-getting-started.pt.md) · [Contenido](README.es.md) · Siguiente: [Llenar una paleta](02-filling-a-palette.es.md)

## Instalar y arrancar

Descargue la última versión desde la
[página de versiones](https://github.com/flomine/open-jingle-palette/releases):

- **Windows**: ejecute el instalador (`…-setup.exe`) y después inicie *Open Jingle Palette* desde
  el menú Inicio. También sirve el zip portátil: descomprímalo y ejecute `openjp.exe`.
- **macOS** (beta): abra el `.dmg` y arrastre la aplicación a *Aplicaciones*; la primera vez,
  haga clic derecho sobre ella y elija *Abrir* (vea la [página de descargas](../DOWNLOAD.es.md)). Buscamos probadores.
- **Linux**: haga ejecutable el AppImage (`chmod +x OpenJinglePalette-*.AppImage`) y
  ejecútelo.

En el primer arranque, el programa pregunta si se muestra todo o si usted elige las partes con
las que trabaja (vea **Funciones** en el [capítulo 8](08-settings.es.md)); después la ventana
muestra una paleta vacía llamada *Mi paleta*.

## La ventana

![La ventana principal](images/es/overview.png)

1. **Pantalla**: la cuenta atrás del sonido en el aire en grandes dígitos de siete segmentos,
   su nombre y la paleta, una barra de progreso, las barras de espectro, la hora, la fecha y el
   número de semana (vea el [capítulo 3](03-playing.es.md)). La cuenta atrás se pone en rojo unos segundos antes del final.
2. **Medidor de picos**: el nivel de los canales izquierdo y derecho.
3. **Jingles fijos**: botones que se quedan en pantalla sea cual sea la paleta
   (vea el [capítulo 5](05-palettes-and-hot-jingles.es.md)).
4. **Botones de la paleta**: un sonido cada uno, 5 filas de 6 por defecto (la cuadrícula se puede cambiar, vea
   el [capítulo 5](05-palettes-and-hot-jingles.es.md)). El número está en la esquina
   superior izquierda, y la duración o el tiempo restante en la esquina inferior derecha.
5. **Panel lateral**: la lista de paletas, la señal horaria y el stream de red.
6. **Modos**: *Mezcla auto*, *Repetición auto*, *Reproducción al pulsar*, *Asignar* y *Preescucha*
   (vea el [capítulo 3](03-playing.es.md)).
7. **Volumen**: el volumen general de la salida principal.
8. **Parar todo**: detiene todos los sonidos a la vez (tecla **Esc**). Junto a él: *MIDI*,
   *Ajustes* y *Acerca de*.

## Leer un botón

![Botones en distintos estados](images/es/buttons.png)

- **Gris**: hay un sonido asignado y listo.
- **Verde**: reproduciéndose. La parte ya reproducida es más oscura y el tiempo restante se muestra
  en la esquina. Un botón verde claro está haciendo un fundido de salida.
- **De color**: un color elegido para el botón. Mientras suena, una franja de su color
  permanece visible a la izquierda.
- **Rojo con «archivo no encontrado»**: el archivo de sonido se ha movido o eliminado.
- **Oscuro**: botón vacío, algo más oscuro que los demás.
- **Contorno rojo**: el sonido termina en unos segundos.

Estas descripciones corresponden al esquema de colores oscuro. En el esquema claro los grises pasan a ser
claros y los botones vacíos son los más pálidos (vea [Ajustes](08-settings.es.md)).

Unas pequeñas insignias en la esquina superior derecha muestran los ajustes del botón:

| Insignia | Significado |
|----------|-------------|
| ⟳ | Bucle |
| dB | Volumen individual |
| FX | Efectos (ecualizador, reverberación, velocidad) |
| CUE | Posición de inicio |
| STOP / REP / HOLD | Modo de reproducción propio: pulsar de nuevo para parar, para reiniciar, o reproducir mientras se mantiene pulsado |
| KEEP | Protegido: no lo detiene una segunda pulsación ni la mezcla auto |
| DUCK | Ducking: baja el volumen de los demás sonidos mientras suena (vea el [capítulo 13](13-linked-sounds.es.md)) |
| LU | Sonoridad normalizada (vea el [capítulo 4](04-adjusting-a-sound.es.md)) |

Si prefiere imágenes a letras, marque **Mostrar los indicadores de los botones como iconos** en
los [ajustes](08-settings.es.md). Cada insignia se convierte entonces en un pequeño icono sobre un disco oscuro, que
sigue siendo legible sobre cualquier color de botón: una flecha circular (bucle), un altavoz (volumen
individual), un destello (efectos), una bandera (posición de inicio), un cuadrado (STOP), una barra con una flecha
que vuelve a ella (REP), una flecha hacia una barra (HOLD), un candado (KEEP), tres barras iguales
(normalizado) y una flecha que apunta hacia abajo sobre una línea (DUCK).

## Guardar

No hay nada que guardar: cada cambio se escribe en el disco de inmediato. Para conservar una copia
de todas sus paletas, use **Exportar…** en la pestaña *Paletas*
(vea el [capítulo 5](05-palettes-and-hot-jingles.es.md)).

Si cierra la ventana mientras suena un sonido, el programa pide confirmación.
