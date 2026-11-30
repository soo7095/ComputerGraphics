"""Optional Python VTK smoke test; verifies assets / representative VTK rendering, not Qt C++ GUI.
Usage: python tests/vtk_mesh_smoke.py [preview.png]
"""
import math, sys
from pathlib import Path
import vtk
root=Path(__file__).resolve().parents[1]
def mesh(name,L,W,H,color):
    r=vtk.vtkOBJReader();r.SetFileName(str(root/'assets'/name));r.Update();p=r.GetOutput()
    assert p.GetNumberOfPoints()>4 and p.GetNumberOfPolys()>4
    assert all(math.isfinite(b) for b in p.GetBounds())
    tr=vtk.vtkTransform();tr.Scale(L,W,H)
    tf=vtk.vtkTransformPolyDataFilter();tf.SetInputConnection(r.GetOutputPort());tf.SetTransform(tr)
    n=vtk.vtkPolyDataNormals();n.SetInputConnection(tf.GetOutputPort());n.ConsistencyOn();n.AutoOrientNormalsOn();n.SplittingOn();n.SetFeatureAngle(45);n.Update()
    assert n.GetOutput().GetPointData().GetNormals() is not None
    a=actor(n.GetOutputPort(),color);a.GetProperty().SetInterpolationToPBR();a.GetProperty().SetMetallic(.36);a.GetProperty().SetRoughness(.34)
    return a

def actor(port,color):
    m=vtk.vtkPolyDataMapper();m.SetInputConnection(port);a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*color);return a

def cube(l,w,h,color,x,y,z):
    c=vtk.vtkCubeSource();c.SetXLength(l);c.SetYLength(w);c.SetZLength(h);a=actor(c.GetOutputPort(),color);a.SetPosition(x,y,z);return a

def cylinder(r,w,color,x,y,z):
    c=vtk.vtkCylinderSource();c.SetRadius(r);c.SetHeight(w);c.SetResolution(64);a=actor(c.GetOutputPort(),color);a.SetPosition(x,y,z);return a
ren=vtk.vtkRenderer();ren.SetBackground(.18,.28,.4);ren.SetBackground2(.63,.78,.91);ren.GradientBackgroundOn();ren.AutomaticLightCreationOff();ren.SetUseFXAA(False)
for pos,intensity,col in [((35,-35,45),.95,(1,.96,.88)),((-20,35,20),.35,(.78,.88,1))]:
    light=vtk.vtkLight();light.SetLightTypeToSceneLight();light.SetPosition(*pos);light.SetFocalPoint(0,0,0);light.SetColor(*col);light.SetIntensity(intensity);ren.AddLight(light)
L,W,H=4.205,1.8,1.55;r=.326
for s,color in [(14,(.10,.38,.70)),(30,(.83,.31,.06))]:
    a=mesh('suv_body.obj',L,W,H,color);a.SetPosition(-s,0,0);ren.AddActor(a)
    a=mesh('suv_cabin.obj',L,W,H,(.12,.21,.29));a.SetPosition(-s,0,0);ren.AddActor(a)
    ren.AddActor(cube(L*.26,W*.73,.025,color,-s+L*.6,0,H*.965))
    for i in range(4):
        x=-s+L-(3.37 if i<2 else .77);y=(1 if i%2==0 else -1)*(.788 if i<2 else .786);side=1 if i%2==0 else -1;outer=y+side*(.205/2+.006)
        ren.AddActor(cylinder(r,.205,(.075,.08,.09),x,y,r));ren.AddActor(cylinder(r*.68,.024,(.60,.63,.67),x,outer,r));a=cube(r*.13,.032,r*1.23,(.21,.24,.27),x,outer+side*.016,r);a.SetOrientation(0,35,0);ren.AddActor(a);a=cube(r*1.23,.032,r*.13,(.21,.24,.27),x,outer+side*.016,r);a.SetOrientation(0,35,0);ren.AddActor(a)
    for i in [-1,1]:
        ren.AddActor(cube(.055,W*.21,.075,(.96,.95,.79),-s+.025,W*.3*i,H*.43));ren.AddActor(cube(.055,W*.22,.08,(.85,.025,.025),-s+L-.025,W*.3*i,H*.47))
plane=vtk.vtkPlaneSource();plane.SetOrigin(-100,-1.75,0);plane.SetPoint1(0,-1.75,0);plane.SetPoint2(-100,1.75,0);plane.Update();uv=plane.GetOutput().GetPointData().GetTCoords()
for i in range(uv.GetNumberOfTuples()):
    u,v=uv.GetTuple(i);uv.SetTuple2(i,u*50,v*1.75)
uv.Modified();image=vtk.vtkImageData();image.SetDimensions(128,128,1);image.AllocateScalars(vtk.VTK_UNSIGNED_CHAR,3);seed=18071
for y in range(128):
    for x in range(128):
        seed=(1664525*seed+1013904223)&0xffffffff;b=64+((seed>>24)%28)
        for c in range(3):image.SetScalarComponentFromDouble(x,y,0,c,b+c)
t=vtk.vtkTexture();t.SetInputData(image);t.RepeatOn();t.InterpolateOn();a=actor(plane.GetOutputPort(),(1,1,1));a.SetTexture(t);ren.AddActor(a)
ren.AddActor(cube(112,27.5,.08,(.20,.34,.19),-50,0,-.055))
for y in [-1.61,1.61]:ren.AddActor(cube(100,.10,.012,(.93,.93,.87),-50,y,.009))
for y in [-2.75,2.75]:
    ren.AddActor(cube(100,.09,.17,(.62,.66,.70),-50,y,.65))
    for s in range(0,101,10):ren.AddActor(cube(.11,.11,.68,(.56,.58,.60),-s,y,.34))
cam=ren.GetActiveCamera();cam.SetPosition(-14+12,-10,6.5);cam.SetFocalPoint(-14-8,0,.55);cam.SetViewUp(0,0,1);cam.SetViewAngle(60);cam.SetClippingRange(.05,250)
if len(sys.argv)>1:
    win=(vtk.vtkEGLRenderWindow() if hasattr(vtk,"vtkEGLRenderWindow") else vtk.vtkRenderWindow());win.SetOffScreenRendering(1);win.SetSize(1200,600);win.AddRenderer(ren);win.Render();w=vtk.vtkWindowToImageFilter();w.SetInput(win);w.Update();writer=vtk.vtkPNGWriter();writer.SetFileName(sys.argv[1]);writer.SetInputConnection(w.GetOutputPort());writer.Write();assert Path(sys.argv[1]).stat().st_size>1000;sc=w.GetOutput().GetPointData().GetScalars();assert any(sc.GetRange(c)[1]>sc.GetRange(c)[0] for c in range(3)), "Black / uniform frame";win.Finalize()
print('VTK',vtk.vtkVersion.GetVTKVersion(),': OBJ, mesh scaling, normals, PBR, texture pipeline and scene construction PASS'+('; offscreen preview written' if len(sys.argv)>1 else ''))
