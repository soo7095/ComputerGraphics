"""VTK-only rendering smoke test for Graphics Lab v0.8. No Qt GUI is exercised.
Usage: python tests/vtk_graphics_lab_smoke.py [output.png]
"""
from pathlib import Path
import sys
import vtk
root = Path(__file__).resolve().parents[1]

def actor(source, rgb):
    m=vtk.vtkPolyDataMapper();m.SetInputConnection(source.GetOutputPort());m.ScalarVisibilityOff()
    a=vtk.vtkActor();a.SetMapper(m);a.GetProperty().SetColor(*rgb);return a

def checker():
    image=vtk.vtkImageData();image.SetDimensions(128,128,1);image.AllocateScalars(vtk.VTK_UNSIGNED_CHAR,3)
    for y in range(128):
        for x in range(128):
            v=(30,109,167) if ((x//16+y//16)%2==0) else (224,232,238)
            for c in range(3):image.SetScalarComponentFromDouble(x,y,0,c,v[c])
    t=vtk.vtkTexture();t.SetInputData(image);t.InterpolateOn();t.RepeatOn();t.UseSRGBColorSpaceOn();return t

for file in ['suv_body.obj','suv_cabin.obj']:
    r=vtk.vtkOBJReader();r.SetFileName(str(root/'assets'/file));r.Update();p=r.GetOutput()
    assert p.GetNumberOfPoints()>0 and p.GetNumberOfPolys()>0, file
    assert p.GetPointData().GetTCoords() is None, 'Built-in OBJ UV assumptions changed'

sphere=vtk.vtkTexturedSphereSource();sphere.SetRadius(1.25);sphere.SetThetaResolution(64);sphere.SetPhiResolution(48)
sphere.Update();assert sphere.GetOutput().GetPointData().GetTCoords() is not None
texture=checker()
window=vtk.vtkEGLRenderWindow() if hasattr(vtk,'vtkEGLRenderWindow') else vtk.vtkRenderWindow()
window.SetOffScreenRendering(1);window.SetSize(1200,600)
styles=[{'wire':True,'pbr':False,'texture':False,'flat':True,'projection':False},
        {'wire':False,'pbr':True,'texture':True,'flat':False,'projection':False}]
for i,s in enumerate(styles):
    ren=vtk.vtkRenderer();ren.SetViewport(i*.5,0,(i+1)*.5,1)
    ren.SetBackground(.11,.16,.23);ren.SetBackground2(.31,.42,.55);ren.GradientBackgroundOn()
    ren.AutomaticLightCreationOff()
    for pos,color,power in [((10,-8,12),(1,.96,.9),1.3),((-6,7,6),(.7,.83,1),.28)]:
        l=vtk.vtkLight();l.SetLightTypeToSceneLight();l.SetPosition(*pos);l.SetFocalPoint(2.08,0,.75)
        l.SetColor(*color);l.SetIntensity(power);ren.AddLight(l)
    a=actor(sphere,(.86,.9,.94));a.SetPosition(2.08,0,1.45)
    if s['wire']:a.GetProperty().SetRepresentationToWireframe()
    if s['flat']:a.GetProperty().SetInterpolationToFlat()
    elif s['pbr']:
        a.GetProperty().SetInterpolationToPBR();a.GetProperty().SetMetallic(.5);a.GetProperty().SetRoughness(.25)
    else:a.GetProperty().SetInterpolationToPhong()
    if s['texture']:
        if s['pbr']:a.GetProperty().SetBaseColorTexture(texture)
        else:a.SetTexture(texture)
    ren.AddActor(a)
    ground=vtk.vtkPlaneSource();ground.SetOrigin(-.5,-3,0);ground.SetPoint1(5.4,-3,0);ground.SetPoint2(-.5,3,0)
    ground.Update()
    uv=ground.GetOutput().GetPointData().GetTCoords()
    for j in range(uv.GetNumberOfTuples()):
        x,y=uv.GetTuple(j);uv.SetTuple2(j,x*2.5,y*2.5)
    uv.Modified()
    floor=actor(ground,(.34,.38,.42));
    if s['texture']:floor.SetTexture(texture);floor.GetProperty().SetColor(1,1,1)
    ren.AddActor(floor)
    cam=ren.GetActiveCamera();cam.SetFocalPoint(2.08,0,.75);cam.SetPosition(7.4,-8.2,4.3)
    cam.SetViewUp(0,0,1);cam.SetViewAngle(42);cam.SetClippingRange(.05,80)
    window.AddRenderer(ren)
window.Render()
filter=vtk.vtkWindowToImageFilter();filter.SetInput(window);filter.ReadFrontBufferOff();filter.Update()
image=filter.GetOutput();sc=image.GetPointData().GetScalars()
assert all(sc.GetRange(c)[1]-sc.GetRange(c)[0]>20 for c in range(3)), 'Image is missing contrast'
assert image.GetDimensions()[0]==1200
if len(sys.argv)>1:
    w=vtk.vtkPNGWriter();w.SetFileName(sys.argv[1]);w.SetInputConnection(filter.GetOutputPort());w.Write()
    assert Path(sys.argv[1]).stat().st_size>12000
print('Graphics Lab VTK smoke PASS: OBJ, UV sphere, checker image, two viewports, wireframe, flat, PBR, texture and capture; VTK',vtk.vtkVersion.GetVTKVersion())
window.Finalize()
