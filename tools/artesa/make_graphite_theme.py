#!/usr/bin/env python3
"""
Artesa: generate the "Graphite" color theme (gtk2_ardour/themes/graphite-artesa.colors)
from the stock dark theme.

Look: layered neutral graphite with a slight blue tint, one blue accent for
selection/active state, conventional status colors (record red, solo yellow,
mute orange, play green), flat panels -- in the spirit of current
Cubase / Studio One versions (no assets or trademarks of those products used).

usage: make_graphite_theme.py <ardour-source-dir>
"""

import re
import sys
import os

src_dir = sys.argv[1] if len(sys.argv) > 1 else '.'
base = os.path.join(src_dir, 'gtk2_ardour', 'themes', 'dark-artesa.colors')
dest = os.path.join(src_dir, 'gtk2_ardour', 'themes', 'graphite-artesa.colors')

# ---------------------------------------------------------------------------
# Palette
# ---------------------------------------------------------------------------
P = {
    # status
    'alert:blue':        '3a8ee6',
    'alert:cyan':        '2bb3c6',
    'alert:green':       '3cc46b',
    'alert:greenish':    '3a8ee6',   # mouse-mode active -> accent
    'alert:orange':      'e8833a',
    'alert:red':         'e5463c',
    'alert:ruddy':       'c9433a',
    'alert:yellow':      'f2c53d',

    # meters: green -> yellow -> orange -> red (flat, modern)
    'meter color0':      '1f8a4c',
    'meter color1':      '2fae5f',
    'meter color2':      '3cc46b',
    'meter color3':      '57d17c',
    'meter color4':      'e3c33d',
    'meter color5':      'e9cf4f',
    'meter color6':      'f08a35',
    'meter color7':      'f08a35',
    'meter color8':      'e5463c',
    'meter color9':      'ff4d40',

    # neutrals (graphite, slight blue tint)
    'neutral:background':    '23262b',
    'neutral:background2':   '3a3f47',
    'neutral:backgroundest': '0f1114',
    'neutral:foreground':    'd9dde3',
    'neutral:foreground2':   'aeb4bd',
    'neutral:foregroundest': 'f2f5f8',
    'neutral:midground':     '6b717a',

    'theme:bg':   '2a2d33',   # window / panel background
    'theme:bg1':  '30343b',   # raised panels
    'theme:bg2':  '15171b',   # clocks, rulers, deepest wells
    'theme:contrasting':           '5fb0ff',   # play head
    'theme:contrasting alt':       'f2c53d',
    'theme:contrasting clock':     'e8eef6',   # bright clock digits
    'theme:contrasting less':      '2bb3c6',   # markers / locations
    'theme:contrasting selection': '3a8ee6',

    'widget:bg':           '3a3e46',   # flat buttons
    'widget:blue':         '3a8ee6',   # knob/fader arcs, active controls
    'widget:blue darker':  '1d2a3a',
    'widget:blue lighter': '5fb0ff',
    'widget:gray':         '4a4f58',
    'widget:green':        '2f9e58',
    'widget:green darker': '1f2e27',
    'widget:orange':       'e8833a',
    'widget:ruddy':        '2d4f75',   # selected track header etc -> accent tinted
    'widget:yellow':       'f2c53d',

    # Artesa additions
    'artesa:accent':          '3a8ee6',
    'artesa:accent dark':     '2d4f75',
    'artesa:accent light':    '5fb0ff',
    'artesa:arrange':         '1e2125',
    'artesa:track lane':      '262a30',
    'artesa:ruler':           '202328',
    'artesa:marker bar':      '2b2f36',
    'artesa:waveform':        '10141a',
    'artesa:region outline':  '0b0d10',
    'artesa:monitor':         '2bb3c6',
}

# ---------------------------------------------------------------------------
# Alias overrides (element -> palette name)
# ---------------------------------------------------------------------------
A = {
    # selection uses the accent, not red
    'selection':                       'artesa:accent',
    'selection rect':                  'artesa:accent',
    'selected region base':            'artesa:accent dark',
    'selected time axis frame':        'artesa:accent',
    'gtk_track_header_selected':       'artesa:accent dark',
    'gtk_bg_selected':                 'artesa:accent',
    'gtk_fg_selected':                 'neutral:foregroundest',
    'range drag rect':                 'artesa:accent',
    'rubber band rect':                'artesa:accent light',
    'control point selected outline':  'artesa:accent light',
    'midi note selected outline':      'artesa:accent light',
    'selected waveform fill':          'neutral:foregroundest',
    'selected waveform outline':       'artesa:region outline',

    # buttons
    'generic button: fill active':     'artesa:accent',
    'generic button: led active':      'artesa:accent light',
    'mixer strip button: fill active': 'artesa:accent',
    'route button: fill active':       'artesa:accent',
    'mouse mode button: fill active':  'artesa:accent',
    'tab button: fill active':         'artesa:accent',
    'page switch button: fill active': 'artesa:accent',
    'transport option button: fill active': 'artesa:accent',
    'monitor button: fill active':     'artesa:monitor',
    'monitor button: led active':      'artesa:monitor',
    'mute button: fill active':        'alert:orange',
    'mute button: led active':         'alert:orange',
    'gtk_mute':                        'alert:orange',
    'solo button: fill active':        'alert:yellow',
    'solo button: led active':         'alert:yellow',
    'gtk_solo':                        'alert:yellow',
    'record enable button: fill active':   'alert:red',
    'transport recenable button: fill active': 'alert:red',
    'punch button: fill active':       'alert:red',
    'latency button: fill active':     'alert:orange',
    'plugin bypass button: led active': 'alert:orange',

    # canvas / editor
    'arrange base':                    'artesa:arrange',
    'audio track base':                'artesa:track lane',
    'midi track base':                 'artesa:track lane',
    'audio bus base':                  'widget:blue darker',
    'ruler base':                      'artesa:ruler',
    'marker bar':                      'artesa:marker bar',
    'range marker bar':                'artesa:marker bar',
    'cd marker bar':                   'artesa:marker bar',
    'arrangement marker bar':          'artesa:marker bar',
    'tempo bar':                       'artesa:marker bar',
    'meter bar':                       'artesa:marker bar',
    'marker bar separator':            'neutral:backgroundest',
    'time axis frame':                 'neutral:backgroundest',
    'track separator':                 'neutral:backgroundest',
    'play head':                       'artesa:accent light',
    'edit point':                      'alert:yellow',
    'grid line major':                 'neutral:background2',
    'grid line minor':                 'theme:bg1',
    'grid line micro':                 'theme:bg',
    'waveform fill':                   'artesa:waveform',
    'waveform outline':                'artesa:waveform',
    'recording waveform fill':         'neutral:foregroundest',
    'clipped waveform':                'alert:red',
    'zero line':                       'artesa:region outline',
    'time axis view item base':        'widget:gray',
    'transport loop rect':             'artesa:accent',
    'location loop':                   'artesa:accent light',
    'location punch':                  'alert:red',
    'transport punch rect':            'alert:ruddy',
    'recording rect':                  'alert:red',
    'gain line':                       'alert:yellow',
    'automation line':                 'artesa:accent light',
    'region automation line':          'artesa:accent light',
    'processor automation line':       'artesa:accent light',
    'control point fill':              'artesa:accent light',
    'control point outline':           'neutral:foregroundest',
    'trim handle':                     'artesa:accent light',
    'summary: view rect':              'artesa:accent light',

    # clocks
    'big clock active: text':          'alert:red',
    'transport clock: text':           'theme:contrasting clock',
    'transport delta clock: text':     'neutral:foreground2',
    'secondary delta clock: text':     'neutral:foreground2',

    # mixer
    'processor fader: fill':           'artesa:accent',
    'processor fader: fill active':    'artesa:accent',
    'processor prefader: fill':        'theme:bg1',
    'processor prefader: fill active': 'theme:bg1',
    'processor postfader: fill':       'widget:green darker',
    'processor postfader: fill active':'widget:green darker',
    'processor fader: led active':     'artesa:accent light',
    'foldback prefader: fill':         'widget:blue darker',
    'tracknumber label: fill':         'theme:bg2',
    'tracknumber label: fill active':  'artesa:accent dark',
    'group tab base':                  'theme:bg2',
    'pan knob: arc start':             'artesa:accent',
    'pan knob: arc end':               'artesa:accent light',
    'stereo panner fill':              'artesa:accent',
    'mono panner fill':                'artesa:accent',
    'gtk_audio_track':                 'theme:bg1',
    'gtk_audio_bus':                   'widget:blue darker',
    'gtk_midi_track':                  'theme:bg1',
}

# ---------------------------------------------------------------------------
# Modifiers (alpha)
# ---------------------------------------------------------------------------
M = {
    'region alpha':             '= alpha:0.92',
    'audio track base':         '= alpha:1.0',
    'midi track base':          '= alpha:1.0',
    'audio bus base':           '= alpha:0.6',
    'selection rect':           '= alpha:0.22',
    'marker bar':               '= alpha:1.0',
    'time axis view item base': '= alpha:0.92',
    'transparent region base':  '= alpha:0.75',
    'loop rectangle':           '= alpha:0.35',
}


def main():
    s = open(base).read()
    s = s.replace('theme-name="dark"', 'theme-name="Artesa Graphite"')

    # palette values
    def repl_color(m):
        name = m.group(1)
        if name in P:
            return '<Color name="%s" value="%sff"/>' % (name, P[name])
        return m.group(0)
    s = re.sub(r'<Color name="([^"]+)" value="[^"]+"/>', repl_color, s)

    # add new palette entries
    existing = set(re.findall(r'<Color name="([^"]+)"', s))
    extra = ''.join('    <Color name="%s" value="%sff"/>\n' % (n, v) for n, v in sorted(P.items()) if n not in existing)
    s = s.replace('  </Colors>', extra + '  </Colors>', 1)

    # aliases
    names = set(re.findall(r'<ColorAlias name="([^"]+)"', s))
    for k in A:
        if k not in names:
            print('warning: alias not in theme:', k, file=sys.stderr)
    def repl_alias(m):
        name = m.group(1)
        if name in A:
            return '<ColorAlias name="%s" alias="%s"/>' % (name, A[name])
        return m.group(0)
    s = re.sub(r'<ColorAlias name="([^"]+)" alias="[^"]+"/>', repl_alias, s)

    # modifiers
    def repl_mod(m):
        name = m.group(1)
        if name in M:
            return '<Modifier name="%s" modifier="%s"/>' % (name, M[name])
        return m.group(0)
    s = re.sub(r'<Modifier name="([^"]+)" modifier="[^"]+"/>', repl_mod, s)

    open(dest, 'w').write(s)
    print('wrote', dest)


if __name__ == '__main__':
    main()
