# Pokémon Platino: port nativo para Nintendo 3DS

Port nativo para 3DS construido a partir de la descompilación
[pret/pokeplatinum](https://github.com/pret/pokeplatinum). Todo el código C del
juego (unos 1000 archivos) se compila para la CPU ARM11 de la 3DS, junto con las
partes en C de NitroSystem y NitroSDK. El hardware de DS que estas librerías
esperan lo proporciona `platform/`.

No incluye datos del juego. Tú aportas tu propia ROM (Platinum USA) y su sistema
de archivos se extrae a `romfs/` al compilar.

Este repositorio es un fork de
[mathibraps/platinum-3hds](https://github.com/mathibraps/platinum-3hds), el port
original. El fork se centra en la **Old 3DS** (rendimiento, lecturas de la SD y
errores visuales). Ver [Créditos](#créditos) y [Cambios de este fork](#cambios-de-este-fork).

## Obtenerlo

El constructor (para tu computador o teléfono) está en los
[releases del repositorio original](https://github.com/mathibraps/platinum-3hds/releases):
fabrica el juego a partir de tu propia ROM de Pokémon Platinum (USA). Arrastra la
ROM sobre él (o elígela en la app de Android); la revisa archivo por archivo y
escribe `Platinum3HDS.cia` (se instala con FBI) y `Platinum3HDS.3dsx`
(Homebrew Launcher). `builder/README.txt` tiene los detalles de cada plataforma.

## Estado

Todo el juego compila y enlaza, tanto para la 3DS (`pokeplatinum.3dsx`) como para
el arnés de pruebas de escritorio. En el arnés ejecuta el `main.c` del propio
decomp desde el arranque: pantallas de copyright y ESRB, intro de Game Freak,
cinemática de apertura (logo 3D, escenas de campo), pantalla de título con
Giratina en 3D y sigue hasta Nueva partida con la intro del Profesor Rowan. Sin
archivo de guardado, START en el título va directo a Nueva partida; el menú
Continuar/opciones debería aparecer cuando exista un guardado.

Funciona en una New 2DS XL y en el emulador Azahar, a 60 fps en la apertura en el
emulador. Este fork se prueba además en una **Old 3DS con Luma3DS**.

| Parte | Estado |
| --- | --- |
| Motores 2D: bancos de VRAM, BG de texto/afín/extendido/bitmap, sprites, ventanas (también la ventana de OBJ), mezcla, brillo maestro | hecho |
| 3D: motor de geometría (matrices, iluminación, recorte, pruebas) y rasterizador (todos los formatos de textura, toon/highlight, alfa, registros de niebla/borde) | hecho |
| SO: la espera de VBlank dirige los frames; manejadores de IRQ, ticks, arenas, bloqueos, RTC (reloj del anfitrión) | hecho |
| Guardado: backup flash de 512 KB en un archivo (`sdmc:/3ds/pokeplat/pokeplat.sav`, escrito por un hilo detrás del juego); menú de inicio con CONTINUE | hecho |
| Pantalla táctil, botones | hecho |
| Efectos HBlank / DMA de HBlank | aproximados una vez por frame |
| Sonido: música, efectos, gritos, reverb | hecho (micrófono: stubs) |
| Wi-Fi, inalámbrico local, ranura GBA, chat de voz | stubs sin conexión |
| Soft reset | cierra la aplicación |
| Opciones del port en X > OPTIONS: 3D EDGES (NORMAL / SMOOTH, 3D con supermuestreo) | hecho (`sdmc:/3ds/pokeplat/settings.txt`) |

**Renderizado en 3DS.**
- 3D: los polígonos pasan por el motor de geometría de DS del port y luego los
  dibuja la GPU de la 3DS (`frontend/gpu3d_3ds.c`, citro3d) sobre una textura. El
  rasterizador por software se conserva para el arnés de escritorio.
- 2D: se compone en la GPU (`frontend/gpu2d_3ds.c`). La CPU solo decodifica cada
  capa de BG y los sprites a imágenes, repartido en dos núcleos en la New 3DS. Luego
  el renderizador describe las reglas de mezcla de la DS como pasadas de GPU
  (`Ntr_ComposeEngine` en `platform/src/ntr_render.c`): prueba alfa, un stencil
  con la capa superior de cada píxel y la mezcla. Las pasadas se dibujan
  directamente en el framebuffer con el frame 3D como textura. La ventana de OBJ
  (la usan las animaciones de movimientos en batalla) es una imagen de su forma,
  dibujada en el búfer de profundidad, y las pasadas de su interior o exterior
  prueban la profundidad. Los frames que las pasadas no cubren (modos de pantalla
  distintos del gráfico, efectos de brillo sobre sprites mezclados o 3D) se
  componen en la CPU.
- Ritmo: 60 Hz en promedio en lugar de cada frame a su propio VBlank. El overworld
  corre su lógica cada dos frames, así que un frame largo lo compensa el corto
  siguiente.
- Las capas de BG cuyas entradas no cambiaron (un hash de sus registros, mapa,
  tiles y paletas) conservan la imagen y la textura del frame anterior.
- Los archivos de la ROM se mantienen abiertos y se leen a través de una caché en
  memoria: hasta 64 MB en la New 3DS y 16 MB en la Old, dejando 24 MB del heap
  libres para el juego (sus bloques son una sola asignación tomada al inicio, así
  que no fragmentan el heap). Guarda bloques de 16 KB llenados de 8 KB en 8 KB,
  porque el juego lee trozos pequeños de sus archivos todo el tiempo y cada
  lectura es una petición a la tarjeta SD (en Azahar una petición de hasta 8 KB
  tarda cerca de un milisegundo, una mayor al menos un frame). Un hilo lee
  archivos hacia la caché antes que el juego, en el tiempo que este deja libre:
  primero los archivos pequeños, luego los de mapas, sonido y texto
  (`frontend/prefetch_list.h`, hecho por `tools/gen_prefetch_list.py` a partir de
  corridas de prueba y la tabla de archivos del decomp), de modo que las cargas
  encuentran sus datos ya en memoria.
- Toda lectura y escritura de archivos, la del guardado incluida, va en trozos de
  como máximo 8 KB (`Ntr_ReadPieces`), que Azahar termina de inmediato. Al
  iniciar, el build comprueba que romfs encuentra cada archivo de la ROM con su
  tamaño (la lista la hace `tools/gen_romfs_list.py` al compilar) y lo monta de
  nuevo si no: en Azahar a veces faltaban algunos archivos tras el montaje y el
  juego fallaba al llegar a ellos.
- Reloj: la New 3DS corre a 804 MHz.
- Tiempos: mantén SELECT + R para mostrar los tiempos de frame a la izquierda de
  la pantalla superior; la línea blanca es 1/60 s.
- `tools/emu_run.sh` y `tools/emu_perf.py` ejecutan el build en el emulador Azahar
  y leen los mismos números por su servidor RPC, incluidas ventanas de medición
  fijas de la apertura. En el emulador toman 16,0 ms (copyright), 16,1 ms (logo
  3D), 16,0 ms (escena de campo) y 15,8 ms (bandas de sprites) por frame.
- `tools/emu_script.sh SCRIPT CSV [SAVE]` ejecuta un guion de prueba en Azahar y
  registra los tiempos de cada frame (juego, geometría 3D y preparación, lecturas
  de archivos, etapas 2D) en un CSV; `tools/frames_summary.py` lista los frames
  que no llegaron a 60 fps. `tools/emu_hostcost_run.sh` mide el tiempo de CPU que
  gasta el propio Azahar por frame. Las líneas de guion `skip mix`,
  `skip geometry`, `skip 2d`, `skip prefetch` y `skip savewriter` apagan partes
  para medirlas. Las lecturas de velocidad de Azahar solo son significativas con
  la pantalla del Mac encendida y desbloqueada.
- `tools/emu_crash_hunt.sh SCRIPT OUT [RUNS] [SAVE]` juega un guion hasta que el
  juego falla y describe el fallo (`tools/emu_crash_dump.py`).
- `tools/emu_battle_runs.sh OUT [RUNS]` juega varias veces el guion de batalla,
  con el resumen de frames de cada corrida, las excepciones de Azahar y los
  problemas de archivos que lee `tools/emu_fs_watch.py` (montajes de romfs,
  aperturas fallidas, lecturas cortas).

**Sonido.** El código de sonido del juego corre sin cambios: los archivos de
sonido del decomp, el reproductor de sonido de NitroSystem y la interfaz de sonido
de NitroSDK, que envía comandos al driver de sonido que corría en la segunda CPU
de la DS (el ARM7).
- El driver es la propia biblioteca de sonido ARM7 de NitroSDK (secuenciador,
  envolventes, asignación de canales), compilada una segunda vez para el ARM7 con
  sus símbolos con prefijo (`platform/include/ntr_snd7.h`). Corre junto al juego y
  se comunica con él por los mismos mensajes PXI y memoria compartida
  (`platform/src/ntr_snd.c`).
- El hardware de sonido de la DS que programa se emula en
  `platform/src/ntr_spu.c`: 16 canales de muestras PCM8, PCM16 e IMA-ADPCM, ondas
  cuadradas y ruido, el mezclador y las dos unidades de captura que usa el reverb
  del juego. La salida es estéreo de 16 bits a la frecuencia de la DS, 32728,5 Hz.
- En la 3DS el driver corre en un hilo de audio y alimenta NDSP. NDSP necesita el
  firmware del DSP, `sdmc:/3ds/dspfirm.cdc` (ejecuta DSP1 una vez para volcarlo);
  sin él el juego corre en silencio y lo avisa en la pantalla inferior.
- El arnés de escritorio y los guiones de prueba corren el driver en el hilo del
  juego, la parte de salida de un frame en cada frame, así que las corridas se
  repiten exactamente; `--wav ARCHIVO` del arnés escribe la salida.

**3D EDGES.** Una fila que el port añade al menú OPTIONS del juego
(`patches/applications/options_menu.c.patch`; las filas están separadas 14 píxeles
en lugar de 16 para que quepa). SMOOTH dibuja el 3D al doble de tamaño y deja que
la GPU promedie cada bloque de 2x2 al componer (`frontend/gpu3d_3ds.c`): los
bordes de polígonos y los modelos 3D (el logo de la apertura, Giratina) se suavizan,
pero las texturas pixel-art del overworld, que pocas veces coinciden con los
píxeles de la pantalla, se vuelven más borrosas. NORMAL es el valor por defecto.
Las opciones del port viven en su propio archivo (`game/port_settings.c`), de modo
que los guardados siguen siendo los que escribe el juego de DS.

**Pantalla ancha.** El build de 3DS renderiza a los tamaños de pantalla de la 3DS,
píxeles 1:1 (`Ntr_SetScreenSizes`; el `--widescreen` del arnés hace lo mismo):
- la imagen de DS (256x192) queda en el medio de cada pantalla;
- las escenas 3D dibujadas con el viewport de pantalla completa muestran más del
  mundo a su alrededor: el motor de geometría ensancha el espacio de recorte y las
  pruebas de caja, así que nada junto a la imagen se descarta;
- las capas de BG continúan a los lados de la imagen (`ExtendLayer` en
  `platform/src/ntr_render.c`):
  - una capa que se desplaza continúa su propio mapa;
  - un fondo (una capa que llena su borde, o una banda que cruza la pantalla) se
    ensancha donde es uniforme, de modo que su decoración de borde pasa al borde de
    la pantalla mientras su centro queda centrado;
  - las ventanas, el texto y las imágenes conservan su tamaño y lugar de DS;
- los sprites también se dibujan a los lados de la imagen (arriba y abajo solo
  cuando entran en ella, ya que los juegos aparcan los sprites sin usar justo
  debajo de la pantalla);
- las ventanas que abarcan la imagen de DS abarcan la pantalla;
- la pantalla táctil de DS es el 256x192 central de la pantalla inferior.

## Cambios de este fork

Medidos en una Old 3DS con Luma3DS (batalla: ~26,2 ms/frame al inicio, ~19,0 ms/frame
hoy, 58,3 % de los frames a 60 fps; overworld ~16,8 ms/frame):

- **Hilo de trabajo 2D apagado en Old 3DS** (`PORT_OLD_3DS_WORKER` en
  `frontend/main_3ds.c`): en esa consola no ayuda.
- **Salto del repintado de sprites** (`platform/src/ntr_render.c`): hash del OAM, la
  paleta y los tiles de OBJ de los sprites visibles; si nada cambió, no se vuelve a
  decodificar ni a subir la textura de OBJ (`obj` 4,2 → 0,82 ms).
- **`HashWords` con 4 acumuladores independientes** (`LayerKey` 2,40 → 1,86 ms).
- **Búsqueda de columna de `ExtendLayer` en una pasada** (`ColumnEq`): elimina los
  picos de ~41 ms cada 16 frames.
- **Ventana blanca de mensajes en batalla**: ya no se estira ni sube y baja (reglas
  nuevas en `ExtendLayer` para filas, bandas y borde izquierdo).
- **Lecturas de la SD**: sonda de la tarjeta (`NtrFS_Probe`) que elige trozos de
  16 KB y lectura directa de 512 KB si la petición cuesta más de 3 ms (~8 ms por
  petición medidos en hardware); precarga de rangos (`frontend/prefetch_ranges.h`,
  74 bloques de 16 KB). La entrada a la primera batalla pasó de 61 peticiones,
  1041 KB y 638 ms a 2-3 peticiones, 48 KB y 28 ms.
  `prefetch_ranges.h` es **específico de la ROM** con la que se probó (Renegade
  Platinum); con otra ROM hay que regenerarlo o no usarlo.
- **`Gpu2D_Begin()` anticipado** (antes de `BeginFrame()`): la CPU deja de esperar a
  la GPU en serie (`wait_behind` 5,9 → 3,3 ms en batalla).
- **Resolución de mayúsculas en rutas del romfs** (`ResolvePathCase` en
  `platform/src/ntr_sys.c`) y **icono de red** que ya no aparece sin conexión
  (`patches/network_icon.c.patch`).
- **Registro de frames** (`frontend/framelog_sd.h`): cada SELECT + R añade un bloque
  a `sdmc:/3ds/pokeplat/frames.txt` con histogramas, etapas 2D, causas de repintado,
  lecturas de la SD y más.

Estado de las ramas del fork: `fix-case-icon` es la rama limpia (solo mayúsculas e
icono de red, sobre la base); `wip-completo` guarda el trabajo y los diagnósticos
hasta aproximadamente el build `diag20`.

## Pendientes

Cola de trabajo, más o menos por prioridad:

1. **Respaldar en git lo posterior a `diag20`.** Hoy solo existe en el árbol de
   trabajo: `platform/src/ntr_render.c`, `platform/src/ntr_sys.c`,
   `frontend/main_3ds.c`, `frontend/framelog_sd.h`, `frontend/prefetch_ranges.h`.
   Otros archivos modificados (`gpu2d_3ds.c`, `gpu3d_3ds.c`, `ntr_g3.c`,
   `ntr_spu.c`, `ntr_wireless.c`, `prefetch_list.h` y similares) vienen de sesiones
   anteriores y hay que revisarlos antes de mezclarlos.
2. **Limpiar los diagnósticos** antes de cualquier subida limpia (`gPortVofs`,
   causa de repintado, bancos de paleta, `ext_modos`, `borde`, `ventana_fila`).
3. **Pull request al repositorio original.** Está limitado a colaboradores y el autor
   no ha respondido; hay que regenerar el texto del PR (rama `fix-case-icon`).
4. **Mochila del overworld:** los iconos pequeños y la sombra salen corridos. Viene de
   antes de los cambios de render recientes; en investigación.
5. **Piplup (y su icono) amarillento** en el menú de ataque y en la selección de
   Pokémon: es un sprite OBJ. Prioridad mínima; falta probar con otro Pokémon.
6. **Rendimiento en batalla.** Los frames pesados (~30 ms) son los que repintan los
   dos motores a la vez (9 % de los frames). Idea siguiente: doble búfer de capas
   (~3 MB más de memoria lineal; falta verificar que quepa en la Old 3DS).
7. **Carga de la partida:** 77-108 peticiones, ~2,1 MB, ~1,1 s en el primer tramo.
8. **Verificar la ventana de mensajes con diálogos del overworld** (el overworld
   sigue viéndose normal).
9. **Overworld con lógica:** frames de ~20 ms en el emulador (el motor de geometría
   es la mayor parte), así que las escenas más cargadas aún pueden perder frames.
10. **Revisar la pantalla ancha pantalla por pantalla:** batallas, el Pokétch y los
    menús restantes.

## Estructura

- `platform/include/ntr_shim.h`: sustituye a `<nitro.h>`. Las constantes, tipos,
  prototipos y ayudantes en línea del SDK se extraen de las cabeceras de NitroSDK
  al compilar (`tools/gen_sdk_defs.py`).
- `platform/include/ntr_memmap.h`: el mapa de memoria de la DS. Registros, VRAM,
  paletas y OAM son memoria del anfitrión, así que las macros de registro del SDK
  funcionan tal como están escritas; los puertos de comandos 3D y los resultados del
  divisor/raíz cuadrada se enrutan a la emulación.
- `platform/src/`:
  - `ntr_gx.c`: bancos de VRAM y GX.
  - `ntr_render.c`: renderizador 2D.
  - `ntr_g3.c`: motor de geometría 3D.
  - `ntr_raster.c`: rasterizador 3D.
  - `ntr_os.c`: interrupciones, VBlank, ticks, DMA, colas de mensajes.
  - `ntr_snd.c`: el driver de sonido ARM7 junto al juego (PXI, su reloj y alarmas);
    `ntr_spu.c`: el hardware de sonido de la DS.
  - `ntr_card.c`: backup del guardado.
  - `ntr_tp.c`: pantalla táctil.
  - `ntr_rtc.c`: reloj de tiempo real.
  - `ntr_crypto.c`: SHA-1, MD5, RC4.
  - `ntr_sys.c`: memoria, sistema de archivos, LZ77.
  - `ntr_sdk_asm.c`: las rutinas en ensamblador del SDK, en C.
- `game/`: reemplazos de `heap.c`, `game_overlay.c` y `boot.c`; `game/stubs/` es
  generado (`tools/update_stubs.sh`). Los heaps del juego son el asignador del
  sistema, pero la memoria liberada solo la reutiliza el heap que la liberó y
  conserva su contenido hasta entonces, como en la DS: el juego lee algo de memoria
  después de liberarla (los sprites que cruzaban de Pueblo Hojaverde a la Ruta 201
  dibujaban con una secuencia de animación liberada, lo que hacía fallar el juego).
  La línea de guion de prueba `heap quarantine KB` rellena la memoria liberada con
  0xdd para encontrar esas lecturas.
- `patches/`: pequeños cambios que se aplican a las fuentes del decomp/SDK al
  copiarlas al build:
  - construcciones exclusivas de Metrowerks, convertidas a C estándar
    (`tools/make_compat_patches.py`, `tools/make_gcc_patches.py`);
  - definiciones duplicadas;
  - correcciones de punteros de 64 bits.
- `frontend/`:
  - `main_3ds.c` (libctru + citro3d), `gpu3d_3ds.c` con `gpu3d.v.pica` (el motor 3D
    en la GPU) y `gpu2d_3ds.c` con `gpu2d.v.pica` (composición en la GPU);
  - `main_host.c`: arnés de escritorio con entrada por guion, capturas PNG y
    tiempos; `compose_ref.c` ejecuta por software las pasadas de composición de la
    GPU para él.
- `tests/`: `obj_test.c` (sprites con iconos reales de la ROM) y `text_bg_test.c`
  (ruta rápida de BG frente a la referencia píxel a píxel, con frames del juego
  real).

## Compilar

Junto a esta carpeta:
- `../decomp`: pret/pokeplatinum;
- `../NitroSDK`: la reconstrucción ntrtwl de NitroSDK, en el commit de `sources.mk`;
- `../NitroSystem`: la reconstrucción correspondiente de NitroSystem;
- `../decomp-gen`: las cabeceras generadas del decomp, hechas por
  `tools/setup_decomp_gen.sh`, que necesita Python ≥ 3.12, clang, ninja, pkg-config
  y libpng.

El script de IA de los entrenadores se ensambla con cualquier `clang` estándar.

```sh
python3 tools/extract_rom.py "/ruta/a/Pokemon - Platinum Version (USA).nds" romfs
tools/setup_decomp_gen.sh
```

3DS (necesita [devkitPro](https://devkitpro.org/wiki/Getting_Started) con `3ds-dev`):

```sh
make            # -> pokeplatinum.3dsx, se ejecuta con el Homebrew Launcher
make meta       # icono del menú HOME, banner y jingle (necesita el arnés de escritorio)
make cia        # -> Platinum3HDS.cia, se instala con FBI o similar
```

`make meta` juega hasta la pantalla de título en el arnés de escritorio y crea el
arte (`tools/make_app_meta.sh`): tres segundos de la música del título como jingle
del banner y, para el icono y el banner, o bien imágenes que pongas en `art/`
(`cover.png`, cuadrada, reducida al icono de 48x48; `logo.png`, con transparencia,
sobre una banda oscurecida de la portada para el banner:
`tools/make_app_art_from.py`) o bien el Giratina 3D de la pantalla de título.
Nada del juego se guarda en el repositorio, tampoco las imágenes de `art/`.
`make cia` necesita [makerom](https://github.com/3DSGuy/Project_CTR) y
[bannertool](https://github.com/carstene1ns/3ds-bannertool) en `../tools-host` (o
define `MAKEROM` y `BANNERTOOL`); su configuración está en `meta/app.rsf` (80 MB en
la Old 3DS, 124 MB y 804 MHz en la New 3DS).

Arnés de pruebas de escritorio (wasm32, necesita wasi-sdk y wasmtime en
`../tools-host`):

```sh
make -f Makefile.host
mkdir -p out/run
tools/run_host.sh build-host/pokeplat_host.wasm romfs out/run --frames 1800 --every 100 \
    --press START@400 --press START@1000 --press A@1300
python3 tools/contact_sheet.py out/run/sheet.png out/run 300 1000 1500
make -f Makefile.host obj-test bg-test
```

Añade `--render-all` para medir el renderizado en cada frame.

El constructor (`builder/`, en Go): la forma en que los releases fabrican el juego a
partir de una ROM. Contiene el programa del port empaquetado sin los archivos del
juego (lo hace `make builder-templates`: un CIA y un 3DSX con un RomFS de relleno,
arte de banner original y la lista de archivos del juego con su SHA-1). Dada una
ROM, lee el sistema de archivos de la DS, comprueba cada archivo contra la lista,
construye el RomFS (nivel 3 para el 3DSX; bajo su árbol de hashes IVFC en el NCCH
del CIA) y rehace los hashes y tamaños que cambia: los hashes del superbloque del
NCCH, el hash del icono del ExeFS, el registro de contenido del TMD. El icono del
menú HOME se hace con el icono de DS de la propia ROM.

```sh
make builder-templates     # builder/templates/ (necesita romfs/ y makerom, bannertool)
tools/make_builder.sh      # dist/: macOS (arm64, x64), Linux (x64, arm64), Windows (x64, arm64)
tools/make_android.sh      # dist/: la app de Android (necesita el JDK y el SDK de Android en ../tools-host)
```

La app de Android (`android/`) se construye sin Gradle (aapt2, javac, d8,
apksigner). Ejecuta el mismo programa constructor, empaquetado como su biblioteca
nativa (Android/arm64, y Linux/x86-64 para emuladores), sobre una copia de la ROM
elegida. Su clave de firma se crea en `../tools-host/android-keystore` la primera
vez; las versiones posteriores deben firmarse con la misma clave para instalarse
encima.

## Pruebas

Los guiones de entrada (`tests/scripts/*.txt`, formato en
`frontend/input_script.c`) juegan con entrada fija y un reloj determinista, así que
una corrida se repite exactamente:

- `new_game.txt`: intro, nombre, dormitorio, menú X, caminar;
- `save.txt`: guarda en el dormitorio;
- `continue.txt`: el menú de inicio con un guardado, CONTINUE;
- `menus.txt`: mochila, tarjeta de entrenador, opciones;
- `opening.txt`: las escenas 2D/3D de la apertura y el título;
- `outside.txt`: caminar y correr por Pueblo Hojaverde, y `battle.txt`: la casa de
  Barry, la Ruta 201, el maletín de Rowan y la primera batalla (ambos desde
  `tests/saves/twinleaf_outside.sav`).

El arnés de escritorio ejecuta uno con `--script ARCHIVO` (y `--wav ARCHIVO` para el
sonido). Añade `--widescreen --gpu-compose` para componer como lo hace la 3DS, con
las pasadas de GPU ejecutadas por software; imprime cualquier frame que caiga al
compositor de CPU y por qué. El build de 3DS ejecuta el mismo guion cuando existe
`sdmc:/pokeplat_script.txt` (partiendo de `sdmc:/pokeplat_test_save.sav` si está).
Guarda los framebuffers de los frames pedidos en `sdmc:/pokeplat_dumps/` y luego
sale.

`tools/geo_check.sh` y `tools/compose_check.sh` capturan escenas con mucho 3D y
mucho 2D en el arnés (composición por CPU y por pasadas de GPU) y las comparan con
una referencia, para comprobar que los cambios pensados para conservar la salida la
conservan.

Para comparar los dos resultados:
- `tools/raw_to_png.py` convierte los volcados de la 3DS a PNG;
- `tools/png_diff.py --tol 8` compara un par;
- `tools/side_by_side.py` pone dos frames uno al lado del otro.

Los frames de la 3DS coinciden con los del `--gpu-compose` del arnés dentro de la
tolerancia (la GPU mezcla en 8 bits). Los frames 3D también difieren por el
redondeo de bordes subpíxel y de texels entre la GPU y el rasterizador por
software. Sin `--gpu-compose`, el arnés compone en la CPU (matemática de color de 5
bits como se escribió para la DS); los dos coinciden dentro de `--tol 8`.

## Créditos

Este proyecto es posible gracias al trabajo de mucha gente:

- **[mathibraps](https://github.com/mathibraps/platinum-3hds)**: autor del port
  nativo original para 3DS (`platinum-3hds`), del que este repositorio es un fork:
  motor 2D y 3D sobre la GPU, emulación del hardware de DS, sonido, constructor y
  herramientas de prueba.
- **[pret/pokeplatinum](https://github.com/pret/pokeplatinum)** y todos sus
  colaboradores: la descompilación de Pokémon Platino de la que sale todo el código
  del juego.
- Los autores de las **reconstrucciones de NitroSDK (ntrtwl) y de NitroSystem** que
  usa el build, y de las herramientas del ecosistema del decomp.
- **[devkitPro](https://devkitpro.org)**, con **libctru**, **citro3d** y **citro2d**:
  la cadena de herramientas y las bibliotecas de la 3DS.
- El equipo del emulador **Azahar**, usado como referencia y para las pruebas
  automatizadas.
- **[Project_CTR (makerom)](https://github.com/3DSGuy/Project_CTR)**,
  **[bannertool](https://github.com/carstene1ns/3ds-bannertool)**, **FBI** y
  **Luma3DS**: construcción e instalación de CIA y ejecución en hardware real.
- **wasi-sdk** y **wasmtime**, para el arnés de pruebas de escritorio.
- **Game Freak**, **Nintendo** y **The Pokémon Company**: el juego original.

## Aviso legal

Este proyecto no incluye ninguna ROM ni datos del juego, y no está afiliado ni
respaldado por Nintendo, Game Freak ni The Pokémon Company. Pokémon y sus nombres y
personajes son marcas de sus respectivos dueños. Necesitas tu propia copia legítima
del juego (Platinum USA) para usarlo.
