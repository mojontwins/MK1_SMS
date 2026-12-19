# Mappy y Ponedor, los de toda la vida

Este documento es para quien quiera (o necesite) seguir usando las herramientas de antes. Si estás empezando, cierra esto y vete al [capítulo 3](./tutorial-cap03.md), que con el **Aportador** es todo más fácil.

## ¿Cuándo me interesa?

* Cuando ya tienes el juego hecho con ellas y no te apetece moverlo.
* Cuando el mapa y los enemigos **no van emparejados**. En un `.apor` hay un mapa con sus bichos. Si tu güego usa el mismo mapa en tres niveles con enemigos distintos, te puede venir mejor tener un `.map` y tres `.ene` sueltos.
* Cuando le tienes cariño a Mappy. No juzgamos.

## Activándolo en la plantilla

En `legacy/` está el mismo mapa de Lala en los formatos antiguos:

| Archivo | Qué es | Con qué se edita |
|---|---|---|
| `level0.fmp` | El proyecto del mapa | Mappy |
| `level0.map` | El mapa exportado, que es lo que se compila | Mappy |
| `level0.ene` | Enemigos y hotspots | Ponedor |
| `behs.txt` | Los comportamientos, separados por comas | Editor de textos |

Para que el güego use estos en vez del `.apor`, quita el comentario de una línea. En `dev/build.sh`:

```
APOR=data/legacy.apor; "$T/apor2sms/apor2sms" --new $APOR --map-in ../legacy/level0.map --ene-in ../legacy/level0.ene --behs-in ../legacy/behs.txt
```

En `dev/build.bat` son dos, y hay que quitarles el `rem` del principio:

```
set APOR=data\legacy.apor
%T%\apor2sms\apor2sms.exe --new %APOR% --map-in ..\legacy\level0.map --ene-in ..\legacy\level0.ene --behs-in ..\legacy\behs.txt || exit /b 1
```

Lo que hace es montar un `.apor` provisional con los tres archivos y seguir por el camino normal. El tamaño del mapa lo coge del `.ene`.

## Pasándose al Aportador

Esa misma orden sirve para **convertir un proyecto antiguo** de una vez por todas. Desde la carpeta de tu güego:

```
    > ..\..\tools\apor2sms\apor2sms.exe --new map\level0.apor --map-in legacy\level0.map --ene-in legacy\level0.ene --behs-in legacy\behs.txt --tileset-in gfx\ts.png
```

Si Mappy te metió un tile negro al principio, añade `--fixmappy`. También puedes hacerlo con el ratón, desde el menú `Archivo > Importar` del Aportador. Y en el otro sentido, el botón `Exportar` saca el `.map` y el `.ene`.

## Un mapa, varios juegos de enemigos

Con el Aportador también se puede: haces un proyecto por cada juego de enemigos, todos con el mismo mapa. Así lo hace **Sgt. Helmet**, y está contado en su [`HOWTO.md`](../../games/01_sgt_helmet/HOWTO.md). La pega es que cuando cambias el mapa hay que actualizarlo en todos.

Con los archivos sueltos sólo hay un `.map`. En el *script*, `rawmapchrrom` se ejecuta una vez y `eneexp3` una por cada `.ene`. Luego, en `levelset.h`, dices qué mapa y qué enemigos lleva cada nivel. Lo de tener varios niveles lo veremos en el capítulo 11.

## Mappy

**Mappy** es viejo, es feo y durante quince años no encontramos nada que nos gustara más. Necesitas la **versión mojona**, que lleva un par de apaños nuestros: está en el repositorio de [**MK1**](https://github.com/mojontwins/MK1), en `env/mappy-mojon.zip`. Descomprímela donde quieras.

**Mappy** maneja dos tipos de archivo:

* **`level0.fmp`** es el proyecto completo, con los dibujos de los tiles y todo. Es el que **abres** para trabajar.
* **`level0.map`** es una ristra de números, uno por casilla, y nada más. Es el que **lee el güego**.

Hay que grabar **los dos**, siempre. Se hace con `File → Save As`, escribiendo el nombre entero con su extensión, primero `level0.map` y luego `level0.fmp`. Cutre, pero efectivo. Si grabas sólo el `.fmp`, el güego no se entera de los cambios y te volverás loco. Si grabas sólo el `.map`, la próxima vez abrirás una versión antigua y perderás trabajo. En Mojonia hay un mono que se dedica exclusivamente a recordárnoslo. Tú ponte un post-it.

### Abriendo el de Lala

1. Abre `legacy/level0.fmp` con `File → Open`.
2. Ve a `MapTools → Dividers`, marca `Enable Dividers` y pon **256** en `Pixel gap x` y **192** en `Pixel gap y`. Son las medidas de una pantalla en píxeles. Aparecerán unas rayas azules que separan las pantallas.

A la derecha tienes la paleta de tiles. Pincha en uno para elegirlo, y pincha en el mapa para ponerlo. Y ya está, ya sabes usar **Mappy**.

### Empezando uno desde cero

Cuando te toque hacer el tuyo:

1. `File → New Map`. Sale un cuadro como este:

![Mappy: nuevo mapa](./img/03_mappy_nuevo.png)

   El 90×50 de la foto es de un güego de Spectrum. Aquí los tiles son de 16×16, y el mapa mide *pantallas de ancho* × 16 por *pantallas de alto* × 12. Para 6×5 pantallas son **96×60**.

2. `File → Import` y elige tu `gfx/ts.png`. Tus tiles aparecerán en la paleta de la derecha.

3. Pon las guías, como antes.

4. Graba `level0.fmp` en la carpeta `legacy/`. Ahora. No cuando acabes.

### Mappy y el tile negro

**Mappy** se empeña en que el tile 0 sea **completamente negro**. El de Lala lo es, así que no hay problema. Pero si tu tile 0 es un cielo azul, **Mappy** mete delante un tile negro suyo y todos los tuyos se corren un puesto: el 0 pasa a ser el 1, el 1 pasa a ser el 2…

No te pelees con él, que es muy mayor. Déjale, y luego avisas a `apor2sms` añadiendo `--fixmappy` a la orden de antes. Así resta uno a todo y aquí no ha pasado nada.

## El Ponedor

### Instalándolo

Copia `ponedor.exe` y `zlib1.dll` desde `src/utils` del repositorio [**MK1**](https://github.com/mojontwins/MK1) a la carpeta `tools` de **MK1_SMS**. Es un programa de Windows. Si ya copiaste `zlib1.dll` en el capítulo 1, te vale ese.

### Abriendo lo de Lala

En `legacy/` está `ponedor.bat`. Dale doble clic a `ponedor.bat`. Abajo, en el recuadro `Open existing`, escribe `level0.ene` y pulsa `Load Existing`:

![Abriendo un archivo en el Ponedor](./img/05_ponedor_abrir.png)

En la foto pone `enems.ene` porque es de un güego de Spectrum. Las fotos de este documento son de allí, de la versión Spectrum de Lala, y por eso se ven esos ladrillos tan familiares con esos colores tan suyos.

El botón `Size` hace que se vea más grande. Yo lo pulso siempre.

El archivo `.ene` se acuerda de dónde están el mapa y el tileset: busca `level0.map` a su lado y el tileset en `gfx/`. Si cambias el mapa con **Mappy**, el Ponedor verá la versión nueva. Si lo tienes abierto, pulsa `Reload`.

### Qué estoy viendo

Esta es la pantalla 24, con el contenido de `level0.ene` dibujado encima:

![La pantalla 24 con sus cosas](./img/05_sala24.png)

Es un esquema nuestro (el Ponedor no pinta los bichos), pero los símbolos son los mismos:

* El **cuadrado amarillo** es donde empieza un enemigo, y el número es su **tipo**.
* El **círculo** es donde termina, y el número es la **velocidad**.
* El **cuadrado naranja** es el hotspot, con su tipo.

Así que aquí hay una araña (01) que baja y sube, un murciélago (03) lento que va hacia la izquierda, una plataforma (04) y una piruleta (01) encima de la mesa.

Más ejemplos, para que veas cómo las gastamos:

![Cuatro pantallas más](./img/05_salas.png)

En la 7 hay una araña en diagonal. En la 21, dos plataformas móviles a distinta altura.

### Moviéndote

* Los **cursores** cambian de pantalla.
* Arriba a la izquierda pone en qué pantalla estás. `NP` es el número, pero **en hexadecimal**: la 24 sale como `18`.
* Arriba a la derecha, la casilla del ratón.
* **G** quita y pone la rejilla.
* **S** graba. Dale mucho a la S.
* **ESC** sale, previa confirmación.

### Poniendo un enemigo

1. Haz clic con el **botón izquierdo** en la casilla donde empieza.
2. Te pide el tipo. Escríbelo y pulsa `OK`.
3. Haz clic en la casilla donde termina.
4. Te pide los atributos. En `Attr` va la velocidad. `s1` y `s2` se quedan como están:

![El atributo es la velocidad](./img/05_ponedor_attr.png)

El botón de cancelar pone `Mal`. Somos así.

### Cambiándolo o borrándolo

Clic izquierdo en la casilla donde **empieza**:

![Editando un enemigo](./img/05_ponedor_editar.png)

Ahí puedes cambiarle el tipo y la velocidad. La **X** lo borra. El paseo no se puede cambiar: si no te gusta, lo borras y lo pones otra vez.

### Poniendo un hotspot

Clic con el **botón derecho** en la casilla y escribe el tipo:

![Poniendo un hotspot](./img/05_ponedor_hotspot.png)

Si ya había uno en esa pantalla, **se mueve** a la casilla nueva, porque sólo puede haber uno. Para quitarlo, botón derecho encima y pones un 0.

### Empezando desde cero

Para un mapa nuevo, en el recuadro de arriba (`Create New`) rellena:

| Casilla | Qué va |
|---|---|
| `Map W`, `Map H` | El tamaño del mapa, en pantallas |
| `Scr W`, `Scr H` | **16** y **12**. Vienen puestos los del Spectrum, que son 15 y 10. Cámbialos |
| `Nenems` | 3 |
| `Adjust` | 0. O un **1** si **Mappy** te metió su tile negro y usas `--fixmappy` |
| `TS` | `..\gfx\ts.png` |
| `Map` | `level0.map` |
| `Output` | `level0.ene` |

Y pulsa `Create New`.

[Índice](./README.md)
