# Capítulo 3: Mapas

## Alicatando

Ya tenemos azulejos. Ahora hay que ponerlos en la pared, uno a uno, hasta que aquello parezca un castillo. Este es el capítulo en el que tu güego deja de ser una idea y empieza a ser un sitio.

Este es el nuestro, enterito:

![El mapa de Lala Prologue](./img/03_mapa.png)

Son **6×5 pantallas**. Cada pantalla mide **16×12 tiles**, así que el mapa completo tiene 96×60 casillas. Las rayas blancas y los números los hemos puesto nosotros. Quédate con cómo se numeran las pantallas, de izquierda a derecha y de arriba abajo empezando por el 0, porque te va a hacer falta todo el rato. Lala empieza en la 24, abajo a la izquierda.

## ¿Qué tamaño le pongo?

Cada pantalla ocupa **192 bytes**, uno por casilla, uses los tiles que uses. Las treinta de Lala son 5.760 bytes. En el cartucho de 128 KB quedan libres más de 75.000, así que por sitio no va a ser. El límite real es otro: **un mapa tiene que caber en un banco**, o sea, en 16 KB, y eso son **85 pantallas distintas**. Si repites alguna idéntica, sólo se guarda una vez.

Pero que quepan ochenta y cinco no quiere decir que haya que ponerlas. Las tienes que dibujar tú, llenarlas de bichos tú y probarlas tú. Para un primer güego, entre quince y treinta van que chutan. Es mejor un mapa pequeño con gracia que un mapa enorme lleno de pasillos.

El tamaño se puede cambiar cuando quieras, así que no te agobies. Empieza pequeño y ya crecerá.

## Antes de dibujar: ¿cuánto salta?

Esto es importante y todo el mundo se lo salta (¡ja!). No puedes diseñar un mapa de plataformas si no sabes adónde llega tu muñeco. Con la configuración de la plantilla lo hemos medido:

![El salto de Lala](./img/03_salto.png)

* Hacia arriba, **3 tiles**. Apretando el botón hasta el final, claro.
* Hacia delante, un hueco de **5 tiles** con carrerilla. El de 6 también se puede, pero hay que saltar con la puntita del pie en el borde. Eso es ser mala persona.
* Si sólo le das un toquecito al botón, Lala da un saltito de nada. El jugador puede medir.

Cuando en el capítulo 6 cambies estos valores para tu güego, vuelve a medir. Haz una pantalla de pruebas con escalones y huecos de varios tamaños. Es media hora y te ahorra rehacer medio mapa.

## El Aportador

Antes hacíamos los mapas en un programa y colocábamos los bichos en otro. Se pasaba uno el día exportando, copiando archivos y olvidándose de copiarlos. Ya no. Ahora está todo en el **Aportador**: el mapa, los comportamientos, los enemigos y los objetos, en un solo archivo que acaba en `.apor`.

(Si vienes de la vieja escuela y no quieres soltar **Mappy** y **Ponedor**, siguen funcionando. Lo contamos en [otro documento](./legacy.md), para no molestar.)

Abre `map/level0.apor` con `Archivo > Abrir`:

![Lala en el Aportador](./img/03_apor_mapa.png)

* En el centro, el **mapa entero**. Las líneas amarillas separan las pantallas, y cada una lleva su número en la esquina.
* A la derecha, la **paleta** con tus tiles.
* Abajo, el chivato: en qué pantalla estás, en qué casilla, en qué píxel y qué tile hay. Son los mismos números que usa el motor, así que te servirán para todo.

### Pintando

Arriba a la izquierda, comprueba que está puesto el modo **Mapa**. Pincha un tile en la paleta y pinta. Lo básico es esto:

| | |
|---|---|
| **Botón izquierdo** | Pintar. Se puede arrastrar |
| **Botón derecho** | Borrar, o sea, poner el tile 0 |
| **ALT + botón izquierdo** | Coger el tile que hay debajo |
| **Cursores** | Saltar de pantalla en pantalla |
| **CTRL + rueda** | Zoom |
| **Botón central**, o ESPACIO + izquierdo | Arrastrar la vista |
| **CTRL + Z** | Huy |

Y cuando le cojas el gusto:

| | |
|---|---|
| **MAYÚSCULAS + arrastrar** | Seleccionar un trozo |
| **CTRL + C**, **CTRL + V** | Copiarlo y pegarlo las veces que quieras. ESC termina |
| **CTRL + F** | Rellenar lo seleccionado con el tile actual |
| **CTRL + R** | Cambiar un tile por otro en todo el mapa |
| **G**, **N**, **E**, **B** | Rejilla, números de pantalla, enemigos y comportamientos |

`CTRL + S` graba. **Y ya está**: no hay que exportar nada. Al compilar, el *script* lee el `.apor` directamente. El botón `Exportar` saca los archivos de las herramientas antiguas, y aquí no lo necesitas.

### Empezando uno desde cero

Cuando te toque hacer el tuyo, `Archivo > Nuevo`:

![Proyecto nuevo](./img/03_apor_nuevo.png)

Ojo, que los valores que trae puestos son los del Spectrum. Para la Master System, **las pantallas son de 16×12**. Si se te olvida, el *script* se niega a compilar y te lo dice. El tamaño del mapa va en pantallas, y los enemigos por pantalla son siempre 3.

Luego:

1. `Archivo > Importar > Tileset` y elige tu `gfx/ts.png`.
2. Pon el comportamiento de cada tile, como en el capítulo 2.
3. Graba en `map/level0.apor`. Ahora. No cuando acabes.

## Cómo hacer pantallas que no den vergüenza

Esto no es ninguna ciencia, pero después de unos cuantos mapas algo se aprende. Muchas veces, a base de hacerlo mal.

* **Los bordes tienen que casar.** Si a la derecha de una pantalla hay un pasillo, en la izquierda de la siguiente tiene que estar el mismo pasillo a la misma altura. Si no, Lala aparecerá dentro de un muro, te mirará y te pedirá explicaciones. **Es el fallo más típico de nuestros güegos**, y mira que lo sabemos.
* **Lo mismo por arriba y por abajo.** Si en el suelo hay un agujero, en el techo de la pantalla de debajo tiene que seguir el agujero.
* **No dejes agujeros en la última fila de pantallas**, que debajo no hay nada.
* **Que se pueda volver.** Si el jugador cae en un sitio del que no puede salir, le toca reiniciar. Eso no es difícil, es feo.
* **De los pinchos se tiene que poder salir.** Los fosos, de dos tiles de hondo como mucho.
* **Huye de las líneas rectas.** Un suelo completamente plano de dieciséis tiles es aburrido. Pon un escalón, una piedra, una vasija con cara de circunstancias.
* **Enseña antes de castigar.** El primer pincho, a la vista y fácil de esquivar. Luego ya te vas viniendo arriba.
* **Pon cosas reconocibles.** El jugador se orienta con «la pantalla de las vasijas», no con «la pantalla 27».

Fíjate en el mapa de Lala. Los tejados rosas están siempre arriba, la tierra marrón está siempre abajo y la pared de ladrillo oscuro significa que estás dentro del castillo. Sin un solo cartel, sabes más o menos por dónde andas.

## El comprobador de bordes

Lo de que casen los bordes lo fallamos tanto que hemos acabado enseñándoselo a una máquina. Pulsa `CTRL + B`:

![Los bordes de Lala](./img/03_apor_bordes.png)

Ejem. **Cuatro errores en nuestro propio mapa.** Te juro que esto no estaba preparado.

Cada línea es un borde en el que a un lado hay un obstáculo y al otro no. Pincha en una y te lleva al sitio, con las casillas marcadas en rojo. Los avisos azules son agujeros por los que se puede salir del mapa. Los de arriba, si son cielo, dan igual.

Que salga un error no quiere decir siempre que haya un problema. Toca mirar:

* El de las pantallas **27 y 28** es un **cerrojo**. Claro, a un lado hay una puerta y al otro no. Está bien como está.
* El de las pantallas **25 y 26** es una **lápida** pegada al borde. Lo hemos probado: si vienes por la izquierda te para y hay que saltarla, y si vienes por la derecha la atraviesas. Es raro, pero no se queda uno atascado.
* Los de las pantallas **1 y 7** y **3 y 9** están entre un piso y otro. Esos te los dejamos a ti.

Lo peligroso de verdad es poder entrar en una pantalla **por dentro de una pared**. Si ves una línea roja, ve al sitio y pásala andando en las dos direcciones.

## Cerrojos

Un cerrojo es un tile más: lo pones donde quieras que haya una puerta. En nuestro tileset es el **15**, el de la cerradura. Lala tiene cuatro, en las pantallas 5, 25 y dos en la 27.

Las **llaves** no se ponen aquí. Van con los objetos, y las pondremos en el capítulo 5.

Cuatro cosas que hay que saber:

* Cada cerrojo **gasta una llave** y cualquiera vale para cualquiera. No hay llaves de colores.
* Como no sabes en qué orden va a abrir el jugador, **piensa en el peor caso**. Si hay una llave encerrada detrás de una puerta, asegúrate de que nadie pueda gastar las demás en tonterías y quedarse sin ella.
* Una puerta de dos tiles de alto son **dos cerrojos**, y dos llaves. Haz las puertas de un tile, como nosotros: Lala tiene el sombrero muy flexible.
* Puede haber **16** como mucho.

## Del mapa al güego

Al compilar verás pasar esto:

```
== map, enemies and hotspots
apor2sms: ../map/level0.apor: 6x5 screens, 70 enemies, 26 objects, 4 keys, 0 refills
MK1_SMS rawmapchrrom ~ data/level0.map (6x5) 30 screens, 5760 bytes
```

`apor2sms` abre tu proyecto y reparte: el mapa por un lado, los bichos por otro y los comportamientos por otro. Luego `rawmapchrrom` parte el mapa en pantallas y apunta dónde están los cerrojos.

La primera línea es un **inventario**, y conviene mirarla: ¿cuadran las llaves con los cerrojos? ¿Hay tantos objetos como creías?

`apor2sms` también se queja cuando ve cosas raras: un tile que no existe, un enemigo con una velocidad imposible, un tileset que ha cambiado y no has reimportado. Lee lo que dice, que lo hace por tu bien.

### Si cambias el tamaño

`Mapa > Propiedades`, pones el nuevo y grabas. Lo que ya había se queda en su sitio, bichos incluidos. El tamaño llega solo hasta el motor y no hay que apuntarlo en ningún lado.

Lo que sí tienes que revisar es `dev/assets/levelset.h`, donde se dice **en qué pantalla empieza** el jugador y en qué casilla. Si has quitado la pantalla 24, ya no puede empezar en la 24:

```c
const unsigned char l_scr_ini [] = 			{ 0 };
const unsigned char l_ini_x [] = 			{ 2 };
const unsigned char l_ini_y [] = 			{ 4 };
```

Acuérdate de que la Y empieza a contar en **1**. Si en el Aportador la casilla es la (2, 3), aquí va un 2 y un 4.

Un poco más abajo está cuántos objetos hay que coger para ganar. Si cambia el número de pantallas, seguramente cambie también eso.

## Vamos al lío

### 1. Unas plataformas en el jardín

Ve a la primera pantalla de abajo a la izquierda (la 24), coge el **tile 6**, el de la tierra colgando con hierba, y pinta tres plataformitas:

![Pintando plataformas en la pantalla 24](./img/03_apor_plataformas.png)

Están en las casillas (1, 4) y (2, 4), (4, 6) y (5, 6), y (2, 8) y (3, 8). Graba, compila y juega:

![Plataformas en el jardín](./img/03_plataformas.png)

Lala empieza de pie encima de la de más arriba, porque la has puesto justo debajo de donde aparece.

Fíjate en que puedes saltar de una a otra **desde abajo**, atravesándolas. Es porque el tile 6 tiene comportamiento 4. Prueba a hacer lo mismo con el ladrillo (tile 1) y verás qué coscorrón.

### 2. De detectives

Abre el comprobador de bordes y mira los dos que quedan, el de las pantallas 1 y 7 y el de las 3 y 9. ¿Se puede llegar hasta ahí? ¿Pasa algo malo si llegas? Empieza la partida al lado, con el truco del capítulo 1, y pruébalo. Luego decide si lo arreglas o lo dejas. Las dos respuestas valen, siempre que sepas por qué.

### 3. Cerrar el paso

Pon un cerrojo (tile 15) en mitad de un pasillo y compila. Si abres `dev/assets/maps.h`, verás que el tuyo ha aparecido en la lista:

```c
const unsigned char map_00_locks [] = {
	0x05, 0xa6, 0x19, 0x79, 0x1b, 0x71, 0x1b, 0x7f
};
```

Esta es la lista original. Van de dos en dos, en hexadecimal: la pantalla, y la casilla con la Y primero y la X después. `0x19, 0x79` es la pantalla 25, fila 7, columna 9. No hace falta que hagas nada con esto, pero es bonito saber leerlo.

Recuerda que has puesto una puerta y no una llave. Ahora el güego a lo mejor no se puede terminar. Enhorabuena, has creado tu primer *bug* de diseño.

### 4. Tu primer mapa

Haz un proyecto nuevo de **3×1**. Sólo tres pantallas: en la primera se aprende a saltar, en la segunda hay algo peligroso y en la tercera está el premio. Es dificilísimo hacerlas bien, y cuando te salgan tendrás el güego medio diseñado.

## Resumiendo

* El mapa se hace en el **Aportador**: 16×12 tiles por pantalla.
* Todo va en `map/level0.apor`. Grabas, compilas y ya.
* `CTRL + B` comprueba los bordes. Los bordes. Los bordes.
* Dónde empieza el jugador se dice en `dev/assets/levelset.h`.

Ya tenemos casa. En el próximo capítulo nos ocupamos de los inquilinos.

[← Capítulo 2: Tileset](./tutorial-cap02.md) · [Índice](./README.md) · [Capítulo 4: Sprites →](./tutorial-cap04.md)
