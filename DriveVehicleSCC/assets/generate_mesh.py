"""Original generic SUV mesh, no external data/branding. +X rear, +Y left, +Z up."""
from math import sin,cos,pi
from pathlib import Path
root=Path(__file__).resolve().parent
# cross-sections: x, half-width, bottom, top. bevelled 8 vertex ring.
def loft(name,rings):
    vs=[]; fs=[]
    for x,w,bot,top in rings:
        h=top-bot; b=min(.045,h*.23)
        for y,z in [(-w*.80,bot),(w*.80,bot),(w,bot+b),(w,top-b),(w*.79,top),(-w*.79,top),(-w,top-b),(-w,bot+b)]: vs.append((x,y,z))
    fs.append(tuple(reversed(range(1,9))))
    for i in range(len(rings)-1):
        for k in range(8):
            a=8*i+k+1;b=8*i+(k+1)%8+1;fs.append((a,b,b+8,a+8))
    fs.append(tuple(range(8*(len(rings)-1)+1,8*len(rings)+1)))
    (root/name).write_text('# original generic SUV component; no OEM CAD\n'+'\n'.join('v %.7f %.7f %.7f'%v for v in vs)+'\n'+'\n'.join('f '+' '.join(map(str,f)) for f in fs)+'\n')
loft('suv_body.obj', [(0,.38,.19,.44),(.045,.47,.12,.52),(.18,.50,.10,.55),(.34,.50,.10,.57),(.65,.50,.10,.57),(.89,.48,.12,.56),(.97,.44,.16,.51),(1,.36,.22,.46)])
loft('suv_cabin.obj',[(.25,.39,.50,.57),(.41,.43,.50,.90),(.48,.42,.50,.98),(.70,.41,.50,1),(.81,.39,.50,.95),(.92,.37,.50,.59)])
