# Capítulo 5: Colocando cosas

## Una casa vacía

Tenemos un castillo con mucho encanto y unos bichos con mucho carácter. Ahora hay que presentarlos. En este capítulo vamos a poner por el mapa los **enemigos**, las **plataformas móviles**, las **llaves** y las **piruletas**.

Para eso tenemos una herramienta, el **Ponedor**. Se llama así porque pone.

## Enemigos

Para el motor, un **enemigo** es cualquier cosa que se mueve sola. Las plataformas móviles también son enemigos, aunque te lleven en volandas. Es un nombre heredado y ya nadie se atreve a cambiarlo.

En cada pantalla puede haber **tres, como mucho**. Contando las plataformas.

De cada enemigo hay que decir cuatro cosas:

1. El **tipo**: qué es y qué dibujo lleva.
2. La casilla donde **empieza**.
3. La casilla donde **termina** su paseo.
4. El **atributo**, que en los enemigos normales es la velocidad.

### Los tipos

De momento nos quedamos con cuatro. Los números son las líneas de la tabla `spr_enems0` del capítulo anterior:

| Tipo | En Lala | Qué hace |
|---|---|---|
| **1** | La araña rosa | Va y viene. Si te toca, pierdes una vida |
| **2** | El bicho azul | Lo mismo |
| **3** | El murciélago verde | Lo mismo, pero en verde |
| **4** | La plataforma | Va y viene. Te puedes subir encima |

Del 1 al 3 se comportan **exactamente igual** y sólo cambia el dibujo. Hay bastantes más tipos, que persiguen, disparan o se esconden, pero hay que activarlos y son cosa del capítulo 10.

### El paseo

Los enemigos normales van del principio al final y vuelven, para siempre. Como los oficinistas.

![Tres clases de paseo](./img/05_trayectorias.png)

* Si el principio y el final están en la misma **fila**, va en **horizontal**.
* Si están en la misma **columna**, en **vertical**.
* Si no coinciden ni en una cosa ni en la otra, el bicho se mueve **en diagonal y rebota** dentro del rectángulo que forman las dos casillas. Esto empezó siendo un fallo del motor. Quedaba tan bien que lo ascendimos a característica.

Aquí tienes uno de los de rebotar, en tres momentos distintos:

![Un bicho azul rebotando](./img/05_diagonal.png)

A los enemigos **el escenario les da igual**: atraviesan paredes sin despeinarse. Si no quieres que un murciélago cruce un muro, no le pongas el final al otro lado.

Las **plataformas**, sólo en horizontal o en vertical. En diagonal no prometemos nada.

### La velocidad

El atributo es la velocidad, y tiene que ser **1, 2 o 4**:

| Valor | Píxeles por segundo | Para qué |
|---|---|---|
| **1** | 25 | Bichos tranquilos, plataformas en sitios complicados |
| **2** | 50 | Lo normal |
| **4** | 100 | Mala leche |

Lala corriendo va a 100, para que te hagas una idea. Son los mismos en una consola europea y en una americana, que de igualar las velocidades ya se ocupa el motor.

Otros números, no. El motor detecta que el bicho ha llegado al final cuando está **justo encima** de la casilla. Si va a saltos raros, se la puede pasar de largo, y entonces se va de la pantalla a ver mundo.

## Hotspots

Un **hotspot** es el sitio donde hay algo que coger. Hay **uno por pantalla** como mucho, y sólo tiene una casilla y un tipo:

| Tipo | Qué es |
|---|---|
| **1** | Objeto. En Lala, piruletas |
| **2** | Llave |
| **3** | Vida. La poción |

Como hay uno por pantalla, hay que echar cuentas **antes** de dibujar el mapa. Con 30 pantallas tienes 30 hotspots, ni uno más. Los nuestros son 26 piruletas y 4 llaves. Y como con **24** piruletas ya se gana, sobran dos: el jugador puede dejarse las que peor le caigan.

Ese 24 está en `dev/assets/levelset.h`:

```c
// # of objects to finish the level
const unsigned char l_player_max_objects [] =	{ 24 };
```

Si cambias el número de piruletas del mapa, **repasa este número**. Si pides más de las que hay, el güego no se acaba nunca. Es un clásico.

## El Ponedor

### Instalándolo

Copia `ponedor.exe` y `zlib1.dll` desde `src/utils` del repositorio [**MK1**](https://github.com/mojontwins/MK1) a la carpeta `tools` de **MK1_SMS**. Es un programa de Windows. Si ya copiaste `zlib1.dll` en el capítulo 1, te vale ese.

### Abriendo lo de Lala

En `enems/` hay dos cosas: `level0.ene`, que es donde está todo lo que hemos colocado, y `ponedor.bat`. Dale doble clic a `ponedor.bat`. Abajo, en el recuadro `Open existing`, escribe `level0.ene` y pulsa `Load Existing`:

![Abriendo un archivo en el Ponedor](./img/05_ponedor_abrir.png)

En la foto pone `enems.ene` porque es de un güego de Spectrum. Las fotos del programa de este capítulo son de allí, de la versión Spectrum de Lala, y por eso se ven esos ladrillos tan familiares con esos colores tan suyos.

El botón `Size` hace que se vea más grande. Yo lo pulso siempre.

El archivo `.ene` se acuerda de dónde están el mapa y el tileset: los busca en `map/` y en `gfx/`. Si cambias el mapa con **Mappy**, el Ponedor verá la versión nueva. Si lo tienes abierto, pulsa `Reload`.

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
| `Adjust` | 0. O un **1** si **Mappy** te metió su tile negro y usas `fixmappy` |
| `TS` | `..\gfx\ts.png` |
| `Map` | `..\map\level0.map` |
| `Output` | `level0.ene` |

Y pulsa `Create New`.

## Del Ponedor al güego

En `build` hay una línea para esto, y no tienes que tocarla:

```
"$T/eneexp3" ../enems/level0.ene assets/enems0.h 0 1 gencounter bin
```

`eneexp3` coge el `.ene` y saca los datos que van al cartucho. De paso, escribe en `dev/assets/enems0.h` cuántas cosas hay de cada tipo. Viene de perlas para pasar lista:

```c
#define MAX_ENEMS_TYPE_1_0 22
#define MAX_ENEMS_TYPE_2_0 18
#define MAX_ENEMS_TYPE_3_0 15
#define MAX_ENEMS_TYPE_4_0 15
...
#define MAX_HOTSPOTS_TYPE_1_0	26
#define MAX_HOTSPOTS_TYPE_2_0	4
```

Veintiséis piruletas y cuatro llaves. ¿Cuadra con los cerrojos de tu mapa? ¿Y con el número de objetos que pides para ganar?

## Cómo repartir sin hacer enemigos

(Sin hacerte enemigos, quiero decir.)

* **Nunca encima de por donde se entra.** El jugador no puede esquivar lo que todavía no ha visto. Entra por todos los lados de la pantalla y comprueba que tienes un segundo para mirar.
* **Que se pueda leer.** Un bicho que va y viene por un pasillo se entiende de un vistazo. Tres a la vez cruzándose en diagonal, no.
* **El premio, donde haya algo que pensar.** Una piruleta en mitad del camino es un trámite. Una piruleta encima de una mesa, con una araña bajando al lado, es una decisión.
* **Las plataformas, con paciencia.** Comprueba que se llega a ellas con el salto que tienes (¡3 tiles!) y que si fallas no es el fin del mundo.
* **No llenes todas las pantallas.** Una sin bichos de vez en cuando es un regalo.
* **Las llaves, lejos de su puerta**, pero no tanto que la gente se olvide de la puerta.

Y luego, que juegue **otra persona**, y tú calladito detrás. Duele, pero es como más se aprende.

## Vamos al lío

### 1. Un azul que rebota

En la pantalla 24, borra la araña que sube y baja y pon en su lugar un bicho azul: tipo **2**, desde la casilla X:1 Y:1 hasta la X:5 Y:6, con velocidad **2**. Ya has visto el resultado: es el de las fotos de la diagonal.

¿Has visto qué diferencia? Un bicho en vertical es una puerta que se abre y se cierra. Uno que rebota es un vecino pesado.

### 2. Vidas para todos

Decíamos que sobraban dos piruletas. Vamos a cambiar una por una poción. Ve a la pantalla 28 (en el Ponedor, `1C`) y, con el botón derecho en la casilla X:10 Y:3, pon un hotspot de tipo **3**:

![Una poción en la pantalla 28](./img/05_pocima.png)

Ahora hay 25 piruletas, una poción, y se sigue ganando con 24. Al cogerla, el corazón sube un punto.

Un detalle: en la plantilla **no hay tope de vidas**. Empiezas con 5, coges la poción y tienes 6. Si prefieres que 5 sea el máximo, añade esta línea en `dev/config.h`, debajo de la de `PLAYER_REFILL`:

```c
#define LIMIT_LIFE
```

¡Mira! Tu primera configuración. En el próximo capítulo hay unas cuantas más.

### 3. Puebla tu mapa

¿Hiciste el mapa de tres pantallas del capítulo 3? Crea su `.ene` con `Create New` y ponle:

* En la primera, **nada**. Que se aprenda a saltar en paz.
* En la segunda, **un** enemigo.
* En la tercera, un enemigo, una plataforma y el premio.

Y en `levelset.h`, pon los objetos que hagan falta para ganar. Compila y juega. Si lo has hecho todo bien, acabas de hacer un güego. Pequeño, sí, pero **con su principio y su final**, que es más de lo que puede decir mucha gente.

## Resumiendo

* Hasta **3 enemigos** (o plataformas) y **1 hotspot** por pantalla.
* Velocidades **1, 2 o 4**. Ni 3, ni 5, ni «a ver qué pasa».
* Si el principio y el final no están alineados, rebota.
* En `enems0.h` tienes el recuento. Que cuadren llaves, cerrojos y piruletas.

En el capítulo 6 nos metemos por fin en `config.h`. Trae bocadillo.

[← Capítulo 4: Sprites](./tutorial-cap04.md) · [Índice](./README.md)
