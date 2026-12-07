#!/usr/bin/env python3
"""Stage the owner's game files for an APK that carries them (gradle -PnfsBundleData=<out>, the builder's
"Game data in APK: Yes").

  stage_bundle_data.py <game root> <out dir>

Writes <out>/game/<same layout as Internal storage/nfsmw> as hard links (same volume,
no extra disk space; falls back to copies) and <out>/game/manifest.txt with one
"size TAB relative/path" line per file, which the launcher (BundledData.java) uses
to copy the files to the device. The result contains game assets: never publish it.
"""
import hashlib, os, shutil, sys

ENTRIES = ['CARS', 'CREDITS', 'FRONTEND', 'GLOBAL', 'LANGUAGES', 'MEMCARD', 'MOVIES', 'NIS', 'SOUND',
           'SUBTITLES', 'TRACKS', 'speed.exe', '00000000.256', 'filelist.txt', 'server.cfg', 'server.dll']
EXPECTED = '80774c2e5d619b4f120b48d4462896fd504c263399d203a238769cffde1d253c'


def main():
    root, out = sys.argv[1], sys.argv[2]
    exe = os.path.join(root, 'speed.exe')
    if hashlib.sha256(open(exe, 'rb').read()).hexdigest() != EXPECTED:
        sys.exit('This speed.exe is not the validated game build (1.3).')
    game = os.path.join(out, 'game')
    os.makedirs(out, exist_ok=True)
    if os.path.exists(game):
        shutil.rmtree(game)
    files = []
    for entry in ENTRIES:
        src = os.path.join(root, entry)
        if os.path.isfile(src):
            files.append(entry)
        elif os.path.isdir(src):
            for d, _, names in os.walk(src):
                for n in names:
                    files.append(os.path.relpath(os.path.join(d, n), root).replace(os.sep, '/'))
        else:
            print(f'[skip] not in this installation: {entry}')
    total = 0
    with open(os.path.join(out, 'manifest.tmp'), 'w', encoding='utf-8', newline='\n') as manifest:
        for rel in sorted(files):
            if '\t' in rel or '\n' in rel:
                sys.exit(f'Unsupported file name: {rel!r}')
            src = os.path.join(root, rel)
            dst = os.path.join(game, rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            try:
                os.link(src, dst)
            except OSError:
                shutil.copy2(src, dst)
            size = os.path.getsize(src)
            total += size
            manifest.write(f'{size}\t{rel}\n')
    os.replace(os.path.join(out, 'manifest.tmp'), os.path.join(game, 'manifest.txt'))
    print(f'{len(files)} files, {total} bytes staged in {game}')


if __name__ == '__main__':
    main()
