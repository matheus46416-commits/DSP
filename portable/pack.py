"""Pack a portable directory after a statically linked Windows launcher.
Usage: python pack.py launcher.exe runtime_directory JackFrost-Portable.exe
"""
import pathlib, struct, sys
launcher, folder, destination = map(pathlib.Path, sys.argv[1:])
files = sorted(p for p in folder.rglob('*') if p.is_file())
with destination.open('wb') as output:
    output.write(launcher.read_bytes())
    offset = output.tell()
    output.write(struct.pack('<I', len(files)))
    for file in files:
        name = file.relative_to(folder).as_posix().encode('ascii')
        data = file.read_bytes()
        output.write(struct.pack('<H', len(name)) + name + struct.pack('<Q', len(data)) + data)
    output.write(b'JFPACK01' + struct.pack('<Q', offset))
print(f'{destination}: {len(files)} files, {destination.stat().st_size:,} bytes')
