# Fuentes del manual de Artesa

El manual (`doc/Artesa-User-Manual.pdf`) se genera desde esta carpeta. Los textos están en inglés.

## Generar el PDF

```
sudo apt-get install weasyprint python3-markdown fonts-inter
python3 doc/manual/build.py
```

Hace falta un clon de git: la portada lleva el commit y su fecha. Al terminar, `unresolved` debe
decir `set()` y `missing figs`, `[]`; si no, hay una referencia o una captura que no existe.

## Qué hay

| Fichero | Contenido |
|---|---|
| `ch/*.md` | Los capítulos |
| `fig/*.png` | Las capturas |
| `figs.py` | Los diagramas (SVG) |
| `style.css` | El aspecto |
| `menus.py`, `prefs.py`, `appx.py` | Sacan los apéndices del código fuente de Artesa |

Los apéndices (menús, atajos, preferencias, herramientas MCP, scripts, exportación y mapas MIDI) se
actualizan solos al generar el PDF. Los capítulos y las capturas, no: al añadir una función hay que
escribirla en `ch/`.

## Marcas propias

| Marca | Resultado |
|---|---|
| `{m:Menu > Orden}` | Ruta de menú |
| `{k:Ctrl+Z}` | Atajo |
| `## Título {#id}` y `{ref:id}` | Referencia con número de capítulo y página |
| `{fig:nombre\|Pie}` | Captura `fig/nombre.png` o diagrama de `figs.py` |
| `{new}` en un título, `{badge}` en el texto | Etiqueta «Artesa» |
| `# Título {part}` | Portadilla de parte |
| `{gen:nombre}` | Apéndice generado |
