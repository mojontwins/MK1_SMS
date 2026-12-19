# Capítulo 4: Sprites

## Cosas que se mueven

Un **sprite** es un dibujo que va por libre. No está pegado a la rejilla del fondo: lo puedes poner en cualquier píxel de la pantalla, y el escenario de detrás ni se entera. Lala es un sprite, los bichos son sprites, y las piruletas y el marcador también.

Todos los de **Lala Prologue** están en `gfx/ss.png`:

![La hoja de sprites de Lala, con los nombres puestos](./img/04_hoja.png)

Los recuadros y los nombres los hemos puesto nosotros. Cada cuadrito es una **celda**, o sea, un dibujo completo. Los nombres (`sspl_00`, `ssen_00`…) son los que tendrán luego en el código, y ahora veremos de dónde salen.

## Un sprite son muchos sprites

La consola sólo sabe pintar sprites de **8×8 píxeles**. Lala mide 16×24, así que en realidad son seis sprites pequeños que van juntos a todas partes, como un equipo de natación sincronizada:

![Seis sprites y un punto de referencia](./img/04_punto.png)

A ese conjunto lo llamamos **metasprite**. La herramienta los monta sola y tú no tienes que preocuparte, pero hay tres reglas de la consola que sí te afectan cuando dibujas.

### Ocho por línea

En una misma línea horizontal de la pantalla sólo se ven **8 sprites de 8×8**. Lala mide dos de ancho. Cada bicho también. O sea que Lala y tres bichos a la misma altura son justo ocho. Añade la piruleta y ya hay dos trocitos que no salen.

El motor lo disimula: **Lala se pinta siempre la primera**, para que no desaparezca nunca, y los demás se van turnando. Si hay demasiada gente en la misma línea, parpadean. ¿Cómo se evita? Diseñando. No pongas a todos los bichos a la misma altura, y no dibujes enemigos anchísimos porque sí.

### La consola no tiene espejo

No sabe darle la vuelta a un sprite. Lala mirando a la derecha y Lala mirando a la izquierda son **dos dibujos diferentes** en la memoria. Tú sólo dibujas **el que mira a la derecha**, y la herramienta hace el otro. Pero ocupa el doble.

### Quince colores

Los sprites tienen su propia paleta: **15 colores y el transparente**, para todos a la vez. Lala, los bichos, los objetos y el marcador. Usamos 13, más el transparente, y por eso al compilar dice `palette 1: 14 colours`.

Aquí la herramienta es menos comprensiva que con el fondo. Si te pasas de quince, no los apaña por su cuenta. Se planta:

```
Fatal: sprites use more than 15 colours
```

## El transparente

Lo que en `ss.png` es **negro** no se pinta, y se ve el fondo que haya detrás. Se lo decimos a la herramienta en `gfx.spt`:

```
TRANSPARENT 0, 0, 0
```

¿La pega? Que entonces no puedes usar el negro para dibujar. Mira la poción en la hoja de sprites: por dentro es negra y, en el güego, a través del cristal se ve la pared. Como es de cristal, cuela.

Si tu muñeco necesita negro **de verdad**, cambia el color transparente por uno que no vayas a usar nunca. El clásico es el rosa chillón:

1. En `ss.png`, rellena de **255, 0, 255** todo el fondo, también los huequecitos: entre las piernas, el agujero de la llave…
2. En `gfx.spt`, pon `TRANSPARENT 255, 0, 255` justo **antes** de `OPEN ss.png`.
3. El marcador sigue teniendo el fondo negro, así que pon `TRANSPARENT 0, 0, 0` justo antes de `OPEN hud_spr.png`.

El orden importa: cada `TRANSPARENT` vale para lo que venga después. Y el negro pasa a ser un color más de los quince.

## `gfx.spt`, segunda parte

En el capítulo 2 vimos cómo se cortaba el tileset. Los sprites se cortan con la orden `SPRITES`:

```
OPEN ss.png
SPRITES sspl, 0, 0, 2, 3, 3, 1, -4, -8 FLIPPED

# Enemies: 4 types, 2 frames each, 2x2 characters
SPRITES ssen, 0, 24, 2, 2, 8, 1, 0, 0 FLIPPED

# Items: potion, key, lollipop
SPRITES ssit, 0, 40, 2, 2, 3, 1, 0, 0
```

Muchos números. Vamos con los de Lala, uno a uno:

| Valor | Qué significa |
|---|---|
| `sspl` | El nombre. Las celdas se llamarán `sspl_00`, `sspl_01`… |
| `0, 0` | En qué **píxel** de la imagen se empieza a cortar |
| `2, 3` | Cuánto mide cada celda, en **caracteres** de 8×8: 2×3 son 16×24 píxeles |
| `3, 1` | Cuántas celdas hay: 3 columnas, 1 fila |
| `-4, -8` | El desplazamiento. Ahora lo vemos |
| `FLIPPED` | Haz también la versión del espejo |

Ojo con las medidas, que unas van en píxeles y otras en caracteres. Nos equivocamos hasta nosotros.

Con `FLIPPED` salen dos versiones de cada celda: `sspl_00_a`, tal y como la has dibujado, y `sspl_00_b`, reflejada. Los objetos no miran a ningún sitio, así que no lo llevan y se llaman `ssit_00` a secas.

### El desplazamiento

El motor no sabe nada de sombreros. Para él, Lala es una **caja de 8×16 píxeles**: es lo que choca con las paredes, lo que se pincha y lo que cabe por los huecos. Y cuando dice «Lala está en tal sitio», habla de la esquina de arriba a la izquierda **de la caja**, el punto amarillo del dibujo de antes.

Pero la celda mide 16×24. Hay que pintarla un poco más a la izquierda y un poco más arriba para que la caja quede centrada y los pies coincidan. Cuatro píxeles a la izquierda y ocho hacia arriba: `-4, -8`.

Si tu protagonista mide **16×16**, el desplazamiento es `-4, 0`. Los enemigos y los objetos de 16×16 no tienen misterio: `0, 0`.

Que la caja sea más estrecha que el dibujo es a propósito. Si un bicho te roza la manga, no pasa nada, y el jugador piensa que es buenísimo. **Perdona siempre un poquito**. La gente no nota que la ayudas, pero nota cuando la matas sin tocarla.

## Quién usa cada dibujo

Ya tenemos las celdas cortadas y con nombre. Ahora hay que decirle al motor cuál va con qué. Eso está en `dev/assets/metasprites.h`, que son tres tablas.

### Lala

```c
const unsigned char * const spr_player [] = {
	// Facing right (offset 0)
	sspl_01_a,										// Standing (offset 0)
	sspl_02_a, sspl_01_a, sspl_00_a, sspl_01_a,		// Walk cycle (offset 1)
	sspl_00_a,										// Airborne (offset 5)

	// Facing left (offset 6)
	sspl_01_b,
	sspl_02_b, sspl_01_b, sspl_00_b, sspl_01_b,
	sspl_00_b
};
```

Seis entradas mirando a la derecha y otras seis, las mismas, mirando a la izquierda:

* La **0** es Lala quieta.
* De la **1** a la **4**, Lala andando. Son cuatro pasos hechos con sólo tres dibujos: pie, centro, otro pie, centro. Un truco más viejo que el hilo negro.
* La **5**, en el aire.

Elegir cuál toca en cada momento es cosa de `dev/my/player_frame_selector.h`, que son una docena de líneas de C. Si un día quieres un dibujo especial para cuando cae, o para cuando lleva un rato parada y se aburre, es ahí. Lo haremos en el capítulo 9.

### Los enemigos

```c
const unsigned char * const spr_enems0 [] = {
	ssen_00_a, ssen_01_a, 0, 0, ssen_00_b, ssen_01_b, 0, 0,		// 1
	ssen_02_a, ssen_03_a, 0, 0, ssen_02_b, ssen_03_b, 0, 0,		// 2
	ssen_04_a, ssen_05_a, 0, 0, ssen_04_b, ssen_05_b, 0, 0,		// 3
	ssen_06_a, ssen_07_a, 0, 0, ssen_06_b, ssen_07_b, 0, 0		// 4 (platform)
};
```

**Una línea por tipo de enemigo**, con ocho huecos: los dos dibujos de la animación mirando a la derecha, dos que sólo usan los que atacan o se mueren de forma especial, y lo mismo hacia la izquierda. Como los nuestros no hacen nada de eso, ponemos ceros.

Los cuatro tipos son, por orden, la araña rosa, el bicho azul, el murciélago verde y la **plataforma móvil**, que siempre es la 4.

### Los objetos

```c
const unsigned char * const spr_hs [] = {
	0, ssit_02, ssit_01, ssit_00
};
```

La posición es el tipo de objeto: el 0 es nada, el 1 son las **piruletas**, el 2 las **llaves** y el 3 las **pociones**, que dan una vida. En el mapa de Lala no hay ninguna poción. Las pondremos tú y yo en el próximo capítulo.

¿Y las que hay en `ts.png`? Esas son sólo para verlas en el editor. Las del güego son estas.

## El marcador

El marcador también son sprites: el corazón con el numerito que sale arriba a la izquierda. Está en `gfx/hud_spr.png`, quince dibujitos de 8×8 en fila: corazón, llave, enemigos, objeto, el signo igual y los números del 0 al 9. Puedes pintarles encima, pero **no les cambies el orden**.

Sale unos segundos cada vez que cambia algo y luego se esconde, para no tapar el güego. En el capítulo 7 hablaremos más de él.

## ¿Cabe todo?

`112 sprite tiles`, decía `smsgfx`. Son los patrones de 8×8 de todos los sprites. En la plantilla hay sitio para **192**.

La cuenta: Lala son 3 celdas × 6 patrones × 2 lados, que son 36. Los enemigos, 8 celdas × 4 × 2, otros 64. Los objetos, 12. Y el marcador, 15. Salen 127, pero hay trocitos repetidos y se quedan en 112.

Queda sitio para unos cuantos bichos más. Si algún día no te llega, hay dos soluciones, y las dos las usan nuestros güegos:

* Que **cada nivel cargue sus enemigos** y no estén todos a la vez.
* Que el protagonista se vaya **copiando a la VRAM sobre la marcha**, sólo el dibujo que se ve. Cheril tiene 22 posturas y ocupa lo que una sola.

Lo veremos en los capítulos 14 y 15.

## Vamos al lío

### 1. Lala de rojo

En `gfx/ss.png`, cambia el morado de Lala (**152, 120, 248**) por un rojo (**255, 0, 0**) en las tres celdas. Compila:

![Lala vestida de rojo](./img/04_gorro.png)

Los colores siguen siendo los mismos en número: se fue un morado y entró un rojo.

### 2. Cambio de papeles

En `metasprites.h`, cambia de sitio las líneas 1 y 2 de `spr_enems0`. Compila. Todas las arañas son ahora bichos azules, y viceversa, sin haber tocado un solo gráfico. La tabla manda.

### 3. Dale vida a un bicho

La animación de cada enemigo son sólo dos dibujos que se alternan. Coge el murciélago verde (las celdas `ssen_04` y `ssen_05`) y píntalo a tu gusto. Pista: si entre un dibujo y otro cambias **sólo una cosa**, las alas o los ojos, parece que se mueve. Si lo cambias todo, parece que tiembla.

### 4. Tu protagonista

Borra a Lala (perdón, Lala) y dibuja al tuyo en las mismas tres celdas de 16×24. Los pies, tocando el borde de abajo. El cuerpo, centrado. Que mire a la derecha. No hay que cambiar nada más: compila y a jugar.

## Resumiendo

* Los sprites están en `gfx/ss.png`, mirando **a la derecha**.
* Se cortan con `SPRITES` en `gfx.spt`, y se reparten en `dev/assets/metasprites.h`.
* 15 colores para todos, y 8 trozos de 8×8 por línea.
* El color transparente lo eliges tú con `TRANSPARENT`.

Ya tenemos casa e inquilinos. Queda repartir las habitaciones.

[← Capítulo 3: Mapas](./tutorial-cap03.md) · [Índice](./README.md) · [Capítulo 5: Colocando cosas →](./tutorial-cap05.md)
