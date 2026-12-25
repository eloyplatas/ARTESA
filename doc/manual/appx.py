import re,json,glob,html,os,xml.etree.ElementTree as ET
from menus import walk,lab
import prefs
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))+'/'
esc=html.escape
def nice(x): return x.replace('...','…').replace(' …','…').strip()
FIX={'toggle-rtawindow':'Realtime Analyzer','toggle-luawindow':'Scripting','toggle-locations':'Locations','toggle-meterbridge':'Meterbridge','undo':'Undo','lock':'Lock','tutorial':'Tutorial','reference':'Reference',
'grid-type-none':'No Grid','grid-type-bar':'Bar','grid-type-beat':'1/4 Note','grid-type-halves':'1/8 Note','grid-type-quarters':'1/16 Note','grid-type-eighths':'1/32 Note','grid-type-asixteenthbeat':'1/64 Note','grid-type-thirtyseconds':'1/128 Note'}
KN={'space':'Space','Return':'Enter','equal':'=','minus':'-','underscore':'_','apostrophe':"'",'semicolon':';','comma':',','period':'.','slash':'/','backslash':'\\','bracketleft':'[','bracketright':']','grave':'`','Tab':'Tab','Escape':'Esc','BackSpace':'Backspace','Page_Up':'Page Up','Page_Down':'Page Down','braceleft':'{','braceright':'}','bar':'|','less':'<','greater':'>','question':'?','colon':':','quotedbl':'"'}
def key(b):
    b=b.strip(); mods=[]
    for a,n in (('PRIMARY','Ctrl'),('SECONDARY','Alt'),('TERTIARY','Shift'),('LEVEL4','Win'),('Primary','Ctrl'),('Secondary','Alt'),('Tertiary','Shift'),('Shift','Shift')):
        if re.search(r'<@'+a+r'@?>',b) or re.search(r'(^|-)'+a+'-',b): 
            if n not in mods: mods.append(n)
    b=re.sub(r'<@\w+@?>','',b); b=re.sub(r'^(?:(?:Primary|Secondary|Tertiary|Shift|Level4)-)+','',b)
    k=KN.get(b,b)
    if k.startswith('KP_'): k='Num '+{'Subtract':'-','Add':'+','Divide':'/','Decimal':'.','Separator':',','Enter':'Enter'}.get(k[3:],k[3:])
    if len(k)==1: k=k.upper()
    return '+'.join(mods+[k])
def kbd(k):
    return '<kbd>'+esc(k)+'</kbd>'
def bindings():
    B={}
    G=[];cur=None
    for l in open(R+'gtk2_ardour/ardour.keys.in'):
        if l.startswith('%') and not l.startswith('%%'):
            p=l[1:].split(None,2); G.append((p[0],p[2].strip().replace('\\&','&')))
        if l.startswith('@') and not l.startswith('@+'):
            p=l[1:].rstrip('\n').split('|')
            g,a,k,d=p[0],p[1],p[2],p[3] if len(p)>3 else ''
            if '||' in l and k=='' : k='|'  
            B.setdefault(a.split('/')[-1],[]).append((key(k),g,a,d))
    return B,G
BB,GG=bindings()
ALL={}
def label(a):
    b=a.split('/')[-1]
    if b in FIX: return FIX[b]
    if b in lab: return nice(lab[b])
    return b.replace('-',' ').capitalize()
def menu_ref():
    out=[];n=0
    SK=re.compile(r'(script|goto-mark|trigger-cue|goto-visual-state|save-visual-state|set-global-quant|zoom-focus)-?')
    main=[w for w in walk() if w[3][0]=='MainMenu']
    # group rows by top menu
    top=None; rows=[]; sub=[]
    def flush():
        nonlocal rows
        if rows: out.append('<h3 id="menu-%s">The %s menu</h3><table class="menu"><thead><tr><th>Command</th><th>Shortcut</th><th>Action name</th></tr></thead><tbody>%s</tbody></table>'%(top.lower(),top,''.join(rows)))
        rows=[]
    TOP={'Session':'Session','Transport':'Transport','Edit':'Edit','RegionMenu':'Region','TrackMenu':'Track','View':'View','WindowMenu':'Window','Help':'Help','MainMenu':'Window'}
    comp={}
    for d,k,a,p in main:
        if k=='M':
            if d==1: continue
            if d==2: flush(); top=TOP.get(a,label(a)); top={'Region':'Region','Track':'Track'}.get(top,top); continue
            rows.append('<tr class="sub"><td colspan="3">%s%s</td></tr>'%('&rsaquo; '*(d-2),esc(label(a)))); continue
        b=a.split('/')[-1]
        m=re.match(r'(.*?)-?(\d+)$',b)
        l=label(a)
        if re.match(r'(script|goto-mark|trigger-cue|goto-visual-state|save-visual-state)-\d+$',b):
            base=m[1]
            if comp.get((top,base)): continue
            comp[(top,base)]=1
            l,ks,b={'script':('Script slots 1–9','','script-1 … script-9'),'goto-mark':('Locate to Mark 1–9','Num 1…9','goto-mark-1 … 9'),'trigger-cue':('Trigger Cue A–H','F1…F8 (Cue page)','trigger-cue-0 … 7'),'goto-visual-state':('Go to View 1–12','F1…F12','goto-visual-state-1 … 12'),'save-visual-state':('Save View 1–12','Ctrl+F1…Ctrl+F12','save-visual-state-1 … 12')}[base]
            kk=kbd(ks) if ks else ''
        else:
            if b.startswith('set-global-quantization'): l=b.replace('set-global-quantization-','').replace('-',' ').capitalize()
            if b.startswith('grid-type') and b not in FIX: l={'thirds':'1/3 beat','sixths':'1/6 beat','twelfths':'1/12 beat','twentyfourths':'1/24 beat','fifths':'1/5 beat','tenths':'1/10 beat','twentieths':'1/20 beat','sevenths':'1/7 beat','fourteenths':'1/14 beat','twentyeighths':'1/28 beat','timecode':'Timecode','minsec':'Minutes:Seconds','cdframe':'CD Frames'}[b[10:]]
            if b.startswith('zoom-focus'): l='Focus: '+b[11:]
            kk=' '.join(kbd(x[0]) for x in BB.get(b,[])[:2])
        n+=1
        rows.append('<tr><td class="ind%d">%s</td><td>%s</td><td><code>%s</code></td></tr>'%(d-2,esc(l),kk,esc(b)))
    flush()
    return '\n'.join(out),n
def shortcuts():
    names=dict(GG); out=[]; seen=set()
    order=['trans','movp','emov','gmode','sess','wvis','edit','gedt','editing','eep','aep','rop','select','gselect','ranges','markers','gmark','mmode','emmode','grid','vis','vws','edtrk','gmon','midi','notes','numpad','rec']
    T={'trans':'Transport and recording','movp':'Moving the playhead','emov':'Moving the playhead in the Editor','gmode':'Transport modes','sess':'Session and files','wvis':'Pages and windows','edit':'Editing','gedt':'Ranges','editing':'Common editing','eep':'With the edit point','aep':'Aligning','rop':'Regions','select':'Selecting','gselect':'Selecting (everywhere)','ranges':'Loop, punch and tempo','markers':'Active marker','gmark':'Markers','mmode':'Tools','emmode':'Tools (Editor)','grid':'Grid','vis':'Zoom and view','vws':'Saved views','edtrk':'Selected tracks','gmon':'Monitor section','midi':'MIDI','notes':'Notes','numpad':'Numeric keypad','rec':'Recorder'}
    n=0
    for g in order:
        rows=[]
        for l in BB.values():
            for k,gg,a,d in l:
                if gg!=g: continue
                b=a.split('/')[-1]
                if g=='vws' and not b.endswith('-1'): continue
                if g=='numpad' and not b=='numpad-1': continue
                t=label(a)
                if g=='vws': t=('Save' if 'save' in b else 'Go to')+' view 1–12'; k=k+' … F12'
                if g=='numpad': t='Go to marker 1–9'; k='Num 1 … 9'
                if 'alternate' in b or 'alt-' in b: t=label(b.replace('alternate-','').replace('alt-',''))+' (alternative)'
                rows.append((k,t)); n+=1
        if rows: out.append('<h4>%s</h4><table class="keys"><tbody>%s</tbody></table>'%(T[g],''.join('<tr><td>%s</td><td>%s</td></tr>'%(kbd(k),esc(t)) for k,t in rows)))
    for f,t in (('mixer','Mixer page'),('trigger','Cue page'),('monitor','Monitor section'),('automation','Automation points'),('step_editing','Step entry')):
        rows=[]
        for k,a in re.findall(r'key="([^"]*)" action="([^"]*)"',open(R+'gtk2_ardour/%s.bindings'%f).read()):
            b=a.split('/')[-1]
            m=re.match(r'(.*-)(\d+)$',b)
            if m and m[1] in('store-mixer-scene-','recall-mixer-scene-','trigger-cue-'):
                if m[2] not in('1','0') or (m[1]=='trigger-cue-' and m[2]!='0'): continue
                t={'store-mixer-scene-':'Store mixer scene 1–12','recall-mixer-scene-':'Recall mixer scene 1–12','trigger-cue-':'Launch scene A–H'}[m[1]]
                kk=key(k)+(' … F8' if 'cue' in b else ' … F12')
            else: t=label(b); kk=key(k)
            rows.append((kk,t)); n+=1
        out.append('<h4>%s</h4><table class="keys"><tbody>%s</tbody></table>'%({'mixer':'Mixer page','trigger':'Cue page','monitor':'Monitor section, with the pointer over it','automation':'Automation points','step_editing':'Step entry'}[f],''.join('<tr><td>%s</td><td>%s</td></tr>'%(kbd(k),esc(t)) for k,t in rows)))
    return '<div class="cols">'+'\n'.join('<div class="kb">%s</div>'%x for x in out)+'</div>',n
def pref_html(f,c,skip=()):
    out=[];n=0
    for p,l in prefs.run(f,c):
        l=[o for o in l if not(o[0]=='O' and re.search(r'Mac VST|Use translations|announcements|macOS',o[1]))]
        if p in skip or not any(o[0]=='O' for o in l): continue
        rows=[]
        for i,o in enumerate(l):
            if o[0]=='H':
                if i+1<len(l) and l[i+1][0]=='O': rows.append('<tr class="sub"><td colspan="2">%s</td></tr>'%esc(o[1]))
            else:
                n+=1; d=esc(o[4])
                if o[3]: d+=('<br>' if d else '')+'<span class="ch">Choices: '+esc('; '.join(o[3]))+'</span>'
                rows.append('<tr><td>%s</td><td>%s</td></tr>'%(esc(o[1].rstrip(':')),d))
        out.append('<h4>%s</h4><table class="prefs"><tbody>%s</tbody></table>'%(esc(p.replace('/',' › ')),''.join(rows)))
    return '\n'.join(out),n
def mcp():
    t=open(R+'libs/surfaces/mcp_http/tools_json.inc').read()
    t=''.join(re.findall(r'R"mcp\((.*?)\)mcp"',t,re.S)) or t
    A=[(x['name'],x['description']) for x in json.loads(t)['tools'] if x['name']!='hello_world']
    NN=[]
    for n,d in A:
        NN.append((n,d.replace('Ardour','Artesa')))
    B=[]
    S=r'"(?:[^"\\]|\\.)*"'
    for f in sorted(glob.glob(R+'gtk2_ardour/artesa_*.cc')):
        t=open(f).read()
        for m in re.finditer(r'(?:\badd|ArtesaRemoteUI::add|\w+::add)\s*\(\s*"([a-zA-Z]+/[a-zA-Z_]+)"\s*,\s*("[^"]+")\s*,',t):
            r=t[m.end():m.end()+4000]; r=r.split('"{\\"type')[0].split('schema')[0]
            d=''.join(re.findall(r'"((?:[^"\\]|\\.)*)"',r)).replace('\\"','"').replace('\\n',' ')
            B.append((m[1],d))
    return NN,B
def first(d,n=230):
    d=' '.join(d.split())
    if len(d)<=n: return d
    c=d[:n]; i=max(c.rfind('. '),c.rfind('; '))
    return c[:i+1] if i>70 else c.rsplit(' ',1)[0]+'…'
def tools_html():
    A,B=mcp()
    def tab(X):
        out='';g=None;rows=[]
        for n,d in X: rows.append('<tr><td><code>%s</code></td><td>%s</td></tr>'%(esc(n),esc(first(d))))
        return '<table class="tools"><tbody>%s</tbody></table>'%''.join(rows)
    seen={}
    for n,d in B: seen.setdefault(n.replace('/','_'),d)
    return tab(sorted(seen.items())),tab(A),len(seen),len(A)
def scripts():
    rows={}
    def g(t,k):
        m=re.search(k+r'\s*=\s*(?:\[\[(.*?)\]\]|"((?:[^"\\]|\\.)*)")',t,re.S)
        return ' '.join((m[1] or m[2]).split()) if m else ''
    for f in sorted(glob.glob(R+'share/scripts/[a-z]*.lua')):
        t=open(f).read(); ty=g(t,r'\["type"\]'); 
        rows.setdefault(ty,[]).append((g(t,'name'),first(g(t,'description').replace('Ardour','Artesa'),170)))
    T={'EditorAction':'Actions','EditorHook':'Hooks','session':'Session scripts','SessionInit':'Session templates','dsp':'Plugins (MIDI and audio)','Snippet':'Snippets'}
    out='';n=0
    for ty in ('EditorAction','EditorHook','session','SessionInit','dsp','Snippet'):
        L=rows[ty]; n+=len(L)
        if ty=='Snippet': out+='<h4>%s</h4><p>%s.</p>'%(T[ty],esc(', '.join(a for a,b in L)))
        else: out+='<h4>%s</h4><table class="tools"><tbody>%s</tbody></table>'%(T[ty],''.join('<tr><td><b>%s</b></td><td>%s</td></tr>'%(esc(a),esc(b)) for a,b in L))
    return out,n
def maps():
    L=[]
    for f in sorted(glob.glob(R+'share/midi_maps/*.map')):
        m=re.search(r'<ArdourMIDIBindings[^>]*name="([^"]*)"',open(f,errors='ignore').read()); L.append(m[1] if m else os.path.basename(f)[:-4])
    return sorted(set(L),key=str.lower)
def scales():
    t=open(R+'libs/ardour/scale.cc').read()
    return None
if __name__=='__main__':
    h,n=menu_ref();print('menu',n); h,n=shortcuts();print('keys',n)
    print('prefs',pref_html('rc_option_editor.cc','RCOptionEditor::RCOptionEditor ()')[1]); print('sess',pref_html('session_option_editor.cc','SessionOptionEditor::SessionOptionEditor')[1])
    a,b,x,y=tools_html(); print('mcp',x,y); print('scr',scripts()[1]); print(maps())
    A,B=mcp()
    print([n for n,d in B if not d or len(d)<25]); print(sorted(set(n.split('/')[0] for n,_ in B)))
