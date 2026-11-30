#!/usr/bin/env python3
"""Python VTK offscreen validation of the actual v0.13 VTP library and core-generated city.
This is NOT the Qt6 C++ GUI. Usage from project root: python tests/city_asset_smoke.py.
"""
from pathlib import Path
import csv, math, collections, sys
import vtk
ROOT=Path(__file__).resolve().parents[1]; ASSETS=ROOT/'assets/city'; RES=ROOT/'results/v0.13-dev2.2'; OLD=False; SAME=False; DATA=ROOT/'results/v0.13-dev2.1'; PREFIX='filmic' if '--filmic' in sys.argv else 'high' if '--shadow' in sys.argv else 'balanced'
lib=collections.defaultdict(list); batches={}; textures={}; part_count=0
materials={}
for line in (ASSETS/'materials.txt').read_text().splitlines():
    if line.startswith('#'):continue
    mesh,normal,orm,metal,rough=line.split();materials[mesh]=(normal,orm,float(metal),float(rough))
DEFAULT=('-', '-', 0., .82)
def texture(tex,srgb):
    if tex=='-':return None
    key=(tex,srgb)
    if key not in textures:
        assert (ASSETS/tex).is_file(),tex
        im=vtk.vtkPNGReader() if tex.endswith('.png') else vtk.vtkJPEGReader();im.SetFileName(str(ASSETS/tex));im.Update();assert max(im.GetOutput().GetDimensions())<=2048;t=vtk.vtkTexture();t.SetInputConnection(im.GetOutputPort());t.InterpolateOn();t.RepeatOn();t.MipmapOn();t.SetUseSRGBColorSpace(srgb);textures[key]=t
    return textures[key]
for line in (ASSETS/'manifest.txt').read_text().splitlines():
    if line.startswith('#'):continue
    name,mesh,tex,*rgb=line.split();reader=vtk.vtkXMLPolyDataReader();reader.SetFileName(str(ASSETS/mesh));reader.Update();pd=reader.GetOutput();assert pd.GetNumberOfCells()>0 and pd.GetPointData().GetNormals() and pd.GetPointData().GetTCoords()
    mat=materials.get(mesh,DEFAULT);texture(tex,True);texture(mat[0],False);texture(mat[1],False);lib[name].append((pd,tex,tuple(map(float,rgb)),mat));part_count+=1
assert len(lib)>=15 and part_count>=61
ren=vtk.vtkRenderer();ren.SetBackground(.18,.28,.40);ren.SetBackground2(.63,.78,.91);ren.GradientBackgroundOn();ren.AutomaticLightCreationOff()
for pos,color,intensity in ([((28,-28,55),(1,.96,.88),.95),((-20,35,20),(.78,.88,1),.35)] if OLD else [((28.284,-28.284,40),(1,.97,.91),1.45)]):
    light=vtk.vtkLight();light.SetLightTypeToSceneLight();light.SetPosition(*pos);light.SetFocalPoint(0,0,0);light.SetColor(*color);light.SetIntensity(intensity);ren.AddLight(light)
def cube(x,y,z):
    s=vtk.vtkCubeSource();s.SetXLength(x);s.SetYLength(y);s.SetZLength(z);s.Update();return s.GetOutput()
def sphere(r):
    s=vtk.vtkSphereSource();s.SetRadius(r);s.SetThetaResolution(12);s.SetPhiResolution(10);s.Update();return s.GetOutput()
def cyl(r,h):
    s=vtk.vtkCylinderSource();s.SetRadius(r);s.SetHeight(h);s.SetResolution(10);s.Update();t=vtk.vtkTransform();t.RotateX(90);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(s.GetOutput());f.SetTransform(t);f.Update();return f.GetOutput()
def batch(pd,tex,c,x,y,z,yaw=0,sx=1,sy=1,sz=1,mat=DEFAULT):
    t=vtk.vtkTransform();t.Translate(-x,y,z);t.RotateZ(-yaw);t.Scale(sx,sy,sz);f=vtk.vtkTransformPolyDataFilter();f.SetInputData(pd);f.SetTransform(t);f.Update();key=(tex,c,mat)
    if key not in batches:batches[key]=vtk.vtkAppendPolyData()
    batches[key].AddInputData(f.GetOutput())
def box(x,y,z,lx,ly,lz,c):batch(cube(lx,ly,lz),'-',c,x,y,z)
asphalt=(.21,.23,.25);grass=(.25,.37,.22);white=(.94,.94,.89);yellow=(.95,.75,.14);metal=(.22,.25,.27)
lines=(DATA/'mixed_district.scccity' if OLD or SAME else DATA/'default_city.scccity').read_text().splitlines();assert lines[0] in ('SCC_CITY 1','SCC_CITY 2');n,speed,count=lines[1].split();start=2
if lines[0]=='SCC_CITY 2':
    x0,x1,x2,y0,y2=map(float,lines[2].split());xs=(x0,x1,x2);ys=(y0,1.75,y2);start=3
else:xs=(60,150,240);ys=(-68.25,1.75,71.75)
assert int(count)==len(lines)-start
def surface(x,y,z,lx,ly,name):
    p=vtk.vtkPlaneSource();p.SetOrigin(-lx/2,-ly/2,0);p.SetPoint1(lx/2,-ly/2,0);p.SetPoint2(-lx/2,ly/2,0);p.Update();pd=p.GetOutput();uv=pd.GetPointData().GetTCoords()
    for i in range(uv.GetNumberOfTuples()):
        a,b=uv.GetTuple2(i);uv.SetTuple2(i,a*lx/3,b*ly/3)
    uv.Modified();prefix='../world/'+name;batch(pd,prefix+'_color.jpg',(1,1,1),x,y,z,mat=(prefix+'_normal.png',prefix+'_orm.png',0.,1.))
surface(150,2,-.04,330,270,'grass')
if not OLD and not SAME:
    surface(150,2,-.09,1000,1000,'grass')
    for i in range(15):
        for j in range(13):
            x=-130+i*40;y=-238+j*40
            if (-65<x<365 and -175<y<175) or (i*11+j*7)%5==0:continue
            x+=(i*13+j*7)%9-4;y+=(i*5+j*11)%9-4;h=12+(i*17+j*13)%39;c=(.42+i%3*.025,.49+j%3*.025,.55+(i+j)%3*.025)
            box(x,y,h*.5,17+i%4*3,16+j%4*3,h,c)
            if (i+j)%3==0:box(x,y,h+1.2,9,9,2.4,c)
for cy in ys:
    surface(150,cy,0,300,7,"asphalt")
    for x in range(4,297,8):
        if all(abs(x-j)>=9 for j in xs):
            box(x,cy,.012,4,.12,.018,yellow)
            for side in (-1,1):box(x,cy+side*3.30,.012,8,.085,.012,white)
    for cx in xs:
        for side in (-1,1):
            box(cx+side*6.5,cy+side*1.75,.02,.16,3.3,.015,white)
            for k in range(6):box(cx+side*4.8,cy-2.9+k*1.15,.019,.9,.55,.012,white)
for cx in xs:
    for lo,hi in [(-120,ys[0]-3.5),(ys[0]+3.5,ys[1]-3.5),(ys[1]+3.5,ys[2]-3.5),(ys[2]+3.5,125)]:surface(cx,(lo+hi)/2,0,7,hi-lo,"asphalt")
    for y in range(-116,122,8):
        if all(abs(y-j)>=9 for j in ys):
            box(cx,y,.012,.12,4,.018,yellow)
            for side in (-1,1):box(cx+side*3.30,y,.012,.085,8,.012,white)
    for cy in ys:
        for side in (-1,1):
            box(cx-side*1.75,cy+side*6.5,.02,3.3,.16,.015,white)
            for k in range(6):box(cx-2.9+k*1.15,cy+side*4.8,.019,.55,.9,.012,white)
for line in lines[start:]:
    name,*vals=line.split();x,y,z,yaw,sx,sy,sz=map(float,vals)
    def put(pd,c,offset,ax=1,ay=1,az=1):batch(pd,'-',c,x,y,z+offset*sz,yaw,sx*ax,sy*ay,sz*az)
    if name=='Tree':
        for pd,tex,c,mat in lib['TreeMesh']:batch(pd,tex,c,x,y,z,yaw,sx,sy,sz,mat)
    elif name=='Lamp':put(cyl(.095,5),metal,2.5);put(cube(.65,.3,.2),(.92,.9,.73),5)
    elif name=='Plaza':
        if OLD or SAME:put(cube(2,2,.1),(.47,.46,.43),0)
        else:
            p=vtk.vtkPlaneSource();p.SetOrigin(-sx,-sy,0);p.SetPoint1(sx,-sy,0);p.SetPoint2(-sx,sy,0);p.Update();uv=p.GetOutput().GetPointData().GetTCoords();
            for i in range(uv.GetNumberOfTuples()):
                u,v=uv.GetTuple2(i);uv.SetTuple2(i,u*2*sx/3,v*2*sy/3)
            uv.Modified();batch(p.GetOutput(),'T_Concrete_BaseColor.jpg',(.92,.92,.90),x,y,z+.05*sz,yaw,1,1,1,('-', '-', 0., .95))
    elif name=='Bench':put(cube(1.65,.46,.13),(.49,.28,.13),.48);put(cube(.12,.35,.4),metal,.2)
    else:
        for pd,tex,c,mat in lib[name]:batch(pd,tex,c,x,y,z,yaw,sx,sy,sz,mat)
for j,cy in enumerate(ys):
    for i,cx in enumerate(xs):
        phase=(4*i+2*j)%44
        for h in (0,1):
            x=cx+(5 if h else -5);y=cy+(-5 if h else 5);batch(cyl(.095,5),'-',metal,x,y,2.5);box(x,y,4.55,.42,.42,1.25,metal);g=(phase<18 if h else 22<=phase<40);yellowphase=(18<=phase<21 if h else 40<=phase<43);active=2 if g else 1 if yellowphase else 0
            for k,c in enumerate(((1,.045,.025),(1,.68,.03),(.05,1,.08))):batch(sphere(.17),'-',tuple(v*(1 if k==active else .09) for v in c),x-(.24 if h else 0),y-(0 if h else .24),4.94-.39*k)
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
with (DATA/'mixed_district_traffic.csv' if OLD or SAME else DATA/'default_city_traffic.csv').open() as f:
    cars=[r for r in csv.DictReader(f) if float(r['t_s'])==0]
assert len(cars)==int(n)
for car in cars:
    theta=float(car['yaw_rad']);x=float(car['front_x_m'])-2.1*math.cos(theta);y=float(car['front_y_m'])-2.1*math.sin(theta);batch(body,'-',colors[int(car['id'])%6],x,y,0,math.degrees(theta));batch(cabin,'-',(.18,.23,.28),x,y,0,math.degrees(theta));batch(wheel,'-',(.075,.08,.09),x,y,0,math.degrees(theta))
# Ego uses initial state from C++ trace (simplified proxy in Python smoke only).
with (DATA/'mixed_district_ego.csv' if OLD or SAME else DATA/'default_city_ego.csv').open() as f:ego=next(csv.DictReader(f));ex=float(ego['ego_front_m'])-2.1025
batch(body,'-',(.1,.38,.7),ex,0,0);batch(cabin,'-',(.18,.23,.28),ex,0,0);batch(wheel,'-',(.075,.08,.09),ex,0,0)
tri=0
for (tex,c,mat),ap in batches.items():
    ap.Update();pd=ap.GetOutput();tri+=pd.GetNumberOfCells();normal,orm,metal,rough=mat
    if normal!='-' and pd.GetPointData().GetNormals() and pd.GetPointData().GetTCoords():
        tf=vtk.vtkTriangleFilter();tf.SetInputData(pd);tang=vtk.vtkPolyDataTangents();tang.SetInputConnection(tf.GetOutputPort());tang.Update();pd=tang.GetOutput();assert pd.GetPointData().GetTangents()
    m=vtk.vtkPolyDataMapper();m.SetInputData(pd);m.ScalarVisibilityOff();a=vtk.vtkActor();a.SetMapper(m);p=a.GetProperty();p.SetColor(*c);p.SetInterpolationToPBR();p.SetMetallic(metal);p.SetRoughness(rough)
    if tex!='-':p.SetBaseColorTexture(texture(tex,True))
    if normal!='-' and pd.GetPointData().GetTangents():p.SetNormalTexture(texture(normal,False));p.SetNormalScale(.55)
    if orm!='-':p.SetORMTexture(texture(orm,False))
    ren.AddActor(a)
# Explicitly reproduce old lighting or new synthetic daylight. No Qt GUI involved.
ren.SetEnvironmentUp(0,0,1);ren.SetEnvironmentRight(1,0,0)
if not OLD:
    hr=vtk.vtkHDRReader();hr.SetFileName(str(ROOT/'assets/world/daylight_synthetic.hdr'));hr.Update()
    from vtk.util.numpy_support import vtk_to_numpy
    a=vtk_to_numpy(hr.GetOutput().GetPointData().GetScalars());a*=.32;hr.GetOutput().GetPointData().GetScalars().Modified()
    env=vtk.vtkTexture();env.SetInputData(hr.GetOutput());env.SetColorModeToDirectScalars();env.MipmapOn();env.InterpolateOn();ren.SetEnvironmentTexture(env,False);ren.UseImageBasedLightingOn()
sky=vtk.vtkSkybox();sky.SetTexture(texture('../world/'+('rural_sky_1k.jpg' if OLD else 'daylight_synthetic.jpg'),OLD));sky.SetProjectionToSphere();sky.SetFloorPlane(0,0,1,0);sky.SetFloorRight(1,0,0);sky.GammaCorrectOff();ren.AddActor(sky)
ren.SetUseFXAA(False)
if '--shadow' in sys.argv:ren.SetUseShadows(True)
if '--filmic' in sys.argv:
    steps=vtk.vtkRenderStepsPass();tone=vtk.vtkToneMappingPass();tone.SetDelegatePass(steps);tone.SetToneMappingType(tone.GenericFilmic);tone.SetExposure(1.0);ren.SetPass(tone)
w=vtk.vtkRenderWindow();w.SetOffScreenRendering(1);w.SetMultiSamples(0);w.SetSize(1200,720);w.AddRenderer(ren)
cam=ren.GetActiveCamera();cam.SetViewUp(0,0,1);cam.SetViewAngle(55)
def capture(name,pos,target):
    cam.SetPosition(*pos);cam.SetFocalPoint(*target);ren.ResetCameraClippingRange();w.Render()
    f=vtk.vtkWindowToImageFilter();f.SetInput(w);f.ReadFrontBufferOff();f.Update();p=vtk.vtkPNGWriter();p.SetFileName(str(RES/(PREFIX+'_'+name+'.png')));p.SetInputConnection(f.GetOutputPort());p.Write()
    from PIL import Image
    import numpy as np
    im=np.array(Image.open(RES/(PREFIX+'_'+name+'.png')).convert('RGB')); assert np.ptp(im)>50; lum=im@np.array([.2126,.7152,.0722]);print(PREFIX,name,'mean display luma',round(lum.mean(),1),'dark fraction (<48)',round((lum<48).mean(),3))
capture('street',(-2,-.2,3.5),(-90,0,4));capture('oblique',(-15,-18,13),(-65,0,2));print('PASS:',len(lib),'asset types',part_count,'mesh parts',tri,'cells');w.Finalize()
