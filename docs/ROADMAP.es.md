<!-- Traducción de ROADMAP.md: mantener los archivos al día en el mismo commit. -->

# Hoja de ruta

[English](ROADMAP.md) | [Français](ROADMAP.fr.md) | Español | [Português (Brasil)](ROADMAP.pt.md)

Esta hoja de ruta describe hacia dónde va Open Jingle Palette. Está pensada tanto para
los estudios de radio como para las compañías de teatro, que necesitan llevar el sonido de un espectáculo
desde una lista de cues sin margen de error.

Las versiones siguen el [versionado semántico](https://semver.org): una versión menor (1.x)
añade funciones y siempre abre los archivos creados con versiones 1.x anteriores; una versión de corrección
(1.x.y) solo corrige errores; la 2.0 solo llegará si un cambio rompe la compatibilidad.

Estado: ✅ hecho · 🚧 en curso · ⬜ previsto

---

## 1.0 — Primera versión pública

Todo el conjunto de funciones de Jingle Palette 4.4.5, más las incorporaciones que siguen, probado en
equipos reales. Las versiones preliminares se publican como `1.0.0-beta.N`.

### Ya en el código ✅

- Paletas de 30 botones, lista de paletas, importación de los archivos `palette.ini` de Jingle Palette
- Mezcla auto, repetición auto, reproducción al pulsar; bucle, pausa y reanudación
- Modo de reproducción por botón y protección contra la parada
- Posición de inicio por botón
- Efectos por botón: volumen, ecualizador de 7 bandas, reverberación, tempo, tono y velocidad
- Colores y etiquetas personalizados, ajustes de fuente y tamaño de las etiquetas
- Jingles fijos (una o dos filas siempre visibles)
- Señal horaria, streams de red
- Pantalla con cuenta atrás y aviso final, reloj, fecha, semana; medidor de picos estéreo
- Salida auxiliar para un codificador de streaming
- Control MIDI con aprendizaje
- Comprobación de actualizaciones, interfaz en inglés y francés
- Compilaciones para Linux (AppImage) y Windows, publicadas con cada etiqueta `v*`

---

## 1.1 — Cuadrícula flexible y edición de botones

Las paletas ya no se limitan a 30 botones, y los botones se pueden reorganizar libremente.

### Cuadrícula variable

- [x] Número de filas por paleta, de 1 a 12, con los botones **+ fila** y **− fila**
      y los mismos comandos en el menú contextual de la cuadrícula
- [x] Insertar o eliminar una fila en cualquier posición; las filas siguientes se desplazan con ella
- [x] Número de columnas por paleta (por ejemplo 4, 6 u 8), para pantallas táctiles y
      portátiles pequeños
- [x] **Seguridad:** no se puede eliminar una fila o columna que contenga al menos un sonido
      asignado. El programa nombra los botones que estorban («Fila 4: los botones 19 y 22
      están asignados») y ofrece moverlos antes a botones libres
- [x] Las paletas antiguas se abren como 5 filas de 6 botones; el archivo de paletas conserva una versión
      de formato para que los archivos más antiguos sean siempre legibles
- [x] El aprendizaje MIDI y los atajos de teclado cubren los botones adicionales

### Copiar, pegar y mover

- [x] Copiar y pegar un botón con todos sus ajustes (sonido, etiqueta, color, volumen,
      efectos, inicio, modo de reproducción): menú contextual y Ctrl+C / Ctrl+V
- [x] Pegar en otra paleta o en los jingles fijos
- [x] Arrastrar y soltar para mover un botón (se intercambia con el de destino), Ctrl+arrastrar para copiar. Una simple
      pulsación reproduce al instante, así que el arrastre empieza con **Mayús** (mover) o **Ctrl** (copiar) pulsada
- [x] **Pegar solo los ajustes:** aplicar el volumen, los efectos y el color de un botón a
      otros sin cambiar sus sonidos
- [x] **Seguridad:** pegar sobre un botón asignado pide confirmación; no se puede
      cambiar nada mientras el botón está en el aire ni mientras el modo espectáculo está activado (vea 1.8)
- [x] Deshacer para estas operaciones (vea 1.8)

### Interfaz

- [x] **Esquema de colores claro** junto al oscuro, que se elige en los ajustes y se aplica
      al instante
- [x] **Indicadores de esquina como iconos** en lugar de letras, sobre discos oscuros, y tinta elegida por
      su contraste con el color de cada botón
- [x] **Panel lateral a la izquierda o a la derecha**, que se elige en los ajustes
- [x] Una interfaz más cuidada: títulos de sección, campos, controles deslizantes, menús, ayudas emergentes y
      barras de desplazamiento

---

## 1.2 — Proyectos

Un espectáculo se convierte en un proyecto autónomo que se puede llevar a otro ordenador.

- [x] **Archivo de proyecto** por espectáculo, que contiene sus paletas, jingles fijos, listas de cues y
      ajustes
- [x] **Carpeta raíz de sonidos** por proyecto: los sonidos que contiene se guardan con rutas
      relativas a ella, de modo que todo el proyecto se puede mover (memoria USB, otro PC, otro
      sistema operativo)
- [x] Lista de proyectos recientes; abrir el último proyecto al arrancar
- [x] **Volver a enlazar los archivos que faltan:** una ventana lista los sonidos que no se encuentran y
      los busca en una carpeta elegida, por nombre y luego por tamaño y huella del
      contenido para distinguir archivos con el mismo nombre; una sola elección puede volver a enlazar todos
      los archivos de una carpeta movida
- [x] **Recopilar el proyecto:** copiar todos los sonidos que usa el proyecto en su carpeta, para
      llevar un espectáculo completo en una sola carpeta
- [x] Importar las paletas actuales a un primer proyecto (migración desde la 1.1)

---

## 1.3 — Edición del sonido

Control preciso de cómo empieza y termina cada sonido.

- [x] **Editor de forma de onda** para cada botón, con zoom y cursor de reproducción
- [x] **Recorte:** puntos de entrada y de salida (cortar el principio y/o el final)
- [x] **Retraso:** empezar un poco después del punto de entrada, independiente del
      recorte para que los bucles sigan usando la región recortada
- [x] **Fundido de entrada y de salida** por botón, con elección de la curva (lineal,
      logarítmica, en S)
- [x] **Control de volumen en cada botón**, bloqueado por defecto; el clic derecho lo bloquea o
      desbloquea, y un candado muestra su estado; un control bloqueado ignora el ratón
      y la rueda
- [x] **Normalización de sonoridad** (EBU R128) por botón o para toda una paleta, de modo que
      todos los sonidos empiecen al mismo nivel
- [x] Panorama (izquierda / derecha)
- [x] Interfaz en **italiano, español, alemán, griego y húngaro**, además de inglés y francés
- [x] Escucha previa dentro del editor en la salida de preescucha (vea 1.9)

---

## 1.4 — Sonidos enlazados

Una pulsación lanza toda una secuencia de sonidos.

- [x] **Grupos:** enlazar dos o más botones; al pulsar cualquiera de ellos (o un botón de grupo)
      arrancan todos
- [x] Cada miembro tiene su propio **retardo**, volumen y efectos (por ejemplo: un trueno,
      lluvia 2 s después, un portazo a los 5 s)
- [x] **Acciones sobre otros sonidos:** un paso de grupo puede parar un sonido, fundirlo a un nivel
      dado (un ambiente bajado a −12 dB), hacerle un fundido de salida o reiniciarlo
- [x] Parar un grupo detiene a todos sus miembros pendientes y en reproducción
- [x] Los botones enlazados muestran una insignia con el nombre del grupo
- [x] Los grupos pueden incluir jingles fijos y sonidos de otras paletas del proyecto
- [x] **Ducking:** mientras suena este sonido, los demás (todos, los de su paleta o
      los miembros de un grupo elegido) bajan en una cantidad fijada y vuelven después
      (una voz sobre un fondo musical)

### Diagnóstico

Para facilitar la notificación y la corrección de los problemas.

- [x] **Archivo de registro** (`openjp.log`) en la carpeta de datos del programa, renovado en cada arranque
      conservando las últimas ejecuciones: versión, sistema, versiones de Qt y FFmpeg, dispositivos de audio y MIDI,
      y después los eventos útiles (archivos que faltan o ilegibles, dispositivo de audio abierto
      o rechazado, proyectos abiertos y guardados, mediciones fallidas, desconexiones del stream) y los
      mensajes de error de Qt y FFmpeg
- [x] Opción de **registro detallado** en los ajustes, desactivada por defecto: cada pulsación de botón y cada
      inicio y parada de un sonido, para reproducir un problema ocurrido durante un espectáculo
- [x] En la ventana Acerca de: **Abrir la carpeta del registro** y **Copiar la información de diagnóstico**
      para pegarla en un informe de error
- [x] Nada personal en el registro (la carpeta personal se sustituye por `~`) y nunca se envía nada
      automáticamente: es el usuario quien decide compartirlo
- [x] Una sección «Informar de un problema» en el capítulo de resolución de problemas del manual

---

## 1.5 — Más efectos

Más formas de dar forma al sonido de cada botón, para radio y teatro. Todos los efectos son por
botón y usan la cadena de efectos y el cuadro de efectos que ya existen.

- [x] **Preajustes de efectos:** un clic para «teléfono», «tras una puerta», «megáfono»,
      «catedral», «sala pequeña»; construidos con el ecualizador y la reverberación que ya existen,
      y después ajustables
- [x] **Filtros de paso alto y de paso bajo** con frecuencia ajustable (sonido amortiguado de
      la habitación de al lado, voz de teléfono o de walkie-talkie)
- [x] **Eco / retardo:** tiempo, repeticiones y mezcla
- [x] **Compresor / limitador** para igualar el nivel de los jingles hablados y de los ambientes
- [x] **Variación aleatoria:** un tono o un volumen ligeramente distintos en cada reproducción, para
      sonidos repetidos como pasos, aplausos o puertas
- [x] **Reproducción al revés**
- [x] **Distorsión / bit crusher** (radio antigua, altavoz dañado, voz de robot)
- [x] **Mono y anchura estéreo**, para comprobar una mezcla en un sistema mono
- [x] **Bucle sin cortes:** fundido cruzado entre el final y el comienzo de un sonido en bucle

---

## 1.6 — Lista de cues

Llevar un espectáculo desde una lista numerada que sigue el guion, con un solo botón **GO**.
Así es como se suele manejar el sonido en el teatro.

- [x] **Lista de cues** por proyecto: cues numerados («Q12 — entra el cartero») con una
      nota para el operador y la página o la línea del guion
- [x] Un cue es un botón, un grupo (1.4) o una lista de acciones (reproducir, parar, fundir,
      fijar el volumen)
- [x] Gran botón **GO** y tecla (Espacio por defecto); muestra el cue actual y el
      siguiente
- [x] **Seguimiento automático:** un cue puede arrancar solo cuando termina el anterior, o tras
      un retardo
- [x] Mover el cursor hacia atrás o hacia delante sin reproducir; saltar a un cue para los ensayos
- [x] **Todo en fundido:** bajar todo en un tiempo elegido, para un apagón o un
      intermedio
- [x] Imprimir o exportar la lista de cues (PDF) para el regidor
- [x] **Hoja de cálculo:** importar y exportar la lista de cues como CSV
- [x] **Deshacer GO:** retirar un GO lanzado por error
- [x] Control MIDI y remoto de GO, atrás y todo en fundido

---

## 1.7 — Funciones: solo lo que necesita

Los estudios de radio y los teatros usan partes distintas del programa. Un locutor de radio no tiene
ninguna necesidad de la lista de cues, ni un regidor de la señal horaria. Cada persona
debería ver solo las funciones con las que trabaja.

- [x] Pestaña **Funciones** en los ajustes: un interruptor por parte (lista de cues, sonidos
      enlazados, stream, señal horaria, jingles fijos, volumen y efectos, MIDI); una parte
      oculta desaparece de la ventana y no se pierde nada, los datos siguen en el archivo
- [x] Una pregunta en el primer arranque: mostrar todo o elegir las funciones
- [x] Una parte oculta también desactiva sus atajos de teclado y acciones MIDI, de modo que
      una tecla nunca dispare algo que no se ve
- [x] Una parte oculta que todavía contiene datos (cues, grupos, jingles fijos) lo indica en la
      ventana
- [x] La ventana de ajustes se divide en pestañas (Funciones, Audio, Lista de cues, Pantalla, Botones de
      jingle), y las opciones de una parte oculta aparecen atenuadas
- [x] Una **pantalla** más viva: cuenta atrás y reloj de siete segmentos, barra de progreso, tiempo transcurrido y
      total, número de sonidos en el aire, el cue que lanzaría GO a continuación y barras de
      espectro animadas
- [ ] Perfiles ya preparados (radio, teatro…), cuando las personas que trabajan en ellos hayan dicho qué
      ocultan; por ahora cada uno marca lo que usa

---

## 1.8 — Seguridad del espectáculo

Nada debería fallar durante una función.

- [x] **Modo espectáculo:** bloquea todas las acciones de edición (asignar, eliminar, mover, pegar,
      ajustes); solo queda posible reproducir; se desbloquea con una pulsación larga o un código
- [x] **Guardado automático** después de cada cambio, con historial: deshacer / rehacer
- [x] **Recuperación tras un fallo:** volver a abrir el proyecto tal como estaba, con un informe de lo que
      ocurrió
- [x] **Comprobación previa al espectáculo:** un botón comprueba que todos los sonidos del proyecto existen
      y se decodifican, y que las salidas de audio responden
- [x] **Reconexión del dispositivo de audio:** si una tarjeta de sonido USB desaparece y vuelve,
      la reproducción se reanuda en ella sin reiniciar el programa
- [x] **Precarga:** cargar todo un proyecto en memoria (un espectáculo suele usar unas pocas
      decenas de sonidos) para que no haya acceso al disco durante la reproducción
- [x] Aviso claro cuando un sonido no se puede reproducir, sin detener los demás
- [x] **Ajustes en una carpeta dedicada:** guardar los ajustes del programa en la
      carpeta que se elija, por ejemplo en una memoria USB, compartida por la versión
      portátil de Windows y el AppImage de Linux

---

## 1.9 — Escucha y salidas

- [x] **Preescucha** con auriculares por una segunda salida, sin enviar nada
      a la sala
- [x] **Varias salidas:** enviar cada botón, grupo o cue a salidas o
      canales elegidos (sala, monitores, un altavoz entre bastidores para un timbre de teléfono
      «real»)
- [x] Medidor de nivel por salida
- [x] Volumen y limitador por salida
- [x] Si una tarjeta de sonido desaparece, sus sonidos van a la salida principal o a una tarjeta
      de respaldo
- [x] **Reproducir / pausar el reproductor del ordenador:** un botón que hace lo mismo que la
      tecla multimedia de un teclado, para pausar y reanudar la música de otro programa

---

## 1.10 — Lista de cues avanzada

- [x] **Puntos de bucle** dentro de un sonido, con un número de repeticiones
- [x] **Salida del bucle:** con GO, el bucle en curso termina y el sonido continúa
- [x] **Marcadores** en un sonido que lanzan un cue
- [x] **Reanudar en ensayo:** volver a empezar desde cualquier cue, con los ambientes que
      deberían estar sonando en ese momento
- [x] **Lista de cues a pantalla completa:** el pie y las notas en letra grande
- [x] **Lista de reproducción** en un botón, con fundido cruzado entre los sonidos
- [x] **Sorteo** entre varios sonidos en un botón

---

## 1.11 — Una nueva interfaz

Las ventanas se reescriben con una herramienta más moderna (Qt Quick) y con un nuevo aspecto.
La parte del programa que reproduce los sonidos no cambia, y los proyectos se abren tal cual.
Esta versión no añade ninguna otra función: todo lo que hace la 1.10 debe funcionar primero
en la nueva interfaz.

- [ ] **Vista Estudio:** la cuadrícula de botones, las paletas en pestañas y la lista de cues
      al lado. El programa se abre en esta vista
- [ ] **Vista Espectáculo (F11, opcional):** la lista de cues en letra grande, con un botón GO
      muy grande, los sonidos en curso y las notas, legible de lejos y a oscuras
- [ ] **Botones en relieve**, que se hunden mientras suenan, cada uno con su pequeño control de
      volumen vertical y su candado
- [ ] Se conservan la pantalla verde de siete segmentos, las barras de espectro y el vúmetro
- [ ] Todas las ventanas con el nuevo aspecto: forma de onda, efectos, cues, proyectos,
      salidas, ajustes
- [ ] **Lista para pantallas táctiles:** zonas de pulsación más grandes, y todos los menús
      accesibles sin clic derecho
- [ ] Se conservan los atajos de teclado, el MIDI, los idiomas, los temas claro y oscuro y el
      modo espectáculo
- [ ] Una versión beta, ofrecida junto a la interfaz actual antes de sustituirla

---

## 1.12 — Android

El propio programa en una tableta y después en un teléfono: el dispositivo reproduce los
sonidos, sin ordenador.

- [ ] **Tableta:** la misma interfaz, adaptada a los dedos
- [ ] **Teléfono:** una disposición más sencilla, con menos botones en pantalla
- [ ] Abrir en la tableta un espectáculo preparado en el ordenador, con todos sus sonidos
- [ ] Los sonidos continúan con la pantalla apagada o con otra aplicación en primer plano
- [ ] Latencia de inicio medida en varios dispositivos, con altavoz, auriculares y tarjeta de
      sonido USB
- [ ] Varias salidas y preescucha, cuando el dispositivo lo permita

---

## 1.13 — Control, controladores y uso compartido

El programa envía órdenes a los programas de iluminación y de vídeo, y responde a más
controladores.

- [ ] **Envío de mensajes OSC y MIDI** desde un botón o un cue
- [ ] **Plantillas listas para usar** para QLC+ (iluminación) y OBS (vídeo)
- [ ] **Stream Deck**, primero mediante Bitfocus Companion
- [ ] Control **OSC**, para mesas de iluminación y controladores de espectáculos
- [ ] **Atajo de teclado por botón**
- [ ] Compatibilidad con pedales USB (como teclado o dispositivo MIDI)
- [ ] Retroalimentación MIDI opcional para iluminar los pads de un controlador

### Uso compartido

Un espectáculo preparado una vez y llevado a todos los ordenadores del equipo. Los sonidos se
reproducen siempre desde una copia local.

- [ ] **Actualizar desde una carpeta compartida:** poner al día la copia local de un proyecto y
      sus sonidos desde una carpeta sincronizada por otro programa (Google Drive, Dropbox,
      Nextcloud) o desde una memoria USB
- [ ] **WebDAV:** lo mismo desde un servidor WebDAV (Nextcloud, muchos discos de red)
- [ ] **Importar un proyecto desde una dirección web**, para distribuir un espectáculo ya
  preparado

---

## 1.14 — Control remoto y actores

Los sonidos se pueden lanzar lejos del ordenador: por el operador desde bambalinas,
o por un actor en el escenario (el timbre de un teléfono, un timbre de puerta, un disparo que debe coincidir
exactamente con el gesto).

### Control remoto del operador

- [ ] **Control remoto web:** una página servida en la red local para manejar GO, los botones y
      todo en fundido desde un teléfono o una tableta entre bastidores

### Disparadores para actores

- [ ] **Página para actores:** una página web de teléfono con uno a cuatro botones muy grandes, cada uno
      enlazado a un sonido, grupo o cue elegido; se puede usar sin mirar la pantalla,
      con una vibración cuando empieza el sonido
- [ ] **Mandos inalámbricos:** los mandos Bluetooth para presentaciones y los disparadores remotos de cámara
      envían pulsaciones de tecla; cualquier tecla que envíen se puede enlazar a un sonido
      (vea los atajos de teclado de la 1.13), de modo que un mando escondido en un bolsillo o en un accesorio
      se convierte en un disparador
- [ ] **Botones caseros:** un sencillo mensaje HTTP u OSC (por ejemplo desde un botón Wi-Fi ESP32
      integrado en un accesorio) puede disparar un sonido
- [ ] **Seguridad de los disparadores para actores:**
  - cada disparador solo alcanza los sonidos a los que está enlazado, nunca el resto del espectáculo
  - el operador **arma** cada disparador para la escena en que se necesita y ve
    cuándo se activa; un disparador desarmado no hace nada
  - protección contra dobles pulsaciones (tiempo muerto configurable)
  - los disparadores siguen funcionando en el modo espectáculo, que solo bloquea la edición
  - el acceso a las páginas web está protegido por un código que se muestra en la pantalla del operador

---

## 1.15 — Biblioteca de sonidos y radio

Encontrar un sonido rápidamente y automatizar más la emisión.

- [ ] **Biblioteca de sonidos:** explorar las carpetas de efectos de sonido y ambientes, con
      etiquetas, favoritos y búsqueda instantánea; arrastrar un sonido a un botón; escucha previa en
      la salida de preescucha
- [ ] **Buscar sonidos en Freesound** y ponerlos en un botón, conservando el nombre del autor
      y la licencia
- [ ] **Ficha de créditos:** el autor y la licencia de cada sonido de un espectáculo, lista
      para exportar
- [ ] **Programación horaria:** lanzar cualquier botón a las horas y los días elegidos
- [ ] **Punto de enlace** en un sonido: el siguiente empieza un poco antes del final
- [ ] **Registro de emisión**, listo para exportar

---

## 1.16 — Imágenes y vídeo sencillos

Una sola pantalla para el público, sin efectos complejos.

- [ ] Mostrar una imagen, un vídeo o un texto a pantalla completa en una segunda pantalla
- [ ] Fundido de entrada, de salida y a negro
- [ ] Inicio desde un botón o un cue, con el sonido enviado a la salida elegida
- [ ] Una pantalla negra en reposo, para que el público nunca vea el escritorio

---

## En todas las versiones: rendimiento y estabilidad

Se trabaja en estos puntos junto con las versiones anteriores.

- [ ] Prioridad de tiempo real para el hilo de audio donde el sistema lo permita
- [x] Registro de eventos y de cortes de audio, fácil de adjuntar a un informe de error
- [ ] Pruebas automatizadas ampliadas a las nuevas funciones; pruebas ejecutadas en Linux y Windows
      con cada cambio
- [ ] Medir y reducir la latencia de inicio y el uso de memoria con paletas grandes
- [ ] Paquetes: AUR, Flathub (con cada versión ya se publican un instalador de Windows y un
      archivo Flatpak)
- [ ] macOS: probar en Mac reales y salir de la beta, compilación para Intel, firma de Apple
      (la imagen de disco para Apple silicon ya se genera con cada versión, en beta)
- [ ] Un proyecto de demostración con sonidos libres

---

## Ideas para más adelante

Aún sin fecha; se agradecen comentarios.

- Código de tiempo (LTC / código de tiempo MIDI) para seguir un vídeo o un espectáculo de luces
- Varios operadores en un mismo espectáculo (proyecto compartido por la red)
- Grabación de la salida del programa
- **Panorama y tono animados en el tiempo** (un coche que pasa, un avión, el efecto Doppler). Necesita
  un editor de curvas en el tiempo, que todavía no existe
- **Panel lateral movible**: un panel acoplable que también pueda colocarse arriba o abajo de la ventana
  (con una disposición ancha y baja de sus pestañas) o flotar como una ventana propia, por ejemplo en una
  segunda pantalla. Necesitaría una forma de encontrarlo de nuevo y volver a colocarlo, y la posición
  se recordaría entre ejecuciones
- Entradas de micrófono en directo y grabación en un botón
- Plugins de efectos (LV2, VST3, CLAP)
- Sonido multicanal (5.1, 7.1)
- Síntesis de voz, para anuncios provisionales
- Un segundo ordenador sincronizado, listo para tomar el relevo
- Control directo de la iluminación (Art-Net, DMX)
- Varias pantallas, mapping de vídeo, NDI
- Cronómetro del espectáculo y foto adjunta a un cue
- Comparación de dos versiones de un proyecto
- Modo concurso con pulsadores
