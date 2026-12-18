"""Apply the C13 UART patch to project-local TMCStepper 0.8.10 only."""

import hashlib
import json
from pathlib import Path
import re


def patched_sources(patch_text, originals):
    """Apply exact unified hunks in memory; never accept fuzzy matches."""
    lines = patch_text.splitlines(keepends=True)
    result = {}
    i = 0
    while i < len(lines):
        if not lines[i].startswith('--- a/'):
            raise RuntimeError('Unexpected UART patch header')
        name = lines[i][6:].rstrip('\n')
        if name not in originals or lines[i + 1] != '+++ b/' + name + '\n':
            raise RuntimeError('Unexpected UART patch path: ' + name)
        source = originals[name].decode().splitlines(keepends=True)
        output, cursor = [], 0
        i += 2
        while i < len(lines) and lines[i].startswith('@@ '):
            match = re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', lines[i])
            if not match:
                raise RuntimeError('Invalid UART patch hunk')
            start = int(match[1]) - 1
            if start < cursor:
                raise RuntimeError('Overlapping UART patch hunks')
            output.extend(source[cursor:start])
            old, new = [], []
            i += 1
            while i < len(lines) and not lines[i].startswith(('@@ ', '--- a/')):
                line = lines[i]
                if line[0] in ' -': old.append(line[1:])
                if line[0] in ' +': new.append(line[1:])
                if line[0] not in ' +-':
                    raise RuntimeError('Unsupported UART patch line')
                i += 1
            if len(old) != int(match[2] or 1) or len(new) != int(match[4] or 1):
                raise RuntimeError('Invalid UART patch hunk size')
            if source[start:start + len(old)] != old:
                raise RuntimeError('UART patch context mismatch: ' + name)
            output.extend(new)
            cursor = start + len(old)
        output.extend(source[cursor:])
        result[name] = ''.join(output).encode()
    if result.keys() != originals.keys():
        raise RuntimeError('Incomplete UART patch')
    return result


def apply_compat(library, patches):
    """Check every input before writing; accept pristine or already-patched files."""
    library, patches = Path(library), Path(patches)
    version = json.loads((library / 'library.json').read_text())['version']
    if version != '0.8.10':
        raise RuntimeError('Creality UART requires TMCStepper 0.8.10, got ' + version)
    stem = patches / 'TMCStepper-0.8.10-creality-uart'
    manifest = json.loads(Path(str(stem) + '.json').read_text())
    contents, pristine = {}, {}
    for name, hashes in manifest.items():
        data = (library / name).read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if digest not in (hashes['original'], hashes['patched']):
            raise RuntimeError('Unrecognized TMCStepper source; refusing to overwrite ' + name)
        contents[name] = data
        if digest == hashes['original']:
            pristine[name] = data
    if not pristine:
        return 0
    patch = Path(str(stem) + '.patch').read_text()
    # Recover interrupted application by accepting whole files already patched.
    sections = re.split(r'(?=^--- a/)', patch, flags=re.MULTILINE)
    for section in filter(None, sections):
        name = section.splitlines()[0][6:]
        if name not in pristine:
            continue
        updated = patched_sources(section, {name: pristine[name]})[name]
        if hashlib.sha256(updated).hexdigest() != manifest[name]['patched']:
            raise RuntimeError('UART patch result hash mismatch: ' + name)
        contents[name] = updated
    for name in pristine:
        temporary = library / (name + '.creality-uart.tmp')
        temporary.write_bytes(contents[name])
        temporary.replace(library / name)
    return len(pristine)


if 'Import' in globals():
    Import('env')
    import pioutil
    if pioutil.is_pio_build() and env.MarlinHas('CREALITY_TMC_UART_COMPAT'):
        project = Path(env.subst('$PROJECT_DIR')).resolve()
        library = (Path(env.subst('$PROJECT_LIBDEPS_DIR')) / env.subst('$PIOENV') / 'TMCStepper').resolve()
        # Never patch a global package or a symlink outside this project.
        if project not in library.parents:
            raise RuntimeError('Creality UART requires project-local TMCStepper sources')
        changed = apply_compat(library, project / 'buildroot/share/e3v3se/patches')
        print('Creality UART: TMCStepper 0.8.10 compatibility patch ready (%d files changed)' % changed)
