#!/usr/bin/env python3
"""Convert only selected CC0 MegaKit glTF meshes to textured VTP parts.
Usage: python tools/prepare_city_assets.py MegaKit.zip (requires numpy, Pillow, vtk)
"""
import sys, json, zipfile, pathlib, hashlib
import numpy as np
from PIL import Image
from io import BytesIO
import vtk
from vtk.util.numpy_support import numpy_to_vtk, numpy_to_vtkIdTypeArray

NAMES = ['Building_Large_2','Building_Medium_2_001','Building_Small_1',
         'Sidewalk_Straight_3m','Sidewalk_Corner_Round_3m','Prop_Planter_Single',
         'Prop_Bollard','Prop_ManholeCover','Prop_Drain','Prop_ACUnit']
BASE = 'Exports/glTF (Godot)/'
OUT = pathlib.Path(__file__).resolve().parents[1]/'assets/city'
OUT.mkdir(parents=True,exist_ok=True)

def convert(z):
    rows=[]; materials=[]; stats={}; textures=set()
    for name in NAMES:
        j=json.loads(z.read(BASE+name+'.gltf')); raw=z.read(BASE+j['buffers'][0]['uri'])
        # Selected source assets all contain one identity-transform mesh.
        assert len(j['nodes'])==1 and len(j['meshes'])==1
        assert not any(k in j['nodes'][0] for k in ('matrix','translation','rotation','scale'))
        def accessor(i):
            a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]
            dtype=np.dtype({5126:'<f4',5125:'<u4',5123:'<u2',5121:'u1'}[a['componentType']]); n={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
            return np.ndarray((a['count'],n),dtype=dtype,buffer=raw,offset=v.get('byteOffset',0)+a.get('byteOffset',0),strides=(v.get('byteStride',dtype.itemsize*n),dtype.itemsize)).copy()
        ps=j['meshes'][0]['primitives']; allpos=np.concatenate([accessor(p['attributes']['POSITION']) for p in ps]); lo=allpos.min(0); hi=allpos.max(0)
        center=(lo+hi)/2; center[1]=lo[1]
        triangles=0; points=0
        for k,p in enumerate(ps):
            assert p.get('mode',4)==4
            a=p['attributes']; pos=accessor(a['POSITION'])-center
            # glTF Y-up to VTK Z-up, right handed; normalize ground and XY pivot.
            pos=pos[:,[0,2,1]];pos[:,1]*=-1
            normal=accessor(a['NORMAL'])[:,[0,2,1]];normal[:,1]*=-1
            uv=accessor(a['TEXCOORD_0']);uv[:,1]=1-uv[:,1]
            faces=accessor(p['indices']).astype(np.int64).reshape(-1,3); triangles+=len(faces);points+=len(pos)
            pts=vtk.vtkPoints();pts.SetData(numpy_to_vtk(np.ascontiguousarray(pos),deep=True))
            cells=vtk.vtkCellArray();cells.SetData(numpy_to_vtkIdTypeArray(np.arange(0,3*(len(faces)+1),3,dtype=np.int64),deep=True),numpy_to_vtkIdTypeArray(faces.ravel(),deep=True))
            pd=vtk.vtkPolyData();pd.SetPoints(pts);pd.SetPolys(cells)
            normals=numpy_to_vtk(np.ascontiguousarray(normal),deep=True);normals.SetName('Normals');pd.GetPointData().SetNormals(normals)
            tc=numpy_to_vtk(np.ascontiguousarray(uv),deep=True);tc.SetName('TCoords');pd.GetPointData().SetTCoords(tc)
            source_mat=j['materials'][p['material']]; mat=source_mat.get('pbrMetallicRoughness',{}); color=mat.get('baseColorFactor',[1,1,1,1]); tex='-'
            if 'baseColorTexture' in mat:
                src=j['images'][j['textures'][mat['baseColorTexture']['index']]['source']]['uri'];tex=pathlib.Path(src).stem+'.jpg'
                if tex not in textures:
                    im=Image.open(BytesIO(z.read(BASE+src))).convert('RGB');im.thumbnail((1024,1024));im.save(OUT/tex,quality=88);textures.add(tex)
            fn=f'{name}_{k}.vtp';writer=vtk.vtkXMLPolyDataWriter();writer.SetFileName(str(OUT/fn));writer.SetInputData(pd);writer.SetDataModeToAppended();writer.SetCompressorTypeToZLib();assert writer.Write()==1
            rows.append(f'{name} {fn} {tex} '+ ' '.join(str(c) for c in color[:3]))
            def data_map(info):
                if not info: return '-'
                src=j['images'][j['textures'][info['index']]['source']]['uri']; dest=pathlib.Path(src).stem+'.png'
                if dest not in textures:
                    im=Image.open(BytesIO(z.read(BASE+src))).convert('RGB'); im.thumbnail((512,512)); im.save(OUT/dest,optimize=True); textures.add(dest)
                return dest
            normal=data_map(source_mat.get('normalTexture')); orm=data_map(mat.get('metallicRoughnessTexture'))
            # Godot exports glTF normal maps; preserve the OpenGL convention and linear color.
            materials.append(f'{fn} {normal} {orm} {mat.get("metallicFactor",1 if orm!="-" else 0)} {mat.get("roughnessFactor",1 if orm!="-" else .82)}')
        stats[name]={'parts':len(ps),'triangles':triangles,'points':points,'size_m':(hi-lo)[[0,2,1]].tolist()}
    (OUT/'materials.txt').write_text('# mesh normal ORM metallic roughness\n'+'\n'.join(materials)+'\n')
    (OUT/'manifest.txt').write_text('# asset mesh texture R G B\n'+'\n'.join(rows)+'\n')
    (OUT/'asset_stats.json').write_text(json.dumps(stats,indent=2));(OUT/'LICENSE_MegaKit.txt').write_bytes(z.read('License_Standard.txt'))
    print(json.dumps(stats,indent=2));print('Textures:',len(textures),'parts:',len(rows))
if __name__=='__main__':
    with zipfile.ZipFile(sys.argv[1]) as z: convert(z)
