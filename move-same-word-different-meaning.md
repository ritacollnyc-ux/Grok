# MOVE: Same Word, Different Meaning

COBOL programmers write `MOVE`. Rust programmers say a value is "moved". The word is the same. What happens to the source is not.

| Language | Code | What happens to the source | Label in our inventory |
|---|---|---|---|
| COBOL | `MOVE A TO B` | Copied. `A` stays readable. | Neither MOVE nor (IS) MINE. Logged as a copy-and-convert residual. |
| Rust | `let b = a;` (a type that is not `Copy`, such as `String`) | Ownership passes to `b`. `a` can no longer be used. | MOVE and (IS) MINE, both partial-structural matches |

The labels come from an inventory based on the 65 semantic primes of Natural Semantic Metalanguage (NSM).

## What each compiler does

**COBOL.** `MOVE A TO B` copies the value of `A` into `B`, and `A` keeps its value. The result is padded or truncated to fit `B`'s PICTURE clause. In our test, moving a 5-character field into a 3-character field silently cut `HELLO` to `HEL`.

**Rust.** `let b = a;` moves a non-`Copy` value. Reading `a` afterwards is a compile error (E0382). Simple `Copy` types, such as integers, are copied instead, and `a` stays usable.

## Tested

| Test | Compiler | Result |
|---|---|---|
| COBOL `MOVE A TO B`, then read `A` | GnuCOBOL 4.0-early-dev, `-Wall` | Compiles with no warnings. `A` is intact. |
| Rust move, then read `b` | rustc 1.100.1, `-D warnings` | Compiles with no warnings |
| Rust move, then read `a` | rustc 1.100.1 | Rejected, E0382 |

## Why it matters

Someone moving code or concepts between the two languages can carry the wrong assumption across. A COBOL programmer may expect the source to survive a Rust move. A Rust programmer may expect a COBOL `MOVE` to give up its source. Rust's compiler catches the first mistake. In our test, COBOL's compiler said nothing about its silent truncation.

Labelling each construct by what it does, not by its keyword, makes the difference visible.

## Sealed records

| | COBOL | Rust |
|---|---|---|
| Bundle manifest (SHA-256) | `b1699dc1c6bfcf715e71f55e9dfbfba46c584284899ff646522b8d8377dabbd7` | `671990a8628863d50bef97ef00f74f99d06a4e30af8dd4c9e5a00ce332c77d5b` |
| Worked example | `c2ed1f7886f9314838ac013804c236b3df61879c88cf48f9f440007eb429bf2e` | `c37c3881c78e7174cfa80adeb29063742a6e7b88c904d9e27e04c97096205648` |
| Labels | `dfe5c7f8dbd51dcce726cf8c93dcff24fe26b478060391da159d00a435c59426` | `e1275a59f297772861e1a3d5794c73908d16c5c6e75cf7e339bb00f9c357c759` |

A matching hash shows a file has not changed. It does not show that a label is right. The labels are our judgement and open to challenge. The compiler tests above were run separately and are not part of the sealed bundles.
