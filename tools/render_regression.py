#!/usr/bin/env python3
"""Render representative artwork, compare with v3, and preview original references.
The v3 snapshot is a change detector, NOT a golden fidelity oracle. Original
exports remain preview-only until matched regions and fonts are available.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from compare_render import compare

ROOT=Path(__file__).resolve().parents[1]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cli',type=Path,default=ROOT/'build/debug/avryj-printshop-cli')
    parser.add_argument('--out',type=Path,default=ROOT/'build/visual-regression')
    parser.add_argument('--baseline-as-candidate',action='store_true',help='Test comparison tooling without native Qt')
    args=parser.parse_args(); out=args.out.resolve(); out.mkdir(parents=True,exist_ok=True)
    cli=args.cli.resolve()
    manifest=json.loads((ROOT/'tests/reference/manifest.json').read_text())
    reports=[]
    for entry in manifest['cases']:
        case=out/entry['id']; case.mkdir(exist_ok=True)
        baseline=ROOT/entry['baseline']; source=ROOT/entry['sig']
        if args.baseline_as_candidate:
            candidate=baseline
        else:
            candidate=case/'current.png'
            candidate.unlink(missing_ok=True)
            env=dict(os.environ,QT_QPA_PLATFORM='offscreen')
            for mode in ('scene','warnings','export'):
                cmd=[str(cli),str(source),'--'+mode]
                if mode=='export': cmd += [str(candidate),'--canvas','--dpi',str(entry['baseline_dpi']),'--allow-approximate']
                result=subprocess.run(cmd,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace')
                (case/(mode+'.txt')).write_text(result.stdout,encoding='utf-8')
                (case/(mode+'.stderr.txt')).write_text(result.stderr,encoding='utf-8')
                if result.returncode:
                    raise RuntimeError(f'{entry["id"]} {mode} failed: {result.stderr}')
        change=compare(baseline,candidate,case/'vs-v3',regions=entry.get('regions'),
                       reason='Same canvas and nominal DPI; compare changes, not correctness.')
        original=compare(ROOT/entry['original'],candidate,case/'vs-original',
                         preview_only=True,reason=entry['reference_limitations'])
        reports.append({'id':entry['id'],'vs_v3':change,'vs_original':original})
    (out/'summary.json').write_text(json.dumps(reports,indent=2)+'\n',encoding='utf-8')
    for r in reports:
        c=r['vs_v3']; print(r['id'], c['status'], c.get('metrics',{}).get('mean_abs_rgb'), 'original:',r['vs_original']['status'])
    print('Reports:',out)
    return 0


if __name__=='__main__':
    raise SystemExit(main())
