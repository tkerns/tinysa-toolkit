"""Draws the screens of the user guide with the firmware's own code. See README.md in this folder.

  python tools/screenshots/render.py                  all screens into docs/user-guide/images
  python tools/screenshots/render.py --out DIR home   some screens (by function name) into DIR
"""
import argparse
import os
import re
import sys

from PIL import PngImagePlugin

import screens
from emulator import Firmware, Program

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--elf', default=os.path.join(ROOT, 'build', 'tinySA4.elf'))
    parser.add_argument('--out', default=os.path.join(ROOT, 'docs', 'user-guide', 'images'))
    parser.add_argument('names', nargs='*', help='functions in screens.py (default: all)')
    options = parser.parse_args()
    if not os.path.exists(options.elf):
        raise SystemExit('%s not found: build the firmware first (scripts/fw-make.sh)' % options.elf)
    chosen = [s for s in screens.SCREENS if not options.names or s.__name__ in options.names]
    unknown = set(options.names) - {s.__name__ for s in chosen}
    if unknown:
        raise SystemExit('unknown screen: ' + ', '.join(sorted(unknown)))

    program = Program(options.elf)
    found = re.search(rb'tinySA Toolkit (\d+\.\d+\.\d+)', program.data)
    wanted = re.search(r'^TOOLKIT_VERSION = (\S+)', open(os.path.join(ROOT, 'Makefile')).read(), re.M)[1]
    version = found[1].decode() if found else '?'
    if version != wanted:
        raise SystemExit('the firmware is version %s, the Makefile says %s: build it again' % (version, wanted))
    os.makedirs(options.out, exist_ok=True)
    for make in chosen:
        fw = Firmware(program, screens.CLOCK, screens.PROFILES)   # every screen starts at power-on
        fw.call('toolkit_goto', 1, program.symbols['menu_toolkit'][0])
        fw.loop()

        def shot(name, title):
            info = PngImagePlugin.PngInfo()
            info.add_text('Title', title)
            info.add_text('Description', 'SIMULATED READINGS, not a measurement. Drawn by the code of '
                          'tinySA Toolkit %s in an emulator on a PC.' % version)
            image = fw.image()
            image.save(os.path.join(options.out, name + '.png'), optimize=True, pnginfo=info)
            print('%-28s %s' % (name, title), flush=True)
        make(fw, shot)
    program.debug.close()


if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(__file__))
    main()
