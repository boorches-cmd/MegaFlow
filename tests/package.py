#!/usr/bin/env python3
"""Create the cold package without bundling the historic RU6 actuator images."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parent.parent
release = root / "release" / "ru8.3-rc2"
archive = release / "MegaFlow_RU8.3-rc2.zip"
paths = {
    name: root / name
    for name in ("README.md", "AGENTS.md", "MegaFlow_MASTER_CONTEXT.md", "CHANGELOG.md", "TODO.md")
}
for directory in ("MegaFlowRU8", "docs", "tests"):
    for path in (root / directory).rglob("*"):
        if path.is_file() and "__pycache__" not in path.parts:
            paths[path.relative_to(root).as_posix()] = path
for variant in ("USB", "ILI9488", "ST7796S"):
    name = f"hex/MegaFlow_RU8.3-rc2_{variant}.hex"
    paths[name] = release / name

manifest = "".join(
    f"{sha256(path.read_bytes()).hexdigest()}  {name}\n" for name, path in sorted(paths.items())
)
manifest_path = release / "SHA256SUMS.txt"
manifest_path.write_text(manifest, encoding="utf-8")
paths["SHA256SUMS.txt"] = manifest_path
with ZipFile(archive, "w") as package:
    for name, path in sorted(paths.items()):
        item = ZipInfo(name, (1980, 1, 1, 0, 0, 0))
        item.compress_type = ZIP_DEFLATED
        item.external_attr = 0o100644 << 16
        package.writestr(item, path.read_bytes())
    assert package.testzip() is None
archive.with_suffix(".zip.sha256").write_text(
    f"{sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n", encoding="utf-8"
)
print(archive)
