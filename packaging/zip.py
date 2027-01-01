"""zip.py App.app out.zip   keeps the executable bits, which some unzip tools need"""
import os, sys, zipfile
app, out = sys.argv[1:3]; root = os.path.dirname(os.path.abspath(app))
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for d, ds, fs in os.walk(app):
        ds.sort()
        for n in ['.'] + sorted(fs):
            p = d if n == '.' else os.path.join(d, n); rel = os.path.relpath(p, root)
            i = zipfile.ZipInfo.from_file(p, rel + ('/' if n == '.' else '')); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3
            x = n == '.' or '/MacOS/' in p.replace(os.sep, '/')
            i.external_attr = ((0o40755 if n == '.' else 0o100755 if x else 0o100644) << 16) | (0x10 if n == '.' else 0)
            z.writestr(i, b'' if n == '.' else open(p, 'rb').read())
