# src: la plantilla

Un güego pequeño y completo (*Lala Prologue*, convertido de MK1_NES `examples/06_lala_prologue`) para copiar y empezar el tuyo.

```
cp -r src games/mi_juego          (Linux)
xcopy /e /i src games\mi_juego    (Windows)
```

Luego `dev/build.sh` o `dev\build.bat`. El tutorial empieza en [`docs/es/README.md`](../docs/es/README.md).

| Carpeta | Qué |
|---|---|
| `map/level0.apor` | El mapa, los enemigos, los objetos y los comportamientos (Aportador) |
| `gfx/`, `ogt/` | Gráficos, música y efectos |
| `sections.txt` | Las secciones de scroll, para `build scroll` |
| `dev/` | Configuración, código y el *script* que lo compila todo |
| `legacy/` | El mismo mapa para Mappy y Ponedor. La plantilla no lo usa |
