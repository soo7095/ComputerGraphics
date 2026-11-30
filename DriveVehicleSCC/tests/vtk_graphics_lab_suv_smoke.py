"""Headless VTK screenshot: actual bundled SUV OBJ, surface vs wireframe. No Qt GUI.
Usage: python tests/vtk_graphics_lab_suv_smoke.py results/v0.8_suv_comparison.png
"""
import sys
from pathlib import Path
import vtk
root=Path(__file__).resolve().parents[1]
win=vtk.vtkEGLRenderWindow() if hasattr(vtk,'vtkEGLRenderWindow') else vtk.vtkRenderWindow()
win.SetOffScreenRendering(1);win.SetSize(1200,620)

def mesh(name,color):
    reader=vtk.vtkOBJReader();reader.SetFileName(str(root/'assets'/name));reader.Update()
    assert reader.GetOutput().GetNumberOfPolys()>0
    transform=vtk.vtkTransform();transform.Scale(4.205,1.8,1.55)
    filt=vtk.vtkTransformFilter();filt.SetInputConnection(reader.GetOutputPort());filt.SetTransform(transform)
    normals=vtk.vtkPolyDataNormals();normals.SetInputConnection(filt.GetOutputPort());normals.ConsistencyOn();normals.AutoOrientNormalsOn();normals.SplittingOff()
    m=vtk.vtkPolyDataMapper();m.SetInputConnection(normals.GetOutputPort())
    a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*color);return a

def shape(src,color,xyz):
    m=vtk.vtkPolyDataMapper();m.SetInputConnection(src.GetOutputPort());a=vtk.vtkActor();a.SetMapper(m)
    a.GetProperty().SetColor(*color);a.SetPosition(*xyz);return a

for n in range(2):
    ren=vtk.vtkRenderer();ren.SetViewport(n*.5,0,(n+1)*.5,1)
    ren.GradientBackgroundOn();ren.SetBackground(.11,.16,.23);ren.SetBackground2(.31,.42,.55)
    ren.AutomaticLightCreationOff()
    for pos,power in [((9,-9,12),1.25),((-7,6,5),.35)]:
        light=vtk.vtkLight();light.SetPosition(*pos);light.SetFocalPoint(2,0,.7);light.SetIntensity(power);ren.AddLight(light)
    parts=[mesh('suv_body.obj',(.18,.42,.74)),mesh('suv_cabin.obj',(.17,.25,.34))]
    top=vtk.vtkCubeSource();top.SetXLength(1.1);top.SetYLength(1.32);top.SetZLength(.028)
    parts.append(shape(top,(.18,.42,.74),(2.52,0,1.49)))
    for i in range(4):
        front=i<2;x=.835 if front else 3.435;y=(1 if i%2==0 else -1)*.787
        cyl=vtk.vtkCylinderSource();cyl.SetRadius(.326);cyl.SetHeight(.205);cyl.SetResolution(40)
        parts.append(shape(cyl,(.10,.12,.15),(x,y,.326)))
        rim=vtk.vtkCylinderSource();rim.SetRadius(.225);rim.SetHeight(.025);rim.SetResolution(40)
        parts.append(shape(rim,(.7,.73,.78),(x,y+(.115 if y>0 else -.115),.326)))
    for p in parts:
        if n==1:
            p.GetProperty().SetRepresentationToWireframe();p.GetProperty().SetColor(.73,.89,1)
            p.GetProperty().SetLineWidth(1.1)
        else:
            p.GetProperty().SetInterpolationToPhong();p.GetProperty().SetSpecular(.4);p.GetProperty().SetSpecularPower(35)
        ren.AddActor(p)
    ground=vtk.vtkPlaneSource();ground.SetOrigin(-.5,-3,0);ground.SetPoint1(5.4,-3,0);ground.SetPoint2(-.5,3,0)
    ren.AddActor(shape(ground,(.34,.38,.42),(0,0,0)))
    camera=ren.GetActiveCamera();camera.SetFocalPoint(2.08,0,.7);camera.SetPosition(7.4,-8.2,4.3)
    camera.SetViewUp(0,0,1);camera.SetViewAngle(42);camera.SetClippingRange(.05,80)
    win.AddRenderer(ren)
win.Render()
filter=vtk.vtkWindowToImageFilter();filter.SetInput(win);filter.ReadFrontBufferOff();filter.Update()
if len(sys.argv)>1:
    w=vtk.vtkPNGWriter();w.SetFileName(sys.argv[1]);w.SetInputConnection(filter.GetOutputPort());w.Write()
    assert Path(sys.argv[1]).stat().st_size>10000
print('Graphics Lab SUV OBJ A/B surface vs wireframe PASS (VTK '+vtk.vtkVersion.GetVTKVersion()+')')
win.Finalize()
