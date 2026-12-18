# E3V3SE-only PlatformIO post-link/package gate. No firmware code or compiler flags change.
from pathlib import Path
import json
import shlex
import os
import sys

Import('env')
root = Path(env.subst('$PROJECT_DIR'))
here = root / 'buildroot/share/e3v3se'
sys.path.insert(0, str(here))
import build_config
import build_artifacts

m = build_config.model(root)
target = m['targets'][m['target']]
# The general Marlin CI matrix is independent of the fork's product builds.
# Never attach this product gate to an unrelated board/test environment.
if env.subst('$PIOENV') == target['environment']:
    build_dir = Path(env.subst('$BUILD_DIR'))
    mapfile = build_dir / 'firmware.map'
    env.Append(LINKFLAGS=['-Wl,-Map,' + str(mapfile)])
    def package(source, target, env):
        try:
            program = Path(env.subst('$PROGNAME'))
            if not program.is_absolute():
                program = (root / program) if len(program.parts) > 1 else (build_dir / program)
            elf, binary = program.with_suffix('.elf'), program.with_suffix('.bin')
            platform = env.PioPlatform()
            packages = []
            for p in [Path(platform.get_dir()) / 'platform.json', *Path(env.subst('$PROJECT_LIBDEPS_DIR')).glob(env.subst('$PIOENV') + '/*/library.json'), *Path(platform.get_package_dir('framework-arduinoststm32')).glob('package.json')]:
                v = json.loads(p.read_text())
                packages.append({'name': v.get('name', p.parent.name), 'version': v.get('version'), 'metadata': str(p)})
            core_header = Path(platform.get_package_dir('framework-arduinoststm32')) / 'cores/arduino/stm32/stm32_def.h'
            import re
            parts = re.findall(r'^#define STM32_CORE_VERSION_(?:MAJOR|MINOR|PATCH)\s+\(0x([0-9A-Fa-f]+)U\)', core_header.read_text(), re.M)
            packages.append({'name': 'STM32duino core', 'version': '.'.join(str(int(v, 16)) for v in parts)})
            # Project objects have the final LDF library include paths/defines;
            # the top-level SCons environment intentionally does not.
            settings_object = next(node for node in env.Flatten(env['PIOBUILDFILES']) if str(node).replace('\\', '/').endswith('/module/settings.cpp.o'))
            project_env = settings_object.get_env()
            compiler_args = shlex.split(project_env.subst('$CXX $CXXFLAGS $CCFLAGS $_CCCOMCOM'))
            compiler_args[0] = project_env.WhereIs(compiler_args[0])
            compiler_environment = dict(os.environ, **{k: str(v) for k, v in env['ENV'].items()})
            macros, defaults = build_artifacts.compiled_configuration(root, compiler_args, compiler_environment)
            return build_artifacts.collect(root, build_dir, elf, binary, mapfile, env.WhereIs(env.subst('$SIZETOOL')), env.WhereIs(env.subst('$CXX')), macros, packages, defaults)
        except Exception as exc:
            report = root / '.e3v3se-build'; report.mkdir(exist_ok=True)
            # A failed packaging/identity check is never an eligibility pass.
            payload = report / 'firmware'
            if payload.exists():
                for p in payload.iterdir():
                    if p.is_file():
                        p.unlink()
            for old in ('manifest.json', 'summary.md'):
                (report / old).unlink(missing_ok=True)
            (report / 'packaging-error.json').write_text(json.dumps({'classification': 'Blocked', 'error': str(exc)}, indent=2) + '\n')
            print('E3V3SE ARTIFACT BLOCKED: ' + str(exc))
            return 1
    env.AddPostAction('buildprog', env.Action(package, 'E3V3SE linked-memory eligibility and build manifest'))
