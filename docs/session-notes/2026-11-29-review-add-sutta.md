# Passage review: Add sutta

**Date:** 29 Nov 2026

## What changed

The passage review page (`scripts/passages/review/`) has an **Add sutta** box under the search field. Type a reference (`MN 21`, `sn 56.11`, `Snp 1.8`, `Dhp 5`) or paste a SuttaCentral link, and the sutta's Sujato translation loads straight away and opens. It doesn't need to be mentioned in the Obsidian vault first.

- `server.py`: new `POST /api/add` that reads the sutta from a bilara-data checkout and appends it to `candidates.json`. Same-origin check as the save endpoint. The checkout defaults to `candidates.json`'s recorded `bilara` path, then `scripts/passages/bilara-data`; `--bilara <path>` overrides.
- `build_candidates.py`: the per-sutta entry is now `candidate()`, shared with the server; `parse_ref()` reads typed references. Every sutta that `selections.json` names is kept on rebuild, so hand-added suttas survive. Candidates carry `added: true` and `candidates.json` records the `bilara` path.
- `index.html`: the form, an "added" badge in the list, a note in the vault section, and the list scrolls to the open sutta.
- `build_passages.py`: the setup instructions now put the checkout at `scripts/passages/bilara-data` (git-ignored).
- A fresh sparse checkout of bilara-data `published` is at `scripts/passages/bilara-data` (commit `c336b29`; `candidates.json` was built from `b8defc2`).

![Add sutta](../session-artifacts/2026-11-29-review-add-sutta-01.png)

## Verification

- Endpoint: existing suttas (MN 21, Snp 1.8, SN 56.11, Dhp 5 → `dhp1-20`), a link (AN 4.41, new), an unknown sutta (MN 999), unreadable text, and a cross-origin request (403).
- Page driven in headless Chrome: error message, "already in the list", and a new add that opens the sutta. No script errors.
- `selected_uids()` includes a hand-added sutta, so a rebuild keeps it.
- The AN 4.41 test entry was removed afterwards; `selections.json` and `candidates.json` match their state before testing.
- Not done: no app build or simulator run, since the app is unchanged. Claude in Chrome wasn't connected, so the check used headless Chrome.

## Also discussed

- Bhikkhu Bodhi's translations: skipped (copyrighted, and not segmented).
- Beginner/advanced tiers: on hold.
- Other Metta Sutta (Snp 1.8) translations: see the answer in the session. None is public domain like Sujato's.
