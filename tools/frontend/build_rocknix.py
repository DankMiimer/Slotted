"""Build Slotted against privately copied ROCKNIX AArch64 libraries. No deployment."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
from tools.frontend.apply import PIN, apply

ROOT = Path(__file__).resolve().parents[2]


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def build(work, sdk, jobs=8):
    work, sdk = Path(work).resolve(), Path(sdk).resolve()
    source, libraries = work / 'frontend', work / 'lib'
    headers, sdl = sdk / 'headers/usr/include', sdk / 'SDL-release-2.32.8/include'
    if subprocess.check_output(['git', '-C', str(source), 'rev-parse', 'HEAD'], text=True).strip() != PIN:
        raise ValueError('Unexpected frontend source pin')
    inputs = json.loads((work / 'libraries.json').read_text())
    for name, expected in inputs.items():
        if sha(libraries / name) != expected:
            raise ValueError('Firmware library input changed: ' + name)
    apply(source)
    # ROCKNIX's EGL/GLES stub DSOs have no GL entry points; the firmware's
    # loaded Mali library exports both APIs. Never bundle that firmware driver.
    (libraries / 'libEGL.so').write_text('INPUT ( ' + str(libraries / 'libmali.so.1') + ' )\n')
    pc = work / 'pkgconfig'
    pc.mkdir(exist_ok=True)
    for name, library, version in [('libvlc', 'libvlc.so.5', '3.0.21'), ('glesv2', 'libmali.so.1', '2.0')]:
        (pc / (name + '.pc')).write_text(f'Name: {name}\nDescription: private ROCKNIX target\nVersion: {version}\nLibs: {libraries/library}\nCflags: -I{headers}\n')
    toolchain = work / 'toolchain.cmake'
    toolchain.write_text('set(CMAKE_SYSTEM_NAME Linux)\nset(CMAKE_SYSTEM_PROCESSOR aarch64)\n'
                         'set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)\nset(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)\n'
                         'set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)\nset(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY NEVER)\n'
                         'set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE NEVER)\n')
    include = f'-DHAVE_INTL -idirafter {headers} -idirafter {headers}/x86_64-linux-gnu'
    cmake = {
        'CMAKE_TOOLCHAIN_FILE': str(toolchain), 'CMAKE_BUILD_TYPE': 'Release',
        'CMAKE_MODULE_PATH': str(ROOT / 'tools/frontend/cmake'),
        'CMAKE_CXX_FLAGS': include, 'CMAKE_C_FLAGS': include,
        'CMAKE_EXE_LINKER_FLAGS': f'-L{libraries} -Wl,--allow-shlib-undefined',
        'GLES2': 'ON', 'BATOCERA': 'ON', 'KNULLI': 'ON', 'CEC': 'OFF',
        'ENABLE_PULSE': 'ON', 'ENABLE_TTS': 'OFF',
        'FREETYPE_INCLUDE_DIR_freetype2': str(headers / 'freetype2'),
        'FREETYPE_INCLUDE_DIR_ft2build': str(headers / 'freetype2'),
        'FREETYPE_LIBRARY_RELEASE': str(libraries / 'libfreetype.so.6'),
        'FreeImage_INCLUDE_DIR': str(headers), 'FreeImage_LIBRARY': str(libraries / 'libfreeimage.so.3'),
        'SDL2_INCLUDE_DIR': str(sdl), 'SDL2_LIBRARY_TEMP': str(libraries / 'libSDL2-2.0.so.0'),
        'SDL2_LIBRARY': str(libraries / 'libSDL2-2.0.so.0'),
        'SLOT_SDL_IMAGE_LIBRARY': str(libraries / 'libSDL2_image-2.0.so.0'),
        'SDLMIXER_INCLUDE_DIR': str(headers / 'SDL2'), 'SDLMIXER_LIBRARY': str(libraries / 'libSDL2_mixer-2.0.so.0'),
        'CURL_INCLUDE_DIR': str(headers / 'x86_64-linux-gnu'), 'CURL_LIBRARY_RELEASE': str(libraries / 'libcurl.so.4'),
        'VLC_INCLUDE_DIR': str(headers), 'VLC_LIBRARIES': str(libraries / 'libvlc.so.5'),
        'RAPIDJSON_INCLUDE_DIRS': str(headers), 'RAPIDJSON_INCLUDE_DIR': str(headers),
        'OPENGLES2_INCLUDE_DIR': str(headers), 'OPENGLES2_gl_LIBRARY': str(libraries / 'libmali.so.1'),
        'PULSEAUDIO_INCLUDE_DIR': str(headers), 'PULSEAUDIO_LIBRARY': str(libraries / 'libpulse.so.0'),
        'UDEV_INCLUDE_DIR': str(headers), 'UDEV_LIBRARY': str(libraries / 'libudev.so.1'),
        'ALSA_INCLUDE_DIR': str(headers), 'ALSA_LIBRARY': str(libraries / 'libasound.so.2'),
    }
    env = dict(os.environ, PKG_CONFIG_LIBDIR=str(pc))
    subprocess.run(['cmake', '-UOPENGLES2_*', '-S', str(source), '-B', str(work / 'arm64'),
                    *['-D' + key + '=' + value for key, value in cmake.items()]], env=env, check=True)
    subprocess.run(['cmake', '--build', str(work / 'arm64'), '-j', str(jobs)], env=env, check=True)
    binary = work / 'emulationstation-slotted'
    subprocess.run(['aarch64-linux-gnu-strip', '-o', str(binary), str(source / 'emulationstation')], check=True)
    receipt = {'kind': 'slotted-rocknix', 'state': 'built-not-installed', 'sourcePin': PIN,
               'binarySha256': sha(binary), 'firmwareLibraries': inputs,
               'sourceFiles': json.loads((source / '.git/slot-presentation-output.json').read_text()),
               'compiler': subprocess.check_output(['aarch64-linux-gnu-g++', '--version'], text=True).splitlines()[0]}
    (work / 'build.json').write_text(json.dumps(receipt, indent=2) + '\n')
    return receipt


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--sdk', type=Path, required=True)
    parser.add_argument('--jobs', type=int, default=8)
    args = parser.parse_args()
    result = build(args.work, args.sdk, args.jobs)
    print(json.dumps({k: result[k] for k in ('state', 'binarySha256', 'sourcePin')}, indent=2))
