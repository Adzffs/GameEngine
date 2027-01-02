"""Synthetic acceptance summaries, not production execution evidence."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import check_review_pair as check

COMMIT, TREE = 'a' * 40, 'b' * 40


def receipt(client):
    names = check.REQUIRED_TESTS | check.STORY_TESTS | (check.CLIENT_REQUIRED_TESTS if client else set())
    count = len(names)
    result = {'commit': COMMIT, 'tree': TREE, 'status': 'commands_passed', 'test_jobs': 1,
              'scope': 'all registered tests; SDL dummy drivers' if client else 'headless only',
              'required_tests': sorted(names), 'missing_required': [],
              'registered_all' if client else 'registered_headless': count,
              'ctest_reported': count, 'ctest_passed': count, 'ctest_nonpassing': [],
              'steps': [{'name': name, 'exit_code': 0, 'log': name + '.log'} for name in sorted(check.STEPS)],
              'python_tests': {'discovered': 4, 'run': 4, 'successful': 4, 'all_discovered_passed': True,
                               **dict.fromkeys(check.NONPASSING, 0),
                               'nonpassing_details': {k: [] for k in check.NONPASSING}}}
    if client:
        result['sdl_environment'] = {'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'}
    return result


class ReviewPairTests(unittest.TestCase):
    def test_matching_pair_is_not_release_approval(self):
        result = check.check_pair(receipt(True), receipt(False), COMMIT, TREE)
        self.assertTrue(result['summary_checks_passed'])
        self.assertFalse(result['release_approved'])

    def test_mismatched_pins_and_swapped_scope(self):
        for key in ('commit', 'tree'):
            with self.subTest(key=key):
                other = receipt(False)
                other[key] = 'c' * 40
                self.assertFalse(check.check_pair(receipt(True), other, COMMIT, TREE)['summary_checks_passed'])
        self.assertFalse(check.check_pair(receipt(False), receipt(True), COMMIT, TREE)['summary_checks_passed'])
        with self.assertRaises(ValueError):
            check.check_pair(receipt(True), receipt(False), 'a', TREE)

    def test_runner_pass_is_not_sufficient(self):
        for changes in ({'test_jobs': 2}, {'test_jobs': True}, {'status': 'failed'},
                        {'missing_required': ['a']}, {'ctest_passed': 1}, {'ctest_nonpassing': ['a']},
                        {'steps': []}, {'sdl_environment': {}}, {'required_tests': []}):
            with self.subTest(changes=changes):
                client = receipt(True)
                client.update(changes)
                self.assertFalse(check.check_pair(client, receipt(False), COMMIT, TREE)['summary_checks_passed'])
        client = receipt(True)
        client['steps'][0]['exit_code'] = 1
        self.assertFalse(check.check_pair(client, receipt(False), COMMIT, TREE)['summary_checks_passed'])

    def test_required_story_registration_and_python_details(self):
        headless = receipt(False)
        headless['required_tests'].remove('QuestDialogueIntegrationTests')
        self.assertFalse(check.check_pair(receipt(True), headless, COMMIT, TREE)['summary_checks_passed'])
        for changes in ({'skipped': 1}, {'all_discovered_passed': False}, {'successful': 3},
                        {'nonpassing_details': {}}, {'discovered': True}):
            with self.subTest(changes=changes):
                headless = receipt(False)
                headless['python_tests'].update(changes)
                self.assertFalse(check.check_pair(receipt(True), headless, COMMIT, TREE)['summary_checks_passed'])

    def test_latest_candidate_registrations_are_mandatory_in_both_scopes(self):
        for name in ('GameLaunchOptionsTests', 'StarterRegionTests',
                     'InventoryTransactionTests', 'RewardTableTests',
                     'AudioAssetChecks', 'WorldArtAssetChecks'):
            for client in (True, False):
                with self.subTest(name=name, client=client):
                    data = receipt(client)
                    self.assertIn(name, data['required_tests'])
                    data['required_tests'].remove(name)
                    count = len(data['required_tests'])
                    data.update(ctest_reported=count, ctest_passed=count)
                    data['registered_all' if client else 'registered_headless'] = count
                    self.assertIn('Missing or invalid mandatory test names',
                                  check.check_receipt(data, COMMIT, TREE, client=client))

    def test_client_only_mandatory_name_rejected_in_headless_summary(self):
        data = receipt(False)
        data['required_tests'].append('AudioPlaybackTests')
        count = len(data['required_tests'])
        data.update(registered_headless=count, ctest_reported=count, ctest_passed=count)
        self.assertIn('Client-only mandatory tests in headless receipt',
                      check.check_receipt(data, COMMIT, TREE, client=False))

    def test_matching_headless_inventories_cannot_include_client_only_test(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            paths = []
            for scope in ('client', 'headless'):
                folder = root / scope
                folder.mkdir()
                paths.append(folder / 'receipt.json')
                entries = [{'name': name, 'properties': [{'name': 'LABELS', 'value': ['headless']}]}
                           for name in sorted(check.REQUIRED_TESTS | check.STORY_TESTS)]
                if scope == 'client':
                    entries.append({'name': 'AudioPlaybackTests', 'properties': [
                        {'name': 'LABELS', 'value': ['client']}]})
                (folder / 'inventory.log').write_text(json.dumps({'tests': entries}), encoding='utf-8')
            self.assertEqual(check.check_inventory_pair(*paths), [])
            for path in paths:
                inventory = path.parent / 'inventory.log'
                data = json.loads(inventory.read_text(encoding='utf-8'))
                data['tests'] = [entry for entry in data['tests'] if entry['name'] != 'AudioPlaybackTests']
                data['tests'].append({'name': 'AudioPlaybackTests', 'properties': [
                    {'name': 'LABELS', 'value': ['headless']}]})
                inventory.write_text(json.dumps(data), encoding='utf-8')
            self.assertEqual(check.check_inventory_pair(*paths),
                             ['Client-only tests in headless inventory: AudioPlaybackTests'])

    def test_paired_python_discovery_counts(self):
        for client_count, headless_count in ((4, 4), (4, 5), (5, 4)):
            with self.subTest(client=client_count, headless=headless_count):
                client, headless = receipt(True), receipt(False)
                for data, count in ((client, client_count), (headless, headless_count)):
                    data['python_tests'].update(discovered=count, run=count, successful=count)
                self.assertEqual(check.check_receipt(client, COMMIT, TREE, client=True), [])
                self.assertEqual(check.check_receipt(headless, COMMIT, TREE, client=False), [])
                result = check.check_pair(client, headless, COMMIT, TREE)
                self.assertEqual(result['summary_checks_passed'], client_count == headless_count)
                self.assertFalse(result['release_approved'])
                if client_count != headless_count:
                    self.assertIn('Python discovery counts differ', result['issues']['pair'][0])

    def test_malformed_receipts_and_cli(self):
        self.assertFalse(check.check_pair([], None, COMMIT, TREE)['summary_checks_passed'])
        with tempfile.TemporaryDirectory() as temp:
            client, headless = Path(temp) / 'client.json', Path(temp) / 'headless.json'
            client.write_text(json.dumps(receipt(True)), encoding='utf-8')
            headless.write_text(json.dumps(receipt(False)), encoding='utf-8')
            command = [sys.executable, str(Path(check.__file__)), str(client), str(headless), COMMIT, TREE]
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertFalse(json.loads(result.stdout)['release_approved'])
            headless.write_text('{"commit":"a","commit":"b"}', encoding='utf-8')
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 1)
            self.assertIn('Duplicate receipt field', result.stderr)


    def test_adjacent_artifacts(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            paths = []
            for client in (True, False):
                folder = root / ('client' if client else 'headless')
                folder.mkdir()
                data = receipt(client)
                path = folder / 'receipt.json'
                path.write_text(json.dumps(data), encoding='utf-8')
                paths.append(path)
                for step in data['steps']:
                    (folder / step['log']).touch()
                names = data['required_tests']
                core = check.REQUIRED_TESTS | check.STORY_TESTS
                entries = [{'name': n, 'properties': [{'name': 'LABELS',
                            'value': ['headless' if n in core else 'client']}]} for n in names]
                (folder / 'inventory.log').write_text(json.dumps({'tests': entries}), encoding='utf-8')
                suite = ET.Element('testsuite', tests=str(len(names)), failures='0',
                                   disabled='0', skipped='0')
                for name in names:
                    ET.SubElement(suite, 'testcase', name=name, status='run')
                ET.ElementTree(suite).write(folder / 'ctest.junit.xml', encoding='utf-8')
                (folder / 'python-tests.json').write_text(json.dumps(data['python_tests']), encoding='utf-8')
            command = [sys.executable, str(Path(check.__file__)), *map(str, paths), COMMIT, TREE, '--verify-artifacts']
            def run(expected):
                result = subprocess.run(command, capture_output=True, text=True)
                self.assertEqual(result.returncode, 0 if expected else 1, result.stderr)
                parsed = json.loads(result.stdout)
                self.assertTrue(parsed['summary_checks_passed'])
                self.assertEqual(parsed['artifact_checks_passed'], expected)
                self.assertFalse(parsed['release_approved'])
                return parsed['artifact_issues']
            run(True)
            build_log = paths[1].parent / 'build.log'
            build_log.unlink()
            self.assertIn('Missing or nonregular command log: build.log', run(False)['headless'])
            build_log.touch()
            original_receipt = paths[1].read_text(encoding='utf-8')
            changed = json.loads(original_receipt)
            next(s for s in changed['steps'] if s['name'] == 'build')['log'] = '../build.log'
            paths[1].write_text(json.dumps(changed), encoding='utf-8')
            self.assertIn('Unexpected command log reference: build', run(False)['headless'])
            paths[1].write_text(original_receipt, encoding='utf-8')
            run(True)
            client_inventory = paths[0].parent / 'inventory.log'
            saved = client_inventory.read_text(encoding='utf-8')
            data = json.loads(saved)
            extra = next(t for t in data['tests'] if t['properties'][0]['value'] == ['client'])
            extra['properties'][0]['value'] = ['headless']
            client_inventory.write_text(json.dumps(data), encoding='utf-8')
            self.assertIn('Headless registrations differ', run(False)['pair'][0])
            client_inventory.write_text(saved, encoding='utf-8')
            folder = paths[1].parent
            inventory = folder / 'inventory.log'
            saved = inventory.read_text(encoding='utf-8')
            data = json.loads(saved)
            for labels in (['client'], 'headless'):
                data['tests'][0]['properties'][0]['value'] = labels
                inventory.write_text(json.dumps(data), encoding='utf-8')
                self.assertTrue(run(False)['pair'])
            inventory.write_text(saved, encoding='utf-8')
            for filename in ('inventory.log', 'ctest.junit.xml', 'python-tests.json'):
                with self.subTest(missing=filename):
                    path = folder / filename
                    saved = path.read_bytes()
                    path.unlink()
                    self.assertTrue(run(False)['headless'])
                    path.write_bytes(saved)
            inventory = folder / 'inventory.log'
            original = inventory.read_text(encoding='utf-8')
            data = json.loads(original)
            data['tests'][0]['name'] = 'SubstituteTest'
            inventory.write_text(json.dumps(data), encoding='utf-8')
            self.assertIn('claimed registrations', run(False)['headless'][0])
            data['tests'][0]['name'] = data['tests'][1]['name']
            inventory.write_text(json.dumps(data), encoding='utf-8')
            self.assertIn('Duplicate CTest', run(False)['headless'][0])
            inventory.write_text(original, encoding='utf-8')
            junit = folder / 'ctest.junit.xml'
            original = junit.read_bytes()
            # Keep every testcase passing while contradicting the suite totals.
            for field, invalid in (('tests', '0'), ('failures', '1'), ('disabled', '1'),
                                   ('skipped', '1'), ('errors', '1'), ('tests', None),
                                   ('failures', None), ('disabled', None), ('skipped', None),
                                   ('tests', 'invalid')):
                with self.subTest(junit_total=field, invalid=invalid):
                    suite = ET.fromstring(original)
                    if invalid is None:
                        del suite.attrib[field]
                    else:
                        suite.set(field, invalid)
                    ET.ElementTree(suite).write(junit, encoding='utf-8')
                    self.assertIn(f'CTest JUnit suite total {field}', run(False)['headless'][0])
            suite = ET.fromstring(original)
            suite.set('errors', '0')
            ET.ElementTree(suite).write(junit, encoding='utf-8')
            run(True)
            junit.write_bytes(original)
            suite = ET.parse(junit).getroot()
            ET.SubElement(suite[0], 'failure')
            ET.ElementTree(suite).write(junit, encoding='utf-8')
            self.assertIn('outcomes differ', run(False)['headless'][0])
            suite = ET.fromstring(original)
            suite.tag = 'unexpected'
            ET.ElementTree(suite).write(junit, encoding='utf-8')
            self.assertIn('Unexpected CTest JUnit root', run(False)['headless'][0])
            junit.write_text('<invalid', encoding='utf-8')
            self.assertTrue(run(False)['headless'])
            junit.write_bytes(original)
            python = folder / 'python-tests.json'
            data = json.loads(python.read_text(encoding='utf-8'))
            data['skipped'] = False  # not the integer zero recorded in the summary
            python.write_text(json.dumps(data), encoding='utf-8')
            self.assertIn('differs from receipt', run(False)['headless'][0])
            python.write_text('{"run":4,"run":4}', encoding='utf-8')
            self.assertIn('Duplicate receipt field', run(False)['headless'][0])

    def test_structured_evidence_rejects_nonregular_paths(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            data = receipt(False)
            for step in data['steps']:
                (folder / step['log']).touch()
            path = folder / 'receipt.json'
            path.write_text(json.dumps(data), encoding='utf-8')
            self.assertEqual(check.read_receipt(path), data)
            names = data['required_tests']
            (folder / 'inventory.log').write_text(json.dumps({
                'tests': [{'name': name} for name in names]}), encoding='utf-8')
            suite = ET.Element('testsuite', tests=str(len(names)), failures='0',
                                   disabled='0', skipped='0')
            for name in names:
                ET.SubElement(suite, 'testcase', name=name, status='run')
            ET.ElementTree(suite).write(folder / 'ctest.junit.xml', encoding='utf-8')
            (folder / 'python-tests.json').write_text(json.dumps(data['python_tests']), encoding='utf-8')
            self.assertEqual(check.check_artifacts(path, data, client=False), [])
            for name in ('receipt.json', 'inventory.log', 'ctest.junit.xml', 'python-tests.json'):
                with self.subTest(name=name):
                    entry = folder / name
                    foreign = folder / ('foreign-' + name)
                    entry.rename(foreign)
                    try:
                        entry.mkdir()
                        with self.assertRaisesRegex(ValueError, 'Nonregular evidence file'):
                            check.require_regular_file(entry)
                        entry.rmdir()
                        if hasattr(os, 'mkfifo'):
                            os.mkfifo(entry)
                            with self.assertRaisesRegex(ValueError, 'Nonregular evidence file'):
                                check.require_regular_file(entry)
                            entry.unlink()
                        try:
                            entry.symlink_to(foreign)
                        except (OSError, NotImplementedError):
                            continue  # Windows may not permit symlink creation.
                        if name == 'receipt.json':
                            with self.assertRaisesRegex(ValueError, 'Nonregular evidence file'):
                                check.read_receipt(entry)
                        else:
                            self.assertTrue(any('Nonregular evidence file' in error
                                                for error in check.check_artifacts(path, data, client=False)))
                    finally:
                        if entry.is_symlink():
                            entry.unlink()
                        foreign.rename(entry)
            self.assertEqual(check.check_artifacts(path, data, client=False), [])

    def test_command_log_presence_and_reference(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            data = receipt(False)
            for step in data['steps']:
                (folder / step['log']).touch()
            self.assertEqual(check.check_command_logs(folder, data), [])
            build = folder / 'build.log'
            build.unlink()
            self.assertIn('Missing or nonregular command log: build.log',
                          check.check_command_logs(folder, data))
            build.mkdir()
            self.assertIn('Missing or nonregular command log: build.log',
                          check.check_command_logs(folder, data))
            build.rmdir()
            build.touch()
            step = next(s for s in data['steps'] if s['name'] == 'build')
            for invalid in (None, '../build.log', 'ctest.log', '/tmp/build.log'):
                with self.subTest(invalid=invalid):
                    step['log'] = invalid
                    self.assertIn('Unexpected command log reference: build',
                                  check.check_command_logs(folder, data))
            step['log'] = 'build.log'
            data['steps'].append({'name': '../foreign', 'log': '../foreign.log'})
            self.assertIn('Unexpected command log reference: ../foreign',
                          check.check_command_logs(folder, data))
            data['steps'].pop()
            self.assertEqual(check.check_command_logs(folder, data), [])
            build.unlink()
            try:
                build.symlink_to(folder / 'ctest.log')
            except (OSError, NotImplementedError):
                return  # Symlink creation may be unavailable on Windows.
            self.assertIn('Missing or nonregular command log: build.log',
                          check.check_command_logs(folder, data))

    def test_artifacts_require_distinct_directories(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            client, headless = root / 'client.json', root / 'headless.json'
            client.write_text(json.dumps(receipt(True)), encoding='utf-8')
            headless.write_text(json.dumps(receipt(False)), encoding='utf-8')
            command = [sys.executable, str(Path(check.__file__)), str(client), str(headless),
                       COMMIT, TREE, '--verify-artifacts']
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 1, result.stderr)
            self.assertIn('distinct evidence directories', result.stdout)


if __name__ == '__main__':
    unittest.main()
