"""Generate original low-poly district props and actual VTK asset thumbnails. No downloads."""
from pathlib import Path
import vtk, collections
root=Path(__file__).resolve().parents[1]/'assets/city'
def cube(x,y,z,c):
 s=vtk.vtkCubeSource();s.SetXLength(x);s.SetYLength(y);s.SetZLength(z);s.SetCenter(*c);s.Update();return s.GetOutput()
def cyl(r,h,c,axis='z'):
 s=vtk.vtkCylinderSource();s.SetRadius(r);s.SetHeight(h);s.SetResolution(24);s.Update();t=vtk.vtkTransform();t.Translate(*c)
 if axis=='z':t.RotateX(90)
 f=vtk.vtkTransformPolyDataFilter();f.SetInputData(s.GetOutput());f.SetTransform(t);f.Update();return f.GetOutput()
def merge(ms):
 a=vtk.vtkAppendPolyData()
 for m in ms:a.AddInputData(m)
 a.Update();return a.GetOutput()
assets=collections.defaultdict(lambda:collections.defaultdict(list))
def part(name,c,m):assets[name][tuple(c)].append(m)
def box(n,c,x,y,z,pos):part(n,c,cube(x,y,z,pos))
stone=(.54,.55,.51);water=(.12,.55,.72);green=(.32,.49,.26);white=(.93,.93,.87);dark=(.11,.13,.15)
n='Park_Fountain';box(n,stone,13,13,.12,(0,0,.06));part(n,stone,cyl(3,.5,(0,0,.35)));part(n,water,cyl(2.75,.07,(0,0,.64)));part(n,stone,cyl(.45,1.5,(0,0,1.0)));part(n,water,cyl(.85,.09,(0,0,1.78)))
n='Park_Playground';box(n,(.68,.47,.27),6,6,.12,(0,0,.06));box(n,(.8,.16,.10),2,2,.15,(0,0,1.8));box(n,(.85,.65,.10),2.3,2.3,.18,(0,0,3.2));
for x in (-.85,.85):
 for y in (-.85,.85):part(n,(.25,.35,.45),cyl(.08,3,(x,y,1.5)))
for i in range(7):box(n,(.15,.55,.75),.45,.65,.13,(1.2+i*.36,0,1.65-i*.23))
n='Parking_Lot';box(n,dark,28,19,.08,(0,0,.04));
for x in range(-12,13,3):box(n,white,.10,5.2,.015,(x,3,.089))
for y in (-8.5,8.5):box(n,stone,27,.20,.16,(0,y,.12))
for n,L,W,H,color in [('Parked_Sedan',4.2,1.78,1.45,(.18,.33,.57)),('Parked_Van',4.2,1.85,2.1,(.85,.83,.75)),('Parked_Bus',9.5,2.5,3.0,(.74,.25,.15)),('Parked_Truck',7.7,2.45,3.0,(.78,.78,.76))]:
 r=.32 if L<5 else .49;bodyz=r+.38
 if n=='Parked_Sedan':box(n,color,L,W,.65,(0,0,bodyz));box(n,dark,L*.55,W*.90,.43,(.08,0,1.15));box(n,color,L*.49,W*.92,.10,(.08,0,1.41))
 elif n=='Parked_Truck':box(n,color,L*.64,W,H-1.0,(L*.15,0,(H+1)/2));box(n,(.18,.36,.56),L*.30,W,1.9,(-L*.34,0,1.45));box(n,dark,.09,W*.85,.52,(-L*.49,0,2.02))
 else:box(n,color,L,W,H-.65,(0,0,(H+.65)/2));box(n,dark,.05,W*.9,.65,(-L*.5,0,H-.65));
 if n in ('Parked_Bus','Parked_Van'):
  for y in (-W/2-.01,W/2+.01):
   for i in range(5 if L>5 else 2):box(n,dark,L*.12,.025,.62,(-L*.34+i*L*.15,y,H-.67))
 for x in (-L*.32,L*.32):
  for y in (-W*.46,W*.46):part(n,dark,cyl(r,.22,(x,y,r),'y'));part(n,(.55,.55,.55),cyl(r*.53,.25,(x,y,r),'y'))
 for y in (-W*.32,W*.32):box(n,(.95,.89,.65),.06,.24,.14,(-L*.5,y,bodyz));box(n,(.6,.04,.03),.06,.24,.14,(L*.5,y,bodyz))
manifest=root/'manifest.txt';lines=[x for x in manifest.read_text().splitlines() if not x.split() or x.split()[0] not in assets]
for n,parts in assets.items():
 for i,(color,ms) in enumerate(parts.items()):
  file=f'{n}_{i}.vtp';w=vtk.vtkXMLPolyDataWriter();w.SetFileName(str(root/file));w.SetInputData(merge(ms));w.SetCompressorTypeToZLib();assert w.Write();lines.append(f'{n} {file} - '+ ' '.join(map(str,color)))
manifest.write_text('\n'.join(lines)+'\n')
# Same source meshes and material colors as manifest; simplified lighting, no textures.
thumb=root/'thumbnails';thumb.mkdir(exist_ok=True);lib=collections.defaultdict(list)
for line in lines:
 if not line.strip() or line.startswith('#'):continue
 n,f,tex,*color=line.split();r=vtk.vtkXMLPolyDataReader();r.SetFileName(str(root/f));r.Update();lib[n].append((r.GetOutput(),tuple(map(float,color))))
lib['Tree']=lib['TreeMesh'];lib['Lamp']=[(cyl(.095,5,(0,0,2.5)),stone),(cube(.65,.3,.2,(0,0,5)),white)];lib['Plaza']=[(cube(2,2,.1,(0,0,0)),stone)];lib['Bench']=[(cube(1.65,.46,.13,(0,0,.48)),(.49,.28,.13)),(cube(.12,.35,.4,(0,0,.2)),dark)]
ren=vtk.vtkRenderer();ren.SetBackground(.14,.19,.24);win=vtk.vtkRenderWindow();win.SetOffScreenRendering(1);win.SetSize(176,132);win.AddRenderer(ren);win.SetMultiSamples(0)
for n,parts in lib.items():
 if n=='TreeMesh':continue
 ren.RemoveAllViewProps()
 for m,c in parts:
  mp=vtk.vtkPolyDataMapper();mp.SetInputData(m);mp.ScalarVisibilityOff();a=vtk.vtkActor();a.SetMapper(mp);a.GetProperty().SetColor(*c);ren.AddActor(a)
 cam=ren.GetActiveCamera();cam.SetPosition(-1,-1,.75);cam.SetFocalPoint(0,0,0);cam.SetViewUp(0,0,1);ren.ResetCamera();cam.Zoom(1.18);ren.ResetCameraClippingRange();win.Render();f=vtk.vtkWindowToImageFilter();f.SetInput(win);f.ReadFrontBufferOff();f.Update();w=vtk.vtkPNGWriter();w.SetFileName(str(thumb/(n+'.png')));w.SetInputConnection(f.GetOutputPort());w.Write()
print(f'{len(assets)} new asset types, {len(list(thumb.glob("*.png")))} thumbnails')
