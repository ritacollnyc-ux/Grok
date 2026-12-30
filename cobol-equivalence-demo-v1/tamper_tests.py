#!/usr/bin/env python3
import json, shutil, subprocess, tempfile
from pathlib import Path

BASE = Path(__file__).resolve().parent
exe = BASE/"harness"/"harness"
claim = BASE/"claim"/"cobol_equivalence_claim_v1.json"
inputs = BASE/"inputs"/"fixed_inputs.txt"

def run(claim_path, inputs_path, cand="correct"):
    return subprocess.run([str(exe), str(claim_path), str(inputs_path), cand], text=True, capture_output=True)

passed = 0
with tempfile.TemporaryDirectory() as td:
    td = Path(td)
    changed = td/"claim.json"
    data = json.loads(claim.read_text())
    data["composition"]["predicate"]["threshold"] = 99999
    changed.write_text(json.dumps(data, indent=2) + "\n")
    r = run(changed, inputs)
    assert r.returncode == 2, r.stdout
    assert "claim_hash_check: REJECT" in r.stdout
    assert "overall: REJECT" in r.stdout
    assert "candidates were not run" in r.stdout
    print("PASS (rejected) [changed claim]: claim_hash_check REJECT")
    passed += 1

    changed_in = td/"inputs.txt"
    changed_in.write_text(inputs.read_text().replace("IN-04 100000 1 0", "IN-04 100000 1 1"))
    r = run(claim, changed_in)
    assert r.returncode == 2, r.stdout
    assert "fixed_inputs_hash_check: REJECT" in r.stdout
    assert "overall: REJECT" in r.stdout
    print("PASS (rejected) [changed fixed inputs]: fixed_inputs_hash_check REJECT")
    passed += 1

    # byte change that keeps JSON valid
    changed2 = td/"claim2.json"
    changed2.write_bytes(claim.read_bytes() + b" ")
    r = run(changed2, inputs)
    assert r.returncode == 2 and "claim_hash_check: REJECT" in r.stdout
    print("PASS (rejected) [claim trailing byte]: claim_hash_check REJECT")
    passed += 1

print("ALL %d TAMPER TESTS PASSED" % passed)
