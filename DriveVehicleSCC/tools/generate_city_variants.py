#!/usr/bin/env python3
"""Generate original lightweight buildings; retain MegaKit models unmodified in shape.
Run after prepare_city_assets.py. 4 facade types, shared solid materials; no external download.
"""
from pathlib import Path
import vtk, json
R=Path(__file__).resolve().parents[1]/'assets/city'
manifest=R/'manifest.txt'; mats=R/'materials.txt'; statsfile=R/'asset_stats.json'
rows=[l for l in manifest.read_text().splitlines() if not l.startswith('City_')]; matrows=[l for l in mats.read_text().splitlines() if not l.startswith('City_')]; stats=json.loads(statsfile.read_text())
def create(name,w,d,floors,wall,glass,style):
    parts={}; h=floors*3.1
    def box(key,x,y,z,dx,dy,dz):
        src=vtk.vtkCubeSource();src.SetCenter(x,y,z);src.SetXLength(dx);src.SetYLength(dy);src.SetZLength(dz);src.Update();parts.setdefault(key,vtk.vtkAppendPolyData()).AddInputData(src.GetOutput())
    box('wall',0,0,h/2,w,d,h);box('trim',0,0,.24,w+.24,d+.24,.48);box('trim',0,0,h+.15,w+.45,d+.45,.3)
    for floor in range(floors):
        z=1.7+3.1*floor
        if style=='bands': box('trim',0,0,3.1*floor+.25,w+.14,d+.14,.18)
        for side in [-1,1]:
            for j in range(int(w/2.4)):
                x=(j-(int(w/2.4)-1)/2)*2.4;box('glass',x,side*(d/2+.025),z,1.65,.06,1.95 if style=='bands' else 1.45)
                if style!='bands':box('trim',x,side*(d/2+.07),z-.82,1.8,.14,.13)
            for j in range(int(d/2.4)):
                y=(j-(int(d/2.4)-1)/2)*2.4;box('glass',side*(w/2+.025),y,z,.06,1.65,1.95 if style=='bands' else 1.45)
    box('trim',0,-d/2-.08,1.3,2.6,.18,2.6);box('glass',0,-d/2-.19,1.3,2.15,.08,2.35)
    box('trim',w*.24,d*.20,h+.65,2.6,2.4,1.0)
    colors={'wall':wall,'glass':glass,'trim':(.46,.47,.46)}; n=0
    for key,ap in parts.items():
        ap.Update(); tri=vtk.vtkTriangleFilter();tri.SetInputConnection(ap.GetOutputPort());tri.Update();pd=tri.GetOutput();n+=pd.GetNumberOfPolys();fn=f'{name}_{key}.vtp';wr=vtk.vtkXMLPolyDataWriter();wr.SetFileName(str(R/fn));wr.SetInputData(pd);assert wr.Write()==1
        rows.append(f'{name} {fn} - '+ ' '.join(map(str,colors[key])));matrows.append(f'{fn} - - {0.25 if key=="glass" else 0} {.23 if key=="glass" else .8}')
    stats[name]={'parts':len(parts),'triangles':n,'size_m':[w,d,h+1.2],'source':'procedural original'}
create('City_Office',16,14,7,(.48,.57,.62),(.09,.18,.24),'bands')
create('City_Apartments',15,12,5,(.72,.60,.46),(.18,.23,.26),'sills')
create('City_Shops',18,11,2,(.49,.32,.24),(.12,.22,.25),'sills')
create('City_Civic',18,15,4,(.71,.71,.65),(.16,.21,.24),'sills')
manifest.write_text('\n'.join(rows)+'\n');mats.write_text('\n'.join(matrows)+'\n');statsfile.write_text(json.dumps(stats,indent=2));print('Generated 4 procedural building variants')
