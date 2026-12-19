# Capítulo 8: Música y efectos

## Chunda chunda

Un güego mudo está a medio hacer. En este capítulo vemos **de dónde sale la música**, cómo se cambia, cómo se pone la tuya y cómo se tocan los efectos.

No hace falta que sepas componer. Nosotros tampoco, y no nos ha parado nunca.

## Quién toca

El chip de sonido de la Master System, el **SN76489**, tiene cuatro voces: **tres de tono**, que hacen *piiii*, y **una de ruido**, que hace *shhhh*. No hay timbres para elegir, ni bajos profundos. Con eso, en los ochenta, se hicieron maravillas.

La música y los efectos **comparten** las cuatro voces. Cuando suena un efecto, se queda con la tercera de tono y con el ruido. Al terminar, la música las recupera por donde iba.

![Qué canal va a cada voz](./img/08_canales.png)

De ahí sale el primer consejo del capítulo: **la melodía, en las dos primeras voces**. Si la pones en la tercera, cada vez que Lala salte le robas la canción.

## De FamiTracker al cartucho

La música de la plantilla está hecha con [**FamiTracker**](http://famitracker.com), que es un programa para componer en la **NES**. Es gratis, hay tutoriales a montones, y es lo que usábamos ya en **AGNES**. Nuestras utilidades traducen de un chip al otro.

En la carpeta `ogt/` de tu güego hay cuatro archivos:

| Archivo | Qué es |
|---|---|
| `music.ftm` | Las canciones, para abrir con FamiTracker |
| `music.txt` | Las mismas, exportadas como texto. **Es lo que se compila** |
| `sounds.ftm` | Los efectos, para abrir con FamiTracker |
| `sounds.s` | Los mismos, convertidos. **Es lo que se compila** |

En `music.ftm` van **todas** las canciones, una detrás de otra. El número de cada una es su puesto en la lista, empezando por el 0. Al compilar se apunta lo que hay en `dev/data/music.log`:

```
Track 0 [Ingame]:153.60 s at 60 Hz, loops to order 0 row 0
  Info: 448 notes below the SN76489 range were raised by octaves
Track 1 [Ingame graveyard]:102.40 s at 60 Hz, loops to order 0 row 0
...
```

Son cinco canciones de **Cheril the Writer**. Lala se las ha pedido prestadas.

### Lo que se pierde por el camino

Los dos chips no son iguales, y en la mudanza se rompe algún jarrón:

* **Los graves.** La nota más baja de la Master System es un **La de 110 hercios**. El triángulo de la NES baja una octava más, y los bajos suelen estar ahí. Las notas que no llegan se **suben de octava**. Es lo que cuenta el mensaje de antes: 448 notas subidas.
* **Los timbres.** La NES puede cambiar el sonido de los pulsos. Aquí sólo hay uno.
* **El ruido.** De 16 tonos de ruido pasamos a 3.
* **Las muestras.** Si usas el canal DPCM, se calla.
* **Los efectos raros.** Arpegios, volúmenes, saltos y cambios de velocidad van bien. Los deslizamientos y vibratos que se ponen en la columna de efectos se ignoran, y te lo dice en el `music.log`.

Si compones pensando en esto desde el principio, no se nota nada. Bajos por encima del La, y listo.

## Cambiando de canción

Vamos a hacer que el castillo suene a piratas, que es la canción 3. El viaje de una canción tiene cuatro paradas:

**1. Convertirla.** En `dev/build.bat`, busca la línea que convierte las músicas. Entre paréntesis están los números de las que se usan, con dos cifras. Añade el `03`:

```
for %%n in (00 03 04) do %T%\vgm2psg.exe data\mus_%%n.vgm data\mus_%%n.psg -q || exit /b 1
```

En Linux es la misma línea de `build.sh`, que empieza por `for n in 00 04`.

**2. Meterla en el cartucho.** En `dev/res.lst` está la lista:

```
# Music
mus_ingame  data/mus_00.psg
mus_title   data/mus_04.psg
```

El nombre de la izquierda es el que usaremos nosotros. El archivo de la derecha, el que suena. Así que basta con cambiar `mus_00` por `mus_03` en la primera.

**3. Ponerle nombre.** En `config.h`, sección **IV**:

```c
#define MUSIC_INGAME 			LIB_MUS_INGAME
#define MUSIC_TITLE				LIB_MUS_TITLE
```

`LIB_` y el nombre de `res.lst` en mayúsculas. Como el nombre no ha cambiado, esto tampoco.

**4. Tocarla.** La del güego la dice cada nivel, al final de `levelset.h`:

```c
const unsigned char l_music [] = 				{ MUSIC_INGAME };
```

Y las demás las tocas tú cuando quieras, con `music_play`. La del título ya la viste en `pres.h`.

Compila y escucha. La canción de los piratas, además, ocupa la mitad. Puedes ver lo que pesa cada cosa en `dev/assets/res_report.txt`.

### Una canción para el final

Ahora una **nueva**: que cuando ganes suene la 2. Las mismas cuatro paradas, más rápido.

En `build.bat`, `(00 02 03 04)`. En `res.lst`, una línea más:

```
mus_fin     data/mus_02.psg
```

En `config.h`:

```c
#define MUSIC_FIN				LIB_MUS_FIN
```

Y en `pres.h`, en la pantalla del final:

```c
case PRES_THE_END:
	_x = 9; _y = 11; pr_str ((unsigned char *) "LO LOGRASTE!!!");
	music_play (MUSIC_FIN);
	break;
```

Para comprobarlo sin jugarte el güego entero: arriba + botón 1 + botón 2.

## Con tus propias canciones

### Desde FamiTracker

1. Abre `ogt/music.ftm`, o empieza uno nuevo, y compón.
2. `File > Export text…`, y grábalo como `ogt/music.txt`.
3. Compila.

Cada vez que cambies algo hay que exportar otra vez. Si no suena el cambio, es que se te ha olvidado. Siempre es eso.

### Desde otro programa

Si prefieres algo que entienda **directamente** el chip de la Master System, usa [**Furnace**](https://github.com/tildearrow/furnace), que es gratis, o **DefleMask**. Elige el sistema *Sega Master System*, compón, y exporta como **VGM**. Cualquier programa que exporte VGM para este chip vale.

Graba el archivo en `ogt/`, por ejemplo como `mi_cancion.vgm`. En `build.bat`, debajo de la línea del `for` de las músicas, añade:

```
%T%\vgm2psg.exe ..\ogt\mi_cancion.vgm data\mus_mia.psg -q || exit /b 1
```

Y en `res.lst`, `data/mus_mia.psg` donde quieras que suene.

Lo bueno de este camino es que lo que oyes en el programa es **exactamente** lo que suena en la consola. Los graves incluidos, o más bien, no incluidos.

### ¿A 50 o a 60?

Las consolas europeas van a 50 cuadros por segundo y las americanas y japonesas a 60. De siempre, eso quería decir que la música iba más lenta en Europa, y hemos crecido pensando que Sonic sonaba así.

Aquí no pasa. Cada canción lleva apuntado a cuánto se compuso, y el motor la toca **a su velocidad** en las dos.

## Los efectos

Los efectos tienen número. En `config.h`, al final del todo, está la lista. Estos son los que suenan en Lala:

| Directiva | Número | Cuándo |
|---|---|---|
| `SFX_JUMP` | 8 | Al saltar |
| `SFX_OBJECT` | 2 | Al coger una piruleta o una llave |
| `SFX_USE` | 3 | Al coger una poción |
| `SFX_TILE` | 1 | Al abrir un cerrojo |
| `SFX_PHIT` | 4 | Cuando te dan |

Los demás son de cosas que Lala no usa: disparos, bloques que se rompen, muelles… Están todos en el [manual](./config.md#música-y-efectos).

Este es el retrato de cuatro de ellos. El tiempo va hacia la derecha, más arriba es más agudo, y el grosor es el volumen. En rosa, el ruido:

![Cuatro efectos](./img/08_efectos.png)

Fíjate en el de saltar: es una raya que sube. Los de recoger cosas son notas sueltas que van subiendo. Romper cosas es ruido que se apaga. No es casualidad: **lo que sube suena bien y lo que baja suena mal**. Con ese truco puedes inventarte casi cualquier efecto.

### Cambiando cuál suena

Son números. Si quieres que Lala salte con el ruido del trampolín, cambia el número:

```c
#define SFX_JUMP				3
```

Y listo.

### Tocando uno tú

```c
sfx_play (SFX_OBJECT, 0);
```

El segundo número era el canal en la NES. En la Master System da igual lo que pongas.

### Haciendo los tuyos

Los efectos vienen de `ogt/sounds.ftm`, que es otro archivo de FamiTracker, con cada efecto en una canción muy corta. Para usarlos hay que dar un rodeo: en FamiTracker, `File > Create NSF…`, y luego convertirlo con `nsf2data`, que está en las utilidades de [**MK1_NES**](https://github.com/mojontwins/MK1_NES/tree/master/src/utils):

```
    > nsf2data.exe sounds.nsf -ca65 -ntsc
```

Eso te da el `sounds.s`.

Si lo tuyo es Furnace, es más corto. Haz el efecto con **la tercera voz de tono y el ruido**, expórtalo como VGM **sin bucle**, y en `build.bat` convierte con `-sfx 23`, que significa «de aquí sólo me interesan la voz 2 y la 3», contando desde 0. Tiene que ir **después** de la línea del `for` de los efectos, para machacar el que había:

```
%T%\vgm2psg.exe ..\ogt\salto.vgm data\fx_08.psg -sfx 23 -q || exit /b 1
```

Un efecto debe durar poco, que mientras suena la música va coja. Los nuestros van de 2 a 48 cuadros: menos de un segundo el más largo.

## ¿Cuánto cabe?

Una canción de las nuestras son entre 3 y 7 KB, y un efecto, entre 10 y 50 bytes. La única regla es que **una canción tiene que caber en un banco**, que son 16 KB. Son muchísimos minutos, así que no te preocupes.

El cartucho de la plantilla es de 128 KB, y nos sobran unos 75. Tranquilo, que cabe todo.

## Vamos al lío

### 1. Música de castillo

Pon la canción 1, la del cementerio, en el güego. Hay lápidas por todas partes. Le pega.

### 2. Que el final se celebre

Haz lo de `MUSIC_FIN`. Y ya puestos, ponle también algo al `GAME OVER!`. Corto y triste.

### 3. Una melodía de cinco notas

Abre FamiTracker, borra la canción 4, que es la del título, y pon cinco notas. Cinco. Que se repitan. Exporta, compila y enciende la consola. Tiene que sonar a **tu** güego. Las buenas melodías de título se silban, y lo que se silba es corto.

## Resumiendo

* Tres voces de tono y una de ruido. Los efectos se quedan con la última de tono y el ruido.
* Una canción pasa por `build.bat`, `res.lst`, `config.h` y, por último, alguien la toca.
* Con FamiTracker hay que **exportar a texto** cada vez.
* Nada por debajo de La 110.
* `sfx_play (SFX_LOQUESEA, 0);`

Con esto ya tienes un güego entero, con su portada y su banda sonora, y has programado lo justo. En el próximo capítulo nos quitamos los ruedines.

[← Capítulo 7: Título, marcador y textos](./tutorial-cap07.md) · [Índice](./README.md) · [Capítulo 9: Los ganchos →](./tutorial-cap09.md)
