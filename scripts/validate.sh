#!/bin/bash
# Check that the XML files are well-formed (needs bash and python3)
set -e

cd "$(dirname "$0")/.."

echo "Validating XML files..."

python3 - <<'PY'
import xml.etree.ElementTree as ET
import sys, glob

errors = 0
for f in sorted(glob.glob('udl/*.xml') + glob.glob('autocomplete/*.xml') + glob.glob('functionList/*.xml')):
    try:
        ET.parse(f)
        print(f'ok    {f}')
    except Exception as e:
        print(f'ERROR {f}: {e}')
        errors += 1

if errors:
    print(f'{errors} file(s) have errors')
sys.exit(1 if errors else 0)
PY
