"""
Make the FarplaneUI ZIP from the files its installer was built from.

    python tools/farplaneui_zip.py <farplaneui checkout>/out/stage/<version> <version> <output folder>

The ZIP holds what FarplaneUI-Setup-<version>.exe installs, plus INSTALL.txt for what Setup does by itself.
"""

import os, sys, zipfile

INSTALL = '''FarplaneUI {v} for PhoenixXI (Ashita v4): installing from the ZIP

FarplaneUI-Setup-{v}.exe does all of this for you. By hand:

1. Close the game.
2. Copy plugins, resources, polplugins and docs from this ZIP into your PhoenixXI folder (usually C:\\PhoenixXI). Say yes
   to merging folders and replacing files.
3. Install Microsoft's Visual C++ runtime, x86, if you don't have it. Without it the plugin stops with error 126:
   https://aka.ms/vs/17/release/vc_redist.x86.exe
4. Turn FarplaneUI on in the PhoenixXI launcher, or type /load farplaneui in game.
5. For the matching window frames and title screen (optional), open config\\pivot\\pivot.ini and add EmberGlass at the end
   of [overlays], with the next free number. If you have one overlay, 0, the new line is:
       1=EmberGlass
   Then restart the game.

The full guide is docs\\FarplaneUI\\README.md. In game, /fpui opens the settings.
'''


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    stage, version, out = sys.argv[1:]
    if not os.path.isfile(os.path.join(stage, 'plugins', 'FarplaneUI.dll')):
        sys.exit(f'no plugins/FarplaneUI.dll in {stage}')
    path = os.path.join(out, f'FarplaneUI-{version}.zip')
    count = 0
    with zipfile.ZipFile(path, 'x', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        z.writestr('INSTALL.txt', INSTALL.format(v=version).replace('\n', '\r\n'))
        for folder, dirs, names in os.walk(stage):
            dirs.sort()
            for name in sorted(names):
                full = os.path.join(folder, name)
                z.write(full, os.path.relpath(full, stage).replace(os.sep, '/'))
                count += 1
    print(f'{path}: {count} files, {os.path.getsize(path) / 1048576:.1f} MB')


if __name__ == '__main__':
    main()
