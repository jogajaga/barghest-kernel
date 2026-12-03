"""Build the bounded BGF1 archive read by the Barghest kernel."""
import struct
import sys
from pathlib import Path

hello, about, audit, output = map(Path, sys.argv[1:])
files = [
    (b"/bin/hello", 1, hello.read_bytes()),
    (b"/bin/about", 1, about.read_bytes()),
    (b"/bin/cerberus", 1, audit.read_bytes()),
    (b"/docs/welcome", 2, b"Public file: welcome to Barghest.\r\n"),
    (b"/etc/protected", 3, b"Protected demonstration file.\r\n"),
]
archive = bytearray(b"BGF1")
for name, label, data in files:
    archive += struct.pack("<32sII", name, label, len(data)) + data
Path(output).write_bytes(archive)
