import re,json,html,os
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))+'/'+'gtk2_ardour/'
UNDEF={'__APPLE__','PLATFORM_WINDOWS','MIXBUS','LIVETRAX','MACVST_SUPPORT','WINDOWS_VST_SUPPORT','AUDIOUNIT_SUPPORT','ENABLE_NLS','PHONE_HOME','VAPOR','NDEBUG_X','HAVE_COCOA','PT_TIMING','WITH_LV1_X','CARBON'}
DEF={'LXVST_SUPPORT','VST3_SUPPORT','LV2_SUPPORT','LV2_EXTENDED','HAVE_BEATBOX_X'}
def pp(t):
    out=[];st=[]
    for l in t.split('\n'):
        s=l.strip()
        m=re.match(r'#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)',s)
        if m:
            k,e=m[1],m[2]
            if k=='ifdef': st.append(e.split()[0] not in UNDEF)
            elif k=='ifndef': st.append(e.split()[0] not in DEF)
            elif k=='if':
                e2=re.sub(r'//.*|/\*.*','',e)
                if re.match(r'0\b',e2): v=False
                else:
                    x=re.sub(r'defined\s*\(?\s*(\w+)\s*\)?',lambda q:str(q[1] not in UNDEF) if q[1] in UNDEF|DEF else 'True',e2)
                    x=x.replace('||',' or ').replace('&&',' and ').replace('!',' not ')
                    try: v=bool(eval(x,{}))
                    except Exception: v=True
                st.append(v)
            elif k=='elif': st[-1]=False
            elif k=='else': st[-1]=not st[-1]
            elif k=='endif': st.pop()
            continue
        if all(st): out.append(l)
    return '\n'.join(out)
S=r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
def lit(x): return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"',x)).replace('\\"','"')
def clean(x):
    x=x.replace('%1','Artesa')
    x=re.sub(r'</?(b|i|tt|small|u)>','',x); x=html.unescape(x)
    x=re.sub(r'(\\n)+',' ',x); x=re.sub(r'\\t',' ',x); x=re.sub(r'\s+',' ',x).strip()
    return x
def run(f,ctor):
    t=pp(open(R+f).read()); i=t.index(ctor); t=t[i:]
    ev=re.compile(r'(?P<new>new\s+(?P<cls>\w+)(?:<[^>]*>)?\s*\(\s*(?:X_\()?"(?P<id>[^"]*)"\)?,\s*(?:string_compose\s*\(\s*)?_\s*\(\s*(?P<lab>'+S+r')\))'
      r'|(?P<head>new\s+OptionEditorHeading\s*\(\s*_\s*\(\s*(?P<ht>'+S+r')\))'
      r'|(?P<add>add_option\s*\(\s*S?_\s*\(\s*(?P<page>'+S+r')\)\s*,\s*(?=(?P<rest>\w+)))'
      r'|(?P<ch>(?:\.|->)add\s*\(\s*[^;]*?_\s*\(\s*(?P<cht>'+S+r')\)\s*\)\s*;)'
      r'|(?P<tip>(?:set_tip|set_tooltip_text|set_note)\s*\([^;]*?_\s*\(\s*(?P<tt>'+S+r'))')
    pages=[];cur={}
    pend=[];inline=None
    def page(p):
        if p not in cur: cur[p]=[]; pages.append(p)
        return cur[p]
    last=None
    for m in ev.finditer(t):
        if m['add']:
            p=lit(m['page']).split('|')[-1]
            if m['rest']=='new': inline=p
            else:
                page(p).extend(pend); pend=[]; inline=None
        elif m['head']:
            o=['H',clean(lit(m['ht']))]
            if inline: page(inline).append(o); inline=None
            else: pend.append(o)
        elif m['new']:
            last=['O',clean(lit(m['lab'])),m['cls'],[], '']
            if inline: page(inline).append(last); inline=None
            else: pend.append(last)
        elif m['ch'] and last and last[2] in ('ComboOption','ComboStringOption','BoolComboOption'): last[3].append(clean(lit(m['cht'])))
        elif m['tip'] and last and not last[4]: last[4]=clean(lit(m['tt']))
    if pend: page('?').extend(pend)
    return [(p,cur[p]) for p in pages]
if __name__=='__main__':
    for f,c in (('rc_option_editor.cc','RCOptionEditor::RCOptionEditor ()'),('session_option_editor.cc','SessionOptionEditor::SessionOptionEditor')):
        for p,l in run(f,c):
            print('##',p,len(l))
            for o in l: print('   ',o if o[0]=='H' else (o[1],o[3],o[4][:70]))
