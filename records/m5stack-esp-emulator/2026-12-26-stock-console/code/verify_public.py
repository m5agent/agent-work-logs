#!/usr/bin/env python3
"""Check a standalone, redacted stock-UIFlow matrix. Does not authenticate to a service."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import json
import re
import sys


def digest(text):
    return sha256(text.encode('utf-8')).hexdigest()


def verify(path, prior=None, strict=False):
    data = path.read_bytes()
    assert len(data) <= 64 * 1024
    report = json.loads(data)
    if prior:
        assert sha256(prior.read_bytes()).hexdigest() == report['prior_attempts_sha256']
    sources = report['sources']
    for key, expected in report['shared_source_sha256'].items():
        assert digest(sources[key]) == expected
    outcomes = {'stock': set(), 'upload': set()}
    batches, sessions, receipts = report['batches'], report['sessions'], set()
    probes = Counter()
    digests = re.compile(r'[0-9a-f]{64}')
    for identity in report['runtimes']:
        assert re.fullmatch('[0-9a-f]{40}', identity['commit'])
        for name in ('binary_sha256', 'rom_sha256', 'service_patch_sha256'):
            assert digests.fullmatch(identity[name])
    for device, row in report['devices'].items():
        assert device not in report['unsupported']
        assert 0 <= row['runtime'] < len(report['runtimes'])
        for name in ('image_sha256', 'padded_sha256'):
            assert digests.fullmatch(row[name])
        for trial in row['trials']:
            tag = trial['batch']
            mode = batches[tag]['mode']
            if 'zip_sha256' in trial:
                receipt = trial['zip_sha256']
                assert digests.fullmatch(receipt) and receipt not in receipts
                receipts.add(receipt)
            probes[tag] += 1
            if trial['status'] != 'PASS':
                assert trial['failure']
                continue
            assert 'zip_sha256' in trial
            mpy, serial = trial['markers']
            nonce = re.fullmatch(r'MPY_([0-9a-f]{8}) 42', mpy)[1]
            assert serial == f'SERIAL_{nonce} 43'
            for key in ('run', 'write'):
                source = sources[key].replace('_N', '_' + nonce)
                target = 'source_sha256' if key == 'run' else 'write_sha256'
                if key == 'run' or target in trial:
                    assert digest(source) == trial[target]
            offsets = trial['offsets']
            assert len(offsets) == 5 and sorted(set(offsets)) == offsets
            assert all(isinstance(x, int) and x >= 0 for x in offsets)
            if 'serial_sha256' in trial:
                assert digests.fullmatch(trial['serial_sha256'])
            outcomes[mode].add(device)
    assert all(probes[name] == values['cases'] for name, values in batches.items())
    assert sum(probes.values()) == sessions['attempts']
    assert len(receipts) == sessions['manifest_verified_before_stop'] == sessions['stopped_purge_0_no_lease_no_flash']
    counts = {name: len(cases) for name, cases in outcomes.items()}
    assert counts == report['distinct_models']['passed']
    if strict:
        assert all(value == report['catalog_models'] for value in counts.values())
    print('Summary consistency verified', counts, 'ZIP digests', len(receipts))
    print('Raw ZIPs are private. This check verifies published fields and source digests only.')


if __name__ == '__main__':
    args = [Path(arg) for arg in sys.argv[1:] if arg != '--complete']
    verify(*args, strict='--complete' in sys.argv[1:])
