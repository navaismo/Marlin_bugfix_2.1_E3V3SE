#!/usr/bin/env python3
"""Portable resolver/eligibility regression for the current product branch (no PlatformIO needed)."""
from pathlib import Path
import json
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'buildroot/share/e3v3se'))
import build_config as config
import build_artifacts as artifacts

class BuildProfiles(unittest.TestCase):
    def setUp(self):
        self.model = config.model(ROOT)
        self.target = self.model['targets'][self.model['target']]

    def test_profiles_and_explicit_override(self):
        for profile in self.model['profiles']:
            for aura in ([False, True] if self.target['aura_supported'] else [False]):
                _, result = config.resolve(ROOT, profile, {'AURA': aura})
                self.assertEqual(result['resolved_options']['AURA_DIAGNOSTICS'], profile == 'Diagnostic' and aura)
                self.assertFalse(result['resolved_options']['RESONANCE_TEST'])
                _, result = config.resolve(ROOT, profile, {'AURA': aura, 'DEBUG_LEVELING_FEATURE': False})
                self.assertFalse(result['resolved_options']['DEBUG_LEVELING_FEATURE'])
                if aura:
                    _, result = config.resolve(ROOT, profile, {'AURA': True, 'AURA_DIAGNOSTICS': False})
                    self.assertFalse(result['resolved_options']['AURA_DIAGNOSTICS'])

    def test_leveling_debug_is_manual_not_a_workflow_option(self):
        self.assertNotIn('leveling_debug', config.schema(self.model))
        self.assertNotIn('leveling_debug', self.model['input_macros'])
        for profile in self.model['profiles']:
            self.assertFalse(self.model['profiles'][profile]['DEBUG_LEVELING_FEATURE'])
            texts, result = config.resolve(ROOT, profile=profile)
            self.assertFalse(config.state(texts, 'DEBUG_LEVELING_FEATURE'))
            # Mesh visualization remains independently selectable without debug.
            texts, result = config.resolve(ROOT, profile=profile, inputs={'bed_level_visualizer': True})
            self.assertTrue(config.state(texts, 'BED_LEVEL_VISUALIZER'))
            self.assertFalse(config.state(texts, 'DEBUG_LEVELING_FEATURE'))
        for value in ('Auto', 'On', 'Off', True, False):
            with self.assertRaises(config.ConfigurationError):
                config.resolve(ROOT, inputs={'leveling_debug': value})
        # The upstream source macro remains available for manual development.
        texts = config.snapshots(ROOT)
        config.write_state(texts, 'DEBUG_LEVELING_FEATURE', True)
        self.assertTrue(config.state(texts, 'DEBUG_LEVELING_FEATURE'))

    def test_conflicts_and_atomic_rejection(self):
        before = config.config_hash(ROOT)
        invalid = [{'AURA': True, 'FT_MOTION': False}, {'AURA': True, 'LIN_ADVANCE': True}, {'AURA': True, 'MONITOR_DRIVER_STATUS': True}, {'AURA': True, 'TMC_DEBUG': False}, {'AURA_DIAGNOSTICS': True, 'AURA': False}, {'DWIN_INPUT_SHAPING_MENU': True, 'FT_MOTION': True}, {'DWIN_SKEW_MENU': True, 'SKEW_CORRECTION': False}, {'BOGUS_FEATURE': True}]
        if not self.target['aura_supported']:
            invalid.append({'AURA': True})
        if self.target['host_only']:
            invalid.extend({n: True} for n in ('SDSUPPORT', 'POWER_LOSS_RECOVERY', 'ONE_CLICK_PRINT'))
        for request in invalid:
            with self.subTest(request=request), self.assertRaises(config.ConfigurationError):
                config.resolve(ROOT, requested=request)
        self.assertEqual(before, config.config_hash(ROOT))

    def test_independent_optional_menus(self):
        for name in ('DWIN_DIMM_MENU', 'DWIN_CUSTOM_EXTRUDE', 'BED_LEVEL_VISUALIZER', 'EXTRA_PREHEAT_LABELS'):
            for value in (False, True):
                _, result = config.resolve(ROOT, requested={name: value})
                self.assertEqual(result['resolved_options'][name], value)
        _, result = config.resolve(ROOT, requested={'DWIN_SKEW_MENU': True})
        self.assertTrue(result['resolved_options']['SKEW_CORRECTION'])
        _, result = config.resolve(ROOT, requested={'FT_MOTION': False, 'DWIN_INPUT_SHAPING_MENU': True})
        self.assertTrue(result['resolved_options']['DWIN_INPUT_SHAPING_MENU'])

    def test_host_browser_is_pure_eva_opt_in(self):
        supported = ('c13_pure_octoprint', 'c13_octorpint_cleanu_eva01', 'c14_pure_octoprint')
        for name, target in self.model['targets'].items():
            self.assertEqual('octoprint_file_browser' in target['inputs'], name in supported)
            if name in supported:
                self.assertFalse(target['inputs']['octoprint_file_browser']['default'])
        if self.model['target'] not in supported:
            with self.assertRaises(config.ConfigurationError):
                config.resolve(ROOT, requested={'OCTOPRINT_FILE_BROWSER': True})
            return
        self.assertFalse(config.state(config.snapshots(ROOT), 'OCTOPRINT_FILE_BROWSER'))
        for profile in self.model['profiles']:
            for value in (None, False, True):
                inputs = {} if value is None else {'octoprint_file_browser': value}
                texts, result = config.resolve(ROOT, profile=profile, inputs=inputs)
                self.assertEqual(config.state(texts, 'OCTOPRINT_FILE_BROWSER'), bool(value))
                self.assertEqual(result['resolved_options']['OCTOPRINT_FILE_BROWSER'], bool(value))
        for dependency in ('OCTOPRINT_PLUGIN', 'M9001_DRAW_PROTOCOL', 'DWIN_RENDER_THUMBNAIL'):
            with self.assertRaises(config.ConfigurationError):
                config.resolve(ROOT, requested={'OCTOPRINT_FILE_BROWSER': True, dependency: False})

    def test_legacy_boolean_and_new_choice_interface(self):
        _, first = config.resolve(ROOT, requested={'DWIN_DIMM_MENU': 'false'})
        _, second = config.resolve(ROOT, inputs={'dwin_dimm_menu': False})
        self.assertEqual(first['resolved_options'], second['resolved_options'])
        with self.assertRaises(config.ConfigurationError):
            config.resolve(ROOT, inputs={'dwin_dimm_menu': True}, requested={'DWIN_DIMM_MENU': False})
        with self.assertRaises(config.ConfigurationError):
            config.resolve(ROOT, inputs={'driver_debug': 'Maybe'})
        with self.assertRaises(config.ConfigurationError):
            config.resolve(ROOT, inputs={'dwin_dimm_menu': 'Auto'})
        self.assertLessEqual(len(config.schema(self.model)), 25)
        subprocess.run([sys.executable, 'buildroot/share/e3v3se/build_workflow.py', '--check'], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)

    def test_macro_evidence_does_not_guess_cpp_expansion(self):
        macros = {'AURA': '', 'STEPS': '{80,80,400,TERN(AURA,433.57,715.12)}', 'DETAILED': 'SHORT', 'SHORT': '"branch-name"'}
        self.assertEqual(artifacts.expand(macros['STEPS'], macros), macros['STEPS'])
        self.assertEqual(artifacts.expand('DETAILED', macros), '"branch-name"')

    def test_linked_section_accounting_and_immutable_limits(self):
        usage = artifacts.linked_usage('.text 200 0\n.rodata 10 200\n.data 4 210\n.bss 8 300\n.debug_info 99999 0\n')
        self.assertEqual((usage['flash'], usage['ram']), (214, 12))
        if self.target['board'] == 'C13':
            self.assertTrue(artifacts.budget({'flash': 241172, 'ram': 26214}, self.target, self.model)['eligible'])
            self.assertFalse(artifacts.budget({'flash': 241173, 'ram': 26214}, self.target, self.model)['eligible'])
            self.assertFalse(artifacts.budget({'flash': 241172, 'ram': 26215}, self.target, self.model)['eligible'])
        else:
            self.assertIsNone(artifacts.budget(usage, self.target, self.model)['limits'])

if __name__ == '__main__':
    unittest.main(verbosity=2)
