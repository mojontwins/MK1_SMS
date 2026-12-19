# Capítulo 3: Mapas

## Alicatando

Ya tenemos azulejos. Ahora hay que ponerlos en la pared, uno a uno, hasta que aquello parezca un castillo. Este es el capítulo en el que tu güego deja de ser una idea y empieza a ser un sitio.

Este es el nuestro, enterito:

![El mapa de Lala Prologue](./img/03_mapa.png)

Son **6×5 pantallas**. Cada pantalla mide **16×12 tiles**, así que el mapa completo tiene 96×60 casillas. Las rayas blancas y los números los hemos puesto nosotros. Quédate con cómo se numeran las pantallas, de izquierda a derecha y de arriba abajo empezando por el 0, porque te va a hacer falta todo el rato. Lala empieza en la 24, abajo a la izquierda.

## ¿Qué tamaño le pongo?

Cada pantalla ocupa **192 bytes**, uno por casilla, uses los tiles que uses. Las treinta de Lala son 5.760 bytes. En el cartucho de 128 KB quedan libres más de 75.000, así que por sitio no va a ser. El límite real es otro: **un mapa tiene que caber en un banco**, o sea, en 16 KB, y eso son **85 pantallas distintas**. Si repites alguna idéntica, sólo se guarda una vez.

Pero que quepan ochenta y cinco no quiere decir que haya que ponerlas. Las tienes que dibujar tú, llenarlas de bichos tú y probarlas tú. Para un primer güego, entre quince y treinta van que chutan. Es mejor un mapa pequeño con gracia que un mapa enorme lleno de pasillos.

**Decídelo antes de empezar a colocar enemigos.** Cambiar el tamaño después se puede, pero el archivo de los bichos va atado al tamaño del mapa y da pereza rehacerlo.

## Antes de dibujar: ¿cuánto salta?

Esto es importante y todo el mundo se lo salta (¡ja!). No puedes diseñar un mapa de plataformas si no sabes adónde llega tu muñeco. Con la configuración de la plantilla lo hemos medido:

![El salto de Lala](./img/03_salto.png)

* Hacia arriba, **3 tiles**. Apretando el botón hasta el final, claro.
* Hacia delante, un hueco de **5 tiles** con carrerilla. El de 6 también se puede, pero hay que saltar con la puntita del pie en el borde. Eso es ser mala persona.
* Si sólo le das un toquecito al botón, Lala da un saltito de nada. El jugador puede medir.

Cuando en el capítulo 6 cambies estos valores para tu güego, vuelve a medir. Haz una pantalla de pruebas con escalones y huecos de varios tamaños. Es media hora y te ahorra rehacer medio mapa.

## Mappy

Para hacer el mapa usamos **Mappy**. Es viejo, es feo y no hemos encontrado nada que nos guste más. Necesitas la **versión mojona**, que lleva un par de apaños nuestros: está en el repositorio de [**MK1**](https://github.com/mojontwins/MK1), en `env/mappy-mojon.zip`. Descomprímela donde quieras.

**Mappy** maneja dos tipos de archivo:

* **`level0.fmp`** es el proyecto completo, con los dibujos de los tiles y todo. Es el que **abres** para trabajar.
* **`level0.map`** es una ristra de números, uno por casilla, y nada más. Es el que **lee el güego**.

Hay que grabar **los dos**, siempre. Se hace con `File → Save As`, escribiendo el nombre entero con su extensión, primero `level0.map` y luego `level0.fmp`. Cutre, pero efectivo. Si grabas sólo el `.fmp`, el güego no se entera de los cambios y te volverás loco. Si grabas sólo el `.map`, la próxima vez abrirás una versión antigua y perderás trabajo. En Mojonia hay un mono que se dedica exclusivamente a recordárnoslo. Tú ponte un post-it.

### Abriendo el de Lala

1. Abre `map/level0.fmp` con `File → Open`.
2. Ve a `MapTools → Dividers`, marca `Enable Dividers` y pon **256** en `Pixel gap x` y **192** en `Pixel gap y`. Son las medidas de una pantalla en píxeles. Aparecerán unas rayas azules que separan las pantallas.

A la derecha tienes la paleta de tiles. Pincha en uno para elegirlo, y pincha en el mapa para ponerlo. Y ya está, ya sabes usar **Mappy**.

### Empezando uno desde cero

Cuando te toque hacer el tuyo:

1. `File → New Map`. Sale un cuadro como este:

![Mappy: nuevo mapa](./img/03_mappy_nuevo.png)

   El 90×50 de la foto es de un güego de Spectrum. Aquí los tiles son de 16×16, y el mapa mide *pantallas de ancho* × 16 por *pantallas de alto* × 12. Para 6×5 pantallas son **96×60**.

2. `File → Import` y elige tu `gfx/ts.png`. Tus tiles aparecerán en la paleta de la derecha.

3. Pon las guías, como antes.

4. Graba `level0.fmp` en la carpeta `map/`. Ahora. No cuando acabes.

### Mappy y el tile negro

**Mappy** se empeña en que el tile 0 sea **completamente negro**. El de Lala lo es, así que no hay problema. Pero si tu tile 0 es un cielo azul, **Mappy** mete delante un tile negro suyo y todos los tuyos se corren un puesto: el 0 pasa a ser el 1, el 1 pasa a ser el 2…

No te pelees con él, que es muy mayor. Déjale, y luego avisas al conversor añadiendo la palabra `fixmappy` en la línea del mapa, que veremos un poco más abajo. Así resta uno a todo y aquí no ha pasado nada.

## Cómo hacer pantallas que no den vergüenza

Esto no es ninguna ciencia, pero después de unos cuantos mapas algo se aprende. Muchas veces, a base de hacerlo mal.

* **Los bordes tienen que casar.** Si a la derecha de una pantalla hay un pasillo, en la izquierda de la siguiente tiene que estar el mismo pasillo a la misma altura. El motor no lo comprueba. Lala aparecerá dentro de un muro, te mirará y te pedirá explicaciones. **Es el fallo más típico de nuestros güegos**, y mira que lo sabemos.
* **Lo mismo por arriba y por abajo.** Si en el suelo hay un agujero, en el techo de la pantalla de debajo tiene que seguir el agujero.
* **No dejes agujeros en la última fila de pantallas**, que debajo no hay nada.
* **Que se pueda volver.** Si el jugador cae en un sitio del que no puede salir, le toca reiniciar. Eso no es difícil, es feo.
* **De los pinchos se tiene que poder salir.** Los fosos, de dos tiles de hondo como mucho.
* **Huye de las líneas rectas.** Un suelo completamente plano de dieciséis tiles es aburrido. Pon un escalón, una piedra, una vasija con cara de circunstancias.
* **Enseña antes de castigar.** El primer pincho, a la vista y fácil de esquivar. Luego ya te vas viniendo arriba.
* **Pon cosas reconocibles.** El jugador se orienta con «la pantalla de las vasijas», no con «la pantalla 27».

Fíjate en el mapa de Lala. Los tejados rosas están siempre arriba, la tierra marrón está siempre abajo y la pared de ladrillo oscuro significa que estás dentro del castillo. Sin un solo cartel, sabes más o menos por dónde andas.

## Cerrojos

Un cerrojo es un tile más: lo pones en **Mappy** donde quieras que haya una puerta. En nuestro tileset es el **15**, el de la cerradura. Lala tiene cuatro, en las pantallas 5, 25 y dos en la 27.

Las **llaves** no se ponen aquí. Van con los objetos, en el capítulo 5.

Cuatro cosas que hay que saber:

* Cada cerrojo **gasta una llave** y cualquiera vale para cualquiera. No hay llaves de colores.
* Como no sabes en qué orden va a abrir el jugador, **piensa en el peor caso**. Si hay una llave encerrada detrás de una puerta, asegúrate de que nadie pueda gastar las demás en tonterías y quedarse sin ella.
* Una puerta de dos tiles de alto son **dos cerrojos**, y dos llaves. Haz las puertas de un tile, como nosotros: Lala tiene el sombrero muy flexible.
* Puede haber **16** como mucho.

## Del mapa al güego

En `dev/build.sh` (y en `build.bat`) está la línea que describe tu mapa:

```
# file, width, height (in screens), lock tile
echo "../map/level0.map,6,5,15,prefix=MAP_00" > data/maps.txt
```

Es una lista separada por comas:

| Trozo | Qué es |
|---|---|
| `../map/level0.map` | El archivo |
| `6,5` | Ancho y alto, **en pantallas** |
| `15` | Qué tile es el cerrojo |
| `prefix=MAP_00` | El nombre que tendrá en el código. No lo toques |

Si necesitas el apaño de **Mappy** y su tile negro, se añade así: `../map/level0.map,6,5,15,fixmappy,prefix=MAP_00`.

Con eso, `rawmapchrrom` parte el mapa en pantallas, apunta dónde están los cerrojos y lo deja listo para el cartucho. Al compilar dirá algo como:

```
MK1_SMS rawmapchrrom ~ ../map/level0.map (6x5) 30 screens, 5760 bytes
```

**Comprueba que el tamaño es el que esperas.** Y si ves esto otro:

```
MK1_SMS rawmapchrrom ~ ../map/level0.map (6x5) (warning: 1 tiles above 47) 30 screens, 5760 bytes
```

es que en el mapa hay un tile con un número mayor que 47, y no existe. Casi siempre es que falta el `fixmappy`, o que se te ha ido el ratón.

### Si cambias el tamaño

Hay que decirlo en **tres sitios**. Por ejemplo, para un mapa de 3×1:

1. En `build.sh` / `build.bat`, el `6,5` pasa a ser `3,1`.
2. En `dev/config.h`:

```c
#define MAP_W 					3		//
#define MAP_H					1		// Map dimmensions in screens
```

3. En `dev/assets/levelset.h`:

```c
const unsigned char l_map_w [] = 				{ 3 };
const unsigned char l_map_h [] =				{ 1 };
```

Y en ese mismo archivo, un poco más arriba, está **dónde empieza** el jugador: pantalla, X e Y. Si has quitado la pantalla 24, ya no puede empezar en la 24:

```c
const unsigned char l_scr_ini [] = 			{ 0 };
const unsigned char l_ini_x [] = 			{ 2 };
const unsigned char l_ini_y [] = 			{ 4 };
```

Además necesitarás un archivo de enemigos nuevo con el mismo tamaño. Lo haremos en el capítulo 5.

## Vamos al lío

### 1. Unas plataformas en el jardín

Abre `level0.fmp`, ve a la primera pantalla de abajo a la izquierda (la 24) y pon con el **tile 6**, el de la tierra colgando con hierba, tres plataformitas como estas:

![Plataformas en el jardín](./img/03_plataformas.png)

Graba el `.map`. Graba el `.fmp`. Compila. Lala empieza de pie encima de la de más arriba, porque la has puesto justo debajo de donde aparece.

Fíjate en que puedes saltar de una a otra **desde abajo**, atravesándolas. Es porque el tile 6 tiene comportamiento 4. Prueba a hacer lo mismo con el ladrillo (tile 1) y verás qué coscorrón.

### 2. Cerrar el paso

Pon un cerrojo en mitad de un pasillo y compila. Si abres `dev/assets/maps.h`, verás que el tuyo ha aparecido en la lista:

```c
const unsigned char map_00_locks [] = {
	0x05, 0xa6, 0x19, 0x79, 0x1b, 0x71, 0x1b, 0x7f
};
```

Esta es la lista original. Van de dos en dos, en hexadecimal: la pantalla, y la casilla con la Y primero y la X después. `0x19, 0x79` es la pantalla 25, fila 7, columna 9. No hace falta que hagas nada con esto, pero es bonito saber leerlo.

Recuerda que has puesto una puerta y no una llave. Ahora el güego a lo mejor no se puede terminar. Enhorabuena, has creado tu primer *bug* de diseño.

### 3. Tu primer mapa

Haz uno de **3×1**. Sólo tres pantallas: en la primera se aprende a saltar, en la segunda hay algo peligroso y en la tercera está el premio. Es dificilísimo hacerlas bien, y cuando te salgan tendrás el güego medio diseñado.

## Resumiendo

* El mapa se hace en **Mappy**: 16×12 tiles por pantalla, guías de 256×192.
* Se graban **dos** archivos: `.fmp` para ti y `.map` para el güego.
* El tamaño se dice en `build`, en `config.h` y en `levelset.h`.
* Los bordes tienen que casar. Los bordes. Los bordes.

Ya tenemos casa. En el próximo capítulo nos ocupamos de los inquilinos.

[← Capítulo 2: Tileset](./tutorial-cap02.md) · [Índice](./README.md) · [Capítulo 4: Sprites →](./tutorial-cap04.md)
