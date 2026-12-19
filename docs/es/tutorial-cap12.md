# Capítulo 12: Scroll

## Que se mueva

Los güegos de **MK1** van por pantallas, de toda la vida. Sales por la derecha, apagón, pantalla nueva. Tiene su encanto, y en el Spectrum no quedaba otra.

Pero la Master System sabe mover el fondo ella sola. Es de las cosas que mejor hace. Así que **MK1_SMS** puede pegar unas pantallas con otras y que la cámara siga a Lala.

¿Cuánto hay que programar? Nada. Compila así:

```
    > build.bat scroll
```

En Linux, `./build.sh scroll`. Sale otra ROM, `lala_scroll.sms`. Ábrela y date una vuelta.

![Scroll](./img/12_scroll.png)

Es el mismo mapa, los mismos bichos y el mismo código. En serio.

## Secciones

El castillo tiene 6×5 pantallas, y la Master System no es muy amiga de mover el fondo en las dos direcciones a la vez. Así que partimos el mapa en **secciones**. Una sección es un grupo de pantallas en línea recta:

* **en fila**, y entonces el scroll es horizontal;
* **en columna**, y es vertical;
* o **una pantalla suelta**, que se queda quieta, como siempre.

Dentro de una sección, la cámara te sigue. Al pasar de una a otra hay un fundido, como antes.

Las secciones se dibujan con letras en `sections.txt`, en la carpeta de tu güego. Un bloque por mapa, una letra por pantalla, y **la misma letra es la misma sección**:

```
map level0.map
AAFGHI
BBFGJJ
CCFGKK
DDFGLL
EEFGMM
```

Y esto es lo que significa, puesto encima del castillo:

![Las secciones del castillo](./img/12_secciones.png)

Cinco pisos en el ala izquierda, de la `A` a la `E`. Dos torres, la `F` y la `G`, que se recorren de arriba abajo. Cuatro pisos en el ala derecha. Y dos habitaciones sueltas, la `H` y la `I`, que son los áticos.

No está puesto al azar. Un castillo tiene pasillos y tiene torres, y las secciones **cuentan la forma del sitio**. Por un pasillo se anda, y por una torre se sube.

### Las reglas

* Una sección es **una línea recta**, sin huecos. Si haces una L, el conversor se niega.
* Una letra que sale una sola vez es una pantalla quieta. También puedes poner un punto, `.`
* Puede ser tan larga como quieras.
* En el nombre del mapa, pon el `.map`, aunque tú uses el `.apor`. Es el que genera `apor2sms`.

Cuando cambies el tamaño del mapa en el Aportador, acuérdate de cambiar también este dibujo. Si no cuadran, te lo dirá al compilar.

### Con varios niveles

En el güego del capítulo 11 hay dos mapas, así que hacen falta dos bloques. El parque son cuatro pantallas seguidas:

```
map level1.map
AAAA
```

Las letras empiezan de nuevo en cada mapa. Y en `levelset.h`, la segunda columna de las dos listas de secciones:

```c
	const unsigned char * const l_sec_room [] = { MAP_00_sec_room, MAP_01_sec_room };
	const unsigned char * const l_sec_info [] = { MAP_00_sec_info, MAP_01_sec_info };
```

## La cámara

La cámara no va pegada a Lala. Hay una zona en el centro en la que puedes moverte sin que se mueva nada, y sólo cuando te sales de ahí la cámara va detrás:

![La zona muerta](./img/12_camara.png)

Se llama **zona muerta**, y está ahí porque una cámara que se mueve con cada pasito marea. Sobre todo al saltar: si el fondo subiera y bajara en cada salto, habría que repartir bolsas.

Si la quieres distinta, añade estas en `config.h`. Son píxeles de la pantalla:

```c
#define SCROLL_ZONE_LEFT		96		// En las horizontales
#define SCROLL_ZONE_RIGHT		144
#define SCROLL_ZONE_TOP			64		// En las verticales
#define SCROLL_ZONE_BOTTOM		104
#define SCROLL_MAX_SPEED		3		// Píxeles por cuadro, como mucho
```

Esos son los valores que se usan si no pones nada. Si Lala va a toda pastilla hacia la derecha, el jugador quiere ver qué viene por la derecha: baja los dos primeros y tendrá más sitio por delante, aunque lo pierda al volver.

`SCROLL_MAX_SPEED` tiene que ser mayor que lo más rápido que se mueva Lala. Son 2 píxeles por cuadro al andar y 4 al caer del todo, y por eso en las caídas largas la cámara se queda un pelín atrás. Si te molesta, baja `PLAYER_VY_FALLING_MAX`.

## Diseñando para el scroll

Aquí viene lo bueno. Que compile a la primera no quiere decir que **funcione** a la primera.

### Se ve lo que hay al lado

Pantalla a pantalla, cada una es una habitación cerrada y cada cambio es una sorpresa. Con scroll, ves venir las cosas. Es más justo y se juega más rápido, pero las sorpresas desaparecen.

Y al revés: un bicho que estaba colocado para pillarte al entrar ahora se ve desde lejos, dándole paseítos a nadie. Repásalos.

### Las costuras

Antes, entre una pantalla y la siguiente había un fundido, y daba igual que no pegaran del todo. Ahora se ven **juntas**. Si el suelo de una es de ladrillo y el de la otra de piedra, se nota la costura.

Pasa `Mapa > Comprobar bordes de pantalla` en el Aportador y mira el mapa desde lejos, con el zoom al mínimo. Si parece un sitio, vas bien. Si parecen treinta postales, hay trabajo.

### Seis bichos

El motor lleva a la vez los enemigos de las **dos** pantallas que se ven. Seis en vez de tres. Sigue siendo una máquina de 1985: si las dos están hasta arriba de fantasmas, puede perder algún cuadro. En el castillo, con los bichos que tiene, va fluido.

### El borde izquierdo

En las secciones horizontales hay una tira de 8 píxeles a la izquierda que no se ve. Es la cortina detrás de la que la consola pinta la columna que está a punto de salir. Lo hacen casi todos los güegos de Master System. Fíjate y ya no podrás dejar de verlo.

## Lo que cambia por dentro

Si has hecho ganchos, casi todos seguirán funcionando. `n_pant` es la pantalla en la que está Lala, `prx` y `pry` su sitio dentro de ella, y las coordenadas siguen siendo las de **esa pantalla**, como siempre. El motor se ocupa de ponerlo todo donde toca.

Hay cuatro cosas que saber:

* `on_entering_screen.h` se ejecuta al pasar de una pantalla a otra, aunque no haya fundido.
* `map_renderer_customization.h` se ejecuta para cada pantalla que **entra en la ventana**, antes de que llegue Lala. Ahí, `n_pant` es la pantalla que se está montando.
* Si pintas un sprite tuyo, la Y tiene que pasar por `scr_y ()`, que la convierte en la de la pantalla. Lo que va fijo, como el reloj del capítulo 9, se pinta tal cual.
* En las secciones horizontales, las estrellas de Lala desaparecen al llegar al borde de su pantalla. En las verticales pasan a la siguiente.

Y hay un par de cosas que el scroll no sabe hacer, como las cuchillas del mapa (`CHAC_CHAC_FROM_MAP`). Si enciendes alguna, te lo dirá el compilador.

## ¿Y si sólo quiero scroll?

La plantilla hace las dos versiones para que las compares. Cuando te decidas por el scroll, deja fijo el modo. En `build.bat`, cambia

```
set VARIANT=
```

por

```
set VARIANT=-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL
```

En `build.sh` es `VARIANT="-DMAP_SCROLL_SECTIONS -Ca-DMAP_SCROLL"`. Y ya no hace falta escribir `scroll`.

Si tu mapa mide **una sola pantalla de ancho** y quieres que sea todo vertical, hay un modo más sencillo, sin secciones: `MAP_SCROLL_VERTICAL`. Es el de Sgt. Helmet, y lo vemos en el capítulo siguiente.

## Vamos al lío

### 1. Dibuja tus secciones

Coge el castillo y pártelo de otra forma. Todo en filas, por ejemplo:

```
AAAAAA
BBBBBB
CCCCCC
DDDDDD
EEEEEE
```

Compila y juega. Es otro güego: las torres se convierten en una pila de pisos, y subir por ellas es un fundido detrás de otro. ¿Mejor? ¿Peor? Ahora ya tienes criterio para decidirlo.

### 2. La torre

Haz un mapa de 1×6, todo una sección, y sube. Con un trampolín de vez en cuando y bolas cayendo. Esto ya es un nivel entero.

### 3. Respirar

Pon una pantalla suelta entre dos secciones largas, con una poción y sin bichos. El fundido, que antes era un estorbo, ahora sirve para algo: dice «descansa, que has llegado».

## Resumiendo

* `build.bat scroll` y `sections.txt`. No hay más.
* Una letra, una sección. En línea recta.
* Fila, horizontal. Columna, vertical. Suelta, quieta.
* Las secciones cuentan la forma del sitio.
* Repasa bichos y costuras, que ahora se ve todo.

Con esto, Lala Prologue está terminado: portada, música, reglas propias, dos niveles y scroll. Enhorabuena. De aquí en adelante tocan cosas raras, y la primera es mirar a nuestros personajes desde arriba.

[← Capítulo 11: Varios niveles](./tutorial-cap11.md) · [Índice](./README.md) · [Capítulo 13: Vista genital →](./tutorial-cap13.md)
