"""Original geometry for equal-footprint sedan/van NPCs. Front -X, Z up."""
from pathlib import Path
import vtk
root=Path(__file__).resolve().parents[1]/'assets/city'
def mesh(name,sections):
 pts=vtk.vtkPoints(); polys=vtk.vtkCellArray()
 for x,halfwidth,bottom,top in sections:
  for y,z in [(-halfwidth,bottom),(halfwidth,bottom),(halfwidth,top),(-halfwidth,top)]:pts.InsertNextPoint(x,y,z)
 def face(ids):
  polys.InsertNextCell(len(ids))
  for i in ids:polys.InsertCellPoint(i)
 face([3,2,1,0]);n=len(sections)
 for i in range(n-1):
  for j in range(4):face([i*4+j,(i+1)*4+j,(i+1)*4+(j+1)%4,i*4+(j+1)%4])
 face([(n-1)*4+i for i in range(4)])
 p=vtk.vtkPolyData();p.SetPoints(pts);p.SetPolys(polys);tri=vtk.vtkTriangleFilter();tri.SetInputData(p);norm=vtk.vtkPolyDataNormals();norm.SetInputConnection(tri.GetOutputPort());norm.ConsistencyOn();norm.AutoOrientNormalsOn();norm.SplittingOn();norm.Update();w=vtk.vtkXMLPolyDataWriter();w.SetFileName(str(root/(name+'.vtp')));w.SetInputConnection(norm.GetOutputPort());assert w.Write()
mesh('NPC_Sedan_body',[(-2.1,.72,.35,.70),(-1.7,.87,.25,.83),(.9,.89,.25,.88),(1.85,.84,.30,.82),(2.1,.72,.38,.68)])
mesh('NPC_Sedan_cabin',[(-1.0,.77,.80,.83),(-.42,.69,.80,1.38),(.58,.69,.82,1.38),(1.25,.77,.83,.87)])
mesh('NPC_Van_body',[(-2.1,.74,.34,.87),(-1.85,.89,.25,1.12),(1.8,.89,.25,1.13),(2.1,.79,.34,1.03)])
mesh('NPC_Van_cabin',[(-1.72,.81,1.02,1.13),(-1.05,.79,1.05,1.85),(1.87,.80,1.05,1.85),(2.03,.75,1.05,1.68)])
