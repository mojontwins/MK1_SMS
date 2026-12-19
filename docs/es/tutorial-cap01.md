# Capítulo 1: Introducción

## ¿Una Master System? ¿Ahora?

![Lala Prologue en la Master System](./img/01_lala.png)

Ahora. ¿Cuándo si no? La Master System es una consola estupenda: lleva un Z80, que es de la familia, tiene unos colores preciosos y no hay que pelearse con ninguna cinta. Y encima cabe en la mochila.

Si has hecho güegos con **MTE MK1** en el Spectrum, muchas cosas te van a sonar: tiles, pantallas, enemigos que van y vienen, un `config.h` como un camión. Si no has hecho un güego en tu vida, mejor todavía, porque no tendrás que olvidar nada. Este tutorial empieza desde cero y sólo da por hecho dos cosas: que sabes abrir una ventana de línea de comandos y que tienes ganas.

Saber C ayuda, pero no hace falta para llegar a tener un güego funcionando. Cuando haya que programar un poquito ya te avisaremos, para que te sientes.

## Pero entonces ¿qué es exactamente esto?

Vamos por partes, que hay muchos nombres:

1. **MTE MK1**, o **la Churrera**, es nuestro motor para hacer güegos de Spectrum *como churros*. Empezó en 2010 y ahí sigue, dando guerra.
2. **AGNES** es **MK1** para la NES.
3. **MK1_SMS** es **AGNES** para la Sega Master System. Es lo que tienes entre manos.

Y **MK1_SMS** se compone de:

1. El **motor**, en `agnes/`. Es un pifostio de código en C y ensamble que sabe mover un muñeco, pintar pantallas, hacer que los malos te quiten vida y todo eso. No lo tocas: lo gobiernas desde un archivo que se llama `config.h`, en el que dices qué partes quieres y cómo se comportan.
2. Las **utilidades de conversión**, en `tools/`. Tú dibujas en tu programa favorito y montas el mapa, con sus bichos y sus cosas, en el **Aportador**, nuestro editor. Las utilidades lo mastican y lo convierten en algo que la consola entiende.
3. Una **plantilla**, en `src/`, que es un güego pequeño y completo para copiar y empezar el tuyo.
4. Tres **güegos de verdad**, en `games/`, para cotillear.
5. Tortilla.

## ¿Y qué se puede hacer?

![Tres güegos hechos con MK1_SMS](./img/01_juegos.png)

Los tres usan exactamente el mismo motor:

* **Sgt. Helmet's Training Day** es de perspectiva genital, o sea, visto desde arriba. Hay tiros, bombas y rehenes.
* **Cheril the Writer** es de plataformas, pantalla a pantalla, con personajes que hablan, objetos que hay que llevar de un sitio a otro y cinco niveles.
* **Espitene** tiene scroll, anillos, jefes finales y seis mundos. No se parece a ningún otro güego de la época y no sabemos de qué nos hablas.

De serie, y sin programar, puedes elegir entre cosas como estas:

* **Vista lateral o genital**. Es lo primero que hay que decidir, porque condiciona todo lo demás.
* **Cómo se mueve el prota**: que salte, que salte siempre, que vuele con un jetpac o que nade. Y cuánto corre, cuánto resbala y cuánto pesa.
* **Cosas en el escenario**: pinchos, escaleras, arenas movedizas, cintas transportadoras, hielo, trampolines, bloques que se rompen, llaves y cerrojos.
* **Malos**: los que van y vienen, los que te persiguen volando, sierras, bichos que saltan desde un foso, torretas… También plataformas móviles, que para el motor son un enemigo más, pero que te cae bien.
* **Formas de repartir**: pisar cabezas, disparar, dar puñetazos.
* **Scroll** horizontal, vertical, o pantallas sueltas de toda la vida. Y todo mezclado en el mismo mapa si quieres.

El truco, como siempre, está en combinar. Y en echarle cara.

## La consola en cinco minutos

No hace falta que te aprendas esto, pero te va a explicar el porqué de casi todas las manías del motor.

* La pantalla es de **256×192 píxeles**. Nuestras pantallas son de 16×12 tiles de 16×16 píxeles, que, echa la cuenta, la llenan enterita.
* Hay **64 colores** para elegir, y se ven **32 a la vez**: una paleta de 16 para el fondo y otra de 16 para los sprites. Nada de dos colores por carácter. Tranquilidad, espectrumeros, que esto se supera.
* Los gráficos viven en la **VRAM**, 16 KB de memoria de vídeo. Es poca, y en el capítulo 2 veremos cómo se reparte.
* Puede haber **64 sprites** de 8×8 a la vez, pero sólo **8 en la misma línea**. El noveno no se ve. Por eso los güegos antiguos parpadean: no es un fallo, es un turno.
* La consola **no sabe darle la vuelta a los sprites**. Si tu muñeco mira a izquierda y derecha, hay que guardarlo dos veces. Esto lo hace sola la herramienta de gráficos.
* Hay **8 KB de RAM**. Sí, ocho. No, no falta un cero.
* El cartucho se divide en **bancos de 16 KB**. Los dos primeros siempre están a mano, y ahí van el motor y tu código. El resto guarda gráficos, mapas y música, y se va asomando cuando hace falta. De eso se ocupa el motor.

## Lala Prologue

En este tutorial vamos a montar **Lala Prologue**. Lala es una maga, y **Lala the Magical** fue uno de los primeros güegos de la Churrera. Este prólogo se quedó a medio hacer en la NES, en el cajón de los güegos con futuro, y nos ha dado pena.

![Unas cuantas pantallas de Lala Prologue](./img/01_salas.png)

Antes de tocar nada hay que decidir **qué se hace en el güego**. Nosotros lo dejamos así:

* Es de **vista lateral** y Lala **salta**.
* El mapa es de **6×5 pantallas**, un castillo con sus jardines y sus agujeros.
* Hay que recoger **24 piruletas**. En el mapa hay 26, así que te puedes dejar dos. Somos buena gente.
* Hay **4 cerrojos** y **4 llaves**. Cada llave abre un cerrojo cualquiera, y luego desaparece.
* Hay tres clases de bichos que quitan vida. Lala no puede matarlos, sólo esquivarlos. Es un prólogo, ya aprenderá.
* Hay **plataformas móviles** para llegar a los sitios altos.

¿Y la historia? A Lala le han robado las piruletas y las han escondido en un castillo. ¿Quién? ¿Para qué quiere nadie veintiséis piruletas? Da igual. La historia se puede escribir al final, y de hecho casi siempre sale así.

¿Por qué este güego y no uno más espectacular? Porque usa justo lo que hace falta para aprender, y porque en la plantilla **ya está entero y funcionando**. Así que el plan es este: en cada capítulo cogemos un trozo, vemos cómo está hecho y lo cambiamos. Desde el primer día tendrás un güego que arranca, y si un día deja de arrancar sabrás que ha sido por lo último que has tocado. Esto, créeme, vale oro.

## Metiendo la cara en el barro

Toca instalar cosas. Es la parte más aburrida de todo el tutorial, así que pon música.

Necesitas:

| Qué | Para qué |
|---|---|
| **MK1_SMS** | Este repositorio. [Descárgalo](https://github.com/mojontwins/mk1_sms) en una carpeta **sin espacios ni tildes** en el nombre |
| **z88dk** | El compilador de C y ensamble |
| **FreeBASIC** | Las utilidades están escritas en BASIC, como Dios manda |
| Un **editor de textos** | Cualquiera que coloree el código. El Bloc de Notas, no |
| Un **programa de dibujo** | Que grabe en `png`. Aseprite, Gimp, Photoshop del año de la polca… |
| **Aportador** | Nuestro editor de mapas, enemigos y objetos, todo en uno. Lo usaremos a partir del capítulo 2 |
| Un **emulador** de Master System | Emulicious y Gearsystem van muy bien |

Con **z88dk** hay un detalle. Su compilador de C, `sccz80`, tiene un pequeño problema con las sumas de números de un byte: en algunos casos se le cae la parte alta del resultado. El motor suma números de un byte todo el rato, así que hay que instalarlo con un parche nuestro que ya va en el repositorio. Los pasos de abajo lo incluyen. **No te lo saltes**, porque el güego compilaría igual y luego haría cosas raras.

### En Windows

1. Descarga la última [*nightly build* de z88dk](http://nightly.z88dk.org/z88dk-win32-latest.zip) y descomprímela en `C:\z88dk`.

2. Instala **git** y un **gcc** para Windows ([w64devkit](https://github.com/skeeto/w64devkit) es el más sencillo) y asegúrate de que los dos están en el `PATH`. Hacen falta para poner el parche y para compilar una de las utilidades.

3. Abre una ventana de línea de comandos en la carpeta de **MK1_SMS** y parchea `sccz80`:

```
    > mkdir C:\tmp
    > toolchain\build_z88dk_windows.bat C:\z88dk C:\tmp
```

4. Dile a Windows dónde está **z88dk**. Esto vale para esa ventana; si no quieres repetirlo cada vez, mételo en las variables de entorno del sistema:

```
    > set PATH=C:\z88dk\bin;%PATH%
    > set ZCCCFG=C:\z88dk\lib\config
```

5. Instala [**FreeBASIC**](https://www.freebasic.net) y añade su carpeta al `PATH`.

6. Copia `libpng.dll.a`, `libpng3.dll` y `zlib1.dll` desde `src\utils` del repositorio [**MK1_NES**](https://github.com/mojontwins/MK1_NES) a la carpeta `tools` de **MK1_SMS**. Son para que la herramienta de gráficos sepa leer `png`.

7. Compila las utilidades:

```
    > tools\build_tools.bat
```

8. Coge `aportador.exe` de `src\utils` en el repositorio [**MK1v3.100**](https://github.com/mojontwins/MK1v3.100/tree/master/src/utils) y ponlo donde te venga bien, por ejemplo en `tools`. No hay que instalar nada más.

### En Linux

1. Necesitas `git`, `gcc`, `g++`, `make`, `bison`, `perl` y los archivos de desarrollo de `libpng`. Están en los repositorios de tu distribución.

2. Descarga, parchea y compila **z88dk**. Desde la carpeta de **MK1_SMS**:

```
    $ PATCH_SCCZ80=1 toolchain/build_z88dk_minimal.sh ~/z88dk
    $ export PATH=~/z88dk/bin:$PATH ZCCCFG=~/z88dk/lib/config
```

3. Descarga [**FreeBASIC**](https://www.freebasic.net) para Linux, descomprímelo y añade su carpeta `bin` al `PATH`.

4. Compila las utilidades:

```
    $ tools/build_tools.sh
```

Si `fbc` se queja de que no encuentra `libtinfo.so.5`, es que tu distribución es demasiado moderna para él. Llevamos un apaño preparado:

```
    $ toolchain/shim/build_shim.sh "$PWD/fblibs"
    $ export LD_LIBRARY_PATH="$PWD/fblibs" FBCOPT="-p $PWD/fblibs"
    $ tools/build_tools.sh
```

5. Compila el **Aportador**. Está en `src/utils/aportador` del repositorio [**MK1v3.100**](https://github.com/mojontwins/MK1v3.100/tree/master/src/utils/aportador). Necesita `cmake` y unas cuantas cabeceras de X11, que vienen apuntadas al principio del propio `build.sh`:

```
    $ ./build.sh
```

La primera vez tarda un ratito, porque se descarga y se compila la librería de ventanas. El ejecutable aparece en `src/utils/linux/aportador`.

### ¿Ha ido bien?

En los dos sistemas, la última línea de `build_tools` tiene que ser una retahíla que empieza por `OK:` y sigue con todas las utilidades:

```
OK: apor2sms vgm2psg ftxt2vgm ftsfx2vgm cstr2bin agnes_lib …
```

Si la ves, ya está. Esto no hay que volver a hacerlo. Puedes ir a por el zumito.

## Probando que todo está bien instalado

Vamos a compilar la plantilla. Entra en `src/dev` y ejecuta `build.bat` (Windows) o `./build.sh` (Linux). Verás pasar esto:

```
== graphics
smsgfx:  122 bg tiles,  112 sprite tiles; palette 0:  15 colours, palette 1:  14 colours
== map, enemies and hotspots
apor2sms: ../map/level0.apor: 6x5 screens, 70 enemies, 26 objects, 4 keys, 0 refills
MK1_SMS rawmapchrrom ~ data/level0.map (6x5) 30 screens, 5760 bytes
== music and SFX
== librarian
== compile
Notice: Available RAM space is 8177 bytes ignoring the stack
Adding main banks 0x00,0x01 (19124 bytes free)
== ROM
agnes_lib: lala.sms: 128 KB, 6 data banks, 0 code banks, header size code $F, checksum $689B
```

¡Y ya tienes `lala.sms`! Ábrelo en el emulador. Estos son los controles:

| Botón | Qué hace |
|---|---|
| Cruceta | Mover a Lala |
| Botón 2 | Saltar. Cuanto más rato lo aprietes, más salta |
| Botón 1 | Empezar a jugar |
| Pausa | Pausa, qué va a hacer |
| Arriba + 1 + 2 | Saltarse el nivel. Es un truco nuestro para probar cosas. No se lo digas a nadie |

Echa una partida. Va en serio: para entender lo que viene ayuda mucho haberse pinchado antes el culo con esos pinchos.

## Empezando un proyecto nuevo

1. Copia la carpeta `src` **dentro de `games`**, con el nombre de tu güego:

```
    > xcopy /e /i src games\mi_guego         (Windows)
    $ cp -r src games/mi_guego               (Linux)
```

Tiene que ser dentro de `games` porque el güego usa el motor y las utilidades del repositorio, y los busca dos o tres carpetas más arriba.

2. Entra en `games/mi_guego/dev`, abre `build.bat` o `build.sh` y busca cerca del principio:

```
GAME=lala
```

Cambia `lala` por el nombre de tu güego, sin espacios. Así se llamará la ROM.

3. Ejecuta el *script*. Debería salir el mismo güego, con otro nombre. ¡Ya eres desarrollador!

A partir de ahora, cuando hablemos de `gfx/` o de `dev/`, nos referimos a las de **tu copia**. Deja `src` tranquila, que así siempre tendrás una plantilla sana para comparar.

## Qué hay en cada carpeta

| Carpeta | Qué hay | Con qué se edita | Capítulo |
|---|---|---|---|
| `gfx/` | Los gráficos en `png`, y `gfx.spt`, que explica cómo convertirlos | Programa de dibujo | 2 y 4 |
| `map/` | El mapa, con los enemigos, las llaves, las piruletas y el comportamiento de cada tile | Aportador | 2, 3 y 5 |
| `ogt/` | La música y los efectos. *Original Güego Track* | FamiTracker, DefleMask… | 8 |
| `dev/` | La configuración y tu código | Editor de textos | 6 en adelante |
| `legacy/` | El mismo mapa para las herramientas de antes, Mappy y Ponedor. Puedes [pasar de ella](./legacy.md) | | |

Y dentro de `dev/`:

* `config.h` es **el archivo importante**. Quédate con su cara.
* `assets/` tiene tablas: qué dibujos usa cada bicho y los datos de cada nivel. También hay archivos que escribe el *script*, y que se reconocen porque lo dicen en la primera línea.
* `my/` son los ganchos: archivitos casi vacíos que el motor ejecuta en momentos concretos (al entrar en una pantalla, cuando te pegan…) para que metas tus cosas sin tocar el motor.
* `res.lst` es la lista de todo lo que va a los bancos del cartucho.
* `data/` es una carpeta de trabajo. La llena el *script* y puedes ignorarla.

## ¿Qué hace `build`?

Todo el trabajo sucio, en orden:

![Del png a la ROM](./img/01_flujo.png)

En azul, lo que haces tú. En amarillo, lo que hacen las herramientas. Los gráficos, el mapa, los bichos y la música se convierten y `agnes_lib` los empaqueta en bancos. Por otro lado, `zcc` compila el motor con tu configuración y tu código. Al final se junta todo en una ROM de 128 KB.

Lo bueno es que **no tienes que acordarte de nada de esto**. Cambias un dibujo, ejecutas `build`, y ya está. En cada capítulo abriremos una de las cajas amarillas para ver qué tiene dentro.

## Un truco para no morir de viejo

Cuando estés retocando la pantalla del tejado no querrás cruzar medio castillo cada vez. Puedes decirle al *script* en qué pantalla y en qué casilla quieres empezar:

```
./build.sh -DTEST_SCR_INI=1 -DTEST_INI_X=2 -DTEST_INI_Y=3
```

* Las **pantallas** se numeran de izquierda a derecha y de arriba abajo, empezando por la 0. En un mapa de 6×5, la primera fila es de la 0 a la 5, la segunda de la 6 a la 11, y así hasta la 29.
* La **X** va de 0 a 15.
* La **Y** va de **1** a 12, que el motor deja una fila invisible por encima de la pantalla. El 1 es la fila de arriba del todo.

Acuérdate de compilar luego sin nada detrás para volver al principio normal.

## Si algo no va

* **`zcc: not found`**, o «no se reconoce como un comando»: falta el `PATH`. Acuérdate de que hay que ponerlo en cada ventana nueva, o dejarlo fijo en el sistema.
* **`MK1_SMS not found`**: has puesto el güego en un sitio raro. Tiene que estar en `games/`.
* **No encuentra `smsgfx`**: no has compilado las utilidades, o alguna falló. Vuelve a ejecutar `build_tools` y lee lo que dice.
* **Compila pero se vuelve loco**: ¿le pusiste el parche a `sccz80`? ¿Seguro?

## Deberes

1. Termínate **Lala Prologue**. Sin el truco. Bueno, vale, con el truco.
2. Cambia el título: abre `dev/my/pres.h`, busca `LALA PROLOGUE` y pon lo que quieras. La fuente sólo tiene mayúsculas, números y unos pocos signos. El `_x` y el `_y` de al lado son la posición, en caracteres de 8×8, en una pantalla de 32×24.
3. Haz una lista con **qué se hace** en tu güego. Cinco frases. Si no te salen, el güego es demasiado grande. O demasiado pequeño.

En el próximo capítulo nos ponemos a pintar azulejos.

[Índice](./README.md) · [Capítulo 2: Tileset →](./tutorial-cap02.md)
