#!/usr/bin/env python3
"""Derive a lower-detail urban tree from the original bundled pine mesh."""
from pathlib import Path
import vtk,json
root=Path(__file__).resolve().parents[1];r=root/'assets/city';w=root/'assets/world';m=r/'manifest.txt';ma=r/'materials.txt';lines=m.read_text().splitlines();mats=ma.read_text().splitlines()
lines=[l for l in lines if not l.startswith('TreeMesh ')];mats=[l for l in mats if not l.startswith('TreeMesh_')]
num=0
for i in range(4):
 rd=vtk.vtkXMLPolyDataReader();rd.SetFileName(str(w/f'pine_a_part{i}.vtp'));rd.Update();pd=rd.GetOutput();tri=vtk.vtkTriangleFilter();tri.SetInputData(pd);dec=vtk.vtkDecimatePro();dec.SetInputConnection(tri.GetOutputPort());dec.SetTargetReduction(.80 if i==2 else .92 if i!=3 else .5);dec.PreserveTopologyOff();dec.SplittingOn();dec.BoundaryVertexDeletionOn();dec.Update();t=vtk.vtkTransform();t.Translate(0,0,.03);t.Scale(.26,.26,.26);tf=vtk.vtkTransformPolyDataFilter();tf.SetInputConnection(dec.GetOutputPort());tf.SetTransform(t);norm=vtk.vtkPolyDataNormals();norm.SetInputConnection(tf.GetOutputPort());norm.ConsistencyOn();norm.SplittingOff();norm.Update();pd=norm.GetOutput();assert pd.GetPointData().GetNormals() and pd.GetPointData().GetTCoords();fn=f'TreeMesh_{i}.vtp';wr=vtk.vtkXMLPolyDataWriter();wr.SetFileName(str(r/fn));wr.SetInputData(pd);assert wr.Write()==1
 n=pd.GetNumberOfPolys();num+=n;print(i,n)
 tex='../world/tree_foliage.png' if i==2 else '../world/tree_bark.jpg';lines.append(f'TreeMesh {fn} {tex} 1 1 1');mats.append(f'{fn} - - 0 .94')
m.write_text('\n'.join(lines)+'\n');ma.write_text('\n'.join(mats)+'\n');print('total',num);stats=json.loads((r/'asset_stats.json').read_text());stats['TreeMesh']={'parts':4,'triangles':num,'source':'bundled pine_a VTP derived from Poly Haven CC0'};(r/'asset_stats.json').write_text(json.dumps(stats,indent=2))
