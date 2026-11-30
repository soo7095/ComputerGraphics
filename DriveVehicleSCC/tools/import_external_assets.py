#!/usr/bin/env python3
"""Install user-downloaded CC0 city assets, without changing Test Mode textures.
Requires Pillow; HDR requires Python VTK and NumPy. No network needed.
"""
import argparse, pathlib, shutil, json
from PIL import Image
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--asphalt-diffuse',type=pathlib.Path);p.add_argument('--asphalt-normal',type=pathlib.Path);p.add_argument('--asphalt-arm',type=pathlib.Path);p.add_argument('--sky-hdr',type=pathlib.Path);p.add_argument('--source',required=True,help='Original asset page and license')
a=p.parse_args();root=pathlib.Path(__file__).resolve().parents[1];out=root/'assets/city/external';out.mkdir(parents=True,exist_ok=True)
if any([a.asphalt_diffuse,a.asphalt_normal,a.asphalt_arm]) and not all([a.asphalt_diffuse,a.asphalt_normal,a.asphalt_arm]):p.error('Supply all three asphalt maps together (OpenGL normal, ARM: AO/roughness/metal).')
if not (a.asphalt_diffuse or a.sky_hdr):p.error('Provide at least one asset.')
written=[]
if a.asphalt_diffuse:
    for src,name in [(a.asphalt_diffuse,'asphalt_color.jpg'),(a.asphalt_normal,'asphalt_normal.png'),(a.asphalt_arm,'asphalt_orm.png')]:
        im=Image.open(src).convert('RGB');im.thumbnail((2048,2048),Image.Resampling.LANCZOS);im.save(out/name);written.append(name)
if a.sky_hdr:
    import vtk,numpy as np
    from vtk.util.numpy_support import vtk_to_numpy
    r=vtk.vtkHDRReader();r.SetFileName(str(a.sky_hdr));r.Update();pd=r.GetOutput();w,h,_=pd.GetDimensions();assert 0<w<=4096 and 0<h<=2048,'Use 1K or 2K Radiance .hdr (not EXR)';s=pd.GetPointData().GetScalars();assert s and s.GetNumberOfComponents()==3
    rgb=vtk_to_numpy(s).reshape(h,w,3);assert np.isfinite(rgb).all() and rgb.max()>0
    # Display preview; separate from linear IBL. Clip extreme solar highlights.
    rgb=rgb/max(float(np.percentile(rgb,90)),.001)*.8;rgb=rgb/(1+rgb);rgb=np.where(rgb<=.0031308,rgb*12.92,1.055*np.maximum(rgb,0)**(1/2.4)-.055)
    Image.fromarray(np.uint8(np.clip(rgb[::-1],0,1)*255)).save(out/'sky.jpg',quality=93);shutil.copyfile(a.sky_hdr,out/'sky.hdr');written+=['sky.jpg','sky.hdr']
manifest=out/'sources.json';records=json.loads(manifest.read_text()) if manifest.exists() else [];records.append({'source':a.source,'files':written});manifest.write_text(json.dumps(records,ensure_ascii=False,indent=2));print('Installed:',written,'Rebuild/copy assets and restart application.')
