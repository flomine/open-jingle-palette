# Publicar una versión

[English](RELEASING.md) | [Français](RELEASING.fr.md) | Español | [Português (Brasil)](RELEASING.pt.md)

Una versión solo se publica cuando pasan las comprobaciones automáticas y manuales siguientes.

## 1. Comprobaciones automáticas

En Linux, con lo necesario para [compilar](BUILDING.es.md):

```sh
tools/release_tests.sh vX.Y.Z
```

La orden compila desde cero, rechaza las advertencias del compilador, ejecuta todas las
pruebas, comprueba las versiones, las traducciones, la documentación y el sitio, y después
hace sonar el programa en tarjetas de sonido virtuales. El sonido del ordenador no se toca.

## 2. Qué cubren los escenarios de usuario

Manejan toda la ventana con el ratón y el teclado, y escuchan lo que llega a la tarjeta de
sonido ([tests/tst_scenarios.cpp](../tests/tst_scenarios.cpp)):

- montar un espectáculo arrastrando archivos, y recuperarlo tras reiniciar;
- varios sonidos a la vez, auto mix, sonido mientras se pulsa, volumen general;
- cambiar de paleta y lanzar jingles permanentes mientras suena algo;
- salir mientras suena algo;
- llevar una obra con la lista de cues, y deshacer un GO;
- el modo espectáculo;
- una lista de sonidos en un botón, una parte repetida que un cue libera, un marcador que
  lanza un cue, retomar un ensayo, la lista de cues a pantalla completa;
- la preescucha en los auriculares mientras suena algo;
- la parada del sonido en el aire con Reproducir / Parar en su editor;
- un archivo de sonido que falta;
- cada cambio hecho desde el menú de un botón, y después deshacer y rehacer;
- los efectos conservados con Aceptar y olvidados con Cancelar, el editor de forma de onda;
- la cuadrícula y las paletas, un sonido al aire que no se puede quitar;
- una larga sesión de cambios hecha de acciones al azar;
- la carga de los sonidos en memoria mientras cambian los botones;
- una tarjeta de sonido desconectada y reconectada durante el espectáculo;
- varios sonidos añadidos a un botón, una parte repetida y un marcador puestos en el editor de
  forma de onda, después Cancelar, Aceptar, deshacer y rehacer;
- la preescucha de un sonido con marcador: nada sale al aire;
- archivos de 8 a 192 kHz, una lista con un archivo dañado y otro que falta;
- una tarjeta de sonido desenchufada en mitad de un fundido cruzado, y una velada de acciones al
  azar sobre todo tipo de botones, con la tarjeta arrancada de vez en cuando;
- una larga serie de clics y teclas apresurados.

El controlador MIDI tiene su propia prueba ([tests/tst_midi.cpp](../tests/tst_midi.cpp)), igual
que las tarjetas de sonido ([tests/tst_devices.cpp](../tests/tst_devices.cpp)).

## 3. Comprobaciones manuales

Ninguna prueba oye, mira ni hace clic como una persona. Antes de publicar, compruebe:

- [ ] una tarjeta de sonido real: el sonido es limpio, sin chasquidos ni cortes;
- [ ] un controlador MIDI real;
- [ ] Windows: instalador y versión portátil, un espectáculo de principio a fin;
- [ ] macOS: la aplicación arranca y suena;
- [ ] la AppImage desde una memoria USB;
- [ ] la ventana en una pantalla pequeña y en una de alta densidad;
- [ ] las novedades de la versión, en cada sistema.

## 4. Publicar

Escriba `docs/release-notes/vX.Y.Z.md`, vuelva a ejecutar las comprobaciones automáticas con
la etiqueta y envíela. GitHub construye cada paquete, lo arranca con `--self-test` en una
máquina limpia y solo publica la versión si todo pasa.
