#!/usr/bin/env python3
"""Build opaque, low-poly leafy canopy replacement for the decimated pine foliage.
Keep the existing trunk. This is a procedural model, not a downloaded tree.
"""
from pathlib import Path
import vtk, random, math
root=Path(__file__).resolve().parents[1]/'assets/city'; rng=random.Random(220)
manifest=root/'manifest.txt'; mats=root/'materials.txt'; lines=[x for x in manifest.read_text().splitlines() if not x.startswith('TreeMesh TreeDense_') and not x.startswith('TreeMesh TreeMesh_2.vtp')]; ml=[x for x in mats.read_text().splitlines() if not x.startswith('TreeDense_')]
for k,col in enumerate([(0.19,.34,.075),(.25,.43,.095),(.30,.48,.13)]):
 ap=vtk.vtkAppendPolyData()
 for i in range(19):
  a=rng.uniform(0,math.tau);z=rng.uniform(2.25,4.85);rad=(1-((z-3.5)/1.65)**2)**.5*rng.uniform(.15,.92); x=rad*math.cos(a); y=rad*math.sin(a)
  sp=vtk.vtkSphereSource();sp.SetThetaResolution(9);sp.SetPhiResolution(7);sp.SetRadius(1);sp.Update();pd=sp.GetOutput(); pts=pd.GetPoints()
  for j in range(pts.GetNumberOfPoints()):
   q=pts.GetPoint(j);f=1+rng.uniform(-.15,.15);pts.SetPoint(j,x+q[0]*f*rng.uniform(.34,.48),y+q[1]*f*rng.uniform(.34,.48),z+q[2]*f*rng.uniform(.42,.56))
  pts.Modified();no=vtk.vtkPolyDataNormals();no.SetInputData(pd);no.SplittingOff();no.ConsistencyOn();no.AutoOrientNormalsOn();no.Update();ap.AddInputData(no.GetOutput())
 ap.Update();pd=ap.GetOutput();# retain texture coordinates for shared editor asset loader
 if not pd.GetPointData().GetTCoords():
  uv=vtk.vtkFloatArray();uv.SetNumberOfComponents(2);uv.SetNumberOfTuples(pd.GetNumberOfPoints());uv.FillComponent(0,0);uv.FillComponent(1,0);pd.GetPointData().SetTCoords(uv)
 fn=f'TreeDense_{k}.vtp';w=vtk.vtkXMLPolyDataWriter();w.SetFileName(str(root/fn));w.SetInputData(pd);assert w.Write()==1
 lines.append(f'TreeMesh {fn} - {col[0]} {col[1]} {col[2]}');ml.append(f'{fn} - - 0 .94');print(fn,pd.GetNumberOfCells())
manifest.write_text('\n'.join(lines)+'\n');mats.write_text('\n'.join(ml)+'\n')
