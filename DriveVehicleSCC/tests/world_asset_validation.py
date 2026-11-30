"""Validate distributable VTK v0.9 world assets, data counts, material channels, preset."""
from pathlib import Path
import json
import vtk
from PIL import Image
p=Path(__file__).resolve().parents[1]
a=p/'assets/world'
cfg=json.loads((p/'config/Highway_Day.sccworld').read_text())
assert cfg['format']=='scc.world.v1'
for name in ['asphalt','grass','barrier']:
 for suf in ['color.jpg','normal.png','orm.png']:
  path=a/f'{name}_{suf}'
  with Image.open(path) as im:
   assert im.size==(1024,1024),(path,im.size)
 if name=='asphalt':
  with Image.open(a/f'{name}_orm.png') as im:
   print(name,'ORM example RGB=',im.getpixel((500,500)))
r=vtk.vtkHDRReader();r.SetFileName(str(a/'rural_sky_1k.hdr'));r.Update()
assert r.GetOutput().GetDimensions()==(1024,512,1)
num=0
for i in range(4):
 path=a/f'pine_a_part{i}.vtp'
 r=vtk.vtkXMLPolyDataReader();r.SetFileName(str(path));r.Update();pd=r.GetOutput()
 assert pd.GetPointData().GetTCoords() is not None
 num+=pd.GetNumberOfPolys()
assert num==81272,num
print('WORLD ASSETS VALID: 3 PBR materials, 1 HDRI, pine VTP UV meshes,',num,'triangles')
