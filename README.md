# Personal fork of Linux

This is a **personal fork** maintained by [@ZzEeKkAa](https://github.com/ZzEeKkAa).
It is **not** an upstream development fork and does not track mainline `master`.

I use it to host source trees of interest and annotate them against their exact
upstream — and, where relevant, SoC-vendor — baselines, so that a specific delta can be
reviewed in isolation with a plain `git diff`. More trees may be added over time; each
gets its own section below. Snapshot branches are kept pristine (no docs or meta commits
on them), so the diffs stay clean.

---

## Upstream reference

| ref | points at | source |
|-----|-----------|--------|
| tag `v5.4.164`, branch `upstream-v5.4.164` | `e3c95128` | pristine stable Linux 5.4.164 — linux-stable (github.com/gregkh/linux) |

---

## CR1000A GPL analysis — Verizon Fios CR1000A (Qualcomm IPQ8072A / ipq807x)

Isolates the Verizon/Arcadyan delta in the CR1000A GPL corresponding-source drop
(firmware **3.6.0.2_BD**) over its exact Qualcomm QSDK baseline.

| ref | points at | source |
|-----|-----------|--------|
| `qcom-baseline` | `99716201` | Qualcomm QSDK `linux-ipq-5.4`, branch `NHSS.QSDK.12.1.5` (2022-09-08, Linux 5.4.164) — git.codelinaro.org/clo/qsdk/oss/kernel/linux-ipq-5.4 |
| `cr1000a-verizon` | `qcom-baseline` + 1 | Verizon/Arcadyan delta — **100 files** (7 new, 93 modified, 0 deleted) |

Layering:

```
v5.4.164 ──(+3953 QSDK commits)──▶ qcom-baseline ──(+Verizon 100-file delta)──▶ cr1000a-verizon
 upstream             Qualcomm                                    Verizon
```

Useful diffs:

- Qualcomm's work over upstream: `git diff v5.4.164 qcom-baseline`
- Verizon's delta over Qualcomm: `git diff qcom-baseline cr1000a-verizon`

Remotes used to build these branches:

- `upstream` — https://github.com/gregkh/linux.git
- `qcom` — https://git.codelinaro.org/clo/qsdk/oss/kernel/linux-ipq-5.4.git

> **Case-sensitivity caveat.** The kernel tree contains filenames that differ only in
> case (e.g. netfilter Xtables headers `xt_CONNMARK.h`/`xt_connmark.h`). Cloning or
> checking out on a case-insensitive filesystem (default macOS APFS, Windows) silently
> clobbers one of each pair. Use a case-sensitive filesystem, or operate at the git-object
> level with `git -c core.ignorecase=false`. The source itself is complete.

---

## Provenance & license

The CR1000A branches derive from Verizon's GPL corresponding-source drop for firmware
3.6.0.2_BD. Vendor import commits are authored "Verizon CR1000A GPL release"; the
committer is the fork owner (who assembled the import, not the author of the vendor code).
All code remains under its original license — Linux is **GPL-2.0**. Provided as-is, with
no warranty.
