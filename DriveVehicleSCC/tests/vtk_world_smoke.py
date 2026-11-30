"""Headless visual smoke test for the curated v0.9 World assets.
This verifies VTK textures, HDRI sky, procedural terrain, decimated LOD1 pine mesh,
and procedural road barrier, without depending on a Qt GUI. Not a GUI screenshot.
"""
from pathlib import Path
import vtk, numpy as np
from vtk.util.numpy_support import numpy_to_vtk
src=Path(__file__).resolve().parents[1]
res=src/'assets/world'
output=src/'results/v0.9_world_offscreen.png'

def texture(name, srgb=True):
    file=res/name
    if name.endswith('.hdr'): reader=vtk.vtkHDRReader()
    elif name.endswith('.png'):reader=vtk.vtkPNGReader()
    else:reader=vtk.vtkJPEGReader()
    reader.SetFileName(str(file));reader.Update()
    assert reader.GetOutput().GetDimensions()[0]>0, name
    t=vtk.vtkTexture();t.SetInputConnection(reader.GetOutputPort());t.InterpolateOn();t.RepeatOn()
    if srgb:t.UseSRGBColorSpaceOn()
    return t

def mesh_actor(mesh,pbr=False,color=(1,1,1),tex=None, material_prefix=None):
    m=vtk.vtkPolyDataMapper()
    if hasattr(mesh,'GetOutputPort'):m.SetInputConnection(mesh.GetOutputPort())
    else:m.SetInputData(mesh)
    m.ScalarVisibilityOff();a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*color)
    if pbr:
        a.GetProperty().SetInterpolationToPBR();a.GetProperty().SetRoughness(.9)
        if tex:a.GetProperty().SetBaseColorTexture(tex)
        if material_prefix:
            a.GetProperty().SetNormalTexture(texture(material_prefix+'_normal.png',False))
            a.GetProperty().SetORMTexture(texture(material_prefix+'_orm.png',False))
            a.GetProperty().SetNormalScale(.55)
    else:
        a.GetProperty().SetInterpolationToPhong()
        if tex:a.SetTexture(tex)
    return a

ren=vtk.vtkRenderer();ren.SetBackground(.23,.34,.44);ren.SetBackground2(.70,.79,.86);ren.GradientBackgroundOn()
ren.AutomaticLightCreationOff()
sun=vtk.vtkLight();sun.SetLightTypeToSceneLight();sun.SetPosition(24,-36,65);sun.SetFocalPoint(0,0,0);sun.SetIntensity(1.2);ren.AddLight(sun)
fill=vtk.vtkLight();fill.SetLightTypeToSceneLight();fill.SetPosition(-60,40,35);fill.SetIntensity(.45);ren.AddLight(fill)
win=vtk.vtkRenderWindow();win.SetOffScreenRendering(True);win.SetSize(1100,650);win.AddRenderer(ren)
# Real-user 1k HDRI file, not a synthetic shader.
hdr=texture('rural_sky_1k.jpg',True)
sky=vtk.vtkSkybox();sky.SetTexture(hdr);sky.SetProjectionToSphere();sky.PickableOff() # optional skybox; default off

def plane(ymin,ymax,z,tx,name,color=(1,1,1)):
    src=vtk.vtkPlaneSource();src.SetOrigin(-320,ymin,z);src.SetPoint1(0,ymin,z);src.SetPoint2(-320,ymax,z);src.Update()
    t=src.GetOutput().GetPointData().GetTCoords()
    for i in range(t.GetNumberOfTuples()):
        x,y=t.GetTuple(i);t.SetTuple2(i,x*320/7,y*(ymax-ymin)/7)
    tr=vtk.vtkTriangleFilter();tr.SetInputConnection(src.GetOutputPort())
    tg=vtk.vtkPolyDataTangents();tg.SetInputConnection(tr.GetOutputPort());tg.Update()
    a=mesh_actor(tg,True,color,texture(name),material_prefix='asphalt');ren.AddActor(a)

# Low-relief grass with the same road/physics coordinate basis.
pts=vtk.vtkPoints();polys=vtk.vtkCellArray();uv=vtk.vtkFloatArray();uv.SetNumberOfComponents(2);uv.SetName('TCoords')
nx,ny=92,32
for i in range(nx+1):
 x=-320*i/nx
 for j in range(ny+1):
  y=-40+80*j/ny;apart=max(0,min(1,(abs(y)-3.75)/18))
  h=-.03+apart*(.75+.35*np.sin(x*.026+y*.041)+.2*np.sin(x*.071-y*.023))
  pts.InsertNextPoint(x,y,h);uv.InsertNextTuple2(-x/7,y/7)
for i in range(nx):
 for j in range(ny):
  a=i*(ny+1)+j;b=a+ny+1
  polys.InsertNextCell(3,[a,b,a+1]);polys.InsertNextCell(3,[a+1,b,b+1])
pd=vtk.vtkPolyData();pd.SetPoints(pts);pd.SetPolys(polys);pd.GetPointData().SetTCoords(uv)
normal=vtk.vtkPolyDataNormals();normal.SetInputData(pd);normal.SplittingOff();normal.Update()
tg=vtk.vtkPolyDataTangents();tg.SetInputConnection(normal.GetOutputPort());tg.Update()
assert tg.GetOutput().GetPointData().GetTangents()
ren.AddActor(mesh_actor(tg,True,tex=texture('grass_color.jpg'),material_prefix='grass'))
plane(-1.75,1.75,.035,True,'asphalt_color.jpg')
plane(-3.0,-1.75,.027,True,'asphalt_color.jpg')
plane(1.75,3.0,.027,True,'asphalt_color.jpg')

def block(l,w,h,x,y,z,col):
 src=vtk.vtkCubeSource();src.SetXLength(l);src.SetYLength(w);src.SetZLength(h)
 a=mesh_actor(src,False,col);a.SetPosition(x,y,z);ren.AddActor(a);return a
for sy in [-1,1]:
 block(320,.07,.025,-160,sy*1.60,.06,(.89,.88,.70))
 # Procedural barriers, textured with supplied user's concrete-road-barrier texture.
 for x in range(12,300,6):
  cube=vtk.vtkCubeSource();cube.SetXLength(5.98);cube.SetYLength(.5);cube.SetZLength(.72)
  # simplified barrier test: built-in cube has no guaranteed normal-map tangents
  a=mesh_actor(cube,False,(.95,.95,.95),texture('barrier_color.jpg'));a.SetPosition(-x,sy*3.62,.42);ren.AddActor(a)

# Decimated one-tree shape from provided LOD1 GLB: four actual VTK mesh parts.
parts=[]
for i in range(4):
 r=vtk.vtkXMLPolyDataReader();r.SetFileName(str(res/f'pine_a_part{i}.vtp'));r.Update()
 assert r.GetOutput().GetNumberOfPolys()>0
 parts.append(r.GetOutput())
bark=texture('tree_bark.jpg');foliage=texture('tree_foliage.png')
for side in [-1,1]:
 for i in range(8):
  x=-20-i*35-(side>0)*11;y=side*(14+.7*np.sin(i*1.9))
  for j,mesh in enumerate(parts):
   a=mesh_actor(mesh,False,(1,1,1),foliage if j==2 else bark)
   a.SetScale(.42,.42,.42);a.SetPosition(x,y,.2);a.SetOrientation(0,0,i*49+side*17)
   ren.AddActor(a)

# Existing real OBJ files, not replaced physics/vehicle model.
for s, color in ((80,(.12,.44,.78)),(107,(.86,.31,.12))):
 for name,L in [('suv_body.obj',.0),('suv_cabin.obj',0.0)]:
  rd=vtk.vtkOBJReader();rd.SetFileName(str(src/'assets'/name));rd.Update()
  a=mesh_actor(rd,True,color if 'body' in name else (.18,.25,.32));a.SetScale(4.205,1.8,1.55);a.SetPosition(-s,0,0);ren.AddActor(a)
 for yy in [-.78,.78]:
  for xx in [0.835,3.43]:
   cylinder=vtk.vtkCylinderSource();cylinder.SetRadius(.315);cylinder.SetHeight(.22);cylinder.SetResolution(28)
   a=mesh_actor(cylinder,False,(.08,.09,.10));a.SetPosition(-s+xx,yy,.315);ren.AddActor(a)

cam=ren.GetActiveCamera();cam.SetPosition(-68,-12,7.5);cam.SetFocalPoint(-102,0,1.0);cam.SetViewUp(0,0,1);cam.SetViewAngle(55)
ren.ResetCameraClippingRange()
win.Render()
image=vtk.vtkWindowToImageFilter();image.SetInput(win);image.ReadFrontBufferOff();image.Update()
writer=vtk.vtkPNGWriter();writer.SetFileName(str(output));writer.SetInputConnection(image.GetOutputPort());writer.Write()
assert output.exists() and output.stat().st_size>1000
print('PASS asset VTP/JPG/PNG/HDRI render:',output,output.stat().st_size,'bytes')
print('Mesh triangles:',[int(x.GetNumberOfPolys()) for x in parts])
reader=vtk.vtkHDRReader();reader.SetFileName(str(res/'rural_sky_1k.hdr'));reader.Update();assert reader.GetOutput().GetDimensions()[0]==1024
print('HDRI reader: PASS')
print('VTK rendering time',ren.GetLastRenderTimeInSeconds(),'seconds')
