"""Produce the portable Windows executable and an offline, release-signed Android APK."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

from android_sdk import ANDROID, CODECS, ENGINE, NDK, ROOT, VERSION, WIN, native_options, run, sdk, work_dir
from signing import JAVA, sign

TOOLS = ANDROID / 'build-tools/36.0.0'
LLVM = NDK / 'toolchains/llvm/prebuilt/windows-x86_64'
PLATFORM = ANDROID / 'platforms/android-36/android.jar'
SEVEN = Path(os.environ.get('BEACON_7Z', 'C:/Program Files/7-Zip/7z.exe'))
VCPKG = Path(os.environ.get('VCPKG_ROOT', 'D:/Programs/vcpkg'))
EXE = 'BeaconIsles.exe'
APK = 'BeaconIsles-arm64.apk'
CATALOG = 'content/catalog.pck'
FONTS = """Game artwork contains rasterized text only. No fonts are installed by the game.
Noto Sans SC © 2014-2021 Adobe (http://www.adobe.com/), with Reserved Font Name 'Source'.
Noto Serif SC © 2017-2023 Adobe (http://www.adobe.com/).
SIL Open Font License 1.1 https://openfontlicense.org/open-font-license-official-text/
"""


def digest(path):
    with path.open('rb') as src:
        return hashlib.file_digest(src,'sha256').hexdigest()


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def output(*args):
    return subprocess.check_output([str(a) for a in args],encoding='utf-8',errors='replace')


def files(root):
    return {p.relative_to(root).as_posix():digest(p) for p in root.rglob('*') if p.is_file()}


def assets():
    run(sys.executable,'-B',ROOT/'tools/paint.py')
    run(sys.executable,'-B',ROOT/'tools/cover.py')


def configure_vs(src, build, *options):
    run('cmake','-S',src,'-B',build,'-G','Visual Studio 18 2026','-A','x64',
        '-DCMAKE_CONFIGURATION_TYPES=Release', *options)


def build_vs(build,*targets):
    run('cmake','--build',build,'--config','Release','--target',*targets,'--parallel','2',
        '--','/nr:false','/verbosity:minimal')


def windows(work):
    build = work/'desktop'
    configure_vs(ROOT,build,f'-DTINA_SDK_ROOT={WIN.as_posix()}')
    build_vs(build,'BeaconIsles')
    payload = build/'game/Release'
    require((payload/CATALOG).is_file(), 'No cooked catalog')
    info=json.loads((WIN/'share/Tina/sdk-Release.json').read_bytes())
    require(info['version']==VERSION, 'Desktop release mismatch')
    # Resolve imports transitively against the SDK and Visual Studio redistributable, never System32 CRTs.
    vswhere=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/Installer/vswhere.exe'
    vs=Path(output(vswhere,'-latest','-property','installationPath','-utf8').strip())
    crt=max((vs/'VC/Redist/MSVC').glob('*/x64/Microsoft.VC*.CRT'),key=lambda p:tuple(map(int,p.parents[1].name.split('.'))))
    providers={p.name.lower():p for folder in (WIN/'bin',crt) for p in folder.glob('*.dll')}
    queue=[payload/EXE]
    resolved=set()
    while queue:
        binary=queue.pop()
        imports=output(LLVM/'bin/llvm-readobj.exe','--coff-imports',binary)
        for name in re.findall(r'^  Name: (.+?\.dll)$',imports,re.M|re.I):
            name=name.lower()
            if name in resolved: continue
            src=providers.get(name)
            if src is None:
                require(name.startswith(('api-ms-','ext-ms-')) or
                        (not name.startswith(('msvcp','vcruntime','concrt')) and (Path(os.environ['SystemRoot'])/'System32'/name).is_file()),
                        'Unresolved import '+name)
                continue
            resolved.add(name)
            dest=payload/src.name
            shutil.copyfile(src,dest)
            queue.append(dest)
    require(resolved=={p.name.lower() for p in payload.glob('*.dll')},'Unexpected extra DLL in staging')
    notices=payload/'licenses'
    shutil.copyfile(ROOT/'LICENSE',notices/'BeaconIsles.txt')
    (notices/'fonts.txt').write_text(FONTS,encoding='utf-8')
    (notices/'engine.txt').write_text('Tina '+VERSION+' Windows x64\n'+info['buildId']+'\n')
    # Provide the matching LGPL sources and instructions to replace the shared library.
    source=VCPKG/'downloads/fribidi-fribidi-v1.0.16.tar.gz'
    port=VCPKG/'ports/fribidi'
    require(hashlib.sha512(source.read_bytes()).hexdigest() in (port/'portfile.cmake').read_text(), 'FriBidi archive mismatch')
    require('1.0.16' in (WIN/'dependencies/share/fribidi/vcpkg.spdx.json').read_text(), 'FriBidi version mismatch')
    for item in [source,port/'meson-crosscompile.patch',port/'portfile.cmake',port/'vcpkg.json']:
        shutil.copyfile(item,notices/item.name)
    (notices/'FriBidi-source.txt').write_text(
        'FriBidi 1.0.16 (LGPL 2.1 or later) https://github.com/fribidi/fribidi\n'
        'See fribidi.txt, the accompanying source archive, patch and vcpkg build recipe.\n'
        'Use BeaconIsles.exe --extract in a writable folder. Replace fribidi-0.dll in\n'
        'BeaconIsles-files with an ABI-compatible build and launch the unpacked BeaconIsles.exe.\n'
        'Modification for your own use and reverse engineering for debugging such modifications are permitted.\n')
    archive=work/'game.zip'
    archive.unlink(missing_ok=True)
    members=files(payload)
    require(all(f==EXE or f==CATALOG or f.lower() in resolved or f.startswith('licenses/') for f in members),
            'Non-release data in packaging directory')
    run(SEVEN,'a','-tzip','-mm=Deflate','-mx=9','-mmt=2','-bd',archive,*sorted(members),cwd=payload)
    launcher=work/'portable'
    configure_vs(ROOT/'windows',launcher,f'-DPAYLOAD={archive.as_posix()}',
                 f'-DMINIZ={ENGINE.as_posix()}/thirdparty/bimg/3rdparty/tinyexr/deps/miniz')
    build_vs(launcher,'BeaconPortable','CheckArchive')
    shutil.copyfile(launcher/'Release/BeaconPortable.exe',work/EXE)
    print('Portable EXE', (work/EXE).stat().st_size, 'bytes, libraries:',sorted(resolved),flush=True)


def check_windows(work):
    payload=work/'desktop/game/Release'
    build_vs(work/'desktop','check-saves','check-picking','check-touch')
    run(SEVEN,'t','-bd',work/'game.zip')
    with tempfile.TemporaryDirectory(prefix='unpacked-',dir=work) as check:
        folder=Path(check)/'中文路径 浮灯群岛'
        run(work/'portable/Release/CheckArchive.exe',work/EXE,folder)
        require(files(folder)==files(payload),'Unpacked bytes differ from Windows release')
        print('Portable EXE verified:',len(files(folder)),'files')
    imports=output(LLVM/'bin/llvm-readobj.exe','--coff-imports',work/EXE)
    require(not re.search(r'Name: (?:vcruntime|msvcp|concrt)',imports,re.I),'Dynamic VC runtime on launcher')
    from PIL import Image
    with Image.open(ROOT/'art/Beacon.ico') as icon:
        require({(16,16),(32,32),(48,48),(256,256)}<=icon.ico.sizes(),'Incomplete Windows icon')
    with Image.open(ROOT/'art/Beacon.png') as image:
        require(image.size==(512,512),'Incorrect store icon')
    catalog=(payload/CATALOG).read_bytes()
    for name in ('Island.png','Horizon.png'):
        with Image.open(ROOT/'art'/name) as image:
            require(image.convert('RGBA').tobytes() in catalog,'Cooked texels mismatch for '+name)
    (work/'win.verified').write_text(digest(work/EXE)+' '+digest(payload/CATALOG))


def native(work):
    build=work/'native'
    run('cmake','-S',ROOT/'android','-B',build,*native_options(),f'-DTina_DIR={(work/"sdk/lib/cmake/Tina").as_posix()}')
    run('cmake','--build',build,'--target','beacon','--parallel','3')


def android(work):
    src=ROOT/'android'
    catalog=work/'desktop/game/Release'/CATALOG
    info=json.loads((work/'sdk/share/Tina/sdk-Release.json').read_bytes())
    require(info['version']==VERSION and 'Android' in info['features'], 'Wrong ARM64 SDK')
    # Each stage is isolated, including d8 output, so a removed class cannot survive a repack.
    with tempfile.TemporaryDirectory(prefix='apk-',dir=work) as stage:
        folder=Path(stage)
        classes, dex, ship = folder/'classes',folder/'dex',folder/'assets'
        lib=folder/'lib/arm64-v8a'
        for path in (classes,dex,lib,ship/'content'): path.mkdir(parents=True)
        shutil.copyfile(catalog,ship/CATALOG)
        notices=ship/'licenses'
        shutil.copytree(work/'sdk/share/licenses/Tina',notices/'Tina')
        shutil.copyfile(ROOT/'LICENSE',notices/'BeaconIsles.txt')
        for package in ('miniaudio','libogg','libvorbis','opus','opusfile'):
            shutil.copyfile(CODECS/'share'/package/'copyright',notices/(package+'.txt'))
        for item in ['NOTICE','NOTICE.toolchain']:
            shutil.copyfile(NDK/item,notices/('NDK-'+item+'.txt'))
        (notices/'fonts.txt').write_text(FONTS,encoding='utf-8')
        (notices/'engine.txt').write_text('Tina '+VERSION+' Android arm64-v8a\n'+info['buildId']+'\n')
        signed_bytes=','.join(str(v if v<128 else v-256) for v in bytes.fromhex(digest(catalog)))
        (folder/'Catalog.java').write_text('package dev.tina.beaconisles; final class Catalog { static final byte[] SHA256={'+signed_bytes+'}; }')
        run(JAVA/'javac.exe','-encoding','UTF-8','--release','8','-classpath',PLATFORM,'-d',classes,
            src/'BeaconActivity.java',folder/'Catalog.java')
        run(JAVA/'java.exe','-cp',TOOLS/'lib/d8.jar','com.android.tools.r8.D8','--release','--lib',PLATFORM,
            '--min-api','24','--output',dex,*sorted(classes.rglob('*.class')))
        run(TOOLS/'aapt2.exe','compile','--dir',src/'res','-o',folder/'res.zip')
        resources, base=folder/'resources.apk',folder/'unsigned.apk'
        run(TOOLS/'aapt2.exe','link','-o',resources,'-I',PLATFORM,'--manifest',src/'AndroidManifest.xml',
            '-A',ship,'--min-sdk-version','24','--target-sdk-version','36',folder/'res.zip')
        for binary in (work/'native/libbeacon.so',LLVM/'sysroot/usr/lib/aarch64-linux-android/libc++_shared.so'):
            run(LLVM/'bin/llvm-strip.exe','--strip-unneeded','-o',lib/binary.name,binary)
        # Write all entries with one ZIP writer. Appending to aapt2's streamed file rewrites
        # its central directory without preserving every local data-descriptor flag.
        with zipfile.ZipFile(resources) as res, zipfile.ZipFile(base,'w') as app:
            for entry in res.infolist():
                app.writestr(entry.filename,res.read(entry),compress_type=entry.compress_type,compresslevel=9)
            app.write(dex/'classes.dex','classes.dex',compress_type=zipfile.ZIP_DEFLATED)
            for so in lib.glob('*.so'): app.write(so,so.relative_to(folder).as_posix(),compress_type=zipfile.ZIP_STORED)
        aligned=folder/'aligned.apk'
        run(TOOLS/'zipalign.exe','-P','16','4',base,aligned)
        sign(TOOLS,aligned,work/APK)


def check_android(work):
    pkg=work/APK
    run(TOOLS/'zipalign.exe','-c','-P','16','4',pkg)
    verified=output(JAVA/'java.exe','-jar',TOOLS/'lib/apksigner.jar','verify','--verbose','--print-certs',pkg)
    print(verified)
    for v in ('v2','v3'):
        require(re.search('Verified using '+v+r' scheme.*: true',verified),'Missing '+v+' signature')
    fingerprint=re.search('certificate SHA-256 digest: ([0-9a-f]{64})',verified).group(1)
    pin=ROOT/'android/release-cert.sha256'
    if pin.exists(): require(pin.read_text().strip()==fingerprint,'APK update signing certificate changed')
    badging=output(TOOLS/'aapt.exe','dump','badging',pkg)
    print('\n'.join(line for line in badging.splitlines() if line.startswith(('package:','application:','launchable-activity:','native-code:','sdkVersion:','targetSdkVersion:'))))
    for fact in ("package: name='dev.tina.beaconisles'", "sdkVersion:'24'", "targetSdkVersion:'36'",
                 "launchable-activity: name='dev.tina.beaconisles.BeaconActivity'", "native-code: 'arm64-v8a'",'浮灯群岛'):
        require(fact in badging,'Unexpected APK metadata: '+fact)
    require('application-debuggable' not in badging and 'uses-permission:' not in badging,'Debug flag or permissions')
    with zipfile.ZipFile(pkg) as app, tempfile.TemporaryDirectory(dir=work) as check:
        names=app.namelist()
        require(app.testzip() is None and len(names)==len(set(names)),'Invalid APK archive')
        require({'classes.dex','assets/licenses/Tina/LICENSE','assets/licenses/engine.txt','assets/'+CATALOG}<=set(names), 'Missing files')
        require(not any(name.lower().endswith(('.jks','.p12','.keystore','.dpapi','.idsig','.dll','.exe')) for name in names),'Unexpected APK content')
        require(any(name.endswith('/beacon.xml') for name in names) and any(name.endswith('/beacon.png') for name in names),'Icons missing')
        require(hashlib.sha256(app.read('assets/'+CATALOG)).hexdigest()==digest(work/'desktop/game/Release'/CATALOG),'Different catalog')
        require(('Tina '+VERSION+' Android').encode() in app.read('assets/licenses/engine.txt'),'APK SDK mismatch')
        expected={'lib/arm64-v8a/libbeacon.so','lib/arm64-v8a/libc++_shared.so'}
        require(expected=={p for p in names if p.endswith('.so')},'Unexpected native libraries')
        for path in sorted(expected):
            require(app.getinfo(path).compress_type==zipfile.ZIP_STORED,'Native library compressed')
            elf=Path(check)/Path(path).name
            elf.write_bytes(app.read(path))
            header=output(LLVM/'bin/llvm-readelf.exe','-h','-lW','-d','-SW',elf)
            require('.debug_' not in header and '.symtab' not in header,'Debug data in release')
            deps=set(re.findall(r'Shared library: \[(.*?)\]',header))
            print(elf.name,'dependencies:',sorted(deps))
            require(deps<={'libc.so','libm.so','liblog.so','libandroid.so','libdl.so','libEGL.so','libGLESv2.so',
                           'libGLESv3.so','libOpenSLES.so','libc++_shared.so','libz.so','libvulkan.so'},'Unresolved native dependency')
            align=[int(line.split()[-1],16) for line in header.splitlines() if line.strip().startswith('LOAD ')]
            require('AArch64' in header and align and min(align)>=16384,'Incompatible ELF layout')
            if elf.name=='libbeacon.so':
                symbols=output(LLVM/'bin/llvm-nm.exe','-D','--defined-only',elf)
                for method in ['create','bind','pause','tap','tick','dispose']:
                    require('Java_dev_tina_beaconisles_BeaconActivity_'+method in symbols,'Missing Android JNI export '+method)
    if not pin.exists(): pin.write_text(fingerprint+'\n',encoding='ascii')
    (work/'apk.verified').write_text(digest(pkg)+' '+digest(work/'desktop/game/Release'/CATALOG))
    print('Android package checks passed')


def stage_release(work):
    current=digest(work/'desktop/game/Release'/CATALOG)
    for marker,name in [('win.verified',EXE),('apk.verified',APK)]:
        require((work/marker).read_text()==digest(work/name)+' '+current,'Package or artwork changed after verification')
    report=work/'SHA256SUMS.txt'
    report.write_text(''.join(f'{digest(work/name)}  {name}\n' for name in (EXE,APK)),encoding='ascii',newline='\n')
    print(report.read_text())
    dest=ROOT/'game/Release'
    dest.mkdir(parents=True,exist_ok=True)
    for name in (EXE,APK,report.name):
        temp=dest/(name+'.new')
        require(not temp.exists(),'Unexpected temporary file: '+str(temp))
        shutil.copyfile(work/name,temp)
        require(digest(temp)==digest(work/name),'Copy failure')
        temp.replace(dest/name)
    print('Release:',dest)


if __name__=='__main__':
    work=work_dir(sys.argv[1])
    steps={'sdk':sdk,'art':lambda _:assets(),'windows':windows,'native':native,'apk':android,
           'check-win':check_windows,'check-apk':check_android,'publish':stage_release}
    for step in sys.argv[2:] or steps:
        print('==',step,flush=True)
        steps[step](work)
