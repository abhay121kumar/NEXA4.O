# ambientcg-pick.py - read the ambientCG API answers saved by e3-fetch.ps1 and print, for each material of the catalogue,
# the assets offered and the 2K JPG download of the first: id, name, tags, licence, zip url, size. Read-only.
#   .tools\python-embed\python.exe -I ambientcg-pick.py <folder with query-*.json>
import json
import os
import sys

sys.stdout.reconfigure(encoding='utf-8')


def main(folder):
    for name in sorted(os.listdir(folder)):
        if not (name.startswith('query-') and name.endswith('.json')):
            continue
        path = os.path.join(folder, name)
        try:
            doc = json.load(open(path, 'r', encoding='utf-8'))
        except Exception as e:
            print('{0}: unreadable ({1})'.format(name, e))
            continue
        assets = doc.get('foundAssets') or []
        print('== {0}: {1} assets'.format(name[6:-5], len(assets)))
        for a in assets[:4]:
            aid = a.get('assetId')
            folders = a.get('downloadFolders') or {}
            pick = None
            for fname, f in folders.items():
                for d in (f.get('downloadFiletypeCategories') or {}).get('zip', {}).get('downloads', []):
                    attr = d.get('attribute', '')
                    if attr == '2K-JPG':
                        pick = (d.get('downloadLink'), d.get('size'), attr)
            print('   {0:24s} {1:40s} tags {2}'.format(str(aid), str(a.get('displayName', ''))[:40], ','.join((a.get('tags') or [])[:6])))
            if pick:
                print('      2K-JPG {0} bytes  {1}'.format(pick[1], pick[0]))
            else:
                attrs = []
                for fname, f in folders.items():
                    for d in (f.get('downloadFiletypeCategories') or {}).get('zip', {}).get('downloads', []):
                        attrs.append(d.get('attribute'))
                print('      no 2K-JPG; offered: {0}'.format(','.join(str(x) for x in attrs[:12])))


if __name__ == '__main__':
    main(sys.argv[1])
