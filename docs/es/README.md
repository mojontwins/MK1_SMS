# Documentación de MK1_SMS

Aquí vive la documentación de **MK1_SMS** (**AGNES** para la Sega Master System) para personas humanas. Si lo que buscas son medidas, ciclos y autopsias del compilador, eso está un piso más arriba, en [`docs/`](../). [In English, here](../en/README.md).

## El tutorial

Vamos a construir un güego de plataformas de principio a fin: **Lala Prologue**. Al final lo estiraremos hasta que tenga scroll, y luego destriparemos **Sgt. Helmet**, **Cheril the Writer** y **Espitene** para ver cómo se hacen las cosas gordas.

* [Capítulo 1: Introducción](./tutorial-cap01.md)
* [Capítulo 2: Tileset](./tutorial-cap02.md)
* [Capítulo 3: Mapas](./tutorial-cap03.md)
* [Capítulo 4: Sprites](./tutorial-cap04.md)
* [Capítulo 5: Colocando cosas](./tutorial-cap05.md)
* [Capítulo 6: `config.h`](./tutorial-cap06.md)
* [Capítulo 7: Título, marcador y textos](./tutorial-cap07.md)
* [Capítulo 8: Música y efectos](./tutorial-cap08.md)
* [Capítulo 9: Los ganchos](./tutorial-cap09.md)
* [Capítulo 10: Más bichos y más trastos](./tutorial-cap10.md)
* [Capítulo 11: Varios niveles](./tutorial-cap11.md)
* [Capítulo 12: Scroll](./tutorial-cap12.md)
* [Capítulo 13: Vista genital](./tutorial-cap13.md), con **Sgt. Helmet's Training Day**
* [Capítulo 14: Bancos y memoria](./tutorial-cap14.md), para cuando el güego engorda
* [Capítulo 15: Cosas de mayores](./tutorial-cap15.md), o **Espitene** por dentro

## Referencias

* [Manual de `config.h`](./config.md): todas las directivas, una por una
* [Los ganchos de `my/`](./ganchos.md): cuándo se ejecuta cada uno y qué puedes tocar
* [La API](./api.md): todas las funciones del motor y de `neslib_sms` que puedes llamar
* [Las herramientas](./herramientas.md): qué hace cada una y qué significa cuando se queja
* [Mappy y Ponedor](./legacy.md): las herramientas de antes, y cómo pasarse al **Aportador**

Los dibujos y los mapas de los ejemplos están en [`ejemplos/`](./ejemplos/). Y si te quedas con ganas, los `HOWTO.md` de cada güego y el [`README.md` de `neslib_sms`](../../neslib_sms/README.md) (en inglés) van todavía más al fondo.
