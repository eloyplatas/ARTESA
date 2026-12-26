<p align="center"><img src="gtk2_ardour/resources/Artesa-icon_256px.png" width="110" alt="Logo de Artesa"></p>

# Artesa

Artesa es una versión personal del DAW [Ardour](https://ardour.org) para Linux: grabación de bandas y solistas, mezcla,
masterización y producción electrónica. Conserva casi todo Ardour y le añade plugins JSFX, Ableton Link, herramientas de
restauración e IA que funcionan en tu equipo, y control desde Claude.

![El editor de Artesa con una sesión de ejemplo](doc/manual/fig/editor.png)

**[Manual de usuario (PDF, en inglés)](doc/Artesa-User-Manual.pdf)** ·
**[Compilar](README-ARTESA.md#compilar-debian-13-trixie)** ·
**[Documentación completa](README-ARTESA.md)**

> [!NOTE]
> Es un proyecto personal en desarrollo, sin relación con el equipo de Ardour. No les envíes a ellos los fallos de Artesa.
> No hay versiones compiladas: hay que compilarla. Las instrucciones son para Debian 13.

## Qué añade a Ardour

| | |
|---|---|
| **Plugins** | [JSFX](README-ARTESA.md#qué-se-ha-añadido-o-mantenido) (los efectos de REAPER) con su interfaz y recarga en caliente, y ayuda para usar [plugins de Windows](README-ARTESA.md#plugins-de-windows-wine--yabridge) con Wine y yabridge |
| **Mezcla** | [Pantalla y Reverb IR](README-ARTESA.md#pantalla-y-reverb-ir-respuestas-a-impulso): impulsos de pantallas con dos micros y de reverbs, [botón FX](README-ARTESA.md#escuchar-una-pista-sin-sus-plugins-botón-fx) por canal, [bypass igualado en volumen y delta](README-ARTESA.md#delta-y-bypass-igualado-en-volumen), [moduladores](README-ARTESA.md#moduladores) y [MIDI Learn](README-ARTESA.md#midi-learn) |
| **Masterización** | [Referencia A/B](README-ARTESA.md#referencia-ab) e [igualado de loudness](README-ARTESA.md#igualar-el-loudness-match-loudness) |
| **Edición** | [Carriles de tomas](README-ARTESA.md#carriles-de-tomas-comping), [marcadores de warp](README-ARTESA.md#marcadores-de-warp-y-cuantizar-audio) y [ajuste de notas a una escala](README-ARTESA.md#ajustar-notas-a-una-escala-fit-to-scale) |
| **Directo** | Mejoras en la [página Cue](README-ARTESA.md#página-cue-clips), [Ableton Link](README-ARTESA.md#ableton-link) y [grabación de la salida a disco](README-ARTESA.md#guardar-la-salida-en-directo-a-disco) |
| **Restauración** | [De-clip, de-click y más](README-ARTESA.md#restauración-de-audio-nativa-cpu), sin modelos que descargar |
| **IA local** | [Separación de stems](README-ARTESA.md#ia-separación-de-stems-nativa-cpu-y-gpu), y [audio a MIDI, búsqueda de samples y masterización con referencia](README-ARTESA.md#ia-audio-a-midi-búsqueda-de-samples-y-masterizado-con-referencia). Los modelos se descargan aparte |
| **Control por IA** | [Servidor MCP](README-ARTESA.md#conectar-claude-mcp) para manejar la sesión desde Claude. Apagado de fábrica, y solo accesible desde tu equipo |

También [se han quitado cosas](README-ARTESA.md#qué-se-ha-quitado): las versiones de Windows y macOS, la importación de
Pro Tools y los plugins propios de Ardour, entre otras.

## Licencia

GPL-2.0-or-later, como Ardour, de Paul Davis y colaboradores. El texto está en [COPYING](COPYING), y las licencias de las bibliotecas
incluidas, en [README-ARTESA.md](README-ARTESA.md#licencias).
