#!/usr/bin/env python3
"""Validate the two actual ARM builds and archive their compiled configuration."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
from elftools.elf.elffile import ELFFile

p = argparse.ArgumentParser()
p.add_argument('artifacts', type=Path)
a = p.parse_args()
b = a.artifacts.resolve()
tools = b / 'pio-core/packages/toolchain-gccarmnoneeabi/bin'
checks = {}
commands_run = []

def run(cmd, cwd):
    commands_run.append({'command': [str(s) for s in cmd], 'cwd': str(cwd)})
    r = subprocess.run([str(s) for s in cmd], cwd=cwd, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(r.stderr[-6000:])
    return r.stdout

def compile_flags(entry):
    args, skip = [], False
    for s in entry['arguments'][1:]:
        if skip:
            skip = False
            continue
        if s in ('-o', '-MF', '-MT', '-MQ'):
            skip = True
        elif s in ('-c', '-MMD', '-MD', '-MP') or s == entry['file']:
            continue
        else:
            args.append(s)
    return [entry['arguments'][0], *args]

keys = ['dedge_x','dedge_y','dedge_z','dedge_e','uart_e','tmc_e',
        'minimum_pulse_ns','pre_dir_ns','post_dir_ns','maximum_driver_rate',
        'hold_e','ft_motion','standard_motion','ft_pressure','tmc_debug',
        'monitor','stop_on_error','current_step_down','watchdog','baud',
        'timer_rate','ft_fs','ft_buffer','e_steps_x100','e_feed_x100',
        'pulse_high_ns','pulse_low_ns','estimated_isr_rate_1x','multistepping_limit',
        'current_x','current_y','current_z','microsteps_x','microsteps_y','microsteps_z',
        'hold_x_x100','hold_y_x100','hold_z_x100','interpolate',
        'hybrid_x','hybrid_y','hybrid_z','ft_default','ft_e_shaper', 'lin_advance']
expressions = ['AXIS_HAS_DEDGE(X)','AXIS_HAS_DEDGE(Y)','AXIS_HAS_DEDGE(Z)','AXIS_HAS_DEDGE(E0)',
              'AXIS_HAS_UART(E0)','ENABLED(E0_IS_TRINAMIC)','MINIMUM_STEPPER_PULSE_NS',
              'MINIMUM_STEPPER_PRE_DIR_DELAY','MINIMUM_STEPPER_POST_DIR_DELAY','MAXIMUM_STEPPER_RATE',
              'ENABLED(FTM_DIR_CHANGE_HOLD_E)','ENABLED(FT_MOTION)','HAS_STANDARD_MOTION','FTM_HAS_LIN_ADVANCE',
              'ENABLED(TMC_DEBUG)','ENABLED(MONITOR_DRIVER_STATUS)','ENABLED(STOP_ON_ERROR)','CURRENT_STEP_DOWN',
              'ENABLED(USE_WATCHDOG)','TMC_BAUD_RATE','STEPPER_TIMER_RATE','FTM_FS','FTM_BUFFER_SIZE',
              'uint32_t(default_steps[3]*100)','uint32_t(default_feed[3]*100)',
              '_min_pulse_high_ns','_min_pulse_low_ns','max_step_isr_frequency_1x','MULTISTEPPING_LIMIT',
              'X_CURRENT','Y_CURRENT','Z_CURRENT','X_MICROSTEPS','Y_MICROSTEPS','Z_MICROSTEPS',
              'uint32_t(X_HOLD_MULTIPLIER*100)','uint32_t(Y_HOLD_MULTIPLIER*100)','uint32_t(Z_HOLD_MULTIPLIER*100)',
              'INTERPOLATE','X_HYBRID_THRESHOLD','Y_HYBRID_THRESHOLD','Z_HYBRID_THRESHOLD',
              'ENABLED(FTM_IS_DEFAULT_MOTION)','ENABLED(FTM_SHAPER_E)','ENABLED(LIN_ADVANCE)']
assert len(keys) == len(expressions)

for label, folder in [('baseline','baseline'),('candidate','standalone')]:
    out, root = b / label, b / 'sources' / folder
    db = json.loads((out / 'compile-commands.json').read_text())
    entry = next(e for e in db if e['file'] == 'Marlin/src/module/stepper.cpp')
    flags = compile_flags(entry)
    probe = out / 'compiled-config.cpp'
    probe.write_text('#include "' + str(root/'Marlin/src/module/stepper.h') + '"\n'
                     '#ifndef CURRENT_STEP_DOWN\n#define CURRENT_STEP_DOWN 0\n#endif\n'
                     'constexpr float default_steps[]=DEFAULT_AXIS_STEPS_PER_UNIT;\n'
                     'constexpr float default_feed[]=DEFAULT_MAX_FEEDRATE;\n'
                     'extern "C" __attribute__((used,section(".tmc_probe"))) const uint32_t tmc_values[]={'
                     + ','.join(expressions) + '};\n')
    obj = out / 'compiled-config.o'
    run([*flags, '-c', probe, '-o', obj], root)
    with obj.open('rb') as f:
        data = ELFFile(f).get_section_by_name('.tmc_probe').data()
    values = dict(zip(keys, struct.unpack('<' + 'I'*len(keys), data)))
    (out / 'compiled-config.json').write_text(json.dumps(values, indent=2)+'\n')
    macros = run([*flags, '-E', '-dM', probe], root)
    (out/'compiled-macros.txt').write_text(macros)
    runout = run([*flags, '-E', '-P', entry['file']], root)
    (out/'stepper-preprocessed.cpp').write_text(runout)
    # Compile a retained instance so DWARF includes the complete ARM layout.
    entry = next(e for e in db if e['file']=='Marlin/src/module/settings.cpp')
    flags = compile_flags(entry)
    source = (root/entry['file']).read_text()
    obj = out/'eeprom-layout.o'
    probe = out/'eeprom-layout.cpp'
    probe.write_text(source+'\n__attribute__((used)) volatile SettingsData tmc_eeprom_layout;\n')
    extra = ['-I'+str(root/'Marlin/src/module'),'-fno-lto']
    run([*flags,*extra,'-c',probe,'-o',obj],root)
    layouts = []
    with obj.open('rb') as f:
        for cu in ELFFile(f).get_dwarf_info().iter_CUs():
            for die in cu.iter_DIEs():
                at = die.attributes
                if die.tag=='DW_TAG_structure_type' and at.get('DW_AT_name') and at['DW_AT_name'].value==b'SettingsDataStruct' and 'DW_AT_byte_size' in at:
                    layouts.append({'size':at['DW_AT_byte_size'].value,'fields':[
                        [d.attributes['DW_AT_name'].value.decode(),d.attributes['DW_AT_data_member_location'].value]
                        for d in die.iter_children() if d.tag=='DW_TAG_member']})
    assert len(layouts)==1, len(layouts)
    trace = '\n#undef EEPROM_WRITE\n#undef EEPROM_READ\n#undef EEPROM_READ_ALWAYS\n'
    trace += '#define EEPROM_WRITE(...) TMC_WRITE_TRACE(#__VA_ARGS__)\n#define EEPROM_READ(...) TMC_READ_TRACE(#__VA_ARGS__)\n#define EEPROM_READ_ALWAYS(...) TMC_ALWAYS_TRACE(#__VA_ARGS__)\n'
    pos=source.index('bool MarlinSettings::save()')
    probe.write_text(source[:pos]+trace+source[pos:])
    pp=run([*flags,*extra,'-E','-P',probe],root)
    layout=layouts[0]
    layout['serialization']=re.findall(r'TMC_(?:WRITE|READ|ALWAYS)_TRACE\(".*?"\)',pp)
    layout['version']=re.search(r'#define EEPROM_VERSION "([^"]+)"',source)[1]
    (out/'eeprom-layout.json').write_text(json.dumps(layout,indent=2)+'\n')
    elf=next(out.glob('*.elf'))
    nm=run([tools/'arm-none-eabi-nm','-S','-C',elf],root)
    dis=run([tools/'arm-none-eabi-objdump','-d','-C',elf],root)
    (out/'symbols.txt').write_text(nm)
    (out/'disassembly.txt').write_text(dis)
    selected=[]
    for title, pattern in [('timer',r'_GLOBAL__sub_I__[^\n]*CrealityTMCSerial[^\n]*'),('baud',r'tmc_serial_begin\(\)'),('watchdog',r'MarlinHAL::watchdog_init\(\)'),('startup',r'SystemInit'),('ft_pulses',r'Stepper::ftMotion_stepper\(\)')]:
        m=re.search(r'^([0-9a-f]+ <'+pattern+r'>:\n.*?)(?=\n[0-9a-f]+ <|\Z)',dis,re.M|re.S)
        assert m,title
        text=m[1];selected.append(text)
        if title=='timer':assert '40001400' in text
        if title=='baud':assert text.count('#19200')==(4 if label=='baseline' else 3)
        if title=='watchdog':assert 'IWatchdogClass::begin' in text and '003d0900' in text
        if title=='startup':assert '08007000' in text and 'e000ed00' in text
    (out/'selected-disassembly.txt').write_text('\n\n'.join(selected))
    assert 'SoftwareSerial::timer' not in nm
    assert 'monitor_tmc_driver' not in nm
    assert ('stepperE0' in nm)==(label=='baseline')
    with elf.open('rb') as f:
        e=ELFFile(f); assert e.get_section_by_name('.isr_vector')['sh_addr']==0x08007000
    checks[label]={'compiled':values,'eeprom':layout,'no_periodic_monitor':True,
                   'uart_objects':4 if label=='baseline' else 3,'bootloader':'0x08007000'}

old,new=checks['baseline']['compiled'],checks['candidate']['compiled']
delta={k:[old[k],new[k]] for k in old if old[k]!=new[k]}
assert set(delta)=={'dedge_e','uart_e','tmc_e'},delta
assert checks['baseline']['eeprom']==checks['candidate']['eeprom']
assert new['e_steps_x100']==71512 and new['baud']==19200
assert new['hold_e']==new['standard_motion']==new['ft_motion']==new['ft_pressure']==new['watchdog']==1
assert new['monitor']==new['stop_on_error']==new['current_step_down']==0
for path in ['Marlin/src/e3v3se/CrealityTMCSerial.cpp','Marlin/src/e3v3se/CrealityTMCSerial.h',
             'Marlin/src/module/stepper.cpp','Marlin/src/module/ft_motion.cpp','Marlin/src/module/settings.cpp']:
    assert (b/'sources/baseline'/path).read_bytes()==(b/'sources/standalone'/path).read_bytes(),path
(b/'evidence/compiled-comparison.json').write_text(json.dumps({'variants':checks,'derived_delta':delta,'motion_engine_sources_unchanged':True},indent=2)+'\n')
(b/'evidence/validation-commands.json').write_text(json.dumps(commands_run,indent=2)+'\n')
print('PASS: both ARM ELFs, mixed stepping flags, unchanged timings, EEPROM layout and serialization; no E UART object or periodic monitor in candidate.')
print('Derived changes:',delta,'EEPROM:',checks['candidate']['eeprom']['size'],'bytes')
