"""Standalone Python VTK pipeline test; does not execute the Qt/C++ application.
Usage: python tests/vtk_review_smoke.py run1.csv run2.csv output.png
"""
import csv, math, sys
from pathlib import Path
import vtk

def read(path):
    with open(path, newline='') as f:
        return [{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]

def actor(source, color):
    mapper=vtk.vtkPolyDataMapper();mapper.SetInputConnection(source.GetOutputPort())
    a=vtk.vtkActor();a.SetMapper(mapper);a.GetProperty().SetColor(*color);return a

def box(x,y,z,center,c,op=1):
    src=vtk.vtkCubeSource();src.SetXLength(x);src.SetYLength(y);src.SetZLength(z);src.SetCenter(*center)
    a=actor(src,c);a.GetProperty().SetOpacity(op);return a

def trail(rows, y, lut):
    pts=vtk.vtkPoints();cells=vtk.vtkCellArray();values=vtk.vtkDoubleArray(); values.SetName('value')
    last=None
    for row in rows[::3]+[rows[-1]]:
        x=-row['ego_front_m'];i=pts.InsertNextPoint(x,y,.12);values.InsertNextValue(row['ego_v_mps']*3.6)
        if last and abs(x-last[1])>1e-8:
            cells.InsertNextCell(2);cells.InsertCellPoint(last[0]);cells.InsertCellPoint(i)
        last=(i,x)
    p=vtk.vtkPolyData();p.SetPoints(pts);p.SetLines(cells);p.GetPointData().SetScalars(values)
    tube=vtk.vtkTubeFilter();tube.SetInputData(p);tube.SetRadius(.085);tube.SetNumberOfSides(8);tube.Update();assert tube.GetOutput().GetNumberOfPoints()>0
    a=actor(tube,(1,1,1));a.GetMapper().SetLookupTable(lut);a.GetMapper().UseLookupTableScalarRangeOn();a.GetProperty().LightingOff();return a

def car(row,y,col,opacity=1):
    x=-row['ego_front_m'];L=4.205;W=1.8;H=1.55;r=.326
    a=[]
    for fn,c in [("suv_body.obj",col),("suv_cabin.obj",(.22,.35,.48))]:
        reader=vtk.vtkOBJReader();reader.SetFileName(str(Path(__file__).resolve().parents[1]/"assets"/fn));reader.Update();assert reader.GetOutput().GetNumberOfPolys()>0
        normals=vtk.vtkPolyDataNormals();normals.SetInputConnection(reader.GetOutputPort());normals.ConsistencyOn();normals.SplittingOn();normals.SetFeatureAngle(45)
        mesh=actor(normals,c);mesh.SetScale(L,W,H);mesh.SetPosition(x,y,0);mesh.GetProperty().SetOpacity(opacity);a.append(mesh)
    for xx in [.9,3.5]:
        for yy in [-.79,.79]:
            source=vtk.vtkCylinderSource();source.SetRadius(r);source.SetHeight(.205);source.SetResolution(32);source.SetCenter(x+xx,y+yy,r)
            wh=actor(source,(.09,.1,.12));wh.GetProperty().SetOpacity(opacity);a.append(wh)
    return a

def text(t):
    a=vtk.vtkTextActor();a.SetInput(t);a.SetPosition(18,18);a.GetTextProperty().SetFontSize(17);return a

r1,r2=map(read,sys.argv[1:3]);lut=vtk.vtkLookupTable();lut.SetTableRange(0,120);lut.SetHueRange(.66,0);lut.SetNanColor(.55,.55,.55,1);lut.Build()
ren=vtk.vtkRenderer();ren.SetBackground(.12,.17,.23); win=vtk.vtkRenderWindow();win.SetOffScreenRendering(1);win.SetSize(1200,700);win.AddRenderer(ren)
road=box(300,3.6,.04,(-150,0,-.025),(.28,.30,.33));ren.AddActor(road)
for y in [-1.7,1.7]:ren.AddActor(box(300,.09,.02,(-150,y,.015),(.9,.9,.9)))
for rows,y,c,name in [(r1,0,(.25,.7,1),'Kp 5.3'),(r2,2.8,(1,.65,.22),'Kp 3.5')]:
    ren.AddActor(trail(rows,y-.18,lut));
    now=min(rows,key=lambda r:abs(r['t_s']-8.0));
    for a in car(now,y,c):ren.AddActor(a)
    for dt in [1,2,3]:
        old=min(rows,key=lambda r:abs(r['t_s']-(8-dt)))
        for a in car(old,y,c,.20):ren.AddActor(a)
    label=vtk.vtkBillboardTextActor3D();label.SetInput(name);label.SetPosition(-now['ego_front_m']+2,y,2);label.GetTextProperty().SetColor(*c);label.GetTextProperty().SetFontSize(17);ren.AddViewProp(label)
    for before,after in zip(rows,rows[1:]):
        if before['mode']!=after['mode'] or before['ego_ax_mps2']>-2>=after['ego_ax_mps2']:
            sp=vtk.vtkSphereSource();sp.SetRadius(.18);sp.SetCenter(-after['ego_front_m'],y,.27);ren.AddActor(actor(sp,(1,.4,.18)))
bar=vtk.vtkScalarBarActor();bar.SetLookupTable(lut);bar.SetTitle('Speed [km/h]');bar.SetNumberOfLabels(5);bar.SetPosition(.02,.1);bar.SetWidth(.09);bar.SetHeight(.4);ren.AddViewProp(bar)
ren.AddViewProp(text('VTK pipeline smoke test | actual C++ run data | t = 8 s\nLateral separation is visual only; ghost positions: t-1, t-2, t-3 s'))
camera=ren.GetActiveCamera();x=-r1[min(range(len(r1)),key=lambda i:abs(r1[i]['t_s']-8))]['ego_front_m'];camera.SetPosition(x+14,-24,23);camera.SetFocalPoint(x+3,1,0);camera.SetViewUp(0,0,1);ren.ResetCameraClippingRange();win.Render()
f=vtk.vtkWindowToImageFilter();f.SetInput(win);f.SetInputBufferTypeToRGB();f.ReadFrontBufferOff();f.Update();assert f.GetOutput().GetDimensions()[:2]==(1200,700)
writer=vtk.vtkPNGWriter();writer.SetFileName(sys.argv[3]);writer.SetInputConnection(f.GetOutputPort());writer.Write();win.Finalize();print('VTK',vtk.vtkVersion.GetVTKVersion(),'tube/LUT/ghost/event actors + RGB capture passed')
