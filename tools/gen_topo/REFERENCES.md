# Topology generator references and third-party licenses

## SimAI-derived HPN generator

[`hpn/gen_hpn.py`](hpn/gen_hpn.py) is adapted from the SimAI topology template:

- Project: [aliyun/SimAI](https://github.com/aliyun/SimAI).
- Source: [`astra-sim-alibabacloud/inputs/topo/gen_Topo_Template.py`](https://github.com/aliyun/SimAI/blob/a57d765c5478f319c5f5ab6fdc53f9cc7f461743/astra-sim-alibabacloud/inputs/topo/gen_Topo_Template.py).
- Reviewed revision: `a57d765c5478f319c5f5ab6fdc53f9cc7f461743`.
- Source subtree license: [upstream MIT LICENSE](https://github.com/aliyun/SimAI/blob/a57d765c5478f319c5f5ab6fdc53f9cc7f461743/astra-sim-alibabacloud/LICENSE), reproduced verbatim in [`licenses/SimAI-ASTRA-MIT.txt`](licenses/SimAI-ASTRA-MIT.txt).

The reused implementation includes `Rail_Opti_SingleToR`,
`Rail_Opti_DualToR_SinglePlane`, `Rail_Opti_DualToR_DualPlane`,
`No_Rail_Opti_SingleToR`, `No_Rail_Opti_DualToR`, `main`, and
`analysis_template`. In the reviewed source, the SingleToR, dual-ToR
single-plane, non-rail SingleToR, non-rail DualToR, and `main` function
bodies match upstream line for line. The dual-plane function and parameter
defaults contain local adaptations.

Multiverse adaptations change the dual-plane topology header, link record
serialization, and local AlibabaHPN defaults, including GPU count, switch
counts, bandwidth, and latency. These modifications do not remove the
upstream attribution or license obligations.

The copyright notices supplied by the source subtree are:

```text
Copyright (c) 2020 Georgia Institute of Technology
Copyright (c) 2020 Facebook Inc
```

The MIT license requires its copyright and permission notice to accompany
copies or substantial portions of the software. Keep
`licenses/SimAI-ASTRA-MIT.txt` with distributions of this adapted generator.
The original upstream Python file has no file-level copyright header;
the notices above are retained from its containing subtree's LICENSE.
The complete MIT copyright, permission, and warranty disclaimer are also
embedded in `hpn/gen_hpn.py`, so a standalone copy retains these notices.

## SimAI repository-level license

SimAI also has a repository-level
[Apache License 2.0](https://github.com/aliyun/SimAI/blob/a57d765c5478f319c5f5ab6fdc53f9cc7f461743/LICENSE).
Its unmodified text is preserved in
[`licenses/SimAI-Apache-2.0.txt`](licenses/SimAI-Apache-2.0.txt) as a record of
the reviewed repository's licensing context. The topology template is
inside the subtree with the separate MIT license cited above; the root
Apache license should not be presented as the only license for that file.
This reference does not assert that upstream offers the template under a
dual-license choice.
The MIT identification is based on the containing source subtree's LICENSE,
not a file-specific license statement or a new clarification from upstream.
If upstream supplies a more specific statement, retain it and reassess this
identification; including both license texts does not by itself resolve
conflicting license scopes.

For code distributed under Apache-2.0, Section 4 requires a license copy,
prominent notices on modified files, retention of relevant attribution
notices, and preservation of applicable NOTICE content when upstream
provides one. No `NOTICE` file or additional file-level attribution was
found for this template in the reviewed SimAI tree. The dates/names in the
Apache appendix are placeholders, not a SimAI copyright notice.

## Software and academic citation

For software provenance, cite the exact source and revision above rather
than only a moving `master` branch. A suitable descriptive reference is:

> SimAI contributors. *SimAI*, topology template
> `astra-sim-alibabacloud/inputs/topo/gen_Topo_Template.py`,
> revision `a57d765c5478f319c5f5ab6fdc53f9cc7f461743`.
> https://github.com/aliyun/SimAI (reviewed 2026-12-22).

This is a local software-reference format, not an upstream-provided citation.
The upstream README's
[official Citation section](https://github.com/aliyun/SimAI/blob/a57d765c5478f319c5f5ab6fdc53f9cc7f461743/README.md#citation)
identifies the following NSDI'25 paper:

> *SimAI: Unifying Architecture Design and Performance Tuning for Large-Scale
> Large Language Model Training with Scalability and Precision.*

The [paper PDF](https://ennanzhai.github.io/pub/nsdi25spring-simai.pdf) is the
link provided by that section. The reviewed README does not provide a BibTeX
entry; use the paper or proceedings metadata for a full bibliography rather
than inventing author lists or identifiers. Academic citation supplements,
and does not replace, source attribution and license retention.

## Distribution

Keep the source header, this reference, and the applicable license text with
source distributions containing this adapted generator. For a standalone
script, retain the complete embedded MIT notice. For a packaged or binary
distribution containing substantial portions of this code, carry the
copyright and permission/disclaimer text in the accompanying third-party
notices. A URL alone is not a substitute for that text.

The repository-level [third-party notices](../../THIRD_PARTY_NOTICES.md)
provide the same attribution for release packaging. They are maintained by
Multiverse and are not an upstream SimAI `NOTICE` file.

## Review scope

The review compared the Python generators in `144/` (including its `.bak`),
`fattree/`, `hpn/`, and `rail_only/` against the topology template in the
reviewed SimAI revision. Substantial source reuse was confirmed for
`hpn/gen_hpn.py`.

No substantial matching implementation was found for the other reviewed
generators against this template. Shared topology concepts, output formats,
or a generic `main` function name alone do not establish code reuse.
This conclusion is limited to the reviewed source; it does not establish
the provenance of every generator or of code in SimAI submodules.

The repository's main license remains in [`../../LICENSE`](../../LICENSE).
It does not replace the source-specific third-party notices retained here.
