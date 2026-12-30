# COBOL Equivalence Demo v1

Source: https://raw.githubusercontent.com/batuhanbatu/cobol-tax-calculator/master/tax-calculator.cob
Retrieved 2026-12-30 10:54:32 EST. Size 788 bytes. Commit 66ad7b3fa9181546b1339d514fa98f17445bb16f (2021-10-26 10:39:45 EDT). Git blob 69ad9616c0f5bce6d93f51a91956400833f49090.
Raw .cob SHA-256: 51c414c236c21a4a772d8ebbb13630472a14a86198f3505e45f149a74fa38076

## Exact lines

Line 8: `       01  USER-INCOME PIC 999999    VALUE ZEROES.`
Line 9: `       01  TAK         PIC ZZZZZZ.99 VALUE ZEROES.`
Line 22: `           IF USER-INCOME > 100000`
Line 23: `               COMPUTE TAK = USER-INCOME * 0.10`
Line 24: `               DISPLAY "THE TAX IS " TAK`
Line 25: `           ELSE`
Line 26: `               DISPLAY "YOU DONT HAVE TAX"`
Line 27: `           END-IF.`

## Stated rule and source

The stated rule is: IF income > 100000 THEN tax = income * 0.10 ELSE tax = 0.
The source matches the predicate USER-INCOME > 100000 and the rate 0.10. It does not match the else assignment. The ELSE branch displays "YOU DONT HAVE TAX" and does not assign TAK. TAK starts at VALUE ZEROES, so after one run from the initial values the stored value remains 0 on that path. The sealed composition records that reading and does not rewrite the source as tax = 0.

## PIC and rounding

USER-INCOME PIC 999999 is an unsigned six-digit integer, 0 through 999999. TAK PIC ZZZZZZ.99 has two decimal places. COMPUTE has no ROUNDED phrase. The judgment used is that extra digits would be truncated toward zero, but every integer income in range times 0.10 is exact to two decimal places, so truncation and rounding agree here. The largest product, 99999.90, fits the field. cobc is not installed, so COBOL was not executed. Expected values come from the composition using integer cents.

Sealed claim SHA-256: 56574c339757fa1d0215a7c623e7f332a955c2ee9ea839be24798786b4ef6c14
Harness source SHA-256: 90183ef2789f969d930374691acfc3c0c7454916689993255467433fda6ae5cd

## Referee verdicts

The harness is the referee for this demo. Constraint Engine v2 reads timeline and prime claims, not this composition type, and was not used. The harness is one possible implementation, not the only one.

| Input | Expected tax | correct | ge (>= instead of >) | rate 0.15 |
| --- | --- | --- | --- | --- |
| 0 | 0.00 | ACCEPT | ACCEPT | ACCEPT |
| 99999 | 0.00 | ACCEPT | ACCEPT | ACCEPT |
| 99999.99 | outside PIC 999999 | OUT_OF_DOMAIN | OUT_OF_DOMAIN | OUT_OF_DOMAIN |
| 100000 | 0.00 | ACCEPT | REJECT | ACCEPT |
| 100000.01 | outside PIC 999999 | OUT_OF_DOMAIN | OUT_OF_DOMAIN | OUT_OF_DOMAIN |
| 100001 | 10000.10 | ACCEPT | ACCEPT | REJECT |
| 250000 | 25000.00 | ACCEPT | ACCEPT | REJECT |
| 999999 | 99999.90 | ACCEPT | ACCEPT | REJECT |
| Overall | | ACCEPT | REJECT | REJECT |

Findings SHA-256, over the findings text before the hash line: correct 7f1dbfa916273d64c9e0f4250f4958757e69c0d88bdfbd4728d18a17f0b2893b; ge 2c2f1470ecb692b144b56687ed41cf5c7a83443ab7122502320b5a6d70e8016e; rate15 4fbd52e019a6dae88b254b27ff395ad8e87f5b9102e5570ce38fd6652ad58245.

## Custody

This demo uses a public file. The workflow is built so that a holder of private COBOL can publish the source hash, the sealed composition, and the harness findings, without publishing the COBOL. The original COBOL need not leave the holder's control. The public source is kept locally as the holder's copy.
