#!/usr/bin/env python3
import hashlib, json, re, subprocess, sys, tempfile, shutil
from pathlib import Path

BASE = Path(__file__).resolve().parent
PM = Path("/workspace/referee-v3.1-prime-source/prime_name_map_v1.json")

def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def run_checks(base=BASE, harness=None):
    base = Path(base)
    n = 0
    def ck(cond, msg):
        nonlocal n
        if not cond:
            raise AssertionError(msg)
        n += 1

    src = base/"sources"/"tax-calculator.cob"
    ck(sha(src) == "51c414c236c21a4a772d8ebbb13630472a14a86198f3505e45f149a74fa38076", "source hash")
    lines = src.read_text().split("\n")
    claim = json.loads((base/"claim"/"cobol_equivalence_claim_v1.json").read_text())
    ck(claim["source"]["sha256"] == sha(src), "claim source hash")
    ck(claim["source"]["commit_sha"] == "66ad7b3fa9181546b1339d514fa98f17445bb16f", "commit")
    for span in claim["evidence_span"]["lines"]:
        ck(lines[span["line"]-1] == span["exact_quote"], "quote line %s" % span["line"])
    ck(claim["discrepancies"][0]["item"] == "else branch", "discrepancy recorded")
    ck("tax = 0" not in src.read_text(), "source has no tax = 0 assignment")
    ck(claim["pic_and_rounding"]["compute"]["rounded_present"] is False, "rounded absent")
    for k in ["evidence_span","encoder_identity","alternatives_considered","loss_ledger","residual_attachment","typed_status"]:
        ck(k in claim and claim[k], "seam " + k)
    pm = {e["name"]: e for e in json.loads(PM.read_text())["mapped"]}
    for el in claim["composition"]["prime_gloss"]["elements"]:
        name = el["prime"]["input_name"]
        ck(name in pm, "unmapped " + name)
        ck(name != "HAVE", "plain HAVE")
        ck(pm[name]["canonical_id"] == el["prime"]["canonical_id"], "canonical " + name)
    ck(sha(base/"inputs"/"fixed_inputs.txt") == claim["fixed_inputs_sha256"], "inputs hash in claim")
    inputs = {x["id"]: x for x in claim["fixed_inputs"]}
    ck(inputs["IN-04"]["expected_tax_cents"] == 0, "100000 expected 0")
    ck(inputs["IN-06"]["expected_tax_cents"] == 1000010, "100001 expected")
    ck(inputs["IN-08"]["expected_tax_cents"] == 9999990, "max expected")
    ck(inputs["IN-03"]["in_domain"] is False and inputs["IN-05"]["in_domain"] is False, "fractional out of domain")

    exe = Path(harness) if harness else base/"harness"/"harness"
    def run(cand, claim_path=None, inputs_path=None):
        return subprocess.run(
            [str(exe), str(claim_path or base/"claim"/"cobol_equivalence_claim_v1.json"),
             str(inputs_path or base/"inputs"/"fixed_inputs.txt"), cand],
            text=True, capture_output=True)

    r = run("correct")
    ck(r.returncode == 0 and "overall: ACCEPT" in r.stdout, "correct overall")
    ck(r.stdout == (base/"findings"/"findings_correct.txt").read_text(), "correct findings unchanged")
    r = run("ge")
    ck(r.returncode == 1 and "overall: REJECT" in r.stdout, "ge overall")
    ck("IN-04 income=100000 expected_cents=0 candidate_cents=1000000 REJECT" in r.stdout, "ge boundary reject")
    r = run("rate15")
    ck(r.returncode == 1 and "overall: REJECT" in r.stdout, "rate15 overall")

    for name in ["correct", "ge", "rate15"]:
        t = (base/"findings"/f"findings_{name}.txt").read_text()
        body, _, tail = t.rpartition("findings_sha256: ")
        ck(hashlib.sha256(body.encode()).hexdigest() == tail.strip(), "findings hash " + name)

    page = (base/"one_page.md").read_text()
    ck("\u2014" not in page, "em dash in one page")
    for bad in ["Grok", "Claude", "ChatGPT"]:
        ck(bad.lower() not in page.lower(), "forbidden " + bad)
    ck("one possible implementation, not the only one" in page, "implementation note")
    ck("need not leave the holder's control" in page, "custody note")
    h = (base/"harness"/"harness.c").read_text()
    ck("one possible implementation" in h and "not the only one" in h, "harness implementation note")
    ck(claim["status"] == "sealed", "claim sealed")

    mp = base/"manifest.json"
    if mp.exists():
        m = json.loads(mp.read_text())
        for rel, info in m["files"].items():
            ck((base/rel).exists() and sha(base/rel) == info["sha256"], "manifest " + rel)
    sp = base/"SHA256SUMS.txt"
    if sp.exists():
        for line in sp.read_text().splitlines():
            hsh, rel = line.split("  ", 1)
            ck(sha(base/rel) == hsh, "sums " + rel)
    return n

if __name__ == "__main__":
    print("ALL %d CHECKS PASSED" % run_checks())
