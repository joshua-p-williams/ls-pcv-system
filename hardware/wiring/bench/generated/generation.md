# W01 generation record

Generated from the authoritative source and renderer; no electrical validation is implied.

- Source SHA-256: `77b4bfd79a10b907a59e8973d840e04bb072bd29c0fb08f8f529418ddd74a136`
- Renderer SHA-256: `68dc2fb06581321223f61578c0de6b5fb08532946b7c41146434fc0c37f18cf5`
- Python: `3.12.10`
- WireViz: `0.4.1`
- PyYAML: `6.0.3`
- Python graphviz binding: `0.21`
- Graphviz executable: `dot - graphviz version 13.1.2 (0)`

Command from repository root, with dependencies installed and `dot` on PATH:

```powershell
python hardware/wiring/bench/render.py
```

Each sectional view selects complete cable groups from `x-w01-views` in the source.
No pin or wire mapping is overridden. Colors follow the source's W01 convention;
the blank USB cable color is unassigned, not a ground indication.
