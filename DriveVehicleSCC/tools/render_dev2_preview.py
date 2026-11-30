"""Offscreen VTK verification of real dev2 geometry, not a Qt GUI screenshot."""
import vtk, pathlib, sys, collections, math, time
root=pathlib.Path(__file__).resolve().parents[1];assets=root/'assets/city';out=root/'results/v0.13-dev2';out.mkdir(exist_ok=True)
file=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else out/'mixed_district.scccity'
lines=file.read_text().splitlines();assert lines[0]=='SCC_CITY 2';n=int(lines[1].split()[2]);xs=tuple(map(float,lines[2].split()[:3]));ys=(float(lines[2].split()[3]),1.75,float(lines[2].split()[4]));objects=[(v[0],tuple(map(float,v[1:]))) for v in (l.split() for l in lines[3:])];assert len(objects)==n
lib=collections.defaultdict(list)
def read(f):
 r=vtk.vtkXMLPolyDataReader();r.SetFileName(str(f));r.Update();m=r.GetOutput();assert m.GetNumberOfPoints()>0 and m.GetNumberOfCells()>0,f;assert all(math.isfinite(x) for x in m.GetBounds()),f;return m
def box(x,y,z,cz=0):
 s=vtk.vtkCubeSource();s.SetXLength(x);s.SetYLength(y);s.SetZLength(z);s.SetCenter(0,0,cz);s.Update();return s.GetOutput()
def pole(r,h):
 s=vtk.vtkCylinderSource();s.SetRadius(r);s.SetHeight(h);s.SetResolution(16);s.Update();t=vtk.vtkTransform();t.Translate(0,0,h/2);t.RotateX(90);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(s.GetOutput());f.SetTransform(t);f.Update();return f.GetOutput()
def mapper(m):
 a=vtk.vtkPolyDataMapper();a.SetInputData(m);a.ScalarVisibilityOff();return a
def act(m,c):
 a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*c);return a
for line in (assets/'manifest.txt').read_text().splitlines():
 if not line.strip() or line.startswith('#'):continue
 name,f,tex,*c=line.split();p=assets/f;assert p.exists();assert tex=='-' or (assets/tex).exists();lib[name].append((mapper(read(p)),tuple(map(float,c))))
lib['Tree']=[(m,(.27,.46,.22)) for m,c in lib['TreeMesh']];lib['Lamp']=[(mapper(pole(.095,5)),(.3,.32,.34)),(mapper(box(.65,.3,.2,5)),(.95,.92,.72))];lib['Bench']=[(mapper(box(1.65,.46,.13,.48)),(.49,.28,.13)),(mapper(box(.12,.35,.4,.2)),(.22,.25,.27))];lib['Plaza']=[(mapper(box(2,2,.1)),(.47,.46,.43))]
assert all(name in lib for name,vals in objects)
for name in lib:
 if name!='TreeMesh':assert (assets/'thumbnails'/f'{name}.png').is_file(),name
ren=vtk.vtkRenderer();ren.SetBackground(.13,.19,.25);ren.SetBackground2(.42,.57,.68);ren.GradientBackgroundOn();win=vtk.vtkRenderWindow();win.SetOffScreenRendering(1);win.SetMultiSamples(0);win.SetSize(1400,900);win.AddRenderer(ren)
def add_box(x,y,z,l,w,h,c):
 a=act(mapper(box(l,w,h)),c);a.SetPosition(-x,y,z);ren.AddActor(a);a.PickableOff();return a
add_box(150,2,-.11,330,270,.1,(.23,.38,.23))
for y in ys:
 add_box(150,y,-.026,300,7,.05,(.23,.25,.27))
 for x in range(2,300,8):
  if all(abs(x-j)>=9 for j in xs):add_box(x,y,.01,4,.12,.018,(.95,.76,.16))
 for x in xs:
  for side in (-1,1):
   for i in range(6):add_box(x+side*4.8,y-2.9+i*1.15,.019,.9,.55,.012,(.9,.9,.86))
for x in xs:
 add_box(x,2.5,-.028,7,245,.05,(.23,.25,.27))
 for y in range(-118,125,8):
  if all(abs(y-j)>=9 for j in ys):add_box(x,y,.01,.12,4,.018,(.95,.76,.16))
 for y in ys:
  for side in (-1,1):
   for i in range(6):add_box(x-2.9+i*1.15,y+side*4.8,.019,.55,.9,.012,(.9,.9,.86))
# Use one mapper per source mesh; per-object actor transforms match C++ editor.
by_object=[]
for name,(x,y,z,yaw,sx,sy,sz) in objects:
 parts=[]
 for m,c in lib[name]:
  a=act(m,c);a.SetPosition(-x,y,z);a.SetOrientation(0,0,-yaw);a.SetScale(sx,sy,sz);ren.AddActor(a);parts.append(a)
 by_object.append(parts)
def camera(pos,target):
 c=ren.GetActiveCamera();c.SetPosition(*pos);c.SetFocalPoint(*target);c.SetViewUp(0,0,1);c.SetViewAngle(52);ren.ResetCameraClippingRange()
def capture(name):
 t=time.perf_counter();win.Render();dt=time.perf_counter()-t;f=vtk.vtkWindowToImageFilter();f.SetInput(win);f.ReadFrontBufferOff();f.Update();w=vtk.vtkPNGWriter();w.SetFileName(str(out/name));w.SetInputConnection(f.GetOutputPort());w.Write();print(f'{name}: {dt:.3f} s CPU-side Render(), offscreen; not GUI FPS')
camera((-150,-250,230),(-150,0,0));capture('district_overview.png')
# Park and parking are verified in separate views. Test real VTK pick on a known asset.
idx=next(i for i,(n,v) in enumerate(objects) if n=='Park_Fountain');x,y,z,*_=objects[idx][1];camera((-x+31,y-30,29),(-x,y,1));capture('park_detail.png')
idx=next(i for i,(n,v) in enumerate(objects) if n=='Parked_Bus');x,y,z,*_=objects[idx][1];camera((-x+26,y-21,19),(-x-4,y+3,1));capture('parking_detail.png')
# Render selected bus outline and 3-axis handles using actual transformed bounds; pick by projection.
parts=by_object[idx];bounds=[min(a.GetBounds()[0] for a in parts),max(a.GetBounds()[1] for a in parts),min(a.GetBounds()[2] for a in parts),max(a.GetBounds()[3] for a in parts),min(a.GetBounds()[4] for a in parts),max(a.GetBounds()[5] for a in parts)]
ren.SetWorldPoint(-x,y,bounds[5],1);ren.WorldToDisplay();u,v,_=ren.GetDisplayPoint();picker=vtk.vtkCellPicker();picker.PickFromListOn();[picker.AddPickList(a) for a in parts];assert picker.Pick(u,v,0,ren)==1 and picker.GetActor() is not None,'offscreen pick failed'
o=vtk.vtkOutlineSource();o.SetBounds(bounds);o.Update();a=act(mapper(o.GetOutput()),(1,.85,.15));a.GetProperty().SetLineWidth(3);a.GetProperty().LightingOff();ren.AddActor(a)
p=(-x,y,bounds[5]+.3);length=6.;
for i,color in enumerate([(1,.15,.12),(.12,.9,.2),(.12,.55,1)]):
 q=list(p);q[i]+=(-length if i==0 else length);l=vtk.vtkLineSource();l.SetPoint1(p);l.SetPoint2(q);l.Update();a=act(mapper(l.GetOutput()),color);a.GetProperty().LightingOff();a.GetProperty().SetLineWidth(4);ren.AddActor(a);sp=vtk.vtkSphereSource();sp.SetCenter(q);sp.SetRadius(.48);sp.Update();a=act(mapper(sp.GetOutput()),color);a.GetProperty().LightingOff();ren.AddActor(a)
capture('gizmo_geometry_preview.png')
# Independent NPC geometry validation.
for name in ['NPC_Sedan','NPC_Van']:
 b=read(assets/(name+'_body.vtp')).GetBounds();c=read(assets/(name+'_cabin.vtp')).GetBounds();assert abs((b[1]-b[0])-4.2)<1e-5;assert c[5]>b[5];print(name,'body/cabin bounds',b,c)
print('VTK',vtk.vtkVersion.GetVTKVersion(),'; city objects',len(objects),'; manifest asset types',len(lib)-1,'; cell picker PASS')
