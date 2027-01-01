# Gera src/arte.h (ícones da barra) e o ícone do programa em SVG.
import re,sys,math,os
aqui=os.path.dirname(os.path.abspath(__file__))
I=[('Texto','<path d="M5 7V4h14v3M12 4v16M9 20h6"/>'),('Seta','<path d="M5 19 19 5M9 5h10v10"/>'),('Linha','<path d="M5 19 19 5"/>'),
('Caixa','<rect x="4" y="5" width="16" height="14"/>'),('Caneta','<path d="M4 20l1-5L16 4l4 4L9 19zM13 7l4 4"/>'),('Marcar','<path d="M8 13l7-9 5 4-7 9zM8 13l5 4-3 2H6zM4 22h16"/>'),
('Numero','<path d="M12 3a9 9 0 0 1 0 18a9 9 0 0 1 0-18zM10 9l2.5-1.5V16.500"/>'),('Tarja','<rect x="3" y="8" width="18" height="8" fill="currentColor"/>'),
('Blur','<path d="M12 3c4 5 6 8 6 11a6 6 0 0 1-12 0c0-3 2-6 6-11z"/>'),('Mover','<path d="M6 3l12 9-6 1 3 6.500-2.500 1-3-6.500-3.500 4z"/>'),('Circulo','<path d="M12 4a8 8 0 0 1 0 16a8 8 0 0 1 0-16z"/>'),('Nota','<path d="M4 4h16v10l-6 6H4zM20 14h-6v6"/>'),('Cor',''),
('Desfazer','<path d="M8 5 4 9l4 4M4 9h10a5 5 0 0 1 0 10H9"/>'),('Refazer','<path d="M16 5l4 4-4 4M20 9H10a5 5 0 0 0 0 10h5"/>'),
('Ler','<path d="M4 8V4h4M16 4h4v4M20 16v4h-4M8 20H4v-4M8 9h8M8 12h8M8 15h5"/>'),('Fixar','<path d="M9 4h6l-1 6 3 3H7l3-3zM12 13v7"/>'),
('Obsidian','<path d="M6 3h8l4 4v14H6zM14 3v4h4M9 13h6M12 10v6"/>'),('Moldura','<rect x="3" y="4" width="18" height="16"/><rect x="7.5" y="8.5" width="9" height="7"/>'),('Espaco','<rect x="3" y="3" width="11" height="11"/><path d="M20 3v3M20 10v3M20 17v3h-3M13 20h-3M6 20H3"/>'),('Gota','<path d="M10.500 7l6.500 6.500M12.500 9l-8 8V20h3l8-8M14 8l3.500-3.500 2.500 2.500-3.500 3.500"/>')]
fl=lambda v:f'{float(v):.2f}f'
def caminho(d):
    t=re.findall(r'[A-Za-z]|-?\d*\.?\d+',d); i=0; subs=[]; cur=None; x=y=0; cmd=''
    def n():
        nonlocal i; i+=1; return float(t[i-1])
    while i<len(t):
        if t[i].isalpha(): cmd=t[i]; i+=1
        R=cmd.islower(); c=cmd.upper(); bx,by=(x,y) if R else (0,0)
        if c=='M': x,y=bx+n(),by+n(); cur=[[(x,y)],0]; subs.append(cur); cmd='l' if R else 'L'
        elif c=='Z': cur[1]=1; x,y=cur[0][0]; cmd=''
        elif c=='L': x,y=bx+n(),by+n(); cur[0].append((x,y))
        elif c=='H': x=bx+n(); cur[0].append((x,y))
        elif c=='V': y=by+n(); cur[0].append((x,y))
        elif c=='C':
            q=[(x,y)]+[(bx+n(),by+n()) for _ in range(3)]
            for k in range(1,9):
                s=k/8; w=[(1-s)**3,3*s*(1-s)**2,3*s*s*(1-s),s**3]; cur[0].append(tuple(sum(w[j]*q[j][m] for j in range(4)) for m in(0,1)))
            x,y=q[3]
        elif c=='A':
            r=n();n();n();la=n();sw=n();x2,y2=bx+n(),by+n()
            dx,dy=x2-x,y2-y; dd=math.hypot(dx,dy); r=max(r,dd/2); h=math.sqrt(max(0,r*r-dd*dd/4)); s=1 if la!=sw else -1
            cx,cy=(x+x2)/2-s*h*dy/dd,(y+y2)/2+s*h*dx/dd; a0=math.atan2(y-cy,x-cx); a1=math.atan2(y2-cy,x2-cx)
            if sw and a1<=a0: a1+=2*math.pi
            if not sw and a1>=a0: a1-=2*math.pi
            for k in range(1,13): a=a0+(a1-a0)*k/12; cur[0].append((cx+r*math.cos(a),cy+r*math.sin(a)))
            x,y=x2,y2
        else: raise SystemExit('comando svg desconhecido '+cmd)
    return subs
pts=[];tr=[]
for k,(nome,svg) in enumerate(I):
    for el in re.findall(r'<[^>]+>',svg):
        if el.startswith('<rect'):
            X,Y,W,H=(float(re.search(rf' {a}="([\d.]+)"',el).group(1)) for a in('x','y','width','height')); subs=[[[(X,Y),(X+W,Y),(X+W,Y+H),(X,Y+H)],2 if 'fill' in el else 1]]
        else: subs=caminho(re.search(r' d="([^"]+)"',el).group(1))
        for p,f in subs: tr.append((k,len(pts),len(p),f)); pts+=p
open(sys.argv[1],'w',encoding='utf-8').write('// gerado por design/gerar_arte.py\n#pragma once\nstatic const float ICP[]={'+','.join(fl(v) for p in pts for v in p)+'};\nstruct Traco{int icone,ini,n,fecha;};\nstatic const Traco ICONES[]={'+','.join('{%d,%d,%d,%d}'%t for t in tr)+'};\n')
def marca(peq): # em tamanho pequeno: traço mais grosso, sem contorno
    a='<rect x="2" y="2" width="60" height="60" rx="13" fill="#262626"'+('/>' if peq else ' stroke="#4a4a4a" stroke-width="1.5"/>')
    d='M14 26V14h12M38 14h12v12M50 38v12H38M26 50H14V38' if peq else 'M17 26v-9h9M38 17h9v9M47 38v9h-9M26 47h-9v-9'
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 64 64">{a}<path d="{d}" fill="none" stroke="{"#a283ff" if peq else "#8a5cf5"}" stroke-width="{8 if peq else 5}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
for n,p in(('icone',0),('icone-pequeno',1)): open(os.path.join(aqui,n+'.html'),'w').write('<body style="margin:0;background:transparent">'+marca(p)+'</body>')
