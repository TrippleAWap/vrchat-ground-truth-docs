# Contributing

This is a **ground-truth** reference. The core discipline: every non-obvious
claim is tagged with how well it is verified, and nothing goes in as fact
unless it was observed.

## Status tags

Mark every claim:

| Tag | Meaning |
| --- | --- |
| *(untagged / `confirmed`)* | Observed directly in a capture, MITM, or dump. Cite the source. |
| `[uncertain]` | Inferred or partially observed. |
| `SPEC-GAP:` | A known unknown — a field/endpoint/value not yet captured. |
| `HIST-` | Historical note from an older build or source. |

If you can't cite where a value came from, it is at best `[uncertain]` — say so.

## Ground rules

- **Cite sources.** A capture file, a MITM log, an IL2CPP dump + build version,
  or an upstream repo. When a newer capture disagrees with a doc, trust the
  capture, update the doc, and keep the old citation as `HIST-`.
- **Never commit secrets or personal data.** No auth tokens/cookies, hardware
  ids, account IDs (`usr_…`), account names, emails, private IPs, or session
  logs that contain any of those. Use the existing placeholders
  (`authcookie_00000000`, `usr_00000000-…`, `REDACTED_HWID`, `donor-host`).
- **Protocol constants** that are baked into every client (e.g. the Photon
  app id) are fine — they're ground truth, not secrets.
- Keep the build green: `mkdocs build --strict` must pass.

## Local preview

```sh
python -m venv .venv
. .venv/bin/activate        # Windows: .venv\Scripts\activate
pip install -r requirements.txt
mkdocs serve                # http://127.0.0.1:8000
```

## License

By contributing you agree your contributions are licensed under
[CC BY 4.0](LICENSE), the same as the rest of the repository.
