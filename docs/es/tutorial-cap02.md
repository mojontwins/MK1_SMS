# Capítulo 2: Tileset

## ¿Tile… qué?

Un *tile* es un azulejo. Un cachito de dibujo, cuadrado, del mismo tamaño que todos los demás cachitos. Con unos pocos azulejos diferentes puedes alicatar un cuarto de baño entero, y con unos pocos tiles puedes alicatar un castillo.

¿Por qué se hace así? Porque guardar el dibujo completo de una pantalla de Master System ocuparía unos 24 KB. **Lala Prologue** tiene treinta pantallas, así que serían más de 700 KB en un cartucho de 128. No cabe ni empujando. En cambio, si guardamos dieciséis dibujitos y una lista que diga cuál va en cada casilla, cada pantalla son 192 números y santas pascuas.

![La primera pantalla, por números](./img/02_pantalla_tiles.png)

Esta es la pantalla en la que empieza Lala, vista por el motor: 16 casillas de ancho y 12 de alto, y en cada una el número de un tile. Los ceros son vacío, los unos son ladrillo y los treces son el suelo con sus pelillos rosas.

La colección completa de azulejos de un güego (o de un nivel) es el **tileset**. Este es el de **Lala Prologue**:

![El tileset de Lala, numerado](./img/02_tileset_lala.png)

Fíjate en dos cosas. Una: **empezamos a contar en el 0**, como las personas de bien. Y dos: cada tile lleva debajo un número amarillo. Eso es el **comportamiento**, y es la otra mitad del asunto.

## Comportamientos

El motor no ve ladrillos ni pinchos. No tiene ni idea de lo que has dibujado. Lo único que sabe es que cada tile tiene un número que le dice qué pasa cuando el muñeco lo toca.

![Lo que ve el motor](./img/02_comportamientos.png)

A la izquierda, un salón del castillo: rojo lo que te para, y verde la rayita en la que te puedes subir. A la derecha, otra habitación con los pinchos en amarillo. Así de triste es la vida de un motor de güegos.

Los comportamientos que usa Lala son los básicos:

| Valor | Nombre | Qué pasa |
|---|---|---|
| **0** | Traspasable | Nada. Es aire, cielo, pared de fondo o un cuadro del tío Narciso |
| **1** | Mata | Se traspasa, pero quita una vida. Pinchos, lava, pota radioactiva |
| **4** | Plataforma | Te paras encima si caes desde arriba, pero puedes saltar a través desde abajo |
| **8** | Obstáculo | No se pasa por ningún lado. Piedro. Duro. Croc |
| **10** | Cerrojo | Un obstáculo que se abre si llevas una llave |

Mira otra vez el tileset. El ladrillo (1) es un 8. La mesita (11) y la vasija (12) son plataformas: puedes saltar desde debajo y subirte. Los pinchos (7) son un 1. Y la pared de ladrillo oscuro (3) es un 0, porque está al fondo. Que esté dibujada más oscura no es casualidad: **el jugador tiene que distinguir de un vistazo lo que es suelo de lo que es decorado**. Si lo consigues, tienes medio tileset hecho.

### Los comportamientos con más salsa

Hay más. Estos hay que activarlos en `config.h`, que es cosa del capítulo 6, pero está bien saber que existen mientras dibujas:

| Valor | Qué es | Se activa con |
|---|---|---|
| **2** | Arenas movedizas | `ENABLE_QUICKSANDS` |
| **9** | Obstáculo no seguro: si mueres, no reapareces ahí | (siempre) |
| **11** | Caja que se empuja | `PLAYER_PUSH_BOXES` |
| **24** (8+16) | Obstáculo que se rompe | `ENABLE_BREAKABLE` |
| **32** | Escalera | `ENABLE_LADDERS` |
| **34** | Tile que se recoge, como los anillos de **Espitene** | `ENABLE_TILE_GET` |
| **40** (8+32) | Cinta transportadora hacia la izquierda | `ENABLE_CONVEYORS` |
| **41** (8+32+1) | Cinta transportadora hacia la derecha | `ENABLE_CONVEYORS` |
| **68** (4+64) | Plataforma de hielo | `ENABLE_SLIPPERY` |
| **72** (8+64) | Obstáculo de hielo | `ENABLE_SLIPPERY` |
| **74** | Trampolín | `ENABLE_TRAMPOLINES` |

¿Ves esos números tan raros? No están puestos al tuntún: los normales se **suman**. Un 8 es un obstáculo, un 16 es «se rompe», y un 24 es un obstáculo que se rompe. El 10, el 11, el 32, el 34 y el 74 son casos especiales y van tal cual.

### Dónde se apuntan

En el **Aportador**, que es donde haremos también el mapa. Ábrelo y carga `map/level0.apor` (`Archivo > Abrir`). A la derecha tienes la paleta con los tiles. Haz **clic derecho** en cualquiera:

![El comportamiento de la vasija](./img/02_apor_behs.png)

Este es el de la vasija. Marcas lo que quieras y el programa hace la suma por ti. Los cerrojos, que son un 10, se ponen marcando el 8 y el 2. Los que no tienen nombre (32, 64) son los de la salsa: una cinta hacia la derecha es 8, 32 y 1.

Si pulsas la tecla **B**, verás el comportamiento de cada tile encima del mapa, con un color para cada cosa. Es la mejor manera de cazar despistes:

![El mapa, con los comportamientos](./img/02_apor_vista.png)

Graba con `CTRL + S`. Al compilar, los comportamientos salen del proyecto y van a parar a `dev/assets/behs.h`. Puedes mirarlo, pero **no lo edites**, que el *script* lo machaca.

### Tiles con plaza fija

Casi todos los tiles pueden ser lo que quieras, pero hay tres con trabajo asignado:

* **El tile 0** es el vacío. Cuando se abre un cerrojo, el motor pone un 0 en su lugar, y cuando empujas una caja, también. Así que el tile 0 tiene que quedar bien en cualquier parte. El cielo negro de Lala es perfecto.
* **El tile 14** es la **caja** si activas las cajas que se empujan. Al moverla, el motor pinta un 14 en la casilla nueva.
* **El tile 15** es el **cerrojo**. Este no es obligatorio: el número se dice en el *script* que compila el güego. Pero llevamos desde 2010 poniéndolo en el 15 y no vamos a cambiar ahora.

En Lala no hay cajas, así que el tile 14 es una piedra con un dibujo muy mono.

## Cómo se dibuja

Abre `gfx/ts.png`. Es una imagen de **256×32 píxeles**, o sea, dos filas de dieciséis tiles de 16×16:

![El png del tileset, con rejilla](./img/02_ts_rejilla.png)

La rejilla la hemos puesto nosotros para que se vea. **No dibujes la rejilla**, que nos conocemos: actívala en tu programa, a 16×16 con dos subdivisiones.

Y ya que estás configurando cosas:

* Dibuja con el **lápiz**, sin suavizado. Un pincel con antialias te llena el dibujo de colorines que no has pedido.
* Si cambias algo de tamaño, que sea **sin interpolación** («vecino más próximo»).
* Graba en `png`, sin transparencias.

En la segunda fila están la poción, la piruleta y la llave. El güego **no los usa**, porque los objetos son sprites y van en otro archivo. Están ahí para el **Aportador**, que dibuja los objetos en el mapa con los tiles **16**, **17** y **18**. Así ves una piruleta y no un cuadradito con un número.

Cuando cambies `ts.png`, dile al Aportador que lo vuelva a leer con `Archivo > Reimportar el tileset actual`. El güego siempre usa el `png` de `gfx/`, pero el editor tiene su propia copia dentro del proyecto. Si se te olvida, te avisamos al compilar.

### ¿Y si quiero más tiles?

Puedes tener **hasta 48**, que son tres filas. Hay que tocar dos cosas:

1. Que `ts.png` mida **256×48**.
2. En `gfx/gfx.spt`, cambiar `METATILES ts0, 0, 0, 16, 2` por `METATILES ts0, 0, 0, 16, 3`. Esos dos últimos números son las columnas y las filas.

Y reimportar el tileset en el Aportador, para que aparezcan los nuevos en la paleta.

Si vienes del Spectrum te estarás preguntando qué castigo tiene usar 48 en vez de 16. Pues ninguno: los mapas ocupan lo mismo. Aquí cada casilla es un byte entero y sobra cartucho.

## Los colores

La Master System tiene 64 colores. Cada uno es una mezcla de rojo, verde y azul, y de cada cosa puedes echar nada, un poco, bastante o mucho. O sea, **0, 85, 170 o 255**:

![Los 64 colores](./img/02_paleta.png)

Aquí tienes [los mismos 64 colores en un png pequeñito](./img/paleta_sms.png), para abrirlo en tu programa de dibujo e ir pinchando con el cuentagotas.

¿Y si usas un color que no está? No explota nada: el conversor lo cambia por el más parecido de los 64. De hecho los gráficos de Lala están dibujados con los colores de la NES, y por eso el azulito oscuro del fondo se ve un pelín más verdoso en la consola. Para empezar no importa. Para un güego tuyo, dibuja directamente con estos colores y te ahorrarás sorpresas.

### Dieciséis y ni uno más

El fondo tiene **una paleta de 16 colores para toda la pantalla**. No es por tile ni por carácter: son 16 en total, sumando el tileset y la fuente de letras.

Lala usa 15. ¿Te acuerdas de lo que salió al compilar?

```
smsgfx:  122 bg tiles,  112 sprite tiles; palette 0:  15 colours, palette 1:  14 colours
```

`palette 0` es la del fondo, y `palette 1` la de los sprites. Así que nos queda hueco para un color más. ¿Qué pasa si nos pasamos? Hemos hecho la prueba: pintamos un arcoíris en un tile que no se usa, y `smsgfx` dijo esto:

```
Warning: background palette full: (170,0,255) ( 32 px) -> (255,85,170)
Warning: background palette full: (255,170,0) ( 32 px) -> (170,85,0)
Warning: background palette full: (0,255,0) ( 32 px) -> (0,170,0)
…
```

Se entiende bien: no cabía ese morado, que salía en 32 píxeles, y lo ha cambiado por un rosa. **Sacrifica siempre los colores que menos se usan**. Si ves estos avisos, el güego funciona, pero algún dibujo no tendrá los colores que pintaste. Busca esos píxeles y arréglalos tú con más cariño que la máquina.

Hay un regalito. Si **todos** los colores de un cachito de 8×8 del fondo están también en la paleta de los sprites, `smsgfx` usa esa y no gasta sitio en la del fondo. Lo hace solo. Es decir, que si repites colores entre el escenario y los bichos, cunden más.

## Lo que pasa por debajo

Esto no lo necesitas para dibujar, pero te explicará qué quiere decir `122 bg tiles`.

A la consola los azulejos de 16×16 le vienen grandes: ella trabaja con cuadraditos de **8×8**, que llamaremos **patrones**. Así que cada tile nuestro se corta en cuatro:

![Un tile son cuatro patrones](./img/02_patrones.png)

Los patrones van a la **VRAM**, donde caben 448 y tienen que convivir el fondo y los sprites. En la plantilla se reparte así:

![La VRAM de Lala](./img/02_vram.png)

Haz la cuenta: 32 tiles por 4 son 128 patrones. ¡Pero el tileset de Lala sólo ocupa 58! Es que `smsgfx` **guarda una sola vez los patrones repetidos**, y como la consola sabe darle la vuelta al fondo (a los sprites no, pero al fondo sí), también aprovecha los que son iguales **reflejados** en un espejo, del derecho o del revés.

¿Qué significa esto para ti?

* Los tiles vacíos no cuestan nada.
* Un bloque simétrico es más barato que uno que no lo es. El tile 5, por ejemplo.
* No te obsesiones. Tienes 256 patrones para el fondo, menos 64 de las letras: caben 48 tiles aunque no se repita ni uno.

Si algún día te pasas, `smsgfx` se planta y te lo dice.

## `gfx.spt`: las instrucciones de montaje

¿Y cómo sabe `smsgfx` que los tiles están en `ts.png` y son de 16×16? Porque se lo decimos en `gfx/gfx.spt`. La parte del fondo es esta:

```
# The font: 64 characters (ASCII 32..95), tiles 0..63
OPEN font.png
CHARSET font, 0, 0, 32, 2

# The tileset: 16 x 2 metatiles of 16x16 pixels. Tiles 16, 17 and 18 are only
# for Aportador: it draws the refills, objects and keys with them
OPEN ts.png
METATILES ts0, 0, 0, 16, 2
```

Se lee casi como una receta:

* `OPEN` abre una imagen. Todo lo que venga después sale de ella.
* `CHARSET` corta caracteres de 8×8: desde el píxel (0, 0), 32 columnas y 2 filas. Es la fuente de letras.
* `METATILES` corta tiles de 16×16: desde el píxel (0, 0), 16 columnas y 2 filas. `ts0` es el nombre que tendrá luego en el código. Aquí a los tiles de 16×16 los llama *metatiles*, para no liarse con los pequeños.
* Las líneas que empiezan por `#` son comentarios.

El resto del archivo habla de los sprites y lo dejamos para el capítulo 4. Puedes ejecutar el conversor a mano, sin compilar el güego, para ver rápidamente cómo vas de colores y de sitio. Desde tu carpeta `gfx`:

```
    > ..\..\..\tools\smsgfx.exe gfx.spt      (Windows)
    $ ../../../tools/smsgfx gfx.spt          (Linux)
```

## Vamos al lío: manchándose las manos

Basta de teoría. Tres cositas, de menos a más.

### 1. Pintar el castillo de verde

Abre `gfx/ts.png` y, **sólo en los tiles 1 y 2** (los ladrillos claros), cambia estos dos colores:

| Antes | Después |
|---|---|
| 0, 235, 219 | 170, 255, 0 |
| 0, 139, 139 | 0, 170, 0 |

Graba, vete a `dev`, ejecuta `build` y mira:

![Lala en un castillo verde](./img/02_verde.png)

Todo el castillo, en todas las pantallas, cambiando dos tiles. Por esto molan los tiles. Y fíjate en que hemos usado un verde lima y un verde que ya estaban en los hierbajos, así que seguimos con 15 colores.

### 2. Vasijas malditas

Ahora no tocamos el dibujo, sólo el comportamiento. En el Aportador, clic derecho en la vasija (el tile 12), quita `4: plataforma` y marca `1: mata`. Graba el proyecto.

Compila y tírate encima de una vasija:

![Lala y la vasija maldita](./img/02_vasija.png)

A la izquierda, Lala a punto de tocarla con 5 de vida. A la derecha, 4, y reapareciendo en el último sitio seguro. El dibujo es el mismo, el mapa es el mismo, y el güego es otro. Además es una canallada, porque la vasija tiene cara de buena. No lo hagas en tus güegos. O avisa.

Déjalo otra vez como plataforma cuando te canses.

### 3. Tu propio tileset

Coge `ts.png` y píntale encima. Pero con cabeza: si mantienes cada cosa en su sitio (suelo donde hay suelo, pinchos donde hay pinchos) **el mapa te seguirá valiendo**, y podrás ver tu tileset en treinta pantallas sin haber dibujado un mapa. Cambia un par de tiles, compila, mira, y sigue. No pintes los dieciséis de golpe.

Si no sabes dibujar, hay tilesets nuestros a patadas en `games/` y en los ejemplos de [**MK1_NES**](https://github.com/mojontwins/MK1_NES). Recorta y pega. Para eso están.

## Cómo lo hacen los demás

![Tilesets de los güegos de ejemplo](./img/02_tilesets_juegos.png)

* **Sgt. Helmet** se ve desde arriba, así que lo primero que hay es suelo de varias clases. Las piedras, las vallas y los muros son obstáculos. Tiene tiles gastados en cosas únicas, como el ordenador que hay que volar y la moto. ¡Siendo 48, se lo puede permitir!
* **Cheril the Writer** usa la segunda fila para **variantes** de la primera: el mismo suelo con un caracol, con una piedrecita… Salpicando unas pocas, el escenario deja de parecer papel pintado. La lava del centro de la primera fila son en realidad arenas movedizas, y cambian de color solas. Lo veremos.
* **Espitene** es la demostración de que con dos rojos y un tablero de ajedrez tienes un mundo con personalidad. Y esa nube ocupa dos tiles.

## Consejos de abuelo

* **Empieza por lo imprescindible**: vacío, suelo, pared y pinchos. Con cuatro tiles ya puedes hacer un mapa.
* **Que se distinga el fondo**. Más oscuro, con menos contraste, con menos detalle. Lo dijimos antes, pero es que es lo más importante.
* **Pruébalos juntos**. Un tile puede ser precioso suelto y quedar horrible repetido veinte veces. Hazte un pegote de 4×4 en tu programa y mira si hace dibujos raros.
* **Guarda un par de colores** para luego. Siempre hacen falta.

## Resumiendo

* El tileset está en `gfx/ts.png`: tiles de 16×16, 16 por fila, hasta 3 filas.
* Los comportamientos se ponen en el **Aportador**: clic derecho en la paleta.
* Son 16 colores para todo el fondo, letras incluidas, de los 64 de la consola.
* `smsgfx` convierte, ahorra y se queja. Lee lo que dice.

En el próximo capítulo pondremos los azulejos en la pared.

[← Capítulo 1: Introducción](./tutorial-cap01.md) · [Índice](./README.md) · [Capítulo 3: Mapas →](./tutorial-cap03.md)
