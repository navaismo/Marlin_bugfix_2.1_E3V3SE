#!/usr/bin/env python3
"""Canonical E3V3SE build presets and option resolution. No firmware algorithms live here."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
FILES = ('Marlin/Configuration.h', 'Marlin/Configuration_adv.h')
DEFINE = r'^(?P<indent>[ \t]*)(?P<comment>//[ \t]*)?#define[ \t]+{name}\b(?P<tail>[^\n]*)'

class ConfigurationError(ValueError):
    pass

def boolean(value):
    if isinstance(value, bool):
        return value
    value = str(value).strip().lower()
    if value in ('1', 'true', 'yes', 'on'):
        return True
    if value in ('0', 'false', 'no', 'off'):
        return False
    raise ConfigurationError(f'Invalid boolean {value!r}; use On/Off, true/false or Auto where supported.')

def choice(value):
    return None if str(value).lower() == 'auto' else boolean(value)

def model(root=ROOT):
    return json.loads((root / 'buildroot/share/e3v3se/build_profiles.json').read_text())

def snapshots(root):
    return {f: (root / f).read_text() for f in FILES}

def config_hash(root):
    return {f: hashlib.sha256((root / f).read_bytes()).hexdigest() for f in FILES}

def find(texts, name):
    pattern = re.compile(DEFINE.format(name=re.escape(name)), re.M)
    for f, text in texts.items():
        match = pattern.search(text)
        if match:
            return f, match
    return None, None

def state(texts, name):
    _, match = find(texts, name)
    if not match or match['comment']:
        return False
    value = re.split(r'//|/\*', match['tail'])[0].strip()
    return value not in ('0', '0x0', 'false')

def write_state(texts, name, enabled):
    f, match = find(texts, name)
    if match is None:
        if enabled:
            raise ConfigurationError(f'{name}=On is unavailable in this source configuration; select Off or a supporting branch.')
        return
    tail = match['tail']
    if enabled:
        tail = re.sub(r'^\s+(?:0|0x0|false)(?=\s*(?://|/\*|$))', '', tail)
    replacement = f"{match['indent']}{'' if enabled else '//'}#define {name}{tail}"
    texts[f] = texts[f][:match.start()] + replacement + texts[f][match.end():]

def schema(m):
    target = m['targets'][m['target']]
    inputs = dict(target['inputs'])
    for name, spec in m['new_inputs'].items():
        if name in ('aura', 'aura_diagnostics') and not target['aura_supported']:
            continue
        inputs[name] = spec
    return inputs

def resolve(root=ROOT, profile=None, requested=None, inputs=None, environment=None):
    m = model(root)
    target_name = m['target']
    target = m['targets'][target_name]
    texts = snapshots(root)
    _, board = find(texts, 'MOTHERBOARD')
    active = (root / 'buildroot/share/e3v3se/active_profile').read_text().strip()
    if board is None or re.split(r'//|/\*', board['tail'])[0].strip() != target['motherboard'] or active != target['active_profile']:
        raise ConfigurationError(f'{target_name}: board/profile differs from the selected branch; use its matching source and environment.')
    if inputs is not None and not isinstance(inputs, dict):
        raise ConfigurationError('Workflow inputs must be a JSON object keyed by existing option names.')
    supplied = dict(inputs or {})
    allowed = schema(m)
    for name in supplied:
        if name not in allowed:
            raise ConfigurationError(f'Workflow option {name!r} is unavailable on {target_name}; use a supporting branch.')
    selected = supplied.get('build_profile', profile or m['default_profile'])
    if profile and selected != profile:
        raise ConfigurationError(f'Conflicting build profiles: {profile} and {selected}.')
    if selected not in m['profiles']:
        raise ConfigurationError(f'Unknown build profile {selected!r}; choose Production, Diagnostic or Development.')
    environment = supplied.get('env', environment or target['environment'])
    if environment != target['environment']:
        raise ConfigurationError(f'{target_name} requires {target["environment"]}; requested {environment}.')
    explicit = {}
    origins = {}
    def put(name, value, origin):
        if value is None:
            return
        if name in explicit and explicit[name] != value:
            raise ConfigurationError(f'Conflicting selections for {name}: {origins[name]} versus {origin}.')
        explicit[name], origins[name] = value, origin
    for name, value in (requested or {}).items():
        if not re.fullmatch(r'[A-Z][A-Z0-9_]*', name):
            raise ConfigurationError(f'Invalid macro name {name!r}.')
        put(name, choice(value), 'explicit macro ' + name)
    for name, value in supplied.items():
        if name in ('env', 'build_profile'):
            continue
        spec = allowed[name]
        if spec['type'] == 'choice' and value not in spec['options']:
            raise ConfigurationError(f'{name}={value!r}: expected {spec["options"]}.')
        resolved_value = boolean(value) if spec['type'] == 'boolean' else choice(value)
        for macro in m['input_macros'][name]:
            put(macro, resolved_value, 'workflow ' + name)
    aura = explicit.get('AURA', state(texts, 'AURA'))
    if aura and not target['aura_supported']:
        raise ConfigurationError(f'AURA=On is unsupported on {target_name}; use C13 Pure, EVA01 or standalone SD. No C14/legacy port is validated.')
    wanted = {}
    for name, value in m['profiles'][selected].items():
        wanted[name] = aura if value == 'if_aura' else value
    wanted.update(target['fixed_macros'])
    wanted.update(explicit)
    def enabled(name):
        return wanted.get(name, state(texts, name))
    derived = []
    def require(name, value, reason):
        if name in explicit and explicit[name] != value:
            raise ConfigurationError(f'{name} explicitly {"On" if explicit[name] else "Off"} conflicts with {reason}; change that selection or disable the requiring feature.')
        previous = enabled(name)
        wanted[name] = value
        derived.append({'macro': name, 'value': value, 'reason': reason, 'changed': previous != value})
    if target['host_only']:
        for name in ('SDSUPPORT', 'POWER_LOSS_RECOVERY', 'DWIN_PLR_MENU', 'ONE_CLICK_PRINT'):
            if enabled(name):
                raise ConfigurationError(f'{name}=On requires SD; {target_name} is host-only.')
        for name, value in target['fixed_macros'].items():
            require(name, value, target_name + ' host protocol')
    if enabled('OCTOPRINT_FILE_BROWSER'):
        if target_name not in ('c13_pure_octoprint', 'c13_octorpint_cleanu_eva01', 'c14_pure_octoprint'):
            raise ConfigurationError('OCTOPRINT_FILE_BROWSER is supported only on C13/C14 Pure OctoPrint and EVA01; no SD+host browser port is included.')
        if not all(enabled(name) for name in ('OCTOPRINT_PLUGIN', 'M9001_DRAW_PROTOCOL', 'DWIN_RENDER_THUMBNAIL')) or enabled('SDSUPPORT'):
            raise ConfigurationError('OCTOPRINT_FILE_BROWSER requires the host-only M9001 v2 plugin/thumbnail configuration; preserve its dependencies or disable the browser.')
    if enabled('AURA_DIAGNOSTICS') and not aura:
        raise ConfigurationError('AURA_DIAGNOSTICS=On requires AURA=On on a supported C13 branch; use Off/Auto otherwise.')
    if aura:
        for name, value in [('FT_MOTION', True), ('NO_STANDARD_MOTION', False), ('LIN_ADVANCE', False), ('FTM_SHAPER_E', False), ('MONITOR_DRIVER_STATUS', False), ('TMC_DEBUG', True)]:
            require(name, value, 'the validated AURA configuration')
        for name in ('X_DRIVER_TYPE', 'Y_DRIVER_TYPE', 'Z_DRIVER_TYPE'):
            _, match = find(texts, name)
            if match is None or re.split(r'//|/\*', match['tail'])[0].strip() != 'TMC2208':
                raise ConfigurationError(f'AURA requires {name}=TMC2208 UART; restore the validated XYZ driver configuration.')
        _, match = find(texts, 'E0_DRIVER_TYPE')
        if match is None or re.split(r'//|/\*', match['tail'])[0].strip() not in ('TMC2208', 'TMC2208_STANDALONE'):
            raise ConfigurationError('AURA requires the validated E driver; restore TMC2208 or explicit TMC2208_STANDALONE.')
        for name, value in [('E0_DRIVER_TYPE', 'TMC2208_STANDALONE'), ('MULTISTEPPING_LIMIT', 1), ('EXPERIMENTAL_E_HIGH_NS', 2000), ('EXPERIMENTAL_E_LOW_NS', 2000), ('FTM_DIR_CHANGE_HOLD_E', True)]:
            derived.append({'macro': name, 'value': value, 'reason': 'existing AURA C++ policy (not a rewritten motion setting)'})
    if enabled('PINPUT_RESONANCE_EVENTS'):
        for name in ('FT_MOTION', 'RESONANCE_TEST', 'EMERGENCY_PARSER'):
            require(name, True, 'PINPUT_RESONANCE_EVENTS')
    if enabled('DWIN_SKEW_MENU'):
        require('SKEW_CORRECTION', True, 'DWIN_SKEW_MENU')
    if enabled('DWIN_PLR_MENU'):
        require('POWER_LOSS_RECOVERY', True, 'DWIN_PLR_MENU')
    if enabled('DWIN_INPUT_SHAPING_MENU') and enabled('FT_MOTION'):
        raise ConfigurationError('DWIN_INPUT_SHAPING_MENU=On is legacy M593 only and conflicts with FT_MOTION=On; turn the menu Off or FT Motion Off.')
    if enabled('DWIN_PRINT_DONE_SOUND'):
        require('DWIN_LCD_BEEP', True, 'DWIN_PRINT_DONE_SOUND')
    if enabled('PINPUT_RESONANCE_EVENTS') and find(texts, 'PINPUT_RESONANCE_EVENTS')[1] is None:
        raise ConfigurationError('Pinput host events are unavailable in this branch; use a supported OctoPrint variant.')
    for name, value in wanted.items():
        write_state(texts, name, value)
    return texts, {'schema_version': 1, 'target': target_name, 'board': target['board'], 'environment': environment, 'profile': selected, 'requested_inputs': supplied, 'requested_macros': requested or {}, 'profile_defaults': m['profiles'][selected], 'resolved_options': {name: state(texts, name) for name in sorted(set(wanted) | {n for names in m['input_macros'].values() for n in names})}, 'derived_dependencies': derived, 'resolution_status': 'Pass', 'source_config_before': config_hash(root)}

def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('options', nargs='*', help='Existing NAME=true|false interface; Auto inherits the preset.')
    p.add_argument('--profile', choices=('Production', 'Diagnostic', 'Development'))
    p.add_argument('--env')
    p.add_argument('--workflow-inputs-env')
    p.add_argument('--inputs-json', type=Path)
    p.add_argument('--output', type=Path, default=ROOT / '.e3v3se-build/request.json')
    p.add_argument('--dry-run', action='store_true')
    a = p.parse_args(argv)
    try:
        requested = {}
        for arg in a.options:
            name, sep, value = arg.partition('=')
            if not sep or name in requested:
                raise ConfigurationError(f'Invalid or duplicate option {arg!r}; expected NAME=On|Off|Auto.')
            requested[name] = value
        inputs = json.loads(a.inputs_json.read_text()) if a.inputs_json else json.loads(os.environ[a.workflow_inputs_env]) if a.workflow_inputs_env else None
        texts, result = resolve(profile=a.profile, requested=requested, inputs=inputs, environment=a.env)
        if not a.dry_run:
            for name, text in texts.items():
                (ROOT / name).write_text(text)
        result['source_config_after'] = {name: hashlib.sha256(text.encode()).hexdigest() for name, text in texts.items()}
        a.output.parent.mkdir(parents=True, exist_ok=True)
        a.output.write_text(json.dumps(result, indent=2) + '\n')
        print(json.dumps(result, indent=2))
        return 0
    except (ConfigurationError, KeyError, TypeError, json.JSONDecodeError) as exc:
        report = ROOT / '.e3v3se-build'
        for old in ('manifest.json', 'summary.md'):
            (report / old).unlink(missing_ok=True)
        if (report / 'firmware').exists():
            for old in (report / 'firmware').iterdir():
                if old.is_file():
                    old.unlink()
        result = {'resolution_status': 'Blocked', 'error': str(exc)}
        a.output.parent.mkdir(parents=True, exist_ok=True)
        a.output.write_text(json.dumps(result, indent=2) + '\n')
        print('CONFIGURATION BLOCKED: ' + str(exc), file=sys.stderr)
        return 2

if __name__ == '__main__':
    sys.exit(main())
