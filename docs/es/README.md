# Documentación de MK1_SMS

Aquí vive la documentación de **MK1_SMS** (**AGNES** para la Sega Master System) para personas humanas. Si lo que buscas son medidas, ciclos y autopsias del compilador, eso está un piso más arriba, en [`docs/`](../).

## El tutorial

Vamos a construir un güego de plataformas de principio a fin: **Lala Prologue**. Al final lo estiraremos hasta que tenga scroll, y luego destriparemos **Sgt. Helmet**, **Cheril the Writer** y **Espitene** para ver cómo se hacen las cosas gordas.

* [Capítulo 1: Introducción](./tutorial-cap01.md)
* [Capítulo 2: Tileset](./tutorial-cap02.md)
* [Capítulo 3: Mapas](./tutorial-cap03.md)
* [Capítulo 4: Sprites](./tutorial-cap04.md)
* [Capítulo 5: Colocando cosas](./tutorial-cap05.md)

Y estos son los que están en el horno (o sea, que todavía no existen):

* Capítulo 6: Primer montaje: `config.h` de cabo a rabo
* Capítulo 7: Título, marcador y textos
* Capítulo 8: Música y efectos
* Capítulo 9: Metiendo mano: los ganchos de `my/`
* Capítulo 10: Más bichos y más trastos
* Capítulo 11: Varios niveles
* Capítulo 12: Scroll: secciones verticales, horizontales y de una pantalla
* Capítulo 13: Vista genital: **Sgt. Helmet's Training Day**
* Capítulo 14: Bancos y memoria: cuando el güego engorda
* Capítulo 15: Cosas de mayores: **Espitene** por dentro

## Referencias

También en el horno:

* Manual de `config.h`: todas las directivas, una por una
* Los ganchos de `my/`: cuándo se ejecuta cada uno y qué puedes tocar
* API del motor y de `neslib_sms`
* Herramientas: `smsgfx`, `apor2sms`, `rawmapchrrom`, `eneexp3`, `agnes_lib` y toda la familia

De momento tienes:

* [Mappy y Ponedor](./legacy.md): las herramientas de antes, y cómo pasarse al **Aportador**

Mientras llega lo demás, los `HOWTO.md` de cada güego y el [`README.md` de `neslib_sms`](../../neslib_sms/README.md) (en inglés) sacan de muchos apuros.
