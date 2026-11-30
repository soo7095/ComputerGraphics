#!/usr/bin/env python3
"""Python VTK offscreen validation of the actual v0.12 VTP library and core-generated city.
This is NOT the Qt6 C++ GUI. Usage from project root: python tests/city_asset_smoke.py.
"""
from pathlib import Path
import csv, math, collections, sys
import vtk
ROOT=Path(__file__).resolve().parents[1]; ASSETS=ROOT/'assets/city'; RES=ROOT/'results/v0.12'
lib=collections.defaultdict(list); batches={}; textures={}; part_count=0
for line in (ASSETS/'manifest.txt').read_text().splitlines():
    if line.startswith('#'):continue
    name,mesh,tex,*rgb=line.split();reader=vtk.vtkXMLPolyDataReader();reader.SetFileName(str(ASSETS/mesh));reader.Update();pd=reader.GetOutput();assert pd.GetNumberOfCells()>0 and pd.GetPointData().GetNormals() and pd.GetPointData().GetTCoords()
    if tex!='-':
        assert (ASSETS/tex).is_file()
        if tex not in textures:
            im=vtk.vtkJPEGReader();im.SetFileName(str(ASSETS/tex));im.Update();assert max(im.GetOutput().GetDimensions())<=1024;t=vtk.vtkTexture();t.SetInputConnection(im.GetOutputPort());t.InterpolateOn();t.RepeatOn();t.MipmapOn();textures[tex]=t
    lib[name].append((pd,tex,tuple(map(float,rgb))));part_count+=1
assert len(lib)==10 and part_count==45
ren=vtk.vtkRenderer();ren.SetBackground(.18,.28,.40);ren.SetBackground2(.63,.78,.91);ren.GradientBackgroundOn();ren.AutomaticLightCreationOff()
for pos,color,intensity in [((28,-28,55),(1,.96,.88),.95),((-20,35,20),(.78,.88,1),.35)]:
    light=vtk.vtkLight();light.SetLightTypeToSceneLight();light.SetPosition(*pos);light.SetFocalPoint(0,0,0);light.SetColor(*color);light.SetIntensity(intensity);ren.AddLight(light)
def cube(x,y,z):
    s=vtk.vtkCubeSource();s.SetXLength(x);s.SetYLength(y);s.SetZLength(z);s.Update();return s.GetOutput()
def sphere(r):
    s=vtk.vtkSphereSource();s.SetRadius(r);s.SetThetaResolution(12);s.SetPhiResolution(10);s.Update();return s.GetOutput()
def cyl(r,h):
    s=vtk.vtkCylinderSource();s.SetRadius(r);s.SetHeight(h);s.SetResolution(10);s.Update();t=vtk.vtkTransform();t.RotateX(90);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(s.GetOutput());f.SetTransform(t);f.Update();return f.GetOutput()
def batch(pd,tex,c,x,y,z,yaw=0,sx=1,sy=1,sz=1):
    t=vtk.vtkTransform();t.Translate(-x,y,z);t.RotateZ(-yaw);t.Scale(sx,sy,sz);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(pd);f.SetTransform(t);f.Update();key=(tex,c)
    if key not in batches:batches[key]=vtk.vtkAppendPolyData()
    batches[key].AddInputData(f.GetOutput())
def box(x,y,z,lx,ly,lz,c):batch(cube(lx,ly,lz),'-',c,x,y,z)
asphalt=(.21,.23,.25);grass=(.25,.37,.22);white=(.94,.94,.89);yellow=(.95,.75,.14);metal=(.22,.25,.27)
xs=(60,150,240);ys=(-68.25,1.75,71.75)
box(150,2,-.14,330,270,.2,grass)
for cy in ys:
    box(150,cy,-.035,300,7,.07,asphalt)
    for x in range(2,300,8):
        if all(abs(x-j)>=9 for j in xs):box(x,cy,.012,4,.12,.018,yellow)
    for cx in xs:
        for side in (-1,1):
            box(cx+side*6.5,cy+side*1.75,.02,.16,3.3,.015,white)
            for k in range(6):box(cx+side*4.8,cy-2.9+k*1.15,.019,.9,.55,.012,white)
for cx in xs:
    box(cx,2.5,-.034,7,245,.068,asphalt)
    for y in range(-118,125,8):
        if all(abs(y-j)>=9 for j in ys):box(cx,y,.012,.12,4,.018,yellow)
    for cy in ys:
        for side in (-1,1):
            box(cx-side*1.75,cy+side*6.5,.02,3.3,.16,.015,white)
            for k in range(6):box(cx-2.9+k*1.15,cy+side*4.8,.019,.55,.9,.012,white)
lines=(RES/'default_city.scccity').read_text().splitlines();assert lines[0]=='SCC_CITY 1';n,speed,count=lines[1].split();assert int(count)==len(lines)-2
for line in lines[2:]:
    name,*vals=line.split();x,y,z,yaw,sx,sy,sz=map(float,vals)
    def put(pd,c,offset,ax=1,ay=1,az=1):batch(pd,'-',c,x,y,z+offset*sz,yaw,sx*ax,sy*ay,sz*az)
    if name=='Tree':put(cyl(.22,2.4),(.38,.23,.13),1.2);put(sphere(1),(.17,.37,.16),3.4,1.6,1.6,2)
    elif name=='Lamp':put(cyl(.095,5),metal,2.5);put(cube(.65,.3,.2),(.92,.9,.73),5)
    elif name=='Plaza':put(cube(2,2,.1),(.47,.46,.43),0)
    elif name=='Bench':put(cube(1.65,.46,.13),(.49,.28,.13),.48);put(cube(.12,.35,.4),metal,.2)
    else:
        for pd,tex,c in lib[name]:batch(pd,tex,c,x,y,z,yaw,sx,sy,sz)
for j,cy in enumerate(ys):
    for i,cx in enumerate(xs):
        phase=(4*i+2*j)%44
        for h in (0,1):
            x=cx+(5 if h else -5);y=cy+(-5 if h else 5);batch(cyl(.095,5),'-',metal,x,y,2.5);box(x,y,4.5,.35,.35,1.05,metal);g=(phase<18 if h else 22<=phase<40);batch(sphere(.26),'-',(.08,1,.03) if g else (1,.03,.03),x,y,4.5)
# NPC pose is from the real C++ headless run, not a hand-placed illustrative scene.
def suv(name):
    r=vtk.vtkOBJReader();r.SetFileName(str(ROOT/'assets'/name));r.Update();t=vtk.vtkTransform();t.Translate(-2.1,0,0);t.Scale(4.2,1.78,1.55);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(r.GetOutput());f.SetTransform(t);n=vtk.vtkPolyDataNormals();n.SetInputConnection(f.GetOutputPort());n.ConsistencyOn();n.AutoOrientNormalsOn();n.Update();return n.GetOutput()
body=suv('suv_body.obj');cabin=suv('suv_cabin.obj')
s=vtk.vtkCylinderSource();s.SetRadius(.31);s.SetHeight(.22);s.SetResolution(12);s.Update();ap=vtk.vtkAppendPolyData()
for x in (-1.3,1.3):
    for y in (-.78,.78):
        t=vtk.vtkTransform();t.Translate(x,y,.31);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(s.GetOutput());f.SetTransform(t);f.Update();ap.AddInputData(f.GetOutput())
ap.Update();wheel=ap.GetOutput()
colors=[(.72,.14,.11),(.12,.26,.69),(.72,.72,.73),(.84,.62,.16),(.18,.52,.38),(.28,.29,.32)]
with (RES/'default_city_traffic.csv').open() as f:
    cars=[r for r in csv.DictReader(f) if float(r['t_s'])==0]
assert len(cars)==int(n)
for car in cars:
    theta=float(car['yaw_rad']);x=float(car['front_x_m'])-2.1*math.cos(theta);y=float(car['front_y_m'])-2.1*math.sin(theta);batch(body,'-',colors[int(car['id'])%6],x,y,0,math.degrees(theta));batch(cabin,'-',(.18,.23,.28),x,y,0,math.degrees(theta));batch(wheel,'-',(.075,.08,.09),x,y,0,math.degrees(theta))
# Ego uses initial state from C++ trace (simplified proxy in Python smoke only).
with (RES/'default_city_ego.csv').open() as f:ego=next(csv.DictReader(f));ex=float(ego['ego_front_m'])-2.1025
batch(body,'-',(.1,.38,.7),ex,0,0);batch(cabin,'-',(.18,.23,.28),ex,0,0);batch(wheel,'-',(.075,.08,.09),ex,0,0)
tri=0
for (tex,c),ap in batches.items():
    ap.Update();pd=ap.GetOutput();tri+=pd.GetNumberOfCells();m=vtk.vtkPolyDataMapper();m.SetInputData(pd);m.ScalarVisibilityOff();a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*c);a.GetProperty().SetInterpolationToPhong();a.GetProperty().SetAmbient(.30);a.GetProperty().SetDiffuse(.70)
    if tex!='-':a.SetTexture(textures[tex])
    ren.AddActor(a)
w=vtk.vtkRenderWindow();w.SetOffScreenRendering(1);w.SetSize(1440,900);w.AddRenderer(ren)
cam=ren.GetActiveCamera();cam.SetPosition(-30,-158,175);cam.SetFocalPoint(-148,5,0);cam.SetViewUp(0,0,1);cam.SetViewAngle(55);ren.ResetCameraClippingRange();w.Render()
def save(name):
    f=vtk.vtkWindowToImageFilter();f.SetInput(w);f.Update();p=vtk.vtkPNGWriter();p.SetFileName(str(RES/name));p.SetInputConnection(f.GetOutputPort());p.Write()
save('city_overview_offscreen.png');cam.SetPosition(-1,-3,7);cam.SetFocalPoint(-61,1.75,3);cam.SetViewUp(0,0,1);cam.SetViewAngle(65);ren.ResetCameraClippingRange();w.Render();save('city_street_offscreen.png')
print(f'PASS: VTK {vtk.vtkVersion.GetVTKVersion()}, {len(lib)} assets, {part_count} VTP parts, {len(textures)} shared textures, {len(batches)} static/proxy batches, {tri} polygons; 2 offscreen previews')
w.Finalize()
