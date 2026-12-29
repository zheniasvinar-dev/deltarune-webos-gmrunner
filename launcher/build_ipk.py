#!/usr/bin/env python3
"""Pack a minimal LG webOS 3.x compatible .ipk (clean ar header without GNU extensions)."""
import io, os, sys, tarfile, time, json

def ar_entry(name: str, data: bytes) -> bytes:
    hdr = f"{name:<16}{int(time.time()):<12}{0:<6}{0:<6}{0o100644:<8o}{len(data):<10}\x60\n".encode("ascii")
    return hdr + data + (b"\n" if len(data) % 2 else b"")

def make_targz(entries: dict) -> bytes:
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode="w:gz", format=tarfile.GNU_FORMAT) as t:
        for path, (data, mode) in entries.items():
            ti = tarfile.TarInfo(name=path)
            ti.size = len(data)
            ti.mode = mode
            ti.uid = 0
            ti.gid = 0
            t.addfile(ti, io.BytesIO(data))
    return buf.getvalue()

def main():
    if len(sys.argv) < 3:
        print("Usage: build_ipk.py <app_dir> <out.ipk>")
        sys.exit(1)
    app_dir, out_ipk = sys.argv[1], sys.argv[2]
    with open(os.path.join(app_dir, "appinfo.json"), "r", encoding="utf-8") as f:
        info = json.load(f)
    app_id = info["id"]
    ver = info.get("version", "1.0.0")

    ctrl = (
        f"Package: {app_id}\nVersion: {ver}\nSection: misc\nPriority: optional\n"
        f"Architecture: all\nInstalled-Size: 100\nMaintainer: webos\n"
        f"Description: {info.get('title', app_id)}\n"
    ).encode("utf-8")
    control_gz = make_targz({"control": (ctrl, 0o644)})

    data_entries = {}
    for root, _, files in os.walk(app_dir):
        for fn in files:
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, app_dir)
            with open(full, "rb") as f:
                data = f.read()
            mode = 0o755 if (os.access(full, os.X_OK) or fn.endswith(".sh")) else 0o644
            data_entries[f"usr/palm/applications/{app_id}/{rel}"] = (data, mode)
    pkginfo = json.dumps({"id": app_id, "version": ver, "app": app_id}).encode("utf-8")
    data_entries[f"usr/palm/packages/{app_id}/packageinfo.json"] = (pkginfo, 0o644)
    data_gz = make_targz(data_entries)

    with open(out_ipk, "wb") as out:
        out.write(b"!<arch>\n")
        out.write(ar_entry("debian-binary", b"2.0\n"))
        out.write(ar_entry("control.tar.gz", control_gz))
        out.write(ar_entry("data.tar.gz", data_gz))
    print(f"Created {out_ipk} ({os.path.getsize(out_ipk)} bytes)")

if __name__ == "__main__":
    main()
