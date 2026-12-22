# Third-party notices

These notices identify the third-party topology code reviewed for this
repository. They supplement the main [LICENSE](LICENSE); they are not a
complete inventory of all dependencies.

## SimAI topology template

**Adapted file:** `tools/gen_topo/hpn/gen_hpn.py`.

**Upstream:** [aliyun/SimAI](https://github.com/aliyun/SimAI),
[`astra-sim-alibabacloud/inputs/topo/gen_Topo_Template.py`](https://github.com/aliyun/SimAI/blob/a57d765c5478f319c5f5ab6fdc53f9cc7f461743/astra-sim-alibabacloud/inputs/topo/gen_Topo_Template.py),
revision `a57d765c5478f319c5f5ab6fdc53f9cc7f461743`.

**Modifications:** Multiverse dual-plane topology header and link record
serialization, plus local GPU, switch, bandwidth, and latency defaults.

The source's containing `astra-sim-alibabacloud/` directory supplies an
MIT license. Its copyright and full license text are retained below and in
[the license copy](tools/gen_topo/licenses/SimAI-ASTRA-MIT.txt).
The upstream Python file does not supply a separate file-level license.
SimAI's root Apache-2.0 license is preserved
[separately](tools/gen_topo/licenses/SimAI-Apache-2.0.txt) as licensing context;
these copies do not assert a dual-license choice.

```text
MIT License

Copyright (c) 2020 Georgia Institute of Technology
Copyright (c) 2020 Facebook Inc

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

No upstream `NOTICE` file was found in the reviewed SimAI tree. This document
is a Multiverse attribution document, not a reproduction of an upstream
`NOTICE`.

See [topology references](tools/gen_topo/REFERENCES.md) for source comparison,
license scope, official academic citation, and distribution guidance. Retain
these notices when distributing substantial portions of the adapted code.
