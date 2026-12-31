"""Build a private ARM64 GameSDK from the matching Tina checkout, without modifying installed SDKs."""
from pathlib import Path
import json
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ.get('TINA_SOURCE', ROOT.parent / 'CMakeProjects/Tina')).resolve()
WIN = Path(os.environ.get('TINA_SDK_ROOT', 'D:/ProgramData/Tina')).resolve()
ANDROID = Path(os.environ.get('ANDROID_HOME', 'D:/Programs/Android/Sdk')).resolve()
NDK = ANDROID / 'ndk/28.2.13676358'
CODECS = Path(os.environ.get('BEACON_ANDROID_DEPS',
              'D:/ProgramData/Tina-android-arm64/dependencies/arm64-android')).resolve()
VERSION = '0.6.0'


def run(*args, cwd=ROOT, **kwargs):
    print('>', *args, flush=True)
    subprocess.run([str(a) for a in args], cwd=cwd, check=True, **kwargs)


def native_options():
    # Limit package discovery to the third party codec prefix and the NDK.
    return ['-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
            f'-DCMAKE_MAKE_PROGRAM={ANDROID.as_posix()}/cmake/3.31.6/bin/ninja.exe',
            f'-DCMAKE_TOOLCHAIN_FILE={NDK.as_posix()}/build/cmake/android.toolchain.cmake',
            '-DANDROID_ABI=arm64-v8a', '-DANDROID_PLATFORM=android-24', '-DANDROID_STL=c++_shared',
            '-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON', '-DCMAKE_POSITION_INDEPENDENT_CODE=ON',
            f'-DCMAKE_FIND_ROOT_PATH={CODECS.as_posix()}', f'-DCMAKE_PREFIX_PATH={CODECS.as_posix()}',
            f'-DVorbis_DIR={CODECS.as_posix()}/share/Vorbis', f'-DOgg_DIR={CODECS.as_posix()}/share/ogg',
            f'-DOpus_DIR={CODECS.as_posix()}/share/opus', f'-DOpusFile_DIR={CODECS.as_posix()}/share/opusfile']


def work_dir(path):
    work = Path(path).resolve()
    if not work.name.startswith('BeaconIsles-') or work == ROOT:
        raise ValueError('Use a separate BeaconIsles-* staging directory')
    temp = work / 'temp'
    temp.mkdir(parents=True, exist_ok=True)
    os.environ.update(TEMP=str(temp), TMP=str(temp), ANDROID_NDK_HOME=str(NDK))
    return work


def sdk(work):
    build, sdk_root = work / 'engine', work / 'sdk'
    if f'project(Tina VERSION {VERSION} ' not in (ENGINE / 'CMakeLists.txt').read_text(encoding='utf-8-sig'):
        raise ValueError('Mismatched Tina source release')
    disabled = 'TESTING EXAMPLES TOOLS BENCHMARKS DOCS PLATFORM_GLFW EDITOR SHADERS PHYSICS2D PHYSICS3D UI_UIA NETWORK_TLS UI_FREETYPE'
    run('cmake', '-S', ENGINE, '-B', build, *native_options(),
        f'-DCMAKE_INSTALL_PREFIX={sdk_root.as_posix()}', '-DTINA_AUTOUPDATE_SUBMODULE=OFF',
        *(f'-DTINA_BUILD_{name}=OFF' for name in disabled.split()),
        '-DTINA_BUILD_AUDIO_MINIAUDIO=ON', '-DTINA_BUILD_RENDER_BGFX=ON',
        '-DTINA_RENDER_BGFX_MOBILE_SHADERS=ON', f'-DTINA_BGFX_SHADERC_EXECUTABLE={WIN.as_posix()}/bin/shaderc.exe',
        f'-DTINA_MINIAUDIO_INCLUDE_DIR={CODECS.as_posix()}/include')
    run('cmake', '--build', build, '--target', 'tina_sdk_install_artifacts', '--parallel', '4')
    run('cmake', '--install', build, '--config', 'Release', '--prefix', sdk_root, stdout=subprocess.DEVNULL)
    info = json.loads((sdk_root / 'share/Tina/sdk-Release.json').read_bytes())
    if info['version'] != VERSION or not {'Android', 'AudioMiniaudio', 'RenderBgfx'} <= set(info['features']):
        raise ValueError('Invalid ARM64 SDK')
    print('Tina', info['version'], info['buildId'], info['features'])


if __name__ == '__main__':
    sdk(work_dir(sys.argv[1]))
