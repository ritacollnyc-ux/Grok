Candidates are compiled into harness/harness.c and selected by name.
correct: IF income > 100000 THEN cents = income * 10 ELSE cents = 0.
ge: same, but uses >= instead of >.
rate15: uses > but multiplies by 15 cents per dollar, a 0.15 rate instead of 0.10.
A binary floating-point multiply by 0.10 was checked separately and matched integer cents on every integer income in the PIC domain, so it is not used as a rejecting candidate.
