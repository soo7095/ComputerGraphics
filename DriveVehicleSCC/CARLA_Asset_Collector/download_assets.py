"""Selective CARLA USD collector; no simulator installation required."""
import argparse
import fnmatch
import hashlib
import json
import posixpath
import re
import sys
import zipfile
from collections import defaultdict
from pathlib import Path, PurePosixPath

REPO = 'jerry73204/carla-0.9.16-isaac-usd'
MIB = 1024**2
USD = {'.usd', '.usda', '.usdc', '.usdz'}
VEHICLES = ['vehicle.tesla.model3', 'vehicle.audi.etron', 'vehicle.toyota.prius',
            'vehicle.nissan.patrol_2021', 'vehicle.mitsubishi.fusorosa',
            'vehicle.carlamotors.european_hgv']
META = ['NOTICE.md', 'README.md', 'MANIFEST.sha256', 'vehicles/vehicles.json',
        'vehicles/vehicles.md', 'vehicles/physics.json', 'vehicles/ue_meta.json',
        'vehicles/props/props.json']
CATEGORIES = {
    'building': (r'building|facade|apartment|office|house|shop|store|hotel|skyscraper|residen|commercial|bldg', 3),
    'tree': (r'tree|foliage|vegetation|oak|maple|palm|shrub|bush', 2),
    'street': (r'traffic.?light|street.?light|lamp|sign|bollard|bench|hydrant|guardrail|manhole|barrier', 3),
    'road': (r'asphalt|sidewalk|pavement|curb|kerb|crosswalk|road|concrete', 2),
}

def suffix(s): return PurePosixPath(s).suffix.lower()
def safe(s):
    p = PurePosixPath(s)
    return bool(s) and not p.is_absolute() and '..' not in p.parts and ':' not in s and '\\' not in s

def size_label(n): return f'{n/MIB:.1f} MiB'

def group_paths(files, prefix):
    groups = defaultdict(list)
    for f in sorted(files):
        if not f.startswith(prefix): continue
        rest = f[len(prefix):]
        if '/' in rest:
            key = prefix + rest.split('/')[0] + '/'
        else:
            # A flat layout: only use the layer itself as a seed, then resolve its dependencies.
            if suffix(f) not in USD and suffix(f) != '.mdl': continue
            key = f
        groups[key].append(f)
    return groups

def plan(files, group_cap):
    candidates=[]; omitted=[]
    for v in VEHICLES:
        prefix='vehicles/'+v+'/'
        paths=sorted(f for f in files if f.startswith(prefix))
        if not paths or not any(suffix(f) in USD for f in paths):
            omitted.append({'group':prefix,'reason':'no USD layer found'}); continue
        candidates.append(('vehicle',prefix,paths))
    for cat,(pattern,limit) in CATEGORIES.items():
        matches=[]
        roots=['Town10HD/Props/','vehicles/props/']
        if cat=='road': roots+=['Town10HD/Materials/']
        for prefix in roots:
            for key, paths in group_paths(files,prefix).items():
                # Match names rather than texture paths where possible.
                names=key[len(prefix):]+' '+ ' '.join(PurePosixPath(p).stem for p in paths if suffix(p) in USD)
                if cat == 'tree' and re.search(r'street.?light|traffic.?light|tree.?pot', names, re.I):
                    continue
                if not re.search(pattern,names,re.I): continue
                if not any(suffix(p) in USD or (cat=='road' and suffix(p)=='.mdl') for p in paths): continue
                n=sum(files[p] for p in paths)
                if n>group_cap or (key.endswith('/') and sum(suffix(p) in USD for p in paths)>12):
                    omitted.append({'group':key,'reason':'broad group; use individual layer candidates','bytes':n})
                    for f in paths:
                        if (suffix(f) in USD or (cat=='road' and suffix(f)=='.mdl')) and re.search(pattern,PurePosixPath(f).stem,re.I) and files[f]<=group_cap:
                            matches.append((files[f],f,[f]))
                    continue
                matches.append((n,key,paths))
        # Prefer distinct named groups and smaller complete assets. Candidates beyond limit are fallback choices.
        for _,key,paths in sorted(matches)[:limit*3]: candidates.append((cat,key,paths))
    # Interleave categories so vehicles do not consume the entire budget first.
    bycat=defaultdict(list)
    for c in candidates: bycat[c[0]].append(c)
    ordered=[]
    while any(bycat.values()):
        for cat in ['vehicle',*CATEGORIES]:
            if bycat[cat]: ordered.append(bycat[cat].pop(0))
    return ordered,omitted

def resolve_ref(owner, ref, files):
    ref=ref.strip().replace('\\','/')
    if not ref: return []
    # USD package references: outer package is the downloadable file.
    ref=ref.split('[',1)[0]
    if ':' in ref or ref.startswith('/'): return []
    rel=posixpath.normpath(posixpath.join(posixpath.dirname(owner),ref))
    if safe(rel) and rel in files: return [rel]
    if safe(rel) and ('<UDIM>' in rel or '<UVTILE>' in rel):
        glob=rel.replace('<UDIM>','[0-9][0-9][0-9][0-9]').replace('<UVTILE>','u*_v*')
        return sorted(f for f in files if fnmatch.fnmatchcase(f,glob))
    return []

def refs_for(path):
    ext=suffix(str(path))
    if ext in USD:
        from pxr import Sdf
        layer=Sdf.Layer.FindOrOpen(str(path))
        if layer is None: raise RuntimeError('USD layer could not be opened')
        refs=set(layer.GetCompositionAssetDependencies() if hasattr(layer,'GetCompositionAssetDependencies') else layer.GetExternalReferences())
        # ASCII serialization also exposes shader asset attributes (e.g. textures).
        refs.update(re.findall(r'(?<!@)@([^@\r\n]+)@(?!@)',layer.ExportToString()))
        return sorted(refs)
    if ext=='.mdl':
        text=path.read_text(encoding='utf-8',errors='replace')
        refs=set(re.findall(r'"([^"\r\n]+\.(?:png|jpe?g|tga|dds|exr|hdr|bmp|tiff?|mdl))"',text,re.I))
        refs.update(name+'.mdl' for name in re.findall(r'\busing\s+\.::([A-Za-z_]\w*)\s+import\b',text))
        return sorted(refs)
    return []

class Collector:
    def __init__(self, files, budget, cache, fetch, inspect=refs_for):
        self.files=files; self.budget=budget; self.cache=Path(cache); self.fetch=fetch; self.inspect=inspect
        self.attempted=set(); self.available=set(); self.bytes=0
    def obtain(self,f):
        if f in self.available: return
        if not safe(f) or f not in self.files: raise RuntimeError('invalid repo path: '+f)
        if f not in self.attempted:
            n=self.files[f]
            if self.bytes+n>self.budget: raise RuntimeError('total download budget reached')
            self.attempted.add(f); self.bytes+=n
        path=Path(self.fetch(f))
        expected=self.cache.joinpath(*PurePosixPath(f).parts)
        if path.resolve()!=expected.resolve() or not expected.is_file(): raise RuntimeError('unexpected download path: '+f)
        if expected.stat().st_size!=self.files[f]: raise RuntimeError('size mismatch: '+f)
        self.available.add(f)
    def collect(self, paths, group_cap):
        seen=set(); pending=list(paths); unresolved=[]; errors=[]; total=0
        while pending:
            f=pending.pop(0)
            if f in seen: continue
            n=self.files[f]
            if total+n>group_cap:
                errors.append('dependency/group budget exceeded: '+f); break
            try:
                self.obtain(f)
            except Exception as e:
                errors.append(f'{f}: {e}'); break
            seen.add(f); total+=n
            if suffix(f) not in USD and suffix(f)!='.mdl': continue
            try: refs=self.inspect(self.cache.joinpath(*PurePosixPath(f).parts))
            except Exception as e:
                errors.append(f'{f}: reference inspection failed: {e}'); continue
            for ref in refs:
                targets=resolve_ref(f,ref,self.files)
                if not targets:
                    unresolved.append({'layer':f,'reference':ref})
                else: pending.extend(t for t in targets if t not in seen)
        return seen,unresolved,errors

def verify_usd(cache, selected):
    from pxr import Sdf, UsdUtils
    results=[]
    for f in sorted(selected):
        if suffix(f) not in USD: continue
        try:
            layers,assets,unresolved=UsdUtils.ComputeAllDependencies(Sdf.AssetPath(str(cache/f)))
            # Check that dependencies resolved by USD are actually in the package, not merely in cache.
            outside=[]
            for path in [l.realPath for l in layers]+list(assets):
                if not path: continue
                outer=str(path).split('[',1)[0]
                try: rel=Path(outer).resolve().relative_to(cache.resolve()).as_posix()
                except ValueError: outside.append(str(path)); continue
                if rel not in selected: outside.append(rel)
            results.append({'layer':f,'unresolved':[str(x) for x in unresolved], 'outside_package':outside})
        except Exception as e: results.append({'layer':f,'error':str(e)})
    return results

def check_manifest(cache, selected):
    if 'MANIFEST.sha256' not in selected: return {'checked':0,'mismatches':[]}
    checked=0; mismatches=[]
    for line in (cache/'MANIFEST.sha256').read_text(encoding='utf-8',errors='replace').splitlines():
        m=re.match(r'^([a-fA-F0-9]{64})\s+\*?(.+)$',line)
        if not m: continue
        f=m.group(2).removeprefix('./')
        if f not in selected: continue
        with (cache/f).open('rb') as stream: digest=hashlib.file_digest(stream,'sha256').hexdigest()
        checked+=1
        if digest.lower()!=m.group(1).lower(): mismatches.append(f)
    return {'checked':checked,'mismatches':mismatches}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output',default=r'D:\CARLA_Assets')
    p.add_argument('--budget-mib',type=int,default=500)
    p.add_argument('--group-mib',type=int,default=100)
    p.add_argument('--plan',action='store_true',help='metadata only, no asset download')
    p.add_argument('--yes',action='store_true',help='skip confirmation')
    p.add_argument('--vehicles-only',action='store_true')
    p.add_argument('--include',action='append',default=[],metavar='REPO_PATH',
                   help='collect only these explicit USD or MDL seed files and their dependencies')
    args=p.parse_args()
    if min(args.budget_mib,args.group_mib)<=0: p.error('limits must be positive')
    from huggingface_hub import HfApi, hf_hub_download
    api=HfApi(); print('Reading repository metadata...',flush=True)
    revision=api.repo_info(REPO,repo_type='dataset',timeout=60).sha
    if not revision: raise RuntimeError('could not pin repository revision')
    entries=api.list_repo_tree(REPO,repo_type='dataset',revision=revision,recursive=True)
    files={e.path:int(e.size) for e in entries if getattr(e,'size',None) is not None and safe(e.path)}
    if not files: raise RuntimeError('empty file index')
    root=Path(args.output).resolve(); root.mkdir(parents=True,exist_ok=True)
    cap=args.group_mib*MIB
    candidates,omitted=plan(files,cap)
    if args.include:
        if args.vehicles_only: p.error('--include and --vehicles-only are mutually exclusive')
        for path in args.include:
            if path not in files or suffix(path) not in USD | {'.mdl'}:
                p.error(f'unknown or unsupported seed: {path}')
        candidates=[('explicit',path,[path]) for path in dict.fromkeys(args.include)]
        omitted=[]
    elif args.vehicles_only: candidates=[c for c in candidates if c[0]=='vehicle']
    metadata=[f for f in META if f in files]
    if 'NOTICE.md' not in metadata: raise RuntimeError('NOTICE.md missing; refusing to package assets without attribution')
    report={'repo':REPO,'revision':revision,'budget_mib':args.budget_mib,'group_mib':args.group_mib,
            'candidates':[{'category':c,'group':k,'files':len(fs),'bytes':sum(files[f] for f in fs)} for c,k,fs in candidates],
            'omitted':omitted,'metadata':metadata}
    (root/'asset_plan.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    for c in report['candidates']: print(f"{c['category']:10} {size_label(c['bytes']):>12}  {c['group']}")
    print(f'Budget: {args.budget_mib} MiB; per group: {args.group_mib} MiB. Dependencies can increase sizes.')
    print('Plan saved:',root/'asset_plan.json')
    if args.plan: return 0
    if not args.yes and input('Download selected candidates within budget? [y/N] ').strip().lower()!='y': return 0
    from pxr import Sdf, UsdUtils  # ensure dependency checker is installed before downloads
    cache=root/'cache'/revision; cache.mkdir(parents=True,exist_ok=True)
    def fetch(f): return hf_hub_download(REPO,f,repo_type='dataset',revision=revision,local_dir=cache)
    collector=Collector(files,args.budget_mib*MIB,cache,fetch)
    selected=set(); groups=[]; counts=defaultdict(int); used_groups=set()
    for f in metadata:
        collector.obtain(f); selected.add(f)
    for category,key,paths in candidates:
        limit=len(args.include) if category=='explicit' else len(VEHICLES) if category=='vehicle' else CATEGORIES[category][1]
        if counts[category]>=limit or key in used_groups: continue
        if sum(files[f] for f in paths)>cap:
            groups.append({'group':key,'category':category,'status':'skipped: group size limit'}); continue
        if collector.bytes+sum(files[f] for f in paths if f not in collector.attempted)>collector.budget:
            groups.append({'group':key,'category':category,'status':'skipped: total size limit'}); continue
        print('Collecting',key,flush=True)
        got,unresolved,errors=collector.collect(paths,cap)
        status='incomplete' if errors or unresolved else 'collected'
        groups.append({'group':key,'category':category,'status':status,'files':sorted(got),'unresolved':unresolved,'errors':errors})
        # Preserve incomplete groups for diagnosis only if all seed files were obtained; never silently call them complete.
        if set(paths)<=got:
            selected.update(got); counts[category]+=1; used_groups.add(key)
        else: print('  Excluded partial group:',key)
    report['groups']=groups; report['selected_counts']=dict(counts)
    report['budget_accounted_bytes']=collector.bytes
    report['package_payload_bytes']=sum(files[f] for f in selected)
    report['usd_dependency_check']=verify_usd(cache,selected)
    report['manifest_check']=check_manifest(cache,selected)
    report['files']=[{'path':f,'bytes':files[f]} for f in sorted(selected)]
    expected_categories=['explicit'] if args.include else ['vehicle'] if args.vehicles_only else ['vehicle',*CATEGORIES]
    report['missing_categories']=[c for c in expected_categories if not counts[c]]
    outreport=root/'collection_report.json'
    outreport.write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf-8')
    if report['manifest_check']['mismatches']:
        raise RuntimeError('source manifest mismatch; see collection_report.json; ZIP not created')
    if not any(suffix(f) in USD for f in selected):
        raise RuntimeError('No USD models selected. Send asset_plan.json and collection_report.json for review.')
    out=root/'CARLA_Selected_Assets.zip'; tmp=root/'CARLA_Selected_Assets.zip.tmp'
    with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED,compresslevel=3) as z:
        for f in sorted(selected): z.write(cache/f,f)
        z.write(outreport,'collection_report.json'); z.write(root/'asset_plan.json','asset_plan.json')
    with zipfile.ZipFile(tmp) as z:
        bad=z.testzip()
        if bad: raise RuntimeError('ZIP CRC failure: '+bad)
    tmp.replace(out)
    warnings=any(g['status']=='incomplete' for g in groups) or any(x.get('unresolved') or x.get('outside_package') or x.get('error') for x in report['usd_dependency_check'])
    print('ZIP:',out,'size:',size_label(out.stat().st_size))
    print('Selected counts:',dict(counts),'Missing categories:',report['missing_categories'])
    print('Dependency warnings:',bool(warnings),'-- see collection_report.json')
    return 0

if __name__=='__main__':
    try: sys.exit(main())
    except Exception as e:
        print('ERROR:',e,file=sys.stderr); sys.exit(1)
