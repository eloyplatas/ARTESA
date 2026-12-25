# diagrams as inline SVG
F='font-family="Inter" font-size="11"'
def box(x,y,w,h,t,fill='#eef2f7',st='#9db2cc',c='#1d2733',fs=11,b=''):
    ls=t.split('\n'); o='<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="%s" stroke="%s"/>'%(x,y,w,h,fill,st)
    for i,l in enumerate(ls): o+='<text x="%g" y="%g" text-anchor="middle" font-family="Inter" font-size="%g" fill="%s" %s>%s</text>'%(x+w/2,y+h/2+4+(i-(len(ls)-1)/2)*13,fs,c,b,l)
    return o
def arr(x1,y1,x2,y2,c='#5b6b7e'):
    import math
    a=math.atan2(y2-y1,x2-x1); L=6
    p=[(x2,y2),(x2-L*math.cos(a-.45),y2-L*math.sin(a-.45)),(x2-L*math.cos(a+.45),y2-L*math.sin(a+.45))]
    return '<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="%s" stroke-width="1.4"/><polygon points="%s" fill="%s"/>'%(x1,y1,x2-4*math.cos(a),y2-4*math.sin(a),c,' '.join('%g,%g'%q for q in p),c)
def tx(x,y,t,a='start',c='#44515f',s=10,b=''): return '<text x="%g" y="%g" text-anchor="%s" font-family="Inter" font-size="%g" fill="%s" %s>%s</text>'%(x,y,a,s,c,b,t)
def svg(w,h,b): return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %g %g" width="100%%">%s</svg>'%(w,h,b)
def signal():
    b=box(0,8,62,30,'Input')+box(0,62,62,30,'Disk')
    b+=arr(62,23,88,40)+arr(62,77,88,60)
    X=88
    for t,w,f in (('Trim',46,'#eef2f7'),('Pre-fader\nprocessors',82,'#f6e3dd'),('Fader',50,'#d5e3f8'),('Post-fader\nprocessors',82,'#dcefe0'),('Panner',56,'#eef2f7'),('Output',54,'#eef2f7')):
        b+=box(X,33,w,34,t,f); 
        if t!='Output': b+=arr(X+w,50,X+w+17,50)
        if t=='Pre-fader\nprocessors': b+=arr(X+w/2,67,X+w/2,98)+tx(X+w/2,110,'pre-fader sends','middle')
        if t=='Post-fader\nprocessors': b+=arr(X+w/2,67,X+w/2,98)+tx(X+w/2,110,'post-fader sends','middle')
        X+=w+17
    return svg(X,118,b)
import random
def wave(x,y,w,h,seed,c,n=90,env=None):
    r=random.Random(seed); o=''
    for i in range(n):
        u=i/n; e=(env(u) if env else (0.35+0.65*abs(__import__("math").sin(u*9+seed)))); a=e*(0.35+0.65*r.random())*h/2
        o+='<line x1="%.1f" x2="%.1f" y1="%.1f" y2="%.1f" stroke="%s" stroke-width="%.2f"/>'%(x+u*w,x+u*w,y+h/2-a,y+h/2+a,c,w/n*0.7)
    return o
def lanes():
    b='';cols=['#2f6fc4','#2f6fc4','#2f6fc4']; W=440
    segs=[(0,.32,1),(.32,.62,0),(.62,1,2)]
    b+=tx(0,24,'Comp',b='font-weight="600"')
    b+='<rect x="60" y="4" width="%d" height="34" rx="3" fill="#cfe0f7"/>'%W
    for i in range(3):
        y=48+i*36
        b+=tx(0,y+18,'Take %d'%(i+1)); b+='<rect x="60" y="%d" width="%d" height="30" rx="3" fill="#eceff3"/>'%(y,W)
        b+=wave(60,y,W,28,i+2,'#aab4c0',130)
    for a,z,t in segs:
        y=48+t*36
        b+='<rect x="%.1f" y="%d" width="%.1f" height="30" rx="2" fill="#cfe0f7" stroke="#2f6fc4"/>'%(60+a*W,y,(z-a)*W)
        for yy,hh in((y,28),(6,30)):
            b+='<svg x="%.1f" y="%d" width="%.1f" height="%d" viewBox="%.1f %d %.1f %d" preserveAspectRatio="none">%s</svg>'%(60+a*W,yy,(z-a)*W,hh,60+a*W,y,(z-a)*W,28,wave(60,y,W,28,t+2,'#2f6fc4',130))
    for a in (.32,.62): b+='<line x1="%.1f" x2="%.1f" y1="4" y2="38" stroke="#1d2733" stroke-dasharray="2 2"/>'%(60+a*W,60+a*W)
    return svg(502,158,b)
def warp():
    b='';import math
    def hits(xs,y,c):
        o=''
        for j in range(len(xs)-1):
            x0,x1=xs[j],xs[j+1]; n=int((x1-x0)/3)
            r=random.Random(j)
            for i in range(n):
                a=math.exp(-i/n*4.5)*16*(.7+.3*r.random())+.6
                o+='<line x1="%.1f" x2="%.1f" y1="%.1f" y2="%.1f" stroke="%s" stroke-width="2"/>'%(x0+i*(x1-x0)/n,x0+i*(x1-x0)/n,y-a,y+a,c)
        return o
    g=[70,177,284,391,498]
    for x in g: b+='<line x1="%d" x2="%d" y1="8" y2="128" stroke="#c9d2dc"/>'%(x,x)
    o=[70,177,304,391,498]
    b+=tx(0,42,'Before')+tx(0,108,'After')
    b+='<rect x="70" y="20" width="428" height="38" fill="#eceff3"/><rect x="70" y="86" width="428" height="38" fill="#dce7f6"/>'
    b+=hits(o,39,'#8b98a7')+hits(g,105,'#2f6fc4')
    for x in (177,304,391): b+='<polygon points="%d,20 %d,12 %d,12" fill="#e8833a"/>'%(x,x-5,x+5)
    for x in (177,284,391): b+='<polygon points="%d,86 %d,78 %d,78" fill="#e8833a"/>'%(x,x-5,x+5)
    b+=arr(304,60,286,76,'#e8833a')
    b+=tx(230,138,'stretched less','middle')+tx(338,138,'stretched more','middle')+tx(123,138,'untouched','middle')+tx(445,138,'untouched','middle')
    return svg(500,144,b)
def mods():
    import math
    b=tx(0,14,'Parameter value',s=9.5)
    P=lambda f:' '.join('%.1f,%.1f'%(20+i*4,f(i)) for i in range(118))
    c=lambda i:78-26/(1+math.exp(-(i-60)/9))
    b+='<polygon points="%s %s" fill="#e3ecf9"/>'%(P(lambda i:c(i)-20),' '.join('%.1f,%.1f'%(20+i*4,c(i)+20) for i in range(117,-1,-1)))
    b+='<polyline points="%s" fill="none" stroke="#5b6b7e" stroke-width="1.4" stroke-dasharray="5 3"/>'%P(c)
    b+='<polyline points="%s" fill="none" stroke="#2f6fc4" stroke-width="1.8"/>'%P(lambda i:c(i)+20*math.sin(i/3.6))
    b+=tx(20,122,'dashed: knob and automation')+tx(205,122,'blue: what the plugin receives',c='#2f6fc4')+tx(400,122,'shaded: depth')
    return svg(500,128,b)
D={'signal':signal,'lanes':lanes,'warp':warp,'mods':mods}
