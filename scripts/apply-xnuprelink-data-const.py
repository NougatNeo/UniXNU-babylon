#!/usr/bin/env python3
"""Keep XnuPrelink's native constants placeable when the kernel grows.

XnuPrelink places the native kernel __DATA_CONST at the start of the root
__DATA_CONST mapping and immediately follows it with __LASTDATA_CONST, the
boundary XNU uses to split kernel constants from prelinked kext constants.
When the native segment grows past the free prefix before the first retained
kext constant, the layout rejects the build instead of moving the segment.

Teach the layout to defer native __DATA_CONST to a dedicated __NATIVE_DCONST
root mapping while keeping __LASTDATA_CONST at the root prefix.  The kernel's
own __DATA_CONST load command still names the relocated range, so XNU's
existing segment lookup maps and protects it without a kernel change.
"""
from pathlib import Path
import sys


def require_replace(text, old, new, marker, label):
    if marker in text:
        return text
    if old not in text:
        raise SystemExit(f"{label}: expected source anchor not found")
    return text.replace(old, new, 1)


def main():
    if len(sys.argv) != 2:
        raise SystemExit(f"usage: {sys.argv[0]} <XnuPrelink>")
    root = Path(sys.argv[1])
    layout = root / "fileset_layout.py"
    segmented = root / "fileset_segmented.py"
    if not layout.is_file() or not segmented.is_file():
        raise SystemExit(f"{root}: XnuPrelink sources not found")

    text = layout.read_text()
    text = require_replace(
        text,
        "        const = self.roots['__DATA_CONST']\n"
        "        self.reserve('__DATA_CONST', const['va'])\n"
        "        self.reserve('__LASTDATA_CONST', align(self.end('__DATA_CONST')))\n",
        "        self.data_const_deferred = self.place_data_const()\n",
        "def place_data_const",
        "fileset_layout.py __init__ constants",
    )
    text = require_replace(
        text,
        "    def place_data(self):\n"
        "        \"\"\"Place native __DATA in a file-backed free hole of root __DATA, or defer to a dedicated RW root segment.\"\"\"\n",
        "    def place_data_const(self):\n"
        "        \"\"\"Place native __DATA_CONST and its trailing marker before retained kext constants.\"\"\"\n"
        "        const = self.roots['__DATA_CONST']\n"
        "        begin = const['va']\n"
        "        end = begin + const['size']\n"
        "        size = self.segment('__DATA_CONST')['size']\n"
        "        last_size = self.segment('__LASTDATA_CONST')['size']\n"
        "        retained = [start for start, _ in self.occupied if begin <= start < end]\n"
        "        limit = min(retained) if retained else end\n"
        "        if align(begin + size) + last_size <= limit:\n"
        "            self.reserve('__DATA_CONST', begin)\n"
        "            self.reserve('__LASTDATA_CONST', align(begin + size))\n"
        "            return False\n"
        "        if begin + last_size > limit:\n"
        "            raise ValueError(f'No room for native __LASTDATA_CONST before {limit:#x}')\n"
        "        self.reserve('__LASTDATA_CONST', begin)\n"
        "        return True\n"
        "\n"
        "    def place_data(self):\n"
        "        \"\"\"Place native __DATA in a file-backed free hole of root __DATA, or defer to a dedicated RW root segment.\"\"\"\n",
        "def place_data_const",
        "fileset_layout.py place_data_const",
    )
    text = require_replace(
        text,
        "        if self.text_rodata is not None:\n"
        "            self.finalize_text_rodata(cache)\n",
        "        if self.data_const_deferred:\n"
        "            segment = self.segment('__DATA_CONST')\n"
        "            address = self.allocate(segment['size'])\n"
        "            self.reserve('__DATA_CONST', address)\n"
        "            self.roots['__NATIVE_DCONST'] = dict(segment, name='__NATIVE_DCONST', va=address,\n"
        "                                                 fileoff=address - cache.base, filesize=segment['size'])\n"
        "        if self.text_rodata is not None:\n"
        "            self.finalize_text_rodata(cache)\n",
        "__NATIVE_DCONST",
        "fileset_layout.py deferred mapping",
    )
    text = require_replace(
        text,
        "        if self.end('__LASTDATA_CONST') > min(b for b, e in self.occupied\n"
        "                                            if self.roots['__DATA_CONST']['va'] <= b < self.roots['__DATA_CONST']['va'] + self.roots['__DATA_CONST']['size']):\n"
        "            raise ValueError('Native constants follow retained kext constants')\n",
        "        retained_const = [b for b, e in self.occupied\n"
        "                          if self.roots['__DATA_CONST']['va'] <= b < self.roots['__DATA_CONST']['va'] + self.roots['__DATA_CONST']['size']]\n"
        "        if retained_const and self.end('__LASTDATA_CONST') > min(retained_const):\n"
        "            raise ValueError('Native constants follow retained kext constants')\n",
        "retained_const = [",
        "fileset_layout.py validate",
    )
    text = require_replace(
        text,
        "        ro = getattr(self, 'text_rodata', None)\n"
        "        if ro is not None:\n"
        "            info['__NATIVE_RODATA'] = {'old': hex(ro['old_va']), 'new': hex(ro['va']),\n"
        "                                       'size': hex(ro['size']), 'split_off': hex(ro['split_off'])}\n"
        "        return info\n",
        "        ro = getattr(self, 'text_rodata', None)\n"
        "        if ro is not None:\n"
        "            info['__NATIVE_RODATA'] = {'old': hex(ro['old_va']), 'new': hex(ro['va']),\n"
        "                                       'size': hex(ro['size']), 'split_off': hex(ro['split_off'])}\n"
        "        if getattr(self, 'data_const_deferred', False):\n"
        "            info['__NATIVE_DCONST'] = {'old': hex(self.segment('__DATA_CONST')['va']),\n"
        "                                       'new': hex(self.roots['__NATIVE_DCONST']['va']),\n"
        "                                       'size': hex(self.roots['__NATIVE_DCONST']['size'])}\n"
        "        return info\n",
        "__NATIVE_DCONST",
        "fileset_layout.py describe",
    )
    layout.write_text(text)

    text = segmented.read_text()
    text = require_replace(
        text,
        "                source = self.layout.segment('__DATA' if name == '__NATIVE_DATA' else name)\n",
        "                source_name = {'__NATIVE_DATA': '__DATA', '__NATIVE_DCONST': '__DATA_CONST'}.get(name, name)\n"
        "                source = self.layout.segment(source_name)\n",
        "__NATIVE_DCONST",
        "fileset_segmented.py root segment permissions",
    )
    segmented.write_text(text)
    print(f"XnuPrelink DATA_CONST overflow handling ready: {root}")


if __name__ == "__main__":
    main()
