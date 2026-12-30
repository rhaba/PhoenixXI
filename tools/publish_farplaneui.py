"""
Publish a FarplaneUI release into plugins/farplaneui/.

    python tools/publish_farplaneui.py <farplaneui checkout> <commit or tag> <release date> <DLL SHA-256>

Replaces plugins/farplaneui/ with that commit's source, less LEFT_OUT below, writes its README from
tools/farplaneui_readme.md and its SHA256SUMS, and updates FarplaneUI's row in the root README. The version is the
commit's own (src/version.hpp). It changes files here only: look at `git diff --stat`, then commit and push.
"""

import hashlib, io, os, re, shutil, subprocess, sys, tarfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(HERE, 'plugins', 'farplaneui')

# Not ours to publish (game files, other people's add-ons, server-derived data), or notes for our own work.
# A folder ends in '/'. The mob data is a pattern: assets/mobdb/<zone>.dat.
LEFT_OUT = ['installer/payload/', 'assets/ttimers/abilities/', 'assets/ttimers/spells/', 'assets/mobdb/icons/',
            'assets/mobdb/btn/', 'assets/mobdb/resist/', 'assets/npcs.dat', 'assets/skillup.dat', 'assets/sounds/fishing/',
            '.github/', '.vscode/', '.claude/', 'docs/agents/', 'converts/', 'AGENTS.md', 'CLAUDE.md', 'PORT_PLAN.md',
            'README.md']
MOB_DATA = re.compile(r'assets/mobdb/[^/]+\.dat$')
# UnboundXI's artwork (the Parchment and Nightfall themes, 3.40 onward) needs its owner's written permission first.
NEEDS_PERMISSION = re.compile(r'unbound|parchment|nightfall', re.I)


def git(repo, *args):
    return subprocess.run(['git', '-C', repo, *args], check=True, capture_output=True).stdout


def left_out(name):
    return bool(MOB_DATA.match(name)) or any(name.startswith(p) if p.endswith('/') else name == p for p in LEFT_OUT)


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    repo, commit, released, dll = sys.argv[1:]
    if not re.fullmatch(r'\d{4}-\d\d-\d\d', released) or not re.fullmatch(r'[0-9A-Fa-f]{64}', dll):
        sys.exit('expected a date like 2026-12-29 and a 64-digit SHA-256')
    version = re.search(r'kPluginVersion\s*=\s*([0-9.]+)', git(repo, 'show', f'{commit}:src/version.hpp').decode())[1]
    files = {}
    with tarfile.open(fileobj=io.BytesIO(git(repo, 'archive', '--format=tar', commit))) as tar:
        for m in tar.getmembers():
            if m.isfile() and not left_out(m.name):
                files[m.name] = tar.extractfile(m).read()
    held = sorted(n for n in files if n.startswith('assets/') and NEEDS_PERMISSION.search(n))
    if held and '--artwork-permission' not in os.environ.get('FARPLANEUI_PUBLISH', ''):
        sys.exit(f'{len(held)} files look like UnboundXI artwork, e.g. {held[0]}: publish only with its owner\'s written '
                 'permission, then set FARPLANEUI_PUBLISH=--artwork-permission')
    keep = {n: open(os.path.join(HERE, 'tools', 'farplaneui', n), 'rb').read() for n in ('LICENSE', 'THIRD_PARTY_NOTICES.md')}
    files.update(keep)

    sums = ''.join(f'{hashlib.sha256(files[n]).hexdigest()}  {n}\n' for n in sorted(files))
    values = {'VERSION': version, 'RELEASED': released, 'DLL': dll.lower(), 'FILES': str(len(files)),
              'SUMS': hashlib.sha256(sums.encode()).hexdigest()}
    readme = open(os.path.join(HERE, 'tools', 'farplaneui_readme.md'), encoding='utf-8').read()
    readme = re.sub(r'\{\{(\w+)\}\}', lambda m: values[m[1]], readme)
    files['README.md'], files['SHA256SUMS'] = readme.encode(), sums.encode()

    root = os.path.join(HERE, 'README.md')
    text = open(root, encoding='utf-8', newline='').read()
    text, n = re.subn(r'(\| \[FarplaneUI\]\(plugins/farplaneui\) \(plugin\) \| )[0-9.]+( \|)', rf'\g<1>{version}\g<2>', text)
    if n != 1:
        sys.exit("FarplaneUI's row in the root README wasn't found")
    if os.path.isdir(DEST):
        shutil.rmtree(DEST)
    for name, data in files.items():
        path = os.path.join(DEST, *name.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(data)
    with open(root, 'w', encoding='utf-8', newline='') as f:
        f.write(text)
    print(f'FarplaneUI {version}: {len(files)} files, {sum(map(len, files.values())) / 1048576:.1f} MB')


if __name__ == '__main__':
    main()
