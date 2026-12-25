import re,glob,json,sys,os
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))+'/'
src={}
for f in glob.glob(R+'gtk2_ardour/*.cc')+glob.glob(R+'libs/gtkmm2ext/*.cc'): src[f]=open(f,errors='ignore').read()
S=r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
lab={}; tip={}
def lit(x): return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"',x)).replace('\\"','"').replace('\\n',' ')
for f,t in src.items():
    # name , _("Label")
    for m in re.finditer(r'(?:X_\s*\(\s*)?"([A-Za-z0-9][A-Za-z0-9_-]*)"\s*\)?\s*,\s*(?:\w+\s*,\s*)?(?:string_compose\s*\(\s*)?_\s*\(\s*'+S+r'\)',t):
        l=lit(m[2])
        if m[1] not in lab: lab[m[1]]=l
    for m in re.finditer(r'\(X_\("([a-z0-9-]+)"\),\s*_\(\s*'+S+r'\)',t):
        lab['toggle-'+m[1]]=lit(m[2])
def tree():
    t=open(R+'gtk2_ardour/ardour.menus.in').read()
    t=re.sub(r'<!--.*?-->','',t,flags=re.S)
    # preprocess
    out=[];st=[]
    defs={'MIXBUS':0,'LIVETRAX':0,'VAPOR':0,'__APPLE__':0}
    for l in t.split('\n'):
        s=l.strip()
        if s.startswith('#ifdef'): st.append(bool(defs.get(s.split()[1],0)));continue
        if s.startswith('#ifndef'): st.append(not defs.get(s.split()[1],0));continue
        if s.startswith('#if'): st.append(False);continue
        if s.startswith('#else'): st[-1]=not st[-1];continue
        if s.startswith('#endif'): st.pop();continue
        if all(st): out.append(s)
    return out
def walk():
    path=[];res=[]
    for s in tree():
        m=re.match(r"<(menu|menubar|popup)\b[^>]*?>",s)
        if m and not s.endswith('/>'):
            a=re.search(r"action=['\"]([^'\"]+)",s); n=re.search(r"name=['\"]([^'\"]+)",s)
            path.append((a or n)[1] if (a or n) else 'MainMenu'); res.append((len(path),'M',path[-1],list(path)));continue
        if re.match('</(menu|menubar|popup)>',s): path.pop();continue
        if s.startswith('<menuitem'):
            a=re.search(r"action=['\"]([^'\"]+)",s)[1]; res.append((len(path)+1,'I',a,list(path)))
    return res
if __name__=='__main__':
    miss=set()
    for d,k,a,p in walk():
        if p[0]!='MainMenu': continue
        b=a.split('/')[-1]
        l=lab.get(b)
        if not l: miss.add(b)
        print('  '*(d-1)+('+' if k=='M' else '-'),l or '??'+b)
    print(miss)
