# Kıyafetsiz (no clothing) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a data-only "Kıyafetsiz" switch to gta6-trainer that hides the current character's clothing (also with Mandy on), restorable on off/quit/swap.

**Architecture:** Lower the worn part count on component 7 (`+0x160`) to the leading base-body prefix of the worn list, and lower the count of the source outfit set (`+0x4C` in the set table) that the worn items name, so a game rebuild stays stripped. Save the old counts and put them back on off/quit/swap.

**Tech Stack:** C (ps5-payload-sdk, `prospero-clang`), trainer TCP API, HTML/JS page, CheatRunner JSON list and C source.

**Spec:** `docs/superpowers/specs/2026-12-26-kiyafetsiz-design.md`

## Global Constraints

- Never read or write the game's code section (`+0`..`+0x8ECC000`); only data. `wr()` heap max 8 bytes; image data only via `ptwalk_write_checked` after range validation (like `set_count()`).
- New persistent key name: `naked`; API `/api/naked/1` and `/api/naked/0` with `X-Trainer: 1`; `/api/state` field `"naked"`.
- Restore on `/api/naked/0`, `/api/quit`, `/api/swap`. Never write BASE list (`0x8B4B1299`) contents or the source set list contents.
- Only proceed when the scan proves clothes are a clean suffix; otherwise write nothing and return `-1`.
- Build for FW 14.40 (SDK in `../ps5-payload-sdk`); `sh build.sh` must succeed with `-Wall -Wextra -Werror`.

## Review Focus

- Character switches (Lucia ↔ Jason) while on: previous character's worn list must be restored, new character only written if its worn list validates (else left untouched).
- Clothes change while on: game rebuilds worn list / switches temp set name; tick must restore stale values safely and re-apply within ~1 s without touching anything not matching the saved layout.
- Clothes already absent (`k == n`): enable returns success, writes nothing; later clothes change gets stripped by tick.
- Invalid/partial layouts (first item not in BASE, base item after a clothes item, n > 64, BASE count out of 16..64, source set not found, source set is BASE): no write, `-1`.
- Save load / Mandy toggle while on: BASE list content changes (Mandy parts); prefix is recomputed on re-apply; Mandy's `mix`/save file untouched.

---

### Task 1: trainer.c data layer, API, state, tick, restore

**Files:**
- Modify: `trainer.c` (after the Mandy block, before `police()`, ~line 1280; handlers ~line 1386; state format/args ~line 1426; tick ~line 1317; poll condition ~line 1453; swap/quit lines 1407-1408)

**Interfaces:**
- Consumes: existing `component()`, `rd()`, `wr()`, `heap()`, `player()`, `same_player()`, `set_count()`, `g_base`, `g_p`, `g_pid`, `g_rc/g_writes/g_fail`, `VA_SETS` (`0xB061E1C`), `BASE` (`0x8B4B1299`), `VT_WORN` (`0xA0A61A0`).
- Produces: `static int on_naked;`, `static int naked(int want)` (0 ok, -1 fail), `static void naked_step(void)`.

Data facts (verified live 2026-12-26):
- Worn component: `component(ped, id, 7, VT_WORN, 0x200)`; `+0x160 u32 n` (1..64); `+0x168` array of `(n+2)/3` block ptrs; block 0x80 bytes; slot `j` at `block + 8 + 40*j` is u64 item ptr; item 0x18 bytes = `u32 part, lib, lib2, place, setname, flags`.
- BASE list: set record with `+0x10 == BASE` and byte `+0x7A == 1`; `+0x4C u32 count` (16..64), `+0x50 u64 list` of 8-byte `{part, lib}` pairs.
- Source set: set record with `+0x10 == worn item setname` and `+0x7A == 1`; its `+0x4C` must equal worn `n`; record addr = `g_base + VA_SETS + 4 + 0x80*index`.
- Live example: BASE 33 body pairs; worn 37 = BASE 33 + 4 clothes (`4C8626CC, 57091078, 62D2E13B, 00897030`); source set `2ECA5F61` index 67.

- [ ] **Step 1: Add the Naked block in `trainer.c`**

```c
#define K_WORN 7u
#define NAKED_MIN 16u
#define NAKED_MAX 64u
#define NAKED_SETS (4u + 0x80u * 192u)
static int on_naked;
static uint8_t g_nsets[NAKED_SETS];
static struct { uint64_t ped, comp, set; uint32_t id, n0, k, set0, sname; int ok; } g_nk;
static int naked(int want);
static void naked_step(void);
```

Implement:
- `static int naked_sets(void)`: `rd(g_base + VA_SETS, g_nsets, sizeof g_nsets)`; first u32 must be 192.
- `static uint64_t naked_rec(unsigned i)`: `g_base + VA_SETS + 4 + 0x80ull * i`.
- `static int naked_base(uint32_t (*b)[2], uint32_t *nb)`: from `g_nsets` pick record `name == BASE && r[0x7A] == 1`; require `16 <= count <= 64`, `heap(list, 8*count)`, `rd(list, b, 8*count)` into `b[64][2]`.
- `static int naked_scan(uint64_t c, uint32_t n, const uint32_t (*b)[2], uint32_t nb, uint32_t *kp, uint32_t *sname)`: read block ptrs `g[22]` from `c+0x168` (`8*((n+2)/3)` bytes); for `i = 0..n-1`: `blk = g[i/3]` must pass `heap(blk,0x80)`; `it` at `blk + 8 + 40*(i%3)` passes `heap(it,0x18)`; `rd(it, w, 0x18)`; all `w[4]` equal (`*sname`), first `n` items. `inb` = `(w[0],w[1])` in `b`; `k` = index of first non-base item; after first non-base, any base item → return `-1`. Require `k >= NAKED_MIN`; return `0`.
- `static int naked_comp_ok(uint64_t c, uint64_t ped)`: `c && heap(c, 0x200) && !rd(c, h, 16) && h[0] == g_base + VT_WORN && (h[1] & ~15ull) == ped`.
- `static int naked_pt_write(uint64_t a, const void *v, size_t n)`: same loop/back-check as `wr()` but without `same_player()` (caller validated the component/record); `n <= 8`, `heap(a & ~63ull, 64)`, `ptwalk_write_checked`, `g_writes/g_fail/g_rc`.
- `static int naked_set_count(uint64_t a, uint32_t v)`: same as `set_count()` body (bounds `o = a - g_base - (VA_SETS + 4)`, `o < 0x80*192`, `o % 0x80 == 0x4C`, `v <= 64`, 4 tries, verify) but without `player()/same_player()`.
- `static int naked_apply(void)`:
  1. `player()`; `c = component(g_p.ped, g_p.id, K_WORN, VT_WORN, 0x200)`; read `n` at `c+0x160`, `1 <= n <= NAKED_MAX`; `naked_sets()`, `naked_base()`, `naked_scan()`.
  2. Find source record `srec` in `g_nsets`: `name == sname && r[0x7A] == 1`; require found, `sname != BASE`, `srec != base record`, count `+0x4C == n`. Verify its list's first `k` pairs are in `b` (read starter `8*k`, if `k < n` require full `8*n` read ok).
  3. If `k == n`: save `g_nk = {g_p.ped, c, srec, g_p.id, n, n, n, sname, 0}` (nothing applied yet); return `0`.
  4. `wr(c + 0x160, &k, 4)` else `-1`; `naked_set_count(srec + 0x4C, k)` else restore `wr(c + 0x160, &n, 4)` and `-1`.
  5. Save `g_nk = {g_p.ped, c, srec, g_p.id, n, k, n, sname, 1}`; return `0`.
- `static int naked_restore(void)`: if `!g_nk.ok` return 0. If `naked_comp_ok(g_nk.comp, g_nk.ped)`: read `v` at `g_nk.comp+0x160`; if `v == g_nk.k`, `wr()` if `same_player()` else `naked_pt_write()` `g_nk.n0`. Set record: read name at `set+0x10` and count at `set+0x4C`; if name == `g_nk.sname && count == g_nk.k`, `naked_set_count(set+0x4C, g_nk.set0)`. Zero `g_nk`; return 0 unless a write failed.
- `static int naked(int want)`:
  - `want == 0`: `r = naked_restore(); on_naked = 0; return r;`
  - `player()` else `-1`; if `on_naked` return 0; if `naked_apply()` `-1`; `on_naked = 1`; return 0.
- `static void naked_step(void)`: if `!on_naked` return; every 1000 ms (static `last`): `if (player()) return;` if `g_nk.ped && (g_p.ped != g_nk.ped || g_p.id != g_nk.id)` → `naked_restore()`; then `c = component(...)`; if `!c` return; read `n`; if `g_nk.ok && c == g_nk.comp && n == g_nk.k`: recheck set count `+0x4C`; if changed from `k`, `naked_set_count(set+0x4C, k)`; return. Otherwise (clothes changed / not applied / clean) `naked_restore(); memset(&g_nk, 0, sizeof g_nk); naked_apply();`.

- [ ] **Step 2: Wire API, state, tick, quit/swap**

In `serve()` POST chain:
```c
else if (!strncmp(c, "naked/1 ", 8)) res = naked(1);
else if (!strncmp(c, "naked/0 ", 8)) res = naked(0);
```
In `tick()` add `naked_step();` after `mandy_step();`.
In poll timeout condition add `|| on_naked`.
In `"swap "` and `"quit "` handlers add `if (on_naked) naked(0);` (and `on_naked = 0;`).
In state `snprintf`: add `"naked":%d` right after `"mandy":%d` and argument `on_naked` in the same position.

- [ ] **Step 3: Build**

Run: `sh build.sh`
Expected: exit 0, `gta6-trainer.elf` written, no warnings.

- [ ] **Step 4: Commit**

```bash
git add trainer.c docs/superpowers/specs/2026-12-26-kiyafetsiz-design.md docs/superpowers/plans/2026-12-26-kiyafetsiz.md
git commit -m "Add Kiyafetsiz (no clothing) data path to trainer"
```

---

### Task 2: Web page and install re-enable list

**Files:**
- Modify: `page.html` (after the Mandy row, ~line 38; status text ~line 66)
- Modify: `kur.sh` (line 6 key tuple)

**Interfaces:**
- Consumes: state field `naked`, API `/api/naked/1|0`.

- [ ] **Step 1: Add page row and status**

Row after Mandy:
```html
<div class="row"><span><b>Kıyafetsiz</b><small id="s-naked"></small></span><button class="sw" role="switch" data-f="naked" aria-label="Kıyafetsiz"></button></div>
```
In the status block add: `$("s-naked").textContent=S.naked?"Açık: giyilen yalnız temel beden":"Kapalı";`

- [ ] **Step 2: Add `naked` to `kur.sh` restore tuple**

Change the printed keys tuple to include `"naked"` after `"mandy"`.

- [ ] **Step 3: Rebuild**

Run: `sh build.sh`
Expected: exit 0 (`page.h` regenerated).

- [ ] **Step 4: Commit**

```bash
git add page.html kur.sh
git commit -m "Kiyafetsiz switch on the page and in the install restore list"
```

---

### Task 3: CheatRunner list and program allowlist

**Files:**
- Modify: `../ps5-cheatrunner-1440/bizimki/PPSA01547_01.003.001_41f5ceab.json`
- Modify: `../ps5-cheatrunner-1440/bizimki/kaynak/src/cr_trainer.c` (`taninan()` ~line 17)

**Interfaces:**
- Consumes: API `/api/naked/1|0` and state field `naked`.
- Produces: list entry `{"name":"Kıyafetsiz","description":"Karakterin kıyafetlerini çıkarır. Mandy ile de çalışır.","type":"checkbox","trainer":"naked","memory":[]}`.

- [ ] **Step 1: JSON entry after Mandy (index 24)**

Insert the object above with 2-space matching indentation; verify `len(mods) == 68`.

- [ ] **Step 2: Allowlist in `cr_trainer.c`**

Add `"naked"` to the `taninan()` array.

- [ ] **Step 3: Rebuild CheatRunner program and list**

Run in `../ps5-cheatrunner-1440/bizimki/kaynak`:
```bash
export PS5_PAYLOAD_SDK=/Volumes/TasinabilirSSD/projects/ps5-payload-sdk
export LLVM_CONFIG=/opt/homebrew/opt/llvm/bin/llvm-config
export PATH=/opt/homebrew/opt/llvm/bin:/opt/homebrew/opt/lld/bin:$PATH
make -f Makefile.kaan -j6
cp build-make/CheatRunner.elf ../CheatRunner-1440.elf
```
Expected: build succeeds.
Then `sh kur/kur.sh liste` (list only) for now; program install happens with the trainer test.

- [ ] **Step 4: Commit**

```bash
git add bizimki/PPSA01547_01.003.001_41f5ceab.json bizimki/kaynak/src/cr_trainer.c bizimki/CheatRunner-1440.elf
git commit -m "Kiyafetsiz checkbox in the CheatRunner list"
```

---

### Task 4: Install, verify in game, document

**Files:**
- Modify: `README.md` (new "Kıyafetsiz" note at end after "Eve girince..." line)

- [ ] **Step 1: Install trainer and program**

Run: `sh kur.sh` in gta6-trainer; then `sh kur/kur.sh program` in ps5-cheatrunner-1440.
Expected: trainer state responds, `panelde 68 hile`.

- [ ] **Step 2: Verify state via API and read-only probe**

- `curl -s -X POST -H 'X-Trainer: 1' http://192.168.2.62:6171/api/naked/1` → JSON `"res":0,"naked":1`; `GET /api/state` shows `"naked":1`.
- With probe (6170, if still up): worn `n == BASE count`, source set `+0x4C == BASE count`; list contents unchanged.
- `POST /api/naked/0` → `"naked":0`; worn `n` and set count back to original (e.g., 37).
- Toggle again `1 → 0 → 1`; ask user to confirm visually (clothes off/on; Mandy on + naked works; clothes change while on re-applies within ~1 s; no "only clothes").
- If renderer does not refresh on count change alone: report back before extending (fallback in spec: also handle the second active set / other refresh), do not claim working.

- [ ] **Step 3: Update README with verified findings**

Add a short "Kıyafetsiz (2026-12-26)" section: original cheat analysis (set/func path, Mandy kit 0x8241E9C0), data path (worn prefix + source set count), API/state/page/CheatRunner, test result, Mandy compatibility note, and update the "No clothing yapılmayacak" line in the CheatRunner remainder section.

- [ ] **Step 4: Commit and push**

```bash
git add README.md
git commit -m "Kiyafetsiz: findings and in-game result"
git push
```
and in ps5-cheatrunner-1440 commit/push list if not yet pushed.
