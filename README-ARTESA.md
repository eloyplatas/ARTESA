# Artesa

Artesa es una versión personal del DAW **Ardour** (GPL-2.0-or-later), pensada para Linux:
grabación de bandas y solistas, mezcla, mastering y producción electrónica, con soporte
nativo de **JSFX** (efectos JS de REAPER) y un **servidor MCP** para controlarla con IA (Claude).

Base: Ardour `master` (commit upstream `1d4d45a`, 21 de diciembre de 2026, posterior a 9.12). Este repositorio es
autónomo: el primer commit contiene el código de Ardour tal cual y los siguientes, los cambios
de Artesa. La versión base (9.11) está fijada en `wscript` (`ARTESA_BASE_VERSION`), así que
no hacen falta etiquetas de git: funciona tanto con `git clone` como con «Download ZIP».

Logo: una artesa gallega (recipiente de madera con cuatro patas y tapa en el que se amasa el
pan) en la que se amasa la música. Fuentes SVG en `tools/artesa/logo/`.

Manual de usuario completo, en inglés: [`doc/Artesa-User-Manual.pdf`](doc/Artesa-User-Manual.pdf).
Se genera desde [`doc/manual/`](doc/manual/).

## Compilar (Debian 13 «trixie»)

```sh
git clone https://github.com/eloyplatas/ARTESA.git artesa
cd artesa

sudo apt-get install python-is-python3 build-essential git ccache pkg-config gettext \
  libboost-dev libasound2-dev libjack-jackd2-dev libglib2.0-dev libglibmm-2.4-dev \
  libsigc++-2.0-dev libcairo2-dev libcairomm-1.0-dev libpango1.0-dev libpangomm-1.4-dev \
  libatk1.0-dev libgdk-pixbuf-2.0-dev libx11-dev libxext-dev libxrandr-dev libxinerama-dev \
  libsndfile1-dev libsamplerate0-dev libfftw3-dev libaubio-dev librubberband-dev \
  vamp-plugin-sdk libcurl4-gnutls-dev libarchive-dev liblo-dev libxml2-dev libusb-1.0-0-dev \
  lv2-dev libserd-dev libsord-dev libsratom-dev liblilv-dev libsuil-dev libogg-dev \
  libflac-dev libvorbis-dev libopus-dev libreadline-dev libwebsockets-dev libfreetype-dev \
  libfontconfig-dev libjpeg-dev libpng-dev libtag-dev itstool python3-libxml2

CC="ccache gcc" CXX="ccache g++" ./waf configure --program-name=Artesa \
    --with-backends=alsa,jack --no-lrdf --no-nls --no-phone-home \
    --freedesktop --optimize --prefix=/opt/artesa
./waf build -j$(nproc)
./gtk2_ardour/ardev            # ejecutar desde el árbol de compilación
sudo ./waf install             # o instalar en /opt/artesa
```

En otras distribuciones los nombres de los paquetes cambian (p. ej. `libtag1-dev` en
sistemas más antiguos); waf indica en el `configure` qué librería falta.

Los nombres quedan separados de Ardour: ejecutable `artesa-9.x`, lanzador `artesa9`,
`artesa9.desktop`, carpeta de configuración `~/.config/artesa9`.

## Qué se ha quitado

- **Windows y macOS**: backends PortAudio y CoreAudio, VST de Windows (FST/vstwin),
  interfaz HWND de VST3, proyectos MSVC, scripts de empaquetado de Windows.
  `libs/fst` se conserva solo por los escáneres de VST2/VST3 de **Linux** (necesarios para yabridge).
- **SoundCloud** (subida al exportar) y **Freesound** (búsqueda/descarga en el navegador de ficheros).
- **Avisos y actualizaciones**: anuncios, pingback, pantalla «nag» al exportar.
- **Descargas**: descarga de librerías y de sesiones demo.
- **Importar sesiones de Pro Tools** (`libs/ptformat`).
- **Beatbox**, ventanas de prueba/depuración (canvas test, toolbar test, curvetest, evtest, idle-o-meter).
- **Plugins incluidos**: los LV2 de Ardour (a-comp, a-delay, a-eq, a-exp, a-reverb, a-vapor y los instrumentos
  a-fluidsynth y Reasonable Synth) y 22 scripts Lua (los DSP y los que dependían de esos plugins).
  Una pista MIDI necesita un instrumento tuyo para sonar. Los únicos efectos incluidos son los propios de
  Artesa (ver *Previo* y *Pantalla y Reverb IR*).
- **Utilidades sin interfaz**: `headless/`, `luasession/`, `session_utils/`.

## Qué se ha añadido o mantenido

- **Host JSFX con ysfx** (`libs/ysfx`, Apache-2.0, commit `5c3452f` de JoepVanlier/ysfx):
  - Nuevo tipo de plugin `JSFX` (`libs/ardour/jsfx_plugin.{h,cc}`), al mismo nivel que LV2/VST3/Lua.
  - Escaneo rápido de solo cabeceras, sin caché ni proceso externo. Por defecto busca en
    `~/.config/artesa9/jsfx` y en **`~/.config/REAPER/Effects`**, así que los JSFX que ya
    usas en REAPER aparecen sin configurar nada. La ruta se puede cambiar en
    *Preferencias → Plugins → JSFX*.
  - Sliders como parámetros automatizables (los ocultos `-slider` no se muestran), enums como
    desplegables, MIDI de entrada/salida, tempo/compás/transporte, latencia (PDC).
  - Estado completo guardado en la sesión (todos los sliders y los datos de `@serialize`).
    El identificador es la ruta relativa, como en REAPER, así que las sesiones son portables.
  - Presets: los de fábrica (`.rpl` junto al JSFX) y los de usuario (`.rpl` en
    `~/.config/artesa9/presets/jsfx/`).
  - Interfaz `@gfx` (`gtk2_ardour/jsfx_plugin_ui.{h,cc}`): render LICE, ratón, rueda, teclado
    y menús `gfx_showmenu`. Los JSFX sin `@gfx` usan los controles genéricos.
  - Filtro «JSFX» en el selector de plugins, en el selector de instrumentos y en la barra del mezclador.
  - **Uso transparente** (segunda tanda):
    - Los JSFX nuevos, borrados o renombrados aparecen sin reiniciar (se revisa cada 2 s).
    - **Recarga en caliente**: al guardar el `.jsfx` (o un `.jsfx-inc` incluido) en tu editor,
      las instancias abiertas se recompilan en ~1 s y conservan el estado. También hay botón
      *Reload* en la ventana `@gfx`. Si cambian los pines o el número de sliders, no se recarga
      y se avisa en el Log (hay que volver a insertar el plugin).
    - Los JSFX aparecen en el *Plugin Manager*.
    - Los sliders ocultos (`-slider`) no salen en la interfaz genérica, pero sí se pueden automatizar.
    - Ventana `@gfx`: escala HiDPI (sigue la escala de la interfaz), `gfx_setcursor`,
      arrastrar y soltar ficheros (`gfx_getdropfile`), y los clics rápidos y dobles clics ya no se pierden.
    - Rutas: `import` busca desde la carpeta raíz donde se encontró el JSFX. `Data` es la
      carpeta hermana `Data` si la raíz se llama `Effects` (como en REAPER), o `<raíz>/Data` en otro caso.
    - Protección: si un JSFX produce inf/NaN, ese bloque se silencia y se avisa una vez en el Log.
      Así no se rompe el bus ni los medidores.
- **Servidor MCP para IA** (`libs/surfaces/mcp_http`): **apagado por defecto**. Se enciende y apaga
  con *Edit → MCP Server for Claude* (o en *Preferencias → Control Surfaces*), y recuerda el
  estado. Punto de acceso: `http://127.0.0.1:4820/mcp` (solo escucha en esta máquina). Admite el
  tipo `jsfx` para listar e insertar plugins, y añade más de 60 herramientas propias de Artesa al
  centenar de Ardour (ver *Conectar Claude (MCP)*).
- **Vídeo de Ardour** (restaurado): línea de tiempo de vídeo con fotogramas, monitor de vídeo
  (xjadeo), servidor de vídeo (harvid), abrir vídeo e importar su audio, exportar a fichero de
  vídeo, bloqueo de regiones a vídeo y la página *Preferencias → Video*. Necesita los programas
  `harvid` y `xjadeo` (en Debian: `sudo apt install harvid xjadeo`) y `ffmpeg`. Si no están los
  `ffmpeg_harvid`/`ffprobe_harvid` del paquete de Ardour, Artesa usa el `ffmpeg`/`ffprobe` del sistema.
- **Superficies de control y página Cue de Ardour**: se conservan todas las superficies (Mackie,
  OSC, Generic MIDI, Push 2, Launchpad, FaderPort, Console1, US-2400, web surfaces…; Maschine 2
  con `--maschine`) y la página de clips/triggers estilo Ableton («Cue»), igual que en Ardour.
- **Analizador en tiempo real** (RTA), **time-stretch StaffPad**, **Rubber Band** y
  **efectos por región**: forman parte del núcleo de Ardour y se mantienen activos.
- Identidad propia: nombre, icono, pantalla de bienvenida y temas `*-artesa.colors`.

## Página Cue (clips)

Además de lo que trae Ardour, la página Cue de Artesa tiene:

- **32 escenas** (Ardour tiene 16): de la A a la Z y de la AA a la AF. Las sesiones guardadas con
  16 se abren con el resto de filas vacías.
- **Tempo y compás por escena:** clic derecho en el botón de una escena → *Scene Tempo and
  Meter…*. Al lanzar la escena (con el ratón, un controlador o MCP), el tempo y el compás
  cambian **donde entran sus clips**, y no antes: lo que suena sigue en su sitio hasta ahí. El cambio
  queda en el mapa de tempo; si se vuelve atrás y se lanza otra escena, los que venían después se
  quitan. Los marcadores Cue de una escena con tempo ponen el suyo en el mapa, y se mueven o se borran con
  el marcador (con *Play Cues* apagado, no). El tooltip del botón muestra el tempo y el compás.
- **Grabar los clips en el arreglo:** botón *Rec Clips* en la barra de transporte (junto a *Rec
  Cues*, si están visibles los controles de Cue) o *Transport → Record Clips to Arrangement*. Con
  la sesión grabando, lo que suena en cada pista desde la página Cue queda anotado y, al parar el
  transporte, se convierte en regiones en esa pista: el clip repetido mientras sonó, cortado donde
  paró, con su ganancia. Los clips de audio que se estiran al tempo se estiran también en el arreglo
  (con Rubber Band). Se deshace de una vez (*record clips*). No hace falta armar pistas: basta con
  activar la grabación global.
- **Motor de clips corregido:** los loops MIDI y los grabados no se retrasan con las vueltas; *Stretch* no se
  come el ataque con búferes pequeños; el último clip que se lanza es el que entra, y *Stop* anula también
  el que espera; *Repeat* y *Gate* repiten bien en cualquier cuantización; al grabar en una casilla, los
  canales quedan alineados y caben los compases pedidos (*hasta parar*, el último compás que quepa en
  `max-audio-clip-duration`, 120 s con la cuenta atrás), y el clip entra en bucle sin silencio.
  - *Tempo y duración:* si el nombre lleva el tempo («break 174bpm»), manda ese, con cualquier número de
    pulsos; los loops de más de 140 BPM ya no se toman por golpes sueltos.
  - *Copias:* un clip copiado a otra casilla, o llevado desde la línea de tiempo, es independiente.
  - *Lanzamiento:* *Legato* entra en el mismo punto en audio y MIDI; la cuantización por compases aguanta los
    cambios de compás; un loop corto sigue sonando mientras espera a otro con cuantización más larga; lo que
    se carga sobre un clip que suena entra al acabar la vuelta.
  - *MIDI:* un clip no envía programas que nadie ha pedido, el mapa de canales funciona también hacia el canal 1,
    y editar mientras suena no deja notas colgadas.
  - *Ventana Cue:* los extremos del clip se ajustan a los pulsos, el editor abre mostrando el clip entero,
    las opciones de seguimiento caben en pantalla y vaciar varias casillas pide confirmación. Lo que se hace a
    un clip se puede deshacer al volver a seleccionarlo.
  - *Tempo y bucle:* si se cambia el tempo mientras suenan clips, siguen a compás; los clips MIDI que no caben en
    el bucle del transporte dan la vuelta como los de audio.
  - *Escenas:* un clip con *Legato* espera a su escena, y los de *Toggle*, *Gate* y *Repeat* ya no se paran al
    lanzarla con el transporte parado y latencia.
  - *Pistas:* los pads aprendidos por MIDI van con su pista, y los clips de una pista duplicada son suyos.
  - *Rec Clips* pone en el arreglo lo que sonó, aunque la casilla haya cambiado, y sigue los cambios de tempo.
  - *Grabar en una casilla:* funciona con el bucle del transporte en marcha; la primera vuelta suena entera
    también con latencia; una nota tocada un pelo antes del compás entra en el compás; el final se funde con lo
    que sonaba justo antes del principio, así que un sonido sostenido no tiene costura; si cambia el tempo
    mientras se graba, el clip conserva sus compases.
  - *Estirado:* un clip que ya va al tempo de la sesión suena tal cual, sin pasar por el estirador; los demás
    siguen el tempo aunque cambie a mitad de la vuelta, y un sonido sostenido da la vuelta sin corte. Con sonidos
    sostenidos, mejor *Mixed* o *Smooth* que *Crisp*.
  - *Sin chasquidos* al lanzar, cambiar o parar un clip en mitad de un sonido.
  - *Casillas:* lo que se vacía **o se reemplaza** (con otro fichero, un arrastre, un *bounce* o un *warp*) se recupera
    con sus ajustes: clic derecho → *Bring Back* (hasta cerrar la sesión; guarda el último). Un fichero o un clip que
    no vale para la pista se rechaza con un aviso; uno estéreo en una pista mono se mezcla.
  - *Cabezal y exportación:* ir a cualquier punto suena igual que haber tocado desde el principio (qué clip, en qué
    vuelta y qué viene después), y exportar un trozo da lo mismo que ese trozo de la exportación entera, esté donde
    esté el cabezal. Un clip estirado puede variar un milisegundo hasta su siguiente vuelta.
  - *Marcadores Cue y escenas:* un marcador actúa en su muestra exacta, también justo en el compás en que un loop da la
    vuelta. *Gate* y *Repeat* lanzados por una escena suenan las veces que dice *Follow Count* (nadie los va a soltar);
    lanzar otra vez la misma escena no corta la cuenta.
  - *Más del lanzamiento:* pulsar otra vez un *Toggle* que espera lo anula; un clip en su parte de silencio cede a tiempo al
    siguiente; *Retrigger* sigue sonando hasta que le toca; *Repeat* de 1/4 dura una negra también en 7/8; lo que se carga
    sobre un *Gate* o un *Repeat* sostenidos entra en la vuelta siguiente.
  - *La ventana cabe en una pantalla de 1366 píxeles:* las letras de las escenas se desplazan con las pistas, y el
    editor del clip ya no la hace crecer. *Rec Cues*, *Rec Clips* y *Play Cues* se ven de serie.

  Se prueba con
  `libs/ardour/test/artesa_clips_test.sh`, que mide el motor muestra a muestra con búferes de 64, 256 y 1024.
- **Separar stems de un clip:** clic derecho en un clip de audio → *Separate Stems…*. Los stems se
  colocan en la misma fila, en pistas nuevas agrupadas, con los ajustes de lanzamiento del clip
  original (estilo, cuantización, acciones de seguimiento, estirado y número de pulsos).
- **Warp a la rejilla por transitorios:** clic derecho en un clip de audio → *Warp to Grid
  (Transients)…*. Encuentra los ataques (con el detector de Ardour y uno de energía propio,
  comprobando cada ataque en la forma de onda) y lleva cada uno a la línea de rejilla más cercana
  (1/8, 1/16 o 1/32, según el número de pulsos del clip), con una fuerza de 0 a 100 %. Corta el clip
  en cada ataque y estira cada trozo por separado con Rubber Band (motor R3), como el modo *Beats* de
  Live, así que cada golpe empieza justo en su sitio y el clip conserva su longitud. Los primeros 8 ms de cada ataque se
  copian tal cual, sin estirar. Escribe un
  fichero nuevo; *Unwarp* (en el mismo menú) devuelve el original mientras Artesa siga abierto.
- **Cuantizar clips MIDI, con swing:** clic derecho en un clip MIDI → *Quantize and Swing…*. Rejilla
  de 1/4 a 1/32 (también tresillos), fuerza de 0 a 100 % y swing de 50 % (recto) a 75 %, como en una
  MPC: 66 % es sensación de tresillo. Se puede probar con el clip sonando y cada cambio se deshace
  con Ctrl+Z. El swing no se acumula: volver a cuantizar con otro valor lo sustituye. Una nota
  adelantada al primer tiempo de la vuelta siguiente pasa al principio del clip. Si las notas también
  se usan en el arreglo o en otra casilla, el clip recibe antes su propia copia.

## Carriles de tomas (comping)

*Track → Show/Hide Take Lanes*, o clic derecho en la cabecera de la pista → *Take Lanes*. Cada toma
aparece en un carril bajo su pista, y la pista es el resultado (*comp*).

- **Elegir un trozo:** arrastra con el ratón sobre el carril de la toma. Ese trozo pasa a la pista en
  el lugar de lo que hubiera, con fundidos cruzados de 10 ms de potencia constante. Respeta el *snap*.
  Doble clic: la región entera. Botón *Use*: la toma entera. Todo se deshace con Ctrl+Z.
- Lo que está en uso se ve en cada carril con el color de la pista.
- **Grabar:** con los carriles encendidos, cada pasada de grabación (también cada vuelta en bucle) crea
  un carril nuevo. En la pista queda la última.
- **Material que ya tenías:** al encenderlos por primera vez, las regiones superpuestas de la pista se
  reparten en carriles. *Make Takes from the Comp's Layers* lo repite cuando quieras.
- **Varias pistas a la vez** (batería, banda): si están en un grupo activo que comparte la selección,
  elegir en una elige lo mismo en las demás, con las tomas grabadas en la misma pasada.
- Clic derecho en un carril: escuchar la región, renombrar o quitar la toma, o guardar el comp actual
  como una toma nueva.
- Funciona con audio y con MIDI. En MIDI no hay fundidos, y las notas son las mismas en la toma y en el
  comp: si editas una nota en un sitio, cambia en el otro.
- Las tomas son *playlists* normales de Ardour: la sesión se abre igual en otra versión. Las
  operaciones que mueven toda la línea de tiempo (insertar tiempo, *ripple*) no las mueven.

## Marcadores de warp y cuantizar audio

Mover golpes o notas dentro de una región de audio, sin cortarla: se arrastra un marcador, el sonido que tiene
debajo va con él y se estira lo que hay hasta el marcador de cada lado. Los bordes de la región no se mueven.

- **Poner un marcador:** Mayús+W, en el punto de edición (*Region → Add Warp Marker*). Solo pone la marca.
- **Moverlo:** arrastra la pestaña naranja de arriba. Se ajusta a la rejilla si está activada, y dice cuánto se
  mueve y cuánto se estira cada lado.
- **Corregir a qué sonido apunta:** Mayús+arrastrar. El audio de ese punto se queda donde se oye.
- **Clic derecho en la pestaña:** llevarlo a la rejilla, devolverlo a su sitio o quitarlo (también Mayús+clic derecho).
- ***Region → Quantize Audio…*:** busca los ataques, les pone marcadores y los lleva a la rejilla, con *swing*, fuerza y
  un límite para no tocar los que estén lejos. También puede solo poner los marcadores, o cuantizar los que ya hay.
- ***Region → Remove Warp Markers*:** el audio vuelve a ser, muestra a muestra, el original.

**Varios micros:** las regiones de un grupo de pistas que comparte la selección (o las seleccionadas), si tienen la misma posición
y duración, se mueven a la vez y se estiran en un solo proceso para que sigan en fase. En *Listen to* se elige en cuál buscar los ataques.

**Cómo suena:** los primeros 12 ms de cada marcador y los últimos momentos antes del siguiente son el original sin tocar; el resto
lo hace Rubber Band R3. Un golpe que esté dentro de un tramo muy estirado y **sin marcador propio** se emborrona: ponle uno.

- El original no se toca. En la carpeta `warp` de la sesión solo se guardan los tramos estirados; si se borra, se
  rehacen al abrir la sesión. *Clean-up Unused Sources* quita los que ya no se usan.
- Un tramo se puede estirar o encoger hasta 8 veces, y los marcadores tienen que estar a 10 ms o más.
- Ardour no puede abrir las regiones con marcadores. Para llevártelas, consolídalas antes con *Bounce*.
- El código está en `libs/ardour/artesa_warp.cc` y `gtk2_ardour/artesa_warp_ui.cc`.

## Ajustar notas a una escala (Fit to Scale)

Lleva a una escala notas MIDI ya escritas y, si quieres, las transpone por grados de ella.

- **Dónde está:** *Region → MIDI → Fit to Scale…*; clic derecho en una nota, en un clip MIDI de la página Cue o en el fondo
  de su editor. Actúa sobre las notas seleccionadas o, si no hay ninguna, sobre todas.
- **Escala:** al abrir sale la de la pista (o la de la sesión, si la pista no tiene).
- **Notas que no están en ella:** a la más cercana (a la misma distancia, la de abajo), abajo, arriba o dejarlas.
- **Mover por grados:** 2 es una tercera, 7 una octava en las escalas de siete notas; en negativo, hacia abajo. Las notas que se dejan
  fuera de la escala conservan su distancia a la nota de abajo.
- **Notas que coinciden:** si dos quedan en el mismo tono, canal y momento, se quita una; si una empieza antes de que acabe la otra,
  la primera se acorta. El diálogo dice cuántas cambian, desaparecen o se acortan antes de aplicar.
- **Un grado arriba o abajo sin diálogo:** acciones *Transpose Up/Down (step of the scale)*, para las notas seleccionadas y con la escala de
  la pista. No traen tecla: se asignan en *Window → Keyboard Shortcuts*.

Un clip cuyas notas también se usan en el arreglo recibe antes su propia copia. El código está en `libs/ardour/artesa_scale.cc` y
`gtk2_ardour/artesa_scale_ui.cc`.

**Corregido de Ardour:** *Key Enforcement → nearest* elegía siempre la nota de arriba; a *Harmonic Minor* le faltaba la quinta;
*Hungarian Minor* tenía otras notas; una tonalidad copiada perdía sus notas. Las sesiones que ya usaran esas dos escalas guardan las
notas antiguas: vuelve a elegir la escala en la pista.

## Consola (ConsoleMC, ConsoleR y ConsoleX3)

Las consolas de Airwindows (Chris Johnson, licencia MIT), integradas en **todas las pistas, los buses y el máster**: la suma y la
tira de canal de cada una (EQ, compresor, filtros y saturación).

El modelo se elige para toda la sesión con el selector *Console* de la barra de transporte, también mientras suena (con un fundido
corto). También está en *Transport → Console Summing* (se le pueden poner atajos, para comparar) y en *Session → Properties → Console*.
Se guarda con la sesión. Para que las sesiones nuevas empiecen con un modelo, elígelo y usa *Session → Properties → Misc → Defaults*.

| Modelo | Suma | Controles de cada canal |
|---|---|---|
| Off | Digital normal, idéntica bit a bit a la de siempre | |
| ConsoleMC | Recoge los graves y colorea en los buses y el máster. A 96 kHz realza además los agudos | Graves, medios (solo realza) y agudos, que saturan al subir. En el máster, solo el nivel *Master* |
| ConsoleR | Hace interactuar las pistas. Cada canal satura siempre un poco | Pasa-altos, compresor, drive y tres picos con frecuencia y Q (solo realzan) |
| ConsoleX3 | Hace interactuar las pistas; una sola queda casi intacta | Entrada, *More* (saturación), compresor/expansor, cuatro bandas (realzan y cortan), pasa-altos y pasa-bajos |

### Tira de canal

Botón *MC EQ*, *R EQ* o *X3 EQ* en cada canal del mezclador, azul cuando hay algo ajustado. Abre el panel, que sigue a la pista
seleccionada. También en *Window → Console Channel Strip…*. Con la consola en Off el botón dice *Console*, atenuado, y al pulsarlo se
elige el modelo.

- **Cada canal guarda ajustes separados para cada modelo.** Al volver a un modelo, vuelven los suyos.
- *In* (o Ctrl+clic en el botón del mezclador) oye el canal como si todo estuviera por defecto.
- Con el botón derecho se copian, pegan y borran ajustes, en todas las pistas seleccionadas si la pista es una de ellas.
- Todos los controles se automatizan (*A → Processor automation → Console*), y admiten moduladores y MIDI Learn.
- La curva es la de los filtros y el EQ con una señal débil. Las frecuencias que se muestran están medidas a 48 kHz y son aproximadas.
- **Dónde está:** después de los plugins y antes del fader. En ConsoleMC va después del fader, como en el original, así que el fader
  empuja la saturación. En el máster va antes de los plugins, para que un limitador siga siendo lo último.
- Bounce, Freeze y exportar la incluyen. Mientras una pista está congelada, sus controles no actúan.

### Suma

- **Cómo funciona:** cada canal se deforma con una curva después del fader, el paneo y el mute, y el bus al que llega la deshace
  tras sumar. Con una sola pista casi se anula; con varias aparece el efecto.
- **Los puertos nunca llevan la curva.** Una pista puede ir a la vez al máster y a una salida física o a JACK sin que allí se oiga, y
  los stems salen sin ella. Por eso, al sumarlos no dan exactamente el máster. La tira de canal sí está en los puertos y en los stems,
  como cualquier plugin: también la saturación de ConsoleR y el recorte de graves de ConsoleMC.
- **Buses:** suman a través de la consola y vuelven a entrar en ella al ir al siguiente. Lo que llega por un envío de efectos se
  suma aparte, sin codificar. Lo que llega de fuera (una entrada física, otro cliente JACK) cuenta como un canal más.
- Grabar un bus en una pista graba la señal de ese bus sin la curva. La sección de monitor y las reverbs surround no la usan.
- No añade latencia.
- **CPU:** por canal estéreo a 48 kHz, medido en un servidor: con los controles por defecto, 0,25 % de un núcleo (X3) o 0,5 % (R y MC); con
  todo en uso, hasta 0,8 % (R), 1,1 % (MC) o 1,3 % (X3). En Off, nada.
- Si a un bus llega a la vez algo de fuera y pistas de Artesa, todo lo de ese bus cuenta como un solo canal.

### Diferencias con los plugins

El sonido es el mismo (diferencia por debajo de 10⁻⁵, con ajustes al azar, a 44,1, 48, 96 y 192 kHz), salvo por esto:

- El fader y el paneo son los de la pista. Un bus tiene una sola tira, no una a la entrada y otra a la salida.
- El compresor de ConsoleR mira 64 muestras cada vez, no el tamaño del búfer: lo exportado suena como lo que se oía. En los buses y
  en el máster mide la señal ya decodificada.
- El de ConsoleX3 no reinicia un límite con cada búfer.
- *More* y el umbral de ConsoleX3 y el EQ de ConsoleMC se mueven sin clics.

El código está en `libs/ardour/artesa_console*.cc` y `gtk2_ardour/artesa_console_window.cc`.
`libs/ardour/test/artesa_console_test.sh` lo compara con los plugins originales y exporta una sesión real con pistas, un bus, faders,
mute, ajustes, automatización, freeze, salidas físicas y cambios de modelo en marcha.

## Referencia A/B

*Window → Reference A/B…*. Compara la mezcla con temas terminados. Si la sesión tiene referencias, en
la barra de transporte aparece el botón *Ref A/B*; también está en *Transport → Mix / Reference (A/B)*,
a la que se le puede poner un atajo.

- La referencia ocupa el lugar de la salida del máster: **no pasa por sus plugins ni por su fader**, y
  la sección de monitor sí se aplica a las dos. **Nunca se exporta.**
- **Misma sonoridad:** mide la mezcla (LUFS integrado) mientras suena y ajusta la referencia a ese nivel.
  Hasta que no has reproducido unos segundos de mezcla, no hay ajuste. *Measure the mix again* empieza
  la medida de cero, por ejemplo tras cambiar mucho la mezcla. Nunca sube la referencia por encima de
  0 dBTP; si haría falta, lo avisa.
- Varias referencias por sesión, cada una con su *trim* y su tramo en bucle (por ejemplo, el
  estribillo). La sonoridad se mide en ese tramo.
- Suena por su cuenta, o siguiendo la posición del transporte.

## Igualar el loudness (Match Loudness)

*Track → Match Loudness…* (pistas seleccionadas), *Region → Gain → Match Loudness…* (regiones seleccionadas) o
*Window → Match Loudness…*. Mide el loudness integrado (LUFS, ITU-R BS.1770-4) y el pico real de cada una, enseña la
ganancia que necesita y cómo quedaría, y la aplica.

- **Qué:** regiones, pistas enteras o **ficheros de audio sueltos**, sin meterlos en la sesión.
- **Objetivo:** un valor en LUFS (*Bring to*) o el loudness de una de ellas (*Match to*). Con *Same gain for all* todas
  reciben la misma ganancia: la más fuerte llega al objetivo y se conserva el equilibrio entre ellas.
- **Pico máximo** en dBTP: la ganancia se queda corta antes de pasarlo (o solo avisa, a elegir). La ventana dice
  hasta qué valor pueden llegar todas sin pasarse, y *Use it* lo pone. No limita ni comprime.
- **En pistas se mide:** el audio con el trim, antes de los plugins, y se aplica a las regiones (todas con la misma
  ganancia: no cambia el equilibrio entre ellas) o al trim; o **lo que sale de la pista**, con plugins, fader y panorama
  (sirve también para buses y pistas MIDI), y se aplica además al fader. Si se aplica antes de los plugins, un compresor
  cambia el resultado: la ventana vuelve a medir, y se puede repetir.
- **En ficheros** escribe copias en el mismo formato, con sus metadatos (los MP3 y similares, a WAV de 24 bits; los de
  16 bits, con *dither*). Los originales no se tocan y nunca se sobrescribe nada.
- *Revert* deshace lo último. La ganancia de las regiones también se deshace con Ctrl+Z.
- Un sonido de menos de 0,4 s no tiene loudness según la norma: se da un valor aproximado y se avisa.
- Una pista mono da 3 LU menos que el mismo audio repetido en los dos canales de un fichero estéreo.

## Guardar la salida en directo a disco

*Session → Save Live Output to Disk…* (**Ctrl+Alt+B**), como *Save live output to disk (bounce)* de
REAPER. Graba en un fichero, en tiempo real, todo lo que sale del bus máster: lo que tocas, los
movimientos de faders, los clips, las colas de los efectos… también con el transporte parado.

- **Empezar:** elige carpeta, nombre y formato y pulsa *Start*. **Terminar:** la misma opción del menú,
  el mismo atajo, o un clic en el tiempo que aparece en la barra de transporte.
- **Formatos:** WAV (pasa solo a RF64 si supera 4 GB), Wave64, AIFF, CAF, FLAC, Ogg Vorbis, Opus y MP3;
  16/24 bit o 32 bit flotante, o la tasa de bits. Frecuencia de la sesión u otra. Mono, estéreo o todos
  los canales del máster.
- ***Save output only while playing or recording*:** se salta el tiempo con el transporte parado.
- ***Stop saving output on first stop*:** termina el fichero la primera vez que paras.
- ***Do not save when below…*:** solo guarda cuando hay señal por encima de un nivel; se pausa si el
  silencio dura más de lo indicado.
- Lo que se salta con estas opciones **no deja hueco** en el fichero (igual que en REAPER).
- **Marcadores y regiones** de la sesión como marcas dentro del fichero (solo WAV): todos, solo
  marcadores, solo regiones, o solo los que empiezan por `#`.
- **Nombre con variables:** `$project`, `$session`, `$date`, `$time`, `$datetime`, `$year`, `$month`, `$day`,
  `$hour`, `$minute`, `$second`, `$tempo`, `$user`. Nunca sobrescribe: si el fichero existe, añade `-2`, `-3`…
- Los WAV, AIFF, CAF y Wave64 se actualizan cada segundo: se pueden abrir mientras se graban y sobreviven a un cuelgue.
- Graba **la mezcla**, aunque en ese momento estés oyendo una referencia A/B. No incluye la claqueta ni la sección de monitor.

## Ableton Link

Botón **Link** en la barra de transporte (o *Transport → Ableton Link*): tempo y compás compartidos por la red local con Ableton Live,
apps de iPad, otros Artesa y cualquier programa o aparato con Link. Con otros conectados, el botón muestra cuántos hay. Se guarda con la sesión.

- **Arranque a compás:** si hay otros, la reproducción espera hasta que su compás coincide con el del cabezal (el botón parpadea). Con clic
  derecho se elige pulso, compás, 2 o 4 compases. Vale también para lanzar escenas y clips de la página Cue.
- **Tempo:** lo cambia cualquiera. Al activar Link con otros ya conectados, **la sesión toma su tempo**. El tempo de una escena se manda a todos.
- **Tempo en marcha:** el cambio entra en el siguiente pulso y se recupera en el posterior. Al parar, la sesión vuelve a tener un solo tempo, el
  último, salvo que hayas grabado: entonces los cambios se quedan en el mapa de tempo, porque lo grabado va con ellos.
- **Sesiones con cambios de tempo propios:** manda Artesa. Al reproducir, envía su tempo y no sigue el de los demás.
- ***Start and Stop with the Others*** (clic derecho): arrancar y parar a la vez. Desactivado de fábrica, porque otro equipo podría parar una grabación.
- **Deriva entre relojes:** se corrige con una variación de velocidad de hasta el 0,3 %, normalmente mucho menos. Si el desfase pasa de 25 ms (por ejemplo, al unirse a
  otros que ya tocan), vuelve a esperar al compás; nunca mientras graba.
- El audio de la línea de tiempo no se estira al cambiar el tempo. Siguen el tempo la claqueta, el MIDI y los clips de Cue con *Stretch*.
- En pausa con sincronía externa (MTC, MIDI Clock, JACK), y no actúa al exportar ni con varispeed.
- Usa multidifusión UDP en el puerto 20808: si no aparece nadie, mira el cortafuegos y que estéis en la misma red.

Código: `libs/ardour/artesa_link.cc` y `gtk2_ardour/artesa_link_ui.cc`; la biblioteca está en `libs/ableton_link/`.

De paso se arregla un fallo que venía de Ardour: si el tempo cambiaba mientras sonaba un clip de audio, sus vueltas siguientes entraban fuera de tiempo.

## Delta y bypass igualado en volumen

Dos botones en la ventana de cualquier plugin que tenga entrada de audio:

- **Delta:** solo lo que el plugin cambia (su salida menos su entrada). Sirve para oír lo que quita un
  de-esser, un compresor o un EQ.
- **Matched Bypass:** la entrada del plugin, pero con la **sonoridad de la salida**, para juzgar el sonido
  y no el volumen. Mide con ponderación K (como los LUFS) en los últimos segundos y sigue los cambios.
  Necesita unos 0,4 s de señal; con la ventana abierta ya va midiendo.

La entrada se retrasa lo mismo que la latencia del plugin. Si un plugin declara mal su latencia, el
delta no se cancela: corrígela con el botón de latencia de su ventana. En el mezclador, el nombre del plugin lleva
delante `Δ` o `≈` mientras están activos. Son solo para escuchar: **no se guardan ni se exportan** (ni entran en Bounce
ni Freeze), pero lo que se guarde con *Save Live Output* sí es lo que se oye.

## Oversampling por plugin

Botón *OS* en la ventana de los plugins **JSFX y VST3** con entrada de audio. Hace trabajar al plugin a 2x o 4x la frecuencia de la
sesión, para que los armónicos que añade no vuelvan como aliasing. Apagado por defecto.

- **Para qué:** distorsión, saturación, clippers y compresores rápidos sin oversampling propio. En ganancia, delays o respuestas a
  impulso no aporta nada, y si el plugin trae el suyo suele ser mejor ese.
- **2x o 4x:** hasta 192 kHz como máximo. Con sesiones a 96 kHz solo hay 2x.
- **Only for export:** 1x al reproducir y el factor elegido al exportar, y también en Bounce y Freeze. Lo exportado puede sonar algo
  distinto de lo que se oye al mezclar.
- **Coste:** la CPU del plugin se multiplica por el factor. Añade 69 muestras de latencia a 2x y 77 a 4x (1,4-1,75 ms a 44,1 y 48 kHz),
  que se compensan junto con la del plugin.
- Filtros de fase lineal, planos hasta 20 kHz a 44,1 kHz. El sidechain pasa por los mismos, y los puntos de automatización de los VST3
  y el MIDI se escalan. Se guarda con la sesión.
- Si un plugin no acepta esa frecuencia, sigue a 1x y se avisa en el registro.
- No está en los efectos por región, ni en LV2, VST2 y Lua, ni para la cadena entera.

El código está en `libs/ardour/artesa_oversampler.cc` y `libs/ardour/plugin.cc`.

## Escuchar una pista sin sus plugins (botón FX)

Botón **FX** en cada canal del mezclador (pistas, buses y máster), también en la tira del editor. Quita de golpe todos los plugins y los
devuelve, **con el volumen igualado**, para comparar con y sin ellos.

- **Tecla:** Ctrl+Mayús+B, para las pistas seleccionadas (*Track → Bypass Plugins of Selected Tracks*). El botón también actúa sobre toda
  la selección si la pista está en ella.
- **Clic derecho:** activar o no *Match Volume* (vale para todas las pistas), y quitar o devolver los plugins de todas a la vez.
- **Igualado:** mide la sonoridad (ponderación K) de la pista con y sin plugins mientras suena, y ajusta la versión *sin*. La primera vez necesita
  0,4 s de señal; empieza a medir al poner el ratón encima. El valor se ve en el texto de ayuda y se guarda con la sesión.
- Los plugins siguen funcionando por detrás: el cambio es inmediato, sin clics y sin mover la latencia. No ahorra CPU.
- No se quitan los envíos, los inserts, el fader ni el instrumento de una pista MIDI (ni lo que haya delante de él).
- **Lo que oyes es lo que se exporta:** con el botón en *FX off*, la exportación y el *Bounce* también salen sin plugins, con la ganancia medida.
- La versión sin plugins puede tener picos más altos a igual sonoridad, y saturar si el máster va muy justo.

El código está en `libs/ardour/artesa_fx_bypass.cc` y `gtk2_ardour/artesa_fx_bypass_button.cc`. Claude: `tracks/bypass_effects`.

## Moduladores

*Window → Modulators…*, o el botón *Mod* de la ventana de un plugin. Mueven parámetros solos, alrededor
del valor que tengan. **No tocan ese valor ni la automatización**: el mando se queda donde lo pusiste y
los dos se suman.

- **LFO:** seno, triángulo, sierra, cuadrada (con ancho), *Sample & Hold* y aleatorio suave.
- **Steps:** patrón de 1 a 64 pasos que se dibuja con el ratón, con *glide*.
- **Envelope:** ADSR que arranca con las notas de una pista MIDI, con el nivel de una pista o con el tempo.
- **Follower:** sigue el nivel de una pista (por ejemplo, el bombo).
- **Macro:** un solo mando para muchos parámetros.

Velocidad pegada al tempo (de 1/32 a 8 compases, con puntillo y tresillo) o libre en Hz. Con el transporte
en marcha, la fase depende de la posición, y el azar es siempre el mismo: una exportación suena igual cada vez.

**Destinos:** cualquier parámetro automatizable de un plugin, fader, trim, nivel de envío, panorama y anchura.
Se añaden desde un menú o con *Add last parameter moved*. Cada uno tiene su cantidad (−100…100 % del
recorrido), y varios moduladores pueden mover el mismo parámetro. Se guardan en la sesión.

- La resolución es de 64 muestras (1,3 ms a 48 kHz). A los VST3 se les mandan los puntos de cada bloque; los que
  no hacen caso de la posición dentro del bloque se mueven a saltos de un bloque de audio.
- Las pistas a las que escuchan *Follower* y *Envelope* se toman después del fader y **antes del mute**
  (sirve un bombo silenciado), con un bloque de audio de retraso.
- En un *Bounce Track* o *Freeze* solo suena la pista que se renderiza: los que escuchan a otra pista no se
  mueven ahí. En la exportación normal, sí.
- Un preset de plugin guardado mientras se modula puede recoger el valor modulado de ese instante.

## MIDI Learn

Casi cualquier parámetro se puede llevar con un controlador MIDI. No hay que preparar nada: la primera vez
se activa la superficie *Generic MIDI* y, si no escucha a ningún puerto, se conectan todas las entradas MIDI
físicas menos *Midi Through*.

- **Clic derecho → MIDI Learn** en faders, trim, panorama, mute, solo, grabar, envíos, mandos del mezclador y
  la ventana genérica de los plugins. Se mueve el mando y ya está. También vale Ctrl + clic central, como en Ardour.
- **Ctrl+Alt+L** (*MIDI Learn: Last Parameter Moved*): aprende el último parámetro movido, también si se movió en
  la ventana propia de un plugin.
- **Botón *MIDI*** en la ventana de cada plugin: el último movido, o elegirlo en la lista.
- **Botón *MIDI Learn*** en *Modulators*: valor de los Macros, velocidad, envolvente, cantidad de cada destino…

*Window → MIDI Assignments…* muestra todo lo aprendido y deja cambiarlo:

- **Kind:** mando normal, botón que alterna o que mantiene su estado, y mandos sin fin (relativos) en sus cuatro variantes.
- **From / To / Inverted:** la parte del recorrido que cubre el mando, y al revés.
- **Pick up:** el parámetro no se mueve hasta que el mando pasa por su valor, para que no salte. Sin marcar, salta al mando.
- **Forget:** olvidar esa asignación.

Se guarda con la sesión. Cada mando mueve un parámetro, y cada parámetro tiene un mando; para mover varios a la
vez, asigna el mando a un Macro. Si falta un plugin, su asignación queda como *missing* y vuelve con él.

Ardour guardaba lo aprendido en la sesión, pero no lo recuperaba al abrirla. En Artesa está corregido.

## Bounce de pista entera (Bounce Track)

*Track → Bounce Track…*, o clic derecho en la cabecera de la pista (o en una zona vacía de la pista
de audio) → *Bounce Track…*. Funciona con las pistas seleccionadas o con la pista pulsada.

- Renderiza **toda la pista** (desde la primera región hasta el final de la última) a una **pista
  de audio nueva**, justo debajo de la original, con su color y sus conexiones de salida.
- **Con procesado** (por defecto): se renderizan los plugins, el trim y el fader con su
  automatización. Se puede añadir una **cola** (0–60 s, 2 s por defecto) para que no se corten
  reverbs y delays. Sin procesado, se copia el audio tal cual (bit a bit) y la pista nueva hereda
  el fader y el trim.
- El **panorama y los envíos no se renderizan**: la pista nueva conserva la posición del panorama
  (el valor, no su automatización) y las salidas. Si una pista manda a un bus de reverb por envío,
  ese envío hay que volver a crearlo en la pista nueva.
- Las **pistas MIDI** se renderizan siempre a través de su instrumento.
- La pista original se puede **silenciar**, **desactivar** (deja de gastar CPU: para «congelarla») o
  dejar como está. Barra de progreso con *Cancel*.
- El *Freeze* de Ardour (clic derecho en una pista de audio) sigue estando: congela la pista en su
  sitio, solo para audio y sin cola.

## IA: separación de stems (nativa, CPU y GPU)

*Region → Separate Stems...* (clic derecho en una región de audio) separa la región en
batería, bajo, voz y resto, o también guitarra y piano, con **Demucs v4**. Todo es nativo,
en C++, sin Python.

- **Motor**: `libs/artesa_ai`, sobre **ONNX Runtime** cargado en tiempo de ejecución
  (`dlopen`). Artesa compila y funciona sin él. Busca solo:
  - la descarga oficial que hace el propio Artesa (`~/.local/share/artesa/onnxruntime-*`);
  - instalaciones de pip o pipx (`onnxruntime`, `onnxruntime-gpu`…);
  - las del sistema (Debian 13: `sudo apt install libonnxruntime1.21`).
- **GPU si la hay**: en modo *Auto* usa CUDA (NVIDIA), MIGraphX o ROCm (AMD) u OpenVINO
  (Intel), según el ONNX Runtime instalado. Si la GPU falla, sigue en la CPU y lo dice.
  Desde el diálogo se puede descargar el ONNX Runtime oficial para CPU o para GPU NVIDIA
  (CUDA 12).
- **Modelos** (MIT, exportaciones ONNX de demucs-onnx): se descargan desde el diálogo la
  primera vez, a `~/.local/share/artesa/models`.
  - *4 stems rápido* (`htdemucs`, 166 MB).
  - *6 stems* con guitarra y piano (`htdemucs_6s`).
  - *4 stems mejor calidad* (`htdemucs_ft`, 4 redes, unas 4 veces más lento).
- **Proceso**: se hace en segundo plano, con barra de progreso y botón Cancelar. Los stems
  entran como pistas nuevas, alineadas con la región, dentro de un grupo «Stems: …», y la
  región original puede quedar silenciada.
- **Preferencias → AI**: estado del motor, dispositivo, ruta de ONNX Runtime y carpeta de
  modelos.
- **Rendimiento orientativo**: unos 2 s de proceso por cada segundo de audio en una CPU de
  2 núcleos. Con GPU es mucho más rápido.
- `libs/artesa_ai` es la base para futuras funciones de IA. `Runtime` y `Session` son
  genéricos para cualquier modelo ONNX.

### Modelos que se preparan en tu equipo

Además de los Demucs, el mismo diálogo ofrece estos modelos. Se publican como checkpoints
de PyTorch, así que se **preparan** una vez con el botón *Prepare...*: Artesa los descarga de
sus autores y los convierte a ONNX con `share/artesa_ai/prepare.py`. Es el mismo mecanismo que
usan los modelos de IA de *Restore Audio* (ver más abajo): hace falta
`sudo apt install python3 python3-venv`, y el entorno de Python ocupa alrededor de 1 GB y se
crea una sola vez.

| Modelo | Stems | Descarga | Licencia |
|---|---|---|---|
| BS-RoFormer SW (jarredou) | bajo, batería, otros, voz, guitarra, piano | ~700 MB | CC BY-NC-SA 4.0 |
| Mini-BS-RoFormer V2 (HiDolen) | bajo, batería, otros, voz | ~190 MB | CC BY-NC 4.0 |
| Mel-Band RoFormer «deux» (becruily) | voz, instrumental | ~900 MB | CC BY-NC 4.0 |
| Mel-Band RoFormer guitar (becruily) | guitarra, y el resto | ~100 MB | sin licencia publicada |
| DrumSep MDX23C (aufr33 y jarredou) | bombo, caja, toms, hi-hat, ride, crash | ~440 MB | sin licencia publicada |

Todas las licencias son no comerciales o no están publicadas. Sirven para uso personal.

- **BS-RoFormer SW** es el de mejor calidad: en el banco de pruebas Multisong de MVSep saca
  unos 3 dB más que HT-Demucs en voz, bajo y batería. También es el más pesado: en la CPU
  tarda varias veces la duración del audio y usa unos 4 GB de RAM. Con GPU va mucho más rápido.
- **Mini-BS-RoFormer V2** no se puede convertir a ONNX (hace la STFT y las máscaras complejas
  dentro de la red). Artesa lo ejecuta con PyTorch en su propio entorno de Python
  (`run_hf_separator.py`), solo en la CPU.
- **deux** saca la voz y el instrumental de la red, sin restar uno del otro.
- **guitar** saca la guitarra, y «otros» es la mezcla menos la guitarra.
- **DrumSep** es para una pista de batería o un stem de batería, no para una mezcla
  completa. Lo normal es separar primero la batería con otro modelo y luego aplicar DrumSep
  a esa región.

La conversión y el proceso en C++ (STFT, segmentos, solapes, residuo) están verificados
contra el código original en PyTorch, con pesos aleatorios: la diferencia es de 1e-6 a 1e-5.

## Restauración de audio (nativa, CPU)

*Region → Restore Audio...* (clic derecho en una o varias regiones de audio) limpia la
región con una cadena de módulos que se activan por separado. El resultado sustituye a la
región como cualquier operación de región: se deshace con Ctrl+Z y los ficheros originales
se quedan en disco. Todo es DSP propio en C++ (`libs/artesa_restore`), sin dependencias y
sin modelos que descargar.

Los módulos actúan siempre en este orden:

1. **DC / subsónico**: quita el offset de continua y lo que hay por debajo de 5 Hz.
2. **De-clip**: reconstruye las crestas recortadas con A-SPADE (reconstrucción dispersa).
   Solo cambian las muestras recortadas. El resultado puede pasar de 0 dBFS (la fuente es
   float). Tiene tres calidades y usa todos los núcleos.
3. **De-click / pop**: detecta con un modelo autorregresivo (error hacia delante y hacia
   atrás) y rellena con interpolación AR por mínimos cuadrados (Janssen; Godsill y Rayner).
   Protege los transitorios de batería y, en estéreo, repara el click en los dos canales.
4. **De-crackle**: lo mismo, afinado para micro-clicks densos (vinilo, pizarra).
5. **De-hum**: encuentra la red (50/60 Hz automático, o una frecuencia propia), sigue su
   deriva por demodulación compleja y trata solo los armónicos que están de verdad.
   - *Sustracción* (por defecto): estima el zumbido estable y lo resta, así que un bombo
     a 50 Hz no se toca.
   - *Notches*: filtros de fase cero, para zumbidos cuyo nivel cambia deprisa.
   - En modo automático solo actúa si el zumbido se distingue claramente. Si está muy
     tapado por la mezcla, elige *50 Hz* (España) y acepta armónicos más débiles. En una
     mezcla hecha con loops exactos al tempo, la propia música tiene líneas estables en
     múltiplos de 50 Hz: mejor limpia la pista grabada que trae el zumbido, antes de mezclar.
6. **De-plosive**: atenúa la banda grave cuando de golpe domina con un golpe sin tono (p,
   b). Pensado para voz.
7. **De-wind**: un paso-altos adaptativo que solo sube mientras hay viento o golpes de
   manipulación (graves sin tono). Pensado para voz y grabaciones de campo. Los dos
   ignoran graves con altura (bombo, bajo), pero en una mezcla completa conviene
   escucharlo antes.
8. **De-hiss / ruido**: reducción de ruido de banda ancha (OM-LSA) con tres formas de
   estimar el ruido:
   - *perfil automático*: sale de los momentos más bajos de cada frecuencia, sin
     confundir tonos sostenidos con ruido;
   - *perfil aprendido*: selecciona con la herramienta Rango un trozo con solo ruido y
     pulsa *Learn from range*;
   - *adaptativo*: para ruido que cambia (MCRA).
9. **De-wow**: mide las variaciones de velocidad de cinta o vinilo (todos los parciales
   moviéndose juntos) y remuestrea para deshacerlas. Opcionalmente corrige también el
   flutter. No sirve para una voz sola con vibrato.

La **preescucha** reproduce 10 s desde el cursor (o desde el inicio de la región) en tres
versiones: *Original*, *Restored* y *Removed only*. Esta última deja oír solo lo que se
quita, para comprobar que no se va música. Los ajustes se conservan mientras Artesa está
abierto, y el diálogo muestra un informe por módulo (clicks reparados, frecuencia de red,
reducción media…).

Las pruebas sintéticas del módulo están en `libs/artesa_restore/tests/restore_test.cc`.

### Modelos de IA en Restore Audio

Entre De-hum y De-plosive hay tres filas de IA. Cada una tiene una mezcla (Mix, de 0 a
100 %) con el original:

| Fila | Modelo | Licencia | Para |
|---|---|---|---|
| AI voice isolation | Inworld Voice Isolator v1 (48 kHz) | Apache-2.0 | Voz y diálogo: quita ruido, música y gente de fondo |
| AI music denoise | Mel-Band RoFormer de aufr33, normal o agresivo | MIT | Ruido de banda ancha en música |
| AI de-reverb | RoFormer de anvuew: «Music and voice» o «Voice in a room» | GPL-3.0 | Quitar reverb |

Cada modelo se **prepara una vez** con el botón *Prepare...*:

1. Artesa crea un entorno de Python propio en `~/.local/share/artesa/pyenv`, con PyTorch
   para CPU (alrededor de 1 GB, una sola vez).
2. Descarga los pesos originales de sus autores.
3. Los convierte a ONNX (`share/artesa_ai/export_*.py`) en la carpeta de modelos y borra
   el checkpoint.

Hace falta tener Python 3 y `python3-venv`:

```bash
sudo apt install python3 python3-venv
```

Desde la terminal:

```bash
python3 share/artesa_ai/prepare.py --model voice-isolator    # o denoise, denoise-aggr, dereverb, dereverb-room
```

Después los modelos corren con ONNX Runtime, en la GPU si la hay (Preferencias → AI).
La conversión y el procesado en C++ (STFT/iSTFT, segmentos, solapes, remuestreo) están
verificados contra el código original en PyTorch: la diferencia es de unos 1e-6.

- **El RoFormer de música va de 1 a 3 veces el tiempo real en CPU.**
- **Voice Isolator es mucho más pesado:** en CPU tarda varias veces la duración del audio.
  Úsalo en las tomas de voz que lo necesiten, o con GPU.
- **Su recurrencia Mamba es un operador propio de Artesa:** ONNX no tiene ese operador,
  así que Artesa lo calcula en C++ con todos los núcleos.

## IA: audio a MIDI, búsqueda de samples y masterizado con referencia

Tres funciones más sobre el mismo motor (`libs/artesa_ai`, ONNX Runtime, CPU o GPU). Sus
modelos se **preparan** una vez con el botón *Prepare...* de cada diálogo, como los de
*Restore Audio* (hace falta `sudo apt install python3 python3-venv`). Desde la terminal:

```bash
python3 share/artesa_ai/prepare.py --model pitch-fcpe   # o clap-music, master-ito
```

| Función | Modelo | Licencia | Preparación |
|---|---|---|---|
| *Region > Audio to MIDI (Pitch)...* | FCPE (torchfcpe 0.0.4) | MIT | ~50 MB |
| *Window > Sample Search...* | CLAP `laion/larger_clap_music_and_speech` | Apache-2.0 | ~800 MB |
| *Region > Master to Reference...* | ITO-Master white-box (Sony Research) | CC BY-NC 4.0 (no comercial) | ~400 MB |

### Audio a MIDI (FCPE)

Para una voz o un instrumento monofónico (voz, bajo, una melodía). Con una mezcla completa,
separa antes los stems y convierte el stem. FCPE da la altura cada 10 ms; Artesa la convierte
en notas y las escribe en una **pista MIDI nueva** bajo la pista de la región (se deshace con
Ctrl+Z; la pista queda). Ajustes:

- *Pitch confidence*: cuánta seguridad necesita un fotograma para contar como nota.
- *Shortest note*, *New note after a move of* (cents), *Re-attack on a rise of* (dB: notas
  repetidas a la misma altura), *Ignore below the loudest by* (dB).
- *Lowest / Highest pitch*: limita el rango (por ejemplo 40–400 Hz para un bajo).
- *Pitch bend*: glissandos y vibrato como pitch bend (rango de ±2 semitonos).
- La velocidad sale del nivel de cada nota.

El grafo exportado incluye el espectrograma mel de FCPE y está comprobado contra torchfcpe.

### Búsqueda de samples (CLAP)

*Window > Sample Search...* (o la acción `artesa-sample-search`). CLAP pone audio y texto
en el mismo espacio, así que se puede buscar:

- **por palabras**, en inglés: «dry 808 kick», «warm analog pad with slow attack»,
  «vinyl crackle», «female vocal chop with reverb»;
- **por sonido**: *Like the selected region* (la región seleccionada en el editor) o
  *Like this result*.

Añade tus carpetas de samples y pulsa *Update index*. Cada fichero se escucha una vez
(10 s; los más largos, en tres ventanas de 10 s repartidas) y el índice se guarda en
`~/.local/share/artesa/sample-index-clap-music.bin`. Las siguientes actualizaciones solo
procesan ficheros nuevos o cambiados. Doble clic para escuchar (por el auditioner de la
sesión), *Import at playhead* para importar en una pista nueva. WAV, AIFF, FLAC, OGG,
Opus, MP3, W64, CAF.

El tokenizador de texto (BPE de RoBERTa) está escrito en C++ (`ai/bpe_tokenizer.cc`) y da
los mismos tokens que el de Hugging Face.

### Masterizar con una referencia (ITO-Master)

*Region > Master to Reference...* sobre la región de una mezcla terminada, eligiendo un
tema de referencia. Como en ITO-Master:

1. la mezcla se **normaliza** igual que en el entrenamiento: ecualización hacia un espectro
   medio, imagen estéreo y sonoridad;
2. una red escucha la referencia y otra **predice los 46 ajustes** de la cadena: EQ
   paramétrico de 6 bandas, saturación, compresor/expansor de 3 bandas, ganancia, anchura
   estéreo y limitador;
3. Artesa aplica la cadena y deja la salida a −14 LUFS (o a la sonoridad de la referencia,
   a un objetivo, o sin tocar). Si eso pasara de 0 dBFS de pico, baja el nivel en vez de
   recortar.

La región se sustituye (Ctrl+Z la devuelve; los ficheros originales quedan en disco) y el
diálogo muestra los ajustes que se han usado, para copiarlos en tus propios plugins.

- Solo se exportan las dos redes. La normalización y la cadena de efectos están
  **reescritas en C++** (`ai/mastering.cc`) y comprobadas contra el código original
  (pyloudnorm, scipy, dasp-pytorch y torchcomp).
- *Analyse the loudest ... s*: los ajustes se predicen con el tramo más fuerte (30 s por
  defecto; 0 = todo, con más memoria). La referencia se analiza en su minuto más fuerte.
- Cuando la mezcla es casi mono, ITO-Master le aplica un efecto Haas con parámetros al azar;
  en Artesa son fijos (20 ms, 0,5, izquierda), para que el resultado se repita.
- **Licencia: CC BY-NC 4.0, solo uso no comercial** (código y pesos de Sony Research). Por
  eso no se incluyen en Artesa: se descargan al preparar el modelo.

### MCP

`pitch/to_midi`, `pitch/prepare_model`, `samples/status`, `samples/prepare_model`,
`samples/index`, `samples/search` (texto, fichero o región), `samples/audition`,
`master/reference` (el mensaje del trabajo termina con los ajustes en JSON) y
`master/prepare_model`. Los procesos largos son trabajos (`jobs/status`).

### Pruebas

`libs/artesa_ai/tests/ai_features_test.cc` compara el C++ con los originales en Python
(`make_refs.py` genera las referencias). Resultados: FCPE a 0,002 cents de torchfcpe,
mismos tokens que `tokenizers`, embeddings de CLAP a 4·10⁻⁷, sonoridad igual que
pyloudnorm (10⁻¹⁴ LU), `firwin2` y `filtfilt` iguales que scipy, normalización de
ITO-Master a 6·10⁻⁸ y cadena de efectos a 4·10⁻⁶ de dasp-pytorch/torchcomp.

## Pistas nuevas: Previo y fader a -18 dB

- **Fader:** las pistas nuevas, de audio o MIDI con instrumento, empiezan a -18 dB. Los buses empiezan a 0 dB, para no bajar dos veces lo
  mismo. En una pista MIDI sin instrumento el fader escala la velocidad, así que también se queda a 0 dB. El valor es
  `Session::new_track_fader_db`. *Bounce Track* con procesado deja la pista nueva a 0 dB, porque el nivel del fader ya está en el audio.
- **Previo:** cada pista de audio nueva, mono o estéreo, lleva Previo como primer plugin, desactivado. Desactivado no gasta CPU ni añade
  latencia. Las plantillas y las pistas duplicadas conservan lo suyo, y las sesiones que ya existen no cambian.

### Previo

El plugin Previo 0.4 de Eloy Platas, pasado a C++ y dentro del programa: no hace falta tener el VST3 ni Rust. Los mismos cuatro previos
(Brit, N-Type, FSF, A-Type), tres motores (Standard, Circuit, Circuit HQ), sobremuestreo de 1x a 8x, compensación, delta, fase y dry/wet.
*Bypass* no está: es el botón del propio plugin en el canal. Los ajustes guardados con el VST3 no se cargan aquí.

- `libs/ardour/artesa_previo_dsp.cc` (señal), `artesa_previo_circuits.cc` (circuitos de Circuit HQ), `artesa_previo_plugin.cc` (plugin) y
  `gtk2_ardour/artesa_previo_ui.cc` (ventana). Los previos se preparan en un hilo que comparten todas las instancias, la primera vez que se
  activa cada una, y se cambian con un fundido de 20 ms.
- `libs/ardour/test/artesa_previo_test.sh <código de Previo>` lo compara con el original.
- Circuit HQ con mucha ganancia: cuando Brit y FSF recortan fuerte, el circuito original deja de converger en algunas muestras y puede
  crujir. Le pasa igual al VST3.

Los previos vienen de HybridEQ y los filtros de sobremuestreo, de OpenPluginSDK (MIT / Apache-2.0):

```
MIT License

Copyright (c) 2026 Marcos Quirino Deida

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Pantalla y Reverb IR (respuestas a impulso)

Dos efectos propios, dentro del programa. Salen en el selector de plugins (filtro *Artesa*) y no añaden latencia. No traen impulsos:
se cargan los de cada uno, y hasta entonces el sonido pasa igual.

- **Pantalla:** pantallas de guitarra y bajo con dos micros. Cada uno tiene su IR, nivel, panorama, fase (Ø), silencio, solo y un retardo de
  0 a 10 ms con resolución menor que una muestra. En una pista mono, *Stereo Output* le da dos salidas para abrir el panorama. *Align Mics* busca el retardo y la fase con los que suman mejor. La gráfica muestra la
  respuesta de cada micro y la de los dos juntos. Filtros de graves y agudos (12 dB por octava) y nivel de salida.
- **Reverb IR:** IRs en mono, estéreo y *true stereo* (un fichero de 4 canales en orden LL, LR, RL, RR, o dos estéreo), de hasta 30 s.
  Inicio, longitud, fundido, invertir, pre-delay, filtros solo en la reverb, anchura, nivel y dry/wet (al 50 % suenan los dos enteros; en un
  bus, 100 %).
- **En los dos:** botones < y > para pasar por los ficheros de la carpeta mientras suena, *Match IR Levels* para que todos suenen igual de
  fuerte, presets, automatización, MIDI Learn, moduladores y MCP (`ir/*`).
- **Con la sesión:** al guardar, el IR se copia a la carpeta `irs` de la sesión. Vale para moverla, guardarla con otro nombre o archivarla.

**Cómo funciona:** las primeras 64 a 256 muestras del impulso se convolucionan directamente y el resto con zita-convolver, que empieza un
bloque más tarde. Así el resultado es exacto y sin latencia con cualquier tamaño de bloque. Los impulsos se preparan en un hilo aparte y
se cambian con un fundido. El código está en `libs/ardour/artesa_ir_dsp.cc` (señal), `libs/ardour/artesa_ir_plugin.cc` (plugin) y
`gtk2_ardour/artesa_ir_plugin_ui.cc` (ventanas). Ardour no puede abrir estos plugins: aparecen como no encontrados.

## Plugins de Windows (Wine + yabridge)

Artesa **no incluye** Wine ni yabridge: usa los del sistema y se encarga del resto
(*Preferencias → Plugins → Windows (yabridge)*):

- Al arrancar detecta `wine` y `yabridgectl` (en `~/.local/share/yabridge` o en el PATH)
  y muestra sus versiones.
- Juzga la combinación y **avisa al arrancar si no funciona**. Por ejemplo, yabridge 5.1.1
  publicado con Wine 9.22 o posterior: las ventanas de los plugins no responden al ratón.
  Las versiones de desarrollo de yabridge a partir de 5.1.1-47 sí llevan el arreglo.
  Wine Staging 9.21 con yabridge 5.1.1 aparece como «combinación recomendada».
- **Sincronización automática**: vigila las carpetas añadidas con `yabridgectl add`. Si
  instalas o desinstalas un plugin ahí, ejecuta `yabridgectl sync --prune` y vuelve a
  escanear los plugins, sin reiniciar. También hay botones «Sync now» y «Scan for new plugins».
- Lista las carpetas sincronizadas y los plugins puenteados (formato, arquitectura y estado).
- Añade `~/.vst/yabridge` a la ruta de VST2 de Linux. Los VST3 de `~/.vst3` ya se escanean siempre.
  Los CLAP se sincronizan, pero Artesa todavía no carga plugins CLAP.
- **Wine propio de Artesa (opcional)**: puedes indicar otro Wine (binario o carpeta de un
  Wine portable con `bin/wine`) y otro prefijo. Solo Artesa los usa, a través de
  `WINELOADER`/`WINESERVER`/`WINEPREFIX`. REAPER y los demás programas siguen con el Wine
  del sistema. Sirve para probar un Wine nuevo sin tocar la configuración de trabajo.

## Afinar voces con PitchNet

[PitchNet](https://github.com/SessionLoops/PitchNet) (AGPLv3, no incluido) es un editor de notas al estilo de Melodyne. Artesa no tiene ARA:
se usa en su modo de captura, como VST3.

1. Ponlo en la pista y abre su ventana.
2. Pulsa el círculo (*Capture*) y reproduce el trozo que quieras afinar, como mucho 5 minutos. Al parar, lo analiza.
3. Edita las notas. Al reproducir, exportar o hacer *Bounce* suena la versión editada; se guarda con la sesión.

Lo que se captura es el audio de esa posición: si luego mueves la región, hay que volver a capturar.

Arreglado en Artesa para que funcione: los plugins que traen su propio ONNX Runtime no se podían cargar a la vez que las funciones de IA de
Artesa, y durante el pre-roll de latencia antes del punto 0 se les decía que el transporte ya estaba en marcha, con lo que la toma sonaba tarde
(37 ms en las pruebas). Además, los plugins que añade, quita o cambia Claude por MCP se manejan en el hilo de la interfaz: con los hechos con
JUCE, Artesa se quedaba bloqueada.

## Interfaz (inspirada en Cubase y Studio One actuales)

- **Tema «Artesa Graphite»** (por defecto): grafito neutro algo azulado en capas, un único
  acento azul para selección y estados activos, y los colores de estado habituales
  (grabar rojo, solo amarillo, mute naranja, play verde). Medidores verde → amarillo → rojo.
  Se genera con `tools/artesa/make_graphite_theme.py` a partir del tema oscuro de Ardour.
- **Controles planos rediseñados** (`libs/widgets`): botones redondeados con un brillo superior
  sutil, knobs con arco de valor sobre un carril hundido y extremos redondeados, y faders
  con tirador sobre el carril.
- **Barra de transporte arriba** (estilo Cubase) por defecto. Se puede poner abajo, al estilo
  Studio One, en *Preferencias → Apariencia → Barra de aplicación*.
- **Color de pista por todas partes**: regiones pintadas con el color de su pista, cabeceras
  con el número de pista sobre su color, nombre del canal coloreado en el mezclador, faders
  con una versión atenuada del color de la pista, y paleta de colores de pista más viva.
- Regiones planas (sin degradado) y con franja de nombre.

Todo es configurable desde *Preferencias → Apariencia* (tema, botones planos, colores de pista).

## Conectar Claude (MCP)

Con el servidor encendido (*Edit → MCP Server for Claude*), añade el servidor a tu cliente MCP como servidor HTTP
(streamable) en `http://127.0.0.1:4820/mcp`. Ejemplo con Claude Code:

```sh
claude mcp add --transport http artesa http://127.0.0.1:4820/mcp
```

**Seguridad:**

- Solo acepta conexiones de esta máquina (`127.0.0.1`).
- Rechaza las peticiones que vengan de páginas web: comprueba las cabeceras `Host` y `Origin` y
  exige `Content-Type: application/json`. Así, una web abierta en el navegador no puede dar órdenes a
  Artesa (tampoco con *DNS rebinding*).
- **Clave de acceso opcional** (*Preferencias → Control Surfaces → MCP → Settings → Require an
  access key*): los clientes tienen que enviar `Authorization: Bearer <clave>`; la ventana da la
  orden completa para Claude Code. Está apagada por defecto. Sirve sobre todo si otras personas
  usan el mismo ordenador con su propia cuenta: un programa que corra con tu usuario puede leer
  la clave (`~/.config/artesa9/mcp_access_key`, solo legible por ti).

Además de las herramientas de Ardour (sesión, transporte, marcadores, pistas, regiones, plugins,
MIDI), Artesa añade las suyas. Se ejecutan en el hilo de la interfaz, como si se usaran a mano, y
las que cambian algo se pueden deshacer.

**Acceso general (llega a casi todo):**

- `actions/list`, `actions/execute`: cualquier acción de los menús y de los atajos de teclado
  (más de 2000). Las que abren un diálogo lo muestran en pantalla.
- `controls/list`, `controls/get`, `controls/set`: cualquier parámetro automatizable (ganancia,
  trim, mute, solo, fase, panorama y anchura, envíos, VCA y todos los parámetros de los plugins:
  LV2, VST, VST3, LADSPA, Lua y JSFX). Valor nativo, posición de fader 0..1, dB, valor con nombre
  u on/off.
- `automation/get`, `automation/set_state`, `automation/add_points`, `automation/clear`.
- `lua/execute`: Lua con las mismas funciones que *Window → Scripting* (`Session`, `Editor`…), para
  lo que no tenga herramienta propia. Corre en el hilo de la interfaz: mejor código corto.

**Funciones de Artesa y de la sesión:**

- `restore/describe`, `restore/apply`, `restore/prepare_model`: la restauración (*Region → Restore
  Audio*), módulos DSP y modelos de IA.
- `stems/models`, `stems/separate`, `stems/get_model`: la separación de stems.
- `pitch/to_midi`, `samples/search`, `samples/index`, `master/reference` y sus
  `*/prepare_model`: audio a MIDI, búsqueda de samples y masterizado con referencia.
- `jobs/list`, `jobs/status`, `jobs/cancel`: las tareas largas (restauración, stems, descargas)
  se lanzan como trabajos y se consultan aquí.
- `presets/list`, `presets/load`, `presets/save`, `presets/delete`: presets de cualquier plugin.
- `ir/get`, `ir/load`, `ir/align`: los impulsos de Pantalla y Reverb IR (cargar, pasar de uno a otro, alinear micros).
- `export/presets`, `export/mix`, `export/stems`: exportar la mezcla o cada pista, con un preset de
  exportación y normalización opcional (LUFS + true peak, o dBFS). Devuelve los ficheros y su
  análisis.
- `analysis/loudness`: mide la mezcla o cada pista (pico, true peak, LUFS integrado, rango de
  sonoridad, máximos a corto plazo y momentáneo) sin dejar ficheros. Va más rápido que el tiempo
  real.
- `video/info`, `video/open`, `video/close`, `video/set_offset`, `video/monitor`, `video/export`.
- `cues/list`, `cues/launch_scene`, `cues/launch`, `cues/stop`, `cues/load`, `cues/clear`, `cues/set`,
  `cues/set_scene`, `cues/record`, `cues/record_to_arrangement`, `cues/quantize`: la página Cue. Ver los
  clips y escenas, lanzarlos y pararlos, cargar ficheros o regiones, ajustes del clip (estilo,
  cuantización, acciones de seguimiento…), tempo de escena, grabar en una casilla y cuantizar.
- `takes/list`, `takes/lanes`, `takes/choose`: tomas y comping.
- `scale/list`, `scale/fit`: escalas, y ajustar a una las notas de una región o de un clip.
- `warp/get`, `warp/add`, `warp/move`, `warp/remove`, `warp/quantize`: marcadores de warp y cuantizar audio.
- `reference/status`, `reference/add`, `reference/set`: referencia A/B.
- `loudness/match`: mide regiones, pistas o ficheros y los lleva a un valor en LUFS o al de uno de ellos.
- `link/status`, `link/set`: Ableton Link: activar, opciones, tempo y precisión de la sincronía.
- `liveOutput/start`, `liveOutput/stop`, `liveOutput/status`: guardar la salida en directo a disco.
- `tracks/bypass_effects`: pistas con y sin plugins, con el volumen igualado.
- `plugins/oversampling`: oversampling de un plugin.
- `console/model`: modelo de la consola de toda la sesión.
- `console/channel`: EQ, compresor, filtros y drive de la consola en pistas, buses o el máster.
- `plugins/compare`: delta y bypass igualado de un plugin, y cuánto cambia la sonoridad.
- `midiLearn/list`, `midiLearn/learn`, `midiLearn/assign`, `midiLearn/set`, `midiLearn/remove`: MIDI Learn y sus asignaciones.
- `modulation/list`, `modulation/add`, `modulation/set`, `modulation/remove`, `modulation/link`: moduladores.
- `tracks/bounce`: bounce de pistas enteras a pistas nuevas (procesado, cola y qué hacer con la
  original), como *Bounce Track…*.
- `groups/list`, `groups/create`, `groups/modify`, `groups/delete`: grupos de pistas.
- `vca/list`, `vca/create`, `vca/assign`, `vca/delete`.
- `ports/list`, `ports/connect`, `ports/disconnect`: conexiones de audio y MIDI (pistas, buses y
  entradas y salidas físicas).

El código está en `gtk2_ardour/artesa_remote*.cc`, y el registro que lee el servidor está en
`libs/ardour/artesa_remote.cc`.

## Licencias

Artesa es GPL-2.0-or-later, como Ardour. Ableton Link también lo es, y Asio usa la licencia Boost 1.0. ysfx y WDL tienen licencias permisivas
(Apache-2.0 / zlib), compatibles. Si distribuyes binarios, debes ofrecer también el código fuente.
