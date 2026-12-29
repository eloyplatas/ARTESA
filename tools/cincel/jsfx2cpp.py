#!/usr/bin/env python3
"""Artesa: turns Cincel (a JSFX, in REAPER's EEL2) into C++.

    tools/cincel/jsfx2cpp.py tools/cincel/Cincel.jsfx libs/ardour/cincel

--vars also writes cincel_vars.inc, a list of all variables that the tests can use.

Cincel.jsfx stays the source: change it there, run this again, and Artesa gets the same sound and the same
window. All sections are translated, and the functions they use (nothing else).

Texts are numbers in EEL2, and they stay so: "texts" are lit (n) and #names are s_name, which mean something to
the string functions of the JSFX host. Those, and the ones that draw, are called through api (); without a
window they do nothing.

What EEL2 does and C++ doesn't is kept on purpose, because the results depend on it:
 - "a - b + c" is (a - b) + c, but "a + b - c" is a + (b - c), and "a * b / c" is a * (b / c)
 - == and != have a tolerance of 0.00001, and so does what counts as true; === and !== are exact
 - operands run left to right; a plain variable is read after the other operand has run
 - names are not case sensitive; object-like names (band1.filter.x) become nested structs, whose types are
   worked out from which functions are called on them
"""
import re, sys, os

RESERVED = set('''int double float char bool void this new delete class struct union enum if else for while do switch case
default break continue return static const sizeof typedef template typename namespace operator public private protected
virtual inline auto register signed unsigned short long goto try catch throw and or not xor true false using friend
near far m gm yes same least most square signum power times mod band bor bxor shl shr bin64 bin32 spl_at inside scratch
bits permute io random seed nowhere size fabs LOOPS CLOSE SHARED log exp sin cos tan pow floor ceil sqrt abs min max y0 y1 yn j0 j1 jn gamma index time init slider block
sample serialize mem gmem spl str M'''.split())

# ---------------------------------------------------------------- lexer
TOK = re.compile(r'''
  (?P<ws>\s+)|(?P<com>//[^\n]*|/\*.*?\*/)|
  (?P<num>0x[0-9a-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+(?![\w.]))?|\.\d+)|
  (?P<dollar>\$x[0-9a-fA-F]+|\$'.'|\$~\d+|\$[a-zA-Z]+)|
  (?P<str>"(?:[^"\\]|\\.)*")|(?P<chr>'(?:[^'\\]|\\.)+')|
  (?P<sid>\#[A-Za-z_0-9.]*)|(?P<id>[A-Za-z_][A-Za-z_0-9.]*)|
  (?P<op>===|!==|==|!=|<=|>=|<<|>>|&&|\|\||\+=|-=|\*=|/=|%=|\|=|&=|\^=|~=|[-+*/%^|&~<>=!?:;,()\[\]])
''', re.X | re.S)

def lex(src, fname):
    out = []; i = 0; com = ''
    while i < len(src):
        m = TOK.match(src, i)
        if not m: raise SyntaxError('%s: %r' % (fname, src[i:i+60]))
        k = m.lastgroup; t = m.group(); i = m.end()
        if k == 'ws':
            if t.count('\n') > 1: com = ''
            continue
        if k == 'com': com += t + '\n'; continue
        out.append((k, t, com)); com = ''
    return out

# ---------------------------------------------------------------- parser (the grammar of eel2.y)
ASG = {'=','+=','-=','*=','/=','%=','|=','&=','^=','~='}
class Fn: pass
class Parser:
    def __init__(s, toks, funcs): s.t = toks; s.i = 0; s.funcs = funcs
    def pk(s, k=0): return s.t[s.i+k][1] if s.i+k < len(s.t) else None
    def kd(s): return s.t[s.i][0] if s.i < len(s.t) else None
    def nx(s): s.i += 1; return s.t[s.i-1]
    def ex(s, v):
        if s.pk() != v: raise SyntaxError('expected %r near %r' % (v, ' '.join(x[1] for x in s.t[max(0,s.i-15):s.i+8])))
        s.i += 1
    def section(s):
        out = []
        while s.i < len(s.t):
            if s.pk() == ';': s.i += 1; continue
            if s.kd() == 'id' and s.pk() == 'function': s.function(); continue
            out.append(s.ifelse())
            if s.i < len(s.t): s.ex(';')
        return ('seq', out)
    def function(s):
        f = Fn(); f.com = s.t[s.i][2]; s.i += 1
        f.name = s.nx()[1]; f.params = []; f.locals = []; f.inst = []
        s.ex('(')
        while s.pk() != ')':
            n = s.nx()[1]
            ref = s.pk() == '*'
            if ref: s.i += 1
            f.params.append((n.lower(), ref, n))
            if s.pk() == ',': s.i += 1
        s.ex(')')
        while s.pk() and s.pk().lower() in ('local','instance','static','globals','global'):
            w = s.nx()[1].lower(); s.ex('('); l = []
            while s.pk() != ')':
                n = s.nx()[1]
                if n != ',': l.append(n)
            s.ex(')')
            if w in ('local','static'): f.locals += l
            elif w == 'instance': f.inst += l
        s.ex('('); f.body = s.expr(); s.ex(')')
        s.funcs[f.name.lower()] = f
    def expr(s):
        l = []
        while s.pk() not in (')', ']', None):
            if s.pk() == ';': s.i += 1; continue
            l.append(s.ifelse())
            if s.pk() != ';': break
        return l[0] if len(l) == 1 else ('seq', l)
    def ifelse(s):
        c = s.binl(0)
        if s.pk() == '?':
            s.i += 1; a = None
            if s.pk() != ':': a = s.ifelse()
            b = None
            if s.pk() == ':': s.i += 1; b = s.ifelse()
            return ('tern', c, a, b)
        return c
    LEV = [('&&','||'), ('<','>','<=','>=','==','===','!=','!=='), ('&','|','~'), ('+',), ('-',), ('*',), ('/',), ('%','<<','>>'), ('^',)]
    def binl(s, k):
        if k == len(s.LEV): return s.unary()
        a = s.binl(k+1)
        while s.pk() in s.LEV[k] and s.kd() == 'op':
            op = s.nx()[1]; a = ('bin', op, a, s.binl(k+1))
        return a
    def unary(s):
        if s.kd() == 'op' and s.pk() in ('+','-','!'):
            op = s.nx()[1]; e = s.unary()
            return e if op == '+' else ('un', op, e)
        return s.assign()
    def assign(s):
        a = s.prim()
        if s.kd() == 'op' and s.pk() in ASG:
            op = s.nx()[1]; return ('asg', op, a, s.ifelse())
        return a
    def prim(s):
        k, t, _ = s.nx()
        if k == 'num': a = ('num', float(int(t,16)) if t[:2] in ('0x','0X') else float(t))
        elif k == 'dollar':
            l = t.lower()
            a = ('num', 3.141592653589793 if l == '$pi' else 2.71828182845904523536 if l == '$e' else 1.61803398874989484820 if l == '$phi'
                 else float(int(t[2:],16)) if l[:2] == '$x' else float(ord(t[2])) if t[1] == "'" else float((1 << int(t[2:])) - 1))
        elif k == 'chr': a = ('num', float(ord(t[1])))
        elif k == 'str':
            l = [t]
            while s.kd() == 'str': l.append(s.nx()[1])
            a = ('str', l)
        elif k == 'sid': a = ('sid', t)
        elif k == 'id':
            if s.pk() == '(':
                s.i += 1; args = []
                while s.pk() != ')':
                    args.append(s.expr())
                    if s.pk() == ',': s.i += 1
                s.ex(')'); post = None
                if t.lower() == 'while' and s.pk() == '(': s.i += 1; post = s.expr(); s.ex(')')
                a = ('call', t, args, post)
            else: a = ('var', t)
        elif t == '(': a = s.expr(); s.ex(')'); a = ('par', a) if a[0] != 'seq' else a
        else: raise SyntaxError('unexpected %r near %r' % (t, ' '.join(x[1] for x in s.t[max(0,s.i-15):s.i+8])))
        while s.pk() == '[':
            s.i += 1; e = None if s.pk() == ']' else s.expr(); s.ex(']'); a = ('idx', a[1] if a[0] == 'par' else a, e)
        if a[0] == 'par': a = a[1]
        return a

# ---------------------------------------------------------------- objects: what each one holds
class Node:
    def __init__(s): s.vars = {}; s.kids = {}
def walk(n, path):
    for k in path: n = n.kids.setdefault(k, Node())
    return n

BUILTIN = {'sin':1,'cos':1,'tan':1,'asin':1,'acos':1,'atan':1,'atan2':2,'exp':1,'log':1,'log10':1,'sqrt':1,'sqr':1,'abs':1,'floor':1,
           'ceil':1,'sign':1,'min':2,'max':2,'pow':2,'invsqrt':1}
EFFECT = {'memset','memcpy','fft','ifft','fft_real','ifft_real','fft_permute','fft_ipermute','file_var','file_mem','file_avail','rand',
          'time_precise','slider_automate','sliderchange'}
# the JSFX host's own functions, for the window
API = 'strlen strcat strcpy strcmp stricmp strncat strncpy strncmp strcpy_substr str_getchar str_setchar sprintf match'.split() + ['gfx_' + x for x in
      'lineto rect line gradrect circle triangle roundrect arc drawnumber drawstr measurestr printf setimgdim blit setfont set showmenu getchar'.split()]
EFFECT |= set(API) - {'strlen','strcmp','stricmp','strncmp','str_getchar'}
# variables that belong to the window while there is one
WINDOW = ['gfx_' + x for x in 'r g b a a2 w h x y mode clear texth dest ext_retina ext_flags'.split()] + ['mouse_' + x for x in 'x y cap wheel hwheel'.split()]
# Scratch of the filter design, which the window does too, for its curves: one for each thread. (In the JSFX
# both share them.) Nothing reads them but the function that has just had them filled in.
SCRATCH = 'ri_sq_re ri_sq_im ri_ua_re ri_ua_im ri_ul_re ri_ul_im mm_t mm_g mm_q mm_s'.split()
# EEL2 keeps local variables from one call to the next. Where the code counts on it (found with
# -Wmaybe-uninitialized, without the '= 0' of the locals), they live outside.
KEPT = {('handle_number_button', 'oldy'), ('handle_number_dial', 'oldy')}
NAME = '#instance_name'          # the one text that the sound needs, too: for the other instances
HOST = {'srate','samplesblock','play_state','play_position','beat_position','tempo','ts_num','ts_denom','num_ch','pdc_delay','pdc_bot_ch',
        'pdc_top_ch','pdc_midi','ext_noinit','ext_nodenorm','ext_tail_size','trigger'} | set(WINDOW)

class Gen:
    def __init__(g, funcs, secs, sliders):
        g.funcs = funcs; g.secs = secs; g.sliders = sliders; g.root = Node(); g.spell = {}; g.warn = []; g.tmp = 0
        g.lits = {}; g.slots = {}; g.any = 0; g.dsp = set()
        g.used = {}; g.usesthis = set(); g.pure = {}; g.calls = []
    # name -> what it is, seen from function f
    def res(g, f, name, obj=False):
        l = name.lower(); p = l.split('.')
        for a, b in zip(p, name.split('.')): g.spell.setdefault(a, b)
        if f:
            if p[0] == 'this': return ('this', p[1:])
            for n, ref, _ in f.params:
                if n == l and not ref and not obj: return ('local', n)
                if ref and p[0] == n and not (l == n and n in f.lset and not obj): return ('ref', n, p[1:])
            if l in f.lset and not obj: return ('local', l)
            for q in f.iset:
                if l == q or l.startswith(q + '.'): return ('this', p)
        return ('global', p)
    def callee(g, f, name):
        """-> (function, namespace) or None for a builtin"""
        l = name.lower()
        p = l.split('.')
        if len(p) > 1 and l in g.funcs: return g.funcs[l], ('global', p[:-1])      # defined with its object's name
        fn = g.funcs.get(p[-1])
        if not fn: return None
        if len(p) == 1: return fn, ('global', [p[0]])
        q = '.'.join(name.split('.')[:-1])
        return fn, g.res(f, q, True)
    # ---- reachability, then types
    def visit(g, f, e):
        if e is None or not isinstance(e, tuple): return
        k = e[0]
        if k == 'seq': [g.visit(f, x) for x in e[1]]
        elif k in ('num','str'): pass
        elif k == 'sid': pass
        elif k == 'var':
            r = g.res(f, e[1])
            if r[0] == 'global': walk(g.root, r[1][:-1]).vars.setdefault(r[1][-1], 1)
            elif r[0] == 'this':
                g.usesthis.add(f.name.lower())
                if not r[1]: raise Exception('bare this in ' + f.name)
                f.acc.append(r)
            elif r[0] == 'ref' and r[2]: f.refs.add(r[1]); f.acc.append(r)
        elif k == 'call':
            c = g.callee(f, e[1])
            if c: g.reach(c[0])
            refs = {}
            for i, x in enumerate(e[2]):
                if c and x[0] == 'str' and '\\x' in x[1][0]: c[0].bin.add(c[0].params[i][0])
                if c and c[0].params and c[0].params[i][0] in c[0].refs:      # a whole object is handed over
                    q = refs[c[0].params[i][0]] = g.res(f, x[1], True)
                    if q[0] == 'ref': f.refs.add(q[1])
                    if q[0] == 'this': g.usesthis.add(f.name.lower())
                else: g.visit(f, x)
            g.visit(f, e[3])
            if c:
                (f.calls if f else g.calls).append(c + (refs,))
                if c[1][0] == 'ref': f.refs.add(c[1][1])
                if c[1][0] == 'this' and c[0].name.lower() in g.usesthis: g.usesthis.add(f.name.lower())
        elif k == 'idx': g.visit(f, e[1]); g.visit(f, e[2])
        elif k == 'un': g.visit(f, e[2])
        elif k in ('bin','asg'): g.visit(f, e[2]); g.visit(f, e[3])
        elif k == 'tern': [g.visit(f, x) for x in e[1:]]
    def reach(g, fn):
        n = fn.name.lower()
        if n in g.used: return
        g.used[n] = fn; fn.refs = set(); fn.bin = set(); fn.acc = []; fn.calls = []
        fn.lset = {x.lower() for x in fn.locals}; fn.iset = [x.lower() for x in fn.inst]
        g.visit(fn, fn.body)
    def analyse(g):
        for n, s in g.secs.items():
            if n == 'gfx': g.dsp = set(g.used)
            g.visit(None, s)
        done = set()
        def at(r, this, refs): return walk(g.root, r[1]) if r[0] == 'global' else walk(this, r[1]) if r[0] == 'this' else walk(refs[r[1]], r[2])
        def run(calls, this, refs):
            for fn, ns, rf in calls:
                t = at(ns, this, refs) if fn.name.lower() in g.usesthis else None
                q = {k: at(v, this, refs) for k, v in rf.items()}
                key = (fn.name.lower(), id(t), tuple(id(q[k]) for k in sorted(q)))
                if key in done: continue
                done.add(key)
                for a in fn.acc:
                    p = a[1] if a[0] == 'this' else a[2]
                    walk(t if a[0] == 'this' else q[a[1]], p[:-1]).vars.setdefault(p[-1], 1)
                run(fn.calls, t, q)
        run(g.calls, None, {})
        for fn in g.used.values():                      # what a function does to globals doesn't depend on who calls it
            run([c for c in fn.calls if c[1][0] == 'global' and all(v[0] == 'global' for v in c[2].values())], None, {})
        g.anyvar = set()
        def names(n): g.anyvar.update(n.vars); [names(k) for k in n.kids.values()]
        names(g.root)
    # ---- does running it change anything?
    def imp(g, f, e):
        if e is None: return False
        k = e[0]
        if k == 'asg': return True
        if k == 'seq': return any(g.imp(f, x) for x in e[1])
        if k == 'call':
            if any(g.imp(f, x) for x in e[2]) or g.imp(f, e[3]): return True
            c = g.callee(f, e[1])
            if c: return not g.ispure(c[0])
            return e[1].lower() in EFFECT
        if k == 'idx': return g.imp(f, e[1]) or g.imp(f, e[2])
        if k == 'un': return g.imp(f, e[2])
        if k == 'bin': return g.imp(f, e[2]) or g.imp(f, e[3])
        if k == 'tern': return any(g.imp(f, x) for x in e[1:])
        return False
    def ispure(g, fn):
        n = fn.name.lower()
        if n not in g.pure:
            g.pure[n] = False
            g.pure[n] = not g.stateful(fn, fn.body)
        return g.pure[n]
    def stateful(g, f, e):
        if e is None or not isinstance(e, tuple): return False
        k = e[0]
        if k == 'asg':
            if not (e[2][0] == 'var' and g.res(f, e[2][1])[0] == 'local'): return True
            return g.stateful(f, e[3])
        if k == 'seq': return any(g.stateful(f, x) for x in e[1])
        if k == 'call':
            if any(g.stateful(f, x) for x in e[2]) or g.stateful(f, e[3]): return True
            c = g.callee(f, e[1])
            return not g.ispure(c[0]) if c else e[1].lower() in EFFECT
        return any(g.stateful(f, x) for x in e[1:] if isinstance(x, tuple))
    # ---- C++ names
    def cn(g, l):
        s = g.spell.get(l, l)
        return s + '_' if s in RESERVED or s.lower() in g.used and s == g.used[s.lower()].name else s
    def member(g, path, isvar):
        return '.'.join(g.cn(k) + ('' if isvar and i == len(path) - 1 or k not in g.anyvar else '_ns') for i, k in enumerate(path))
    def name(g, f, r, isvar=True):
        if r[0] == 'local': return '%s_%s' % (f.name, g.cn(r[1])) if f and (f.name.lower(), r[1]) in KEPT else g.cn(r[1])
        if r[0] == 'ref': return g.cn(r[1]) + ('_o' if r[1] in f.refs else '') + ('.' + g.member(r[2], isvar) if r[2] else '')
        if r[0] == 'this': return 'self' + ('.' + g.member(r[1], isvar) if r[1] else '')
        if isvar and len(r[1]) == 1 and r[1][0] in WINDOW: return '(*%s)' % r[1][0]
        if isvar and len(r[1]) == 1 and re.fullmatch(r'spl\d', r[1][0]): return 'spl[%s]' % r[1][0][3]
        return g.member(r[1], isvar)
    def t(g): g.tmp += 1; return 't_%d' % g.tmp
    # ---- expressions
    def num(g, v):
        s = repr(v)
        return s if v >= 0 else '(%s)' % s
    def order(g, f, l, r, fmt):
        """left, right -> fmt(l, r), in EEL2's order"""
        il, ir = g.imp(f, l), g.imp(f, r)
        if not il and not ir or l[0] == 'num' or r[0] == 'num': return fmt(g.ex(f, l), g.ex(f, r))
        if ir and l[0] == 'var':
            b = g.t(); return '({ double %s = %s; %s; })' % (b, g.ex(f, r), fmt(g.ex(f, l), b))
        a = g.t(); L = g.ex(f, l)
        if ir:
            b = g.t(); return '({ double %s = %s; double %s = %s; %s; })' % (a, L, b, g.ex(f, r), fmt(a, b))
        return '({ double %s = %s; %s; })' % (a, L, fmt(a, g.ex(f, r)))
    BOOL = {'<','>','<=','>=','==','!=','===','!==','&&','||'}
    def isbool(g, e): return e[0] == 'bin' and e[1] in g.BOOL or e[0] == 'un' and e[1] == '!'
    def cond(g, f, e):
        if e[0] == 'bin':
            op = e[1]
            if op in ('&&','||'): return '(%s %s %s)' % (g.cond(f, e[2]), op, g.cond(f, e[3]))
            if op in ('<','>','<=','>='): return g.order(f, e[2], e[3], lambda a, b: '(%s %s %s)' % (a, op, b))
            if op in ('===','!=='): return g.order(f, e[2], e[3], lambda a, b: '(%s %s %s)' % (a, op[:2], b))
            if op == '==': return g.order(f, e[2], e[3], lambda a, b: 'same (%s, %s)' % (a, b))
            if op == '!=': return g.order(f, e[2], e[3], lambda a, b: '!same (%s, %s)' % (a, b))
        if e[0] == 'un' and e[1] == '!': return '!' + g.cond(f, e[2])
        if e[0] == 'num': return 'true' if abs(e[1]) >= 1e-5 else 'false'
        return 'yes (%s)' % g.ex(f, e)
    def lv(g, f, e):
        if e[0] == 'var':
            r = g.res(f, e[1]); return g.name(f, r)
        if e[0] == 'idx':
            if e[1][0] == 'var' and e[1][1].lower() == 'gmem': return 'gm (%s)' % (g.ex(f, e[2]) if e[2] else '0.0')
            if e[2] is None: return 'm (%s)' % g.ex(f, e[1])
            return 'm (%s)' % g.order(f, e[1], e[2], lambda a, b: '%s + %s' % (a, b))
        if e[0] == 'asg': return g.ex(f, e)
        raise Exception('not assignable: %r' % (e,))
    def ex(g, f, e):
        k = e[0]
        if k == 'num': return g.num(e[1])
        if k == 'var' or k == 'idx': return g.lv(f, e)
        if k == 'un':
            if e[1] == '-': return '(-%s)' % g.ex(f, e[2])
            return '(%s ? 1.0 : 0.0)' % g.cond(f, e)
        if k == 'bin':
            op = e[1]
            if op in g.BOOL: return '(%s ? 1.0 : 0.0)' % g.cond(f, e)
            if op in '+-*/': return g.order(f, e[2], e[3], lambda a, b: '(%s %s %s)' % (a, op, b))
            fn = {'^':'power','%':'mod','&':'band','|':'bor','~':'bxor','<<':'shl','>>':'shr'}[op]
            if op == '^' and e[3] == ('num', 2.0) and e[2][0] == 'var': return 'power (%s, 2.0)' % g.ex(f, e[2])
            return g.order(f, e[2], e[3], lambda a, b: '%s (%s, %s)' % (fn, a, b))
        if k == 'asg':
            op = e[1]; r = e[3]
            if e[2][0] == 'sid': return g.api(f, {'=':'strcpy', '+=':'strcat'}[op], [e[2], r])
            if e[2][0] == 'idx' and (g.imp(f, r) or g.imp(f, e[2])):
                a = g.t(); return '({ double& %s = %s; %s; })' % (a, g.lv(f, e[2]), g.asg(op, a, g.ex(f, r), g.imp(f, r)))
            return '(%s)' % g.asg(op, g.lv(f, e[2]), g.ex(f, r), g.imp(f, r))
        if k == 'tern':
            a = g.ex(f, e[2]) if e[2] else '0.0'; b = g.ex(f, e[3]) if e[3] else '0.0'
            return '(%s ? %s : %s)' % (g.cond(f, e[1]), a, b)
        if k == 'seq':
            if not e[1]: return '0.0'
            s = ' '.join(x.strip() for y in e[1][:-1] for x in g.st(f, y, 0))
            return '({ %s %s; })' % (s, g.ex(f, e[1][-1]))
        if k == 'call': return g.call(f, e)
        if k == 'str': return 'lit (%d)' % g.lits.setdefault(' '.join(e[1]), len(g.lits))
        if k == 'sid': return g.sname(e[1])
        raise Exception('ex %r in %s' % (e, f.name if f else '-'))
    def asg(g, op, l, r, impr):
        if op == '=' : return '%s = %s' % (l, r)
        if op in ('+=','-=','*=','/='):
            if impr and op != '=':       # the variable is read after the right side has run
                a = g.t(); return '({ double %s = %s; %s %s %s; })' % (a, r, l, op, a)
            return '%s %s %s' % (l, op, r)
        fn = {'%=':'mod','|=':'bor','&=':'band','^=':'power','~=':'bxor'}[op]
        return '%s = %s (%s, %s)' % (l, fn, l, r)
    def sname(g, s):
        if s == '#': g.any += 1; s = '#any%d' % g.any      # each one is a text of its own
        n = 's_' + s[1:].lower().replace('.', '_'); g.slots.setdefault(n, len(g.slots)); return n
    def api(g, f, n, a):
        """a function of the host: it takes the addresses of its arguments, and can write to them"""
        pre = []; p = []; a = a or [('num', 0.0)]
        for x in a:
            if x[0] in ('var', 'idx'): p.append('&' + g.lv(f, x)); continue
            v = g.t(); pre.append('double %s = %s;' % (v, g.ex(f, x))); p.append('&' + v)
        v = g.t(); g.apis.add((n, len(a)))
        return '({ %s double* %s[] = {%s}; api (A_%s, %d, %s); })' % (' '.join(pre), v, ', '.join(p), n, len(a), v)
    def args(g, f, a, refs=None):
        """arguments, in order"""
        refs = refs or [0] * len(a)
        L = lambda x, rf: ' '.join(x[1]) if x[0] == 'str' and '\\x' in x[1][0] else g.name(f, g.res(f, x[1], True), False) if rf == 2 else g.lv(f, x) if rf else g.ex(f, x)
        if sum(g.imp(f, x) for x in a) and len(a) > 1:
            pre = []; out = []
            for x, rf in zip(a, refs):
                if rf or x[0] == 'num': out.append(L(x, rf)); continue
                v = g.t(); pre.append('double %s = %s;' % (v, g.ex(f, x))); out.append(v)
            return ' '.join(pre), out
        return '', [L(x, rf) for x, rf in zip(a, refs)]
    def call(g, f, e):
        n = e[1].lower(); a = e[2]; c = g.callee(f, e[1])
        if c:
            fn, ns = c
            if not a and len(fn.params) == 1: a = [('num', 0.0)]      # f () is f (0)
            pre, out = g.args(f, a, [2 if p[0] in fn.refs else 1 if p[1] else 0 for p in fn.params]) if fn.params else ('', [])
            if fn.name.lower() in g.usesthis: out = [g.name(f, ns, False)] + out
            s = '%s (%s)' % (g.fname(fn), ', '.join(out))
            return '({ %s %s; })' % (pre, s) if pre else s
        if n == 'loop' or n == 'while': return '({ %s 0.0; })' % ' '.join(x.strip() for x in g.st(f, e, 0))
        if n == 'spl': return 'spl_at (%s)' % g.ex(f, a[0])
        if n == 'str_getchar' and len(a) == 3 and a[0][0] == 'var' and f and a[0][1].lower() in f.bin: return 'bin%s (%s, %s)' % ({100.0:'64', 102.0:'32'}[a[2][1]], g.cn(a[0][1].lower()), g.ex(f, a[1]))
        if f and f.name.lower() in g.dsp and a and a[0][0] == 'sid' and a[0][1].lower() == NAME:
            if n == 'strlen': return 'name_size ()'
            if n == 'str_getchar': return 'name_char (%s)' % g.ex(f, a[1])
        if n == 'file_string': return '0.0'                # as in Artesa's JSFX host, where it isn't there
        if n == 'file_open': return '(-1.0)'                 # no theme.txt and no settings.txt
        if n in ('file_text', 'file_close'): return '0.0'
        if n == 'file_var': return 'file_var (%s)' % g.lv(f, a[1])
        if n == 'file_mem': return 'file_mem (%s, %s)' % (g.ex(f, a[1]), g.ex(f, a[2]))
        if n == 'file_avail': return 'file_avail ()'
        if n in ('slider_automate','sliderchange'): return '0.0 /* %s */' % n      # whoever draws the window looks at the sliders afterwards
        if n == 'time_precise': return 'time_precise ()'
        if n in API: return g.api(f, n, a)
        if n in BUILTIN or n in EFFECT:
            pre, out = g.args(f, a)
            fn = {'abs':'fabs','min':'least','max':'most','pow':'power','sign':'signum','sqr':'square','floor':'floor','rand':'random'}.get(n, n)
            s = '%s (%s)' % (fn, ', '.join(out))
            return '({ %s %s; })' % (pre, s) if pre else s
        if n == 'get_host_placement': return '0.0'
        raise Exception('unknown function %s in %s' % (e[1], f.name if f else '-'))
    def fname(g, fn): return fn.name.replace('.', '_') + ('_f' if fn.name in RESERVED else '')
    # ---- statements
    def st(g, f, e, d):
        T = '\t' * d; k = e[0]
        if k == 'seq': return [x for y in e[1] for x in g.st(f, y, d)]
        if k == 'tern':
            c = g.cond(f, e[1]); a = g.st(f, e[2], d+1) if e[2] else []; b = g.st(f, e[3], d+1) if e[3] else []
            if not a and not b: return ['%s%s;' % (T, c)] if g.imp(f, e[1]) else []
            c = c if c[0] == '(' and c[1] != '{' and g.bal(c) else '(%s)' % c
            if not a: return ['%sif (!%s) {' % (T, c)] + b + [T + '}']
            o = ['%sif %s {' % (T, c)] + a
            if b:
                if e[3][0] == 'tern' and b[0].strip().startswith('if ') :
                    b = [x[1:] for x in b]; o += [T + '} else ' + b[0].strip()] + b[1:]; return o
                o += [T + '} else {'] + b
            return o + [T + '}']
        if k == 'call' and not g.callee(f, e[1]):
            n = e[1].lower()
            if n == 'loop':
                v = g.t(); return ['%sfor (int %s = times (%s); %s > 0; --%s) {' % (T, v, g.ex(f, e[2][0]), v, v)] + g.st(f, e[2][1], d+1) + [T + '}']
            if n == 'while':
                v = g.t(); h = '%sfor (int %s = LOOPS; %s > 0; --%s) {' % (T, v, v, v); c = e[2][0]
                pre = []
                if c[0] == 'seq': pre = [x for y in c[1][:-1] for x in g.st(f, y, d+1)]; c = c[1][-1]
                q = ['%s\tif (!%s) { break; }' % (T, g.cond(f, c))]
                return [h] + pre + q + (g.st(f, e[3], d+1) if e[3] else []) + [T + '}']
        if not g.imp(f, e): return []
        s = g.ex(f, e)
        if s[0] == '(' and s[-1] == ')' and g.bal(s) and k == 'asg': s = s[1:-1]
        if s.startswith('({') : s = '(void) ' + s
        return [T + s + ';']
    def bal(g, s):
        n = 0
        for i, c in enumerate(s):
            n += (c == '(') - (c == ')')
            if n == 0: return i == len(s) - 1
    def ret(g, f, e, d):
        T = '\t' * d
        if e[0] == 'seq' and e[1]: return [x for y in e[1][:-1] for x in g.st(f, y, d)] + g.ret(f, e[1][-1], d)
        if e[0] == 'tern':
            c = g.cond(f, e[1]); c = c if c[0] == '(' and c[1] != '{' and g.bal(c) else '(%s)' % c
            o = ['%sif %s {' % (T, c)] + (g.ret(f, e[2], d+1) if e[2] else [T + '\treturn 0;']) + [T + '}']
            return o + (g.ret(f, e[3], d) if e[3] else [T + 'return 0;'])
        if e[0] == 'call' and not g.callee(f, e[1]) and e[1].lower() in ('loop','while') or e == ('seq', []): return g.st(f, e, d) + [T + 'return 0;']
        s = g.ex(f, e)
        if s[0] == '(' and g.bal(s): s = s[1:-1] if not s.startswith('({') else s
        return ['%sreturn %s;' % (T, s)]
    # ---- the file
    def struct(g, n, key, out):
        """the type of an object: one per shape"""
        kids = [(k, g.struct(c, k, out)) for k, c in sorted(n.kids.items())]
        kids = [x for x in kids if x[1]]
        if not n.vars and not kids: return None
        sig = (tuple(sorted(n.vars)), tuple(kids))
        if sig in g.types: return g.types[sig]
        base = re.sub(r'\d+$', '', g.spell.get(key, key)); base = base[0].upper() + base[1:]; c = base + '_t'; i = 2
        while c in g.types.values(): c = '%s%d_t' % (base, i); i += 1
        g.types[sig] = c
        v = sorted(g.cn(x) for x in n.vars); L = ['struct %s {' % c]
        for i in range(0, len(v), 8): L.append('\tdouble ' + ', '.join('%s = 0' % x for x in v[i:i+8]) + ';')
        for k, t in kids: L.append('\t%s %s;' % (t, g.member([k], False)))
        out += L + ['};', '']
        return c
    def emit(g):
        g.types = {}; g.apis = set(); S = []; F = []; r = g.root
        top = [(k, g.struct(c, k, S)) for k, c in r.kids.items()]
        gv = [x for x in r.vars if not re.fullmatch(r'spl\d|gmem', x)]
        G = ['\t// what the code calls its global variables']; v = sorted((g.cn(x) for x in gv if x not in HOST and x not in SCRATCH), key=str.lower)
        for i in range(0, len(v), 8): G.append('\tdouble ' + ', '.join('%s = 0' % x for x in v[i:i+8]) + ';')
        for a, b in sorted(KEPT): G.append('\tdouble %s_%s = 0;' % (g.used[a].name, g.cn(b)))
        G.append('\tstatic inline thread_local double ' + ', '.join('%s = 0' % g.cn(x) for x in SCRATCH) + ';')
        for k, t in top:
            if t: G.append('\t%s %s;' % (t, g.member([k], False)))
        at = len(G)
        for n, fn in g.used.items():
            ps = ['S& self'] if n in g.usesthis else []; T = (['class S'] if ps else []) + ['class O%d' % i for i, p in enumerate(fn.params) if p[0] in fn.refs]
            ps += ['%s %s' % ('O%d&' % i if p in fn.refs else 'char const*' if p in fn.bin else 'double&' if rf else 'double', g.cn(p) + ('_o' if p in fn.refs else '')) for i, (p, rf, sp) in enumerate(fn.params)]
            c = fn.com.strip()
            F.append((c + '\n' if c else '') + ('template <%s> ' % ', '.join(T) if T else '') + 'double %s (%s)' % (g.fname(fn), ', '.join(ps)))
            b = ['{']
            loc = []
            for x in fn.locals:
                if (n, x.lower()) not in KEPT and x.lower() not in loc and x.lower() not in [q[0] for q in fn.params if q[0] not in fn.refs]: loc.append(x.lower())
            if loc: b.append('\tdouble ' + ', '.join('%s = 0' % g.cn(x) for x in loc) + ';')
            b += g.ret(fn, fn.body, 1) + ['}', '']
            F[-1] += '\n' + '\n'.join(b)
        for n, s in g.secs.items(): F.append('void run_%s ()\n{\n%s\n}\n' % (n, '\n'.join(g.st(None, s, 1))))
        assert len(g.slots) + len(g.lits) <= 1024        # the numbered texts that EEL2 has
        G[at:at] = ['\t// the numbers of the texts: #names, then "texts"', '\tstatic constexpr double TEXTS = %d;' % len(g.slots)] + ['\tstatic constexpr double %s;' % ', '.join('%s = %d' % x for x in list(g.slots.items())[i:i+8]) for i in range(0, len(g.slots), 8)]
        g.flat = []
        def fl(n, path):
            for v in n.vars:
                if not path and (v in HOST or v in SCRATCH or re.fullmatch(r'spl\d|gmem', v)): continue
                g.flat.append(('.'.join(path + [v]), g.member(path + [v], True)))
            for k, c in n.kids.items(): fl(c, path + [k])
        fl(r, [])
        return S, G, F

def main(src, outdir, variables=False):
    base = os.path.dirname(src); raw = open(src, encoding='utf-8').read()
    funcs = {}; secs = {'init': []}
    def load(text, name):
        parts = re.split(r'^@(\w+)[^\n]*$', text, flags=re.M)
        for i in range(1, len(parts), 2):
            n = parts[i]
            r = Parser(lex(parts[i+1], name), funcs).section(); secs.setdefault(n, []).extend(r[1])
    head = raw[:re.search(r'^@', raw, re.M).start()]
    for m in re.finditer(r'^import\s+(.*)$', head, re.M): load(open(os.path.join(base, m[1].strip()), encoding='utf-8').read(), m[1])
    load(raw, 'Cincel.jsfx')
    # texts set in @init are set when there is a window, which has them
    secs['texts'] = []
    def texts(e):
        if not e: return
        if e[0] == 'asg' and e[2][0] == 'sid' or e[0] == 'call' and e[1].lower() in ('strcpy', 'theme_load'): secs['texts'].append(e)
        else:
            for x in e:
                if isinstance(x, tuple): texts(x)
                elif isinstance(x, list): texts(tuple(x))
    texts(tuple(secs['init']))
    secs['gfx'] = secs.pop('gfx')
    sl = re.findall(r'^slider(\d+):(?:(\w+)=)?([-\d.]*)<([^>]*)>(.*)$', head, re.M)
    g = Gen(funcs, {k: ('seq', v) for k, v in secs.items()}, sl)
    for n, a, d, r, t in sl: g.spell[(a or 'slider' + n).lower()] = a or 'slider' + n; g.root.vars[(a or 'slider' + n).lower()] = 1
    for h in HOST: g.root.vars[h] = 1
    g.analyse(); S, G, F = g.emit()
    print('functions %d of %d (%d for the sound), struct types %d, globals %d, texts %d, #names %d' % (len(g.used), len(funcs), len(g.dsp), len(g.types), len(g.root.vars), len(g.lits), len(g.slots)))
    dim = re.search(r'^@gfx\s+(\d+)\s+(\d+)', raw, re.M); G.append('\tstatic constexpr int WINDOW_WIDTH = %s, WINDOW_HEIGHT = %s;' % dim.groups())
    ver = re.search(r'^version:\s*([\d.]+)', head, re.M)[1]
    H = '// Made by tools/cincel/jsfx2cpp.py from Cincel.jsfx %s. Don\'t change it here: change the JSFX and run it again.\n' % ver
    data = [f for f in F if '"\\x' in f]; code = [f for f in F if f not in data]
    open(outdir + '/cincel_state.inc', 'w').write(H + '\n' + '\n'.join(G) + '\n')
    open(outdir + '/cincel_types.inc', 'w').write(H + '\n' + '\n'.join(S))
    open(outdir + '/cincel_code.inc', 'w').write(H + '\n' + '\n'.join(code))
    open(outdir + '/cincel_tables.inc', 'w').write(H + '\n' + '\n'.join(data))
    open(outdir + '/cincel_text.inc', 'w').write(H + '\n' + '\n'.join('TEXT (%s)' % x for x in g.lits) + '\n')
    open(outdir + '/cincel_api.inc', 'w').write(H + '\n' + '\n'.join('API (%s)' % x for x in sorted({n for n, k in g.apis})) + '\n')
    if variables: open(outdir + '/cincel_vars.inc', 'w').write('\n'.join('VAR ("%s", %s)' % x for x in g.flat) + '\n')      # for the tests
    P = [H]
    for n, a, d, r, t in sl:
        q = r.split('{'); lo = q[0].split(','); en = q[1].rstrip('}') if len(q) > 1 else ''
        P.append('SLIDER (%s, %s, %s, %s, %s, %s, "%s", "%s")' % (n, g.cn((a or 'slider' + n).lower()), d or '0', lo[0], lo[1], (lo[2].split(':')[0] if len(lo) > 2 and lo[2] else '0'), t.strip().lstrip('-').replace('"', "'"), en))
    open(outdir + '/cincel_sliders.inc', 'w').write('\n'.join(P) + '\n')
if __name__ == '__main__': main(sys.argv[1], sys.argv[2], '--vars' in sys.argv)
