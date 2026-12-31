"""Build the standalone Tina WebGL 2 game with the local Windows host tools."""
from pathlib import Path
import base64
import gzip
import html
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def shell(destination, catalog, content_root, *notices):
    def encode(data):
        return base64.b64encode(data).decode('ascii')

    credits = ['Beacon Isles 1.0.0 · Tina 0.6.0 · WebAssembly / WebGL 2',
               'Noto Sans SC © 2014–2021 Adobe. Noto Serif SC © 2017–2023 Adobe.\n'
               'SIL Open Font License 1.1 · Rasterized text only.']
    for name in notices:
        path = Path(name)
        title = 'Beacon Isles' if path == ROOT / 'LICENSE' else path.parent.name
        credits.append(title + ' / ' + path.name + '\n' + path.read_text(encoding='utf-8-sig'))
    template = (ROOT / 'web/shell.html').read_text(encoding='utf-8')
    # The browser expands exactly the catalog produced by the host cooker into MEMFS.
    # No cross-origin fetch, worker, network connection or local HTTP server is needed.
    values = {'ROOT': content_root, 'CREDITS': html.escape('\n\n'.join(credits)),
              'COVER': encode((ROOT / 'BeaconIsles.jpg').read_bytes()),
              'ICON': encode((ROOT / 'art/Beacon.png').read_bytes()),
              'CATALOG': encode(gzip.compress(Path(catalog).read_bytes(), compresslevel=7, mtime=0))}
    for key, value in values.items():
        template = template.replace('@' + key + '@', value)
    Path(destination).write_text(template, encoding='utf-8', newline='\n')


def build(directory):
    work = Path(directory).resolve()
    if not work.name.startswith('BeaconIsles-') or work == ROOT or ROOT in work.parents:
        raise ValueError('Use a separate BeaconIsles-* Web build directory')
    work.mkdir(parents=True, exist_ok=True)
    temp = work / 'temp'
    temp.mkdir(exist_ok=True)
    env = os.environ.copy()
    emsdk = Path(env.get('EMSDK') or 'D:/Programs/emsdk').resolve()
    em = emsdk / 'upstream/emscripten'
    vcpkg = Path(env.get('VCPKG_ROOT') or 'D:/Programs/vcpkg').resolve()
    source = Path(env.get('TINA_SOURCE') or ROOT.parent / 'CMakeProjects/Tina').resolve()
    sdk = Path(env.get('TINA_SDK_ROOT') or 'D:/ProgramData/Tina').resolve()
    ninja = shutil.which('ninja') or next((vcpkg / 'downloads/tools').glob('ninja-*/ninja.exe'), None)
    if not ninja:
        raise FileNotFoundError('Ninja is required to build Tina for WebAssembly')
    directories = [emsdk, em, Path(ninja).parent, sdk / 'bin']
    for tool in ('python', 'node'):
        dirs = sorted((emsdk / tool).glob('*/' + tool + '.exe'), reverse=True)
        if dirs:
            directories.append(dirs[0].parent)
    env.update(EMSDK=emsdk.as_posix(), EMSCRIPTEN_ROOT=em.as_posix(),
               TEMP=str(temp), TMP=str(temp), PYTHONDONTWRITEBYTECODE='1',
               PATH=os.pathsep.join([*(str(d) for d in directories), env['PATH']]))
    toolchain = em / 'cmake/Modules/Platform/Emscripten.cmake'
    subprocess.run(['cmake', '-S', ROOT / 'web', '-B', work, '-G', 'Ninja',
                    '-DCMAKE_BUILD_TYPE=Release', f'-DCMAKE_MAKE_PROGRAM={Path(ninja).as_posix()}',
                    f'-DCMAKE_TOOLCHAIN_FILE={vcpkg.as_posix()}/scripts/buildsystems/vcpkg.cmake',
                    f'-DVCPKG_MANIFEST_DIR={source.as_posix()}', '-DVCPKG_MANIFEST_NO_DEFAULT_FEATURES=ON',
                    f'-DVCPKG_INSTALL_OPTIONS=--x-buildtrees-root={work.as_posix()}/ports/buildtrees;--x-packages-root={work.as_posix()}/ports/packages',
                    '-DVCPKG_TARGET_TRIPLET=wasm32-emscripten', '-DVCPKG_MANIFEST_FEATURES=',
                    f'-DVCPKG_CHAINLOAD_TOOLCHAIN_FILE={toolchain.as_posix()}',
                    f'-DTINA_SOURCE={source.as_posix()}', f'-DTINA_SDK_ROOT={sdk.as_posix()}',
                    f'-DPython3_EXECUTABLE={Path(sys.executable).as_posix()}'], env=env, check=True)
    subprocess.run(['cmake', '--build', work, '--target', 'BeaconIslesWeb', '--parallel',
                    env.get('CMAKE_BUILD_PARALLEL_LEVEL', '4'), '--', '-k', '0'], env=env, check=True)
    site = ROOT / 'game/Web'
    site.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=site) as staging:
        page = Path(staging) / 'BeaconIsles.html'
        shutil.copyfile(work / 'site/BeaconIsles.html', page)
        page.replace(site / page.name)
    print('Web:', site / 'BeaconIsles.html')


if __name__ == '__main__':
    if sys.argv[1:2] == ['--shell']:
        shell(*sys.argv[2:])
    elif len(sys.argv) == 2:
        build(sys.argv[1])
    else:
        raise SystemExit('Usage: py -B tools/web.py D:/TinaBuild/BeaconIsles-web')
