import re,glob,os,sys,html,subprocess,base64
os.chdir(os.path.dirname(os.path.abspath(__file__)))
import markdown,appx,figs
from appx import esc
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))+'/'
sha=subprocess.check_output(['git','-C',R,'rev-parse','--short=8','HEAD'],text=True).strip()
day=subprocess.check_output(['git','-C',R,'log','-1','--date=format:%-d %B %Y','--format=%cd'],text=True,env=dict(os.environ,LC_ALL='C')).strip()
BADGE='<span class="badge"></span>'
mh,mn=appx.menu_ref(); kh,kn=appx.shortcuts()
ph,pn=appx.pref_html('rc_option_editor.cc','RCOptionEditor::RCOptionEditor ()'); sh,sn=appx.pref_html('session_option_editor.cc','SessionOptionEditor::SessionOptionEditor')
ta,tb,na,nb=appx.tools_html(); sc,scn=appx.scripts()
def exports():
    rows=[]
    q={'BWAV 24bit Export':'Broadcast WAV, 24-bit','BWAV 32float Export':'Broadcast WAV, 32-bit float','CD (Red Book)':'WAV for CD','FLAC 24 bit':'FLAC, 24-bit','MP3 (extreme)':'MP3','MP3 (medium)':'MP3','MP3 (standard)':'MP3','Ogg_Vorbis':'Ogg Vorbis','Ring Tone':'WAV, telephone quality'}
    for f in sorted(glob.glob(R+'share/export/*.format')):
        n=os.path.basename(f)[:-7]; t=open(f).read()
        r=re.search(r'<SampleRate rate="([^"]*)"',t)[1]; r={'1':'Session','SR_Session':'Session','SR_48':'48 kHz','44100':'44.1 kHz','8000':'8 kHz'}.get(r,r)
        z=re.search(r'<Normalize([^>]*)>',t)[1]; e=dict(re.findall(r'([\w-]+)="([^"]*)"',z))
        on=e.get('enabled') in('1','true')
        nm='—' if not on else (('%s LUFS, %s dBTP'%(e['lufs'].replace('-','−'),e['dbtp'].replace('-','−'))) if e.get('loudness') in('1','yes','true') else 'Peak to 0 dBFS')
        rows.append('<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>'%(esc(n.replace('_',' ')),q.get(n,'WAV'),r,nm))
    pr=', '.join(esc(os.path.basename(f)[:-7].replace('_',' ')) for f in sorted(glob.glob(R+'share/export/*.preset'),key=str.lower))
    return '<table><thead><tr><th>Profile</th><th>File</th><th>Sample rate</th><th>Normalization</th></tr></thead><tbody>%s</tbody></table><p>Profiles that normalize to 0 dBFS leave no margin for conversion to lossy formats. Edit them if you want a ceiling of −1 dB.</p><p><b>Presets</b>, which combine one or more profiles: %s.</p>'%(''.join(rows),pr)
GEN={'menus':mh,'keys':kh,'prefs':ph,'sess':sh,'mcpa':ta,'mcpb':tb,'scripts':sc,'exports':exports(),'maps':esc(', '.join(appx.maps())),
 'mcpintro':'<p>There are %d tools. The names below use underscores, as clients receive them; Artesa also accepts a slash after the area, as in <code>stems/separate</code>. Each tool describes its own parameters to the client, so you never have to write them by hand. Long descriptions are shortened here.</p>'%(na+nb)}
SHOTS=json=None
CAP=[]
def fig(n,c):
    if n in figs.D: body=figs.D[n]()
    else:
        p='fig/%s.png'%n
        if not os.path.exists(p):
            CAP.append(n); return ''
        body='<img src="%s">'%p
    return '<figure class="%s">%s<figcaption>%s</figcaption></figure>'%('dia' if n in figs.D else 'shot',body,c)
SYM={'Left':'←','Right':'→','Up':'↑','Down':'↓'}
def kk(s): return '<kbd>'+'</kbd><i class="pl">+</i><kbd>'.join(esc(SYM.get(x,x)) for x in (['+'] if s=='+' else re.split(r'\+(?=.)',s)))+'</kbd>'
heads=[]
def conv(t):
    code=[]
    def stash(m): code.append(m[0]); return 'CODEZ%dZ'%(len(code)-1)
    t=re.sub(r'```.*?```',stash,t,flags=re.S)
    t=re.sub(r'\{fig:(\w+)\|([^}]*)\}',lambda m:'\n\n<div class="F">'+fig(m[1],m[2])+'</div>\n\n',t)
    t=re.sub(r'\{gen:(\w+)\}',lambda m:'GENZ%sZGEN'%m[1],t)
    t=re.sub(r'\{m:([^}]*)\}',lambda m:'<span class="menu">'+' <span class="gt">›</span> '.join(esc(x) for x in m[1].split(' > '))+'</span>',t)
    t=re.sub(r'\{k:(.+?)\}(?!\})',lambda m:kk(m[1]).replace('|','&#124;').replace('`','&#96;').replace('*','&#42;').replace('_','&#95;').replace('\\','&#92;'),t)
    t=re.sub(r'\{ref:([\w-]+)\}',lambda m:'<a class="ref" href="#%s">REFZ%sZREF</a>'%(m[1],m[1]),t)
    t=t.replace('{badge}',BADGE)
    t=re.sub(r'^(#+ .*?) \{new\}(.*)$',lambda m:m[1]+' '+BADGE+m[2],t,flags=re.M)
    t=re.sub(r'^(# .*?) \{part\}$',r'\1 {.part}',t,flags=re.M)
    t=re.sub('CODEZ(\\d+)Z',lambda m:code[int(m[1])],t)
    return markdown.markdown(t,extensions=['tables','fenced_code','attr_list','admonition','sane_lists','md_in_html'])
body=''.join(conv(open(f).read())+'\n' for f in sorted(glob.glob('ch/*.md')))
body=re.sub(r'<p>GENZ(\w+?)ZGEN</p>|GENZ(\w+?)ZGEN',lambda m:GEN[m[1] or m[2]],body)
# number headings: h1 part, h2 chapter, h3 section
c=[0,0,0]; T={}; toc=[]; uid=0; ROM=['','I','II','III','IV','V','VI','VII','VIII','IX','X','XI','XII','XIII','XIV','XV','XVI','XVII','XVIII']
def num(m):
    global uid
    l=int(m[1]); at=m[2]; tx=m[3]; pid=re.search(r'id="([^"]+)"',at)
    if pid: i=pid[1]
    else: uid+=1; i='s%d'%uid; at+=' id="%s"'%i
    plain=html.unescape(re.sub(r'<span class="badge">.*?</span>','',tx)); plain=re.sub('<[^>]+>','',plain).strip()
    nb='badge' in tx
    if l==1: c[0]+=1; n=ROM[c[0]]; toc.append((1,n,plain,i,0)); T[i]=plain; return '<h1%s><span class="pn">Part %s</span>%s</h1>'%(at,n,tx)
    if l==2: c[1]+=1; c[2]=0; n=str(c[1])
    elif l==3: c[2]+=1; n='%d.%d'%(c[1],c[2])
    else: return m[0]
    toc.append((l,n,plain,i,nb)); T[i]=(('Chapter %s'%n) if l==2 else ('Section %s'%n))+', <i>%s</i>'%esc(plain)
    return '<h%d%s><span class="n">%s</span> %s</h%d>'%(l,at,n,tx,l)
body=re.sub(r'<h([1-4])((?:\s[^>]*)?)>(.*?)</h\1>',num,body,flags=re.S)
miss=set()
def rr(m):
    if m[1] not in T: miss.add(m[1]); return '??'
    return T[m[1]]
body=re.sub('REFZ([\\w-]+?)ZREF',rr,body)
body=body.replace('…</span>.','…</span>').replace('…</span>\n','…</span>\n')
print('unresolved',miss,'missing figs',CAP)
tocs='';open_=False
for l,n,p,i,b in toc:
    bd=' <span class="dot"></span>' if b else ''
    if l==1: tocs+='<div class="t1"><a href="#%s">Part %s &nbsp; %s</a></div>'%(i,n,esc(p))
    elif l==2: tocs+='<div class="t2"><a href="#%s"><span class="tn">%s</span>%s%s</a></div>'%(i,n,esc(p),bd)
    elif not i.startswith('menu-'): tocs+='<div class="t3"><a href="#%s"><span class="tn">%s</span>%s%s</a></div>'%(i,n,esc(p),bd)
logo=open(R+'tools/artesa/logo/artesa-mark.svg').read(); open('fig/logo.svg','w').write(logo)
cover='''<section class="cover"><img src="fig/logo.svg"><div class="ct">Artesa</div><div class="cs">User Manual</div><div class="cd">Recording, editing, clips, mixing and mastering on Linux</div><div class="cv">Artesa 9 &nbsp;·&nbsp; source code at commit %s &nbsp;·&nbsp; %s</div></section>'''%(sha,day)
H='<!doctype html><html lang="en"><head><meta charset="utf-8"><title>Artesa User Manual</title><meta name="author" content="Eloy Platas"><meta name="description" content="User manual for the Artesa digital audio workstation"><link rel="stylesheet" href="style.css"></head><body>%s<section class="toc"><div class="toch">Contents</div><p class="tocn"><span class="dot"></span> marks what exists only in Artesa.</p>%s</section>%s</body></html>'%(cover,tocs,body)
open('manual.html','w').write(H)
from weasyprint import HTML
d=HTML('manual.html').render(); d.write_pdf('../Artesa-User-Manual.pdf'); print('pages',len(d.pages),'words',len(re.sub('<[^>]+>',' ',H).split()),'counts',mn,kn,pn,sn,na,nb,scn)
