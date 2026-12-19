# MK1_SMS documentation

This is where the documentation of **MK1_SMS** (**AGNES** for the Sega Master System) for human beings lives. If you are after measurements, cycles and compiler autopsies, that's one floor up, in [`docs/`](../). [En español, aquí](../es/README.md).

## The tutorial

We'll build a platform gaem from start to finish: **Lala Prologue**. In the end we'll stretch it until it scrolls, and then we'll gut **Sgt. Helmet**, **Cheril the Writer** and **Espitene** to see how the big stuff is done.

* [Chapter 1: Introduction](./tutorial-ch01.md)
* [Chapter 2: Tileset](./tutorial-ch02.md)
* [Chapter 3: Maps](./tutorial-ch03.md)
* [Chapter 4: Sprites](./tutorial-ch04.md)
* [Chapter 5: Placing things](./tutorial-ch05.md)
* [Chapter 6: `config.h`](./tutorial-ch06.md)
* [Chapter 7: Title, HUD and texts](./tutorial-ch07.md)
* [Chapter 8: Music and sound effects](./tutorial-ch08.md)
* [Chapter 9: Hooks](./tutorial-ch09.md)
* [Chapter 10: More creatures and more stuff](./tutorial-ch10.md)
* [Chapter 11: Several levels](./tutorial-ch11.md)
* [Chapter 12: Scrolling](./tutorial-ch12.md)
* [Chapter 13: Genital view](./tutorial-ch13.md), with **Sgt. Helmet's Training Day**
* [Chapter 14: Banks and memory](./tutorial-ch14.md), for when the gaem puts on weight
* [Chapter 15: Grown-up stuff](./tutorial-ch15.md), or **Espitene** on the inside

## References

* [`config.h` manual](./config.md): every directive, one by one
* [The `my/` hooks](./hooks.md): when each one runs and what you can touch
* [The API](./api.md): every engine and `neslib_sms` function you can call
* [The tools](./tools.md): what each one does and what it means when it complains
* [Mappy and Ponedor](./legacy.md): our older tools, and how to move to **Aportador**

The drawings and maps for the examples are shared with the Spanish version, in [`docs/es/ejemplos/`](../es/ejemplos/). And if you want more, each gaem's `HOWTO.md` and the [`neslib_sms` `README.md`](../../neslib_sms/README.md) go even deeper.
