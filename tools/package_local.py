"""Package the local assembled game, excluding saves, logs and obsolete assets.

This does not publish media to GitHub. See THIRD_PARTY.md before redistribution.
"""
from pathlib import Path
import zipfile

root=Path(__file__).resolve().parents[1]
folder=root/'dist/ArcomageHD'
target=root/'dist/ArcomageHD-Amiga-DBLPAL-256.zip'
with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED) as archive:
    for path in sorted(folder.rglob('*')):
        if not path.is_file() or path.suffix in ('.sav','.log') or path.name in ('Cards.bin','CostProbeO0','EffectDump'):continue
        archive.write(path,'ArcomageHD/'+path.relative_to(folder).as_posix())
with zipfile.ZipFile(target) as archive:
    assert archive.testzip() is None
    print(f'{target}: {len(archive.infolist())} files, {target.stat().st_size} bytes, CRC check PASS')
