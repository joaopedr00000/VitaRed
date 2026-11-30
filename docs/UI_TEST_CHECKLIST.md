# VitaRed UI laboratory 0.2 — hardware QA

This is an offline test build. All sample posts, comment counts, comments and gallery illustrations are fictional. No API, account, real Reddit media or playback is implemented.

## Installation
Download the VitaRed artifact from the latest successful Actions run for this revision, extract VitaRed.vpk, install through VitaShell. Close any previous build first. To test built-in fixtures, temporarily rename ux0:data/VitaRed/posts.tsv if it exists.

## Checklist
- [ ] 01 Launch app; no crash, home screen visible, DEMO label.
- [ ] 02 Compare original visual concept: header, search field, sidebar, orange outline, rounded feed cards.
- [ ] 03 D-pad / left stick: select posts; no focus jumps beyond list.
- [ ] 04 Left: focus sidebar; Up/Down: select section or community; X: open; Right: return to feed.
- [ ] 05 L/R: cycle sections; O: return.
- [ ] 06 Touch: tap each sidebar item and a card; swipe vertically without opening a card accidentally.
- [ ] 07 Home / Popular / Communities: each view and community filter.
- [ ] 08 Select: Hot / New / Top; verify order changes for New and Top.
- [ ] 09 Square / search bar: type VITA, Space, Del, Clear; Start or Go submits. Search nonexistent word; O clears.
- [ ] 10 Open post; check text wrapping, scroll, back and selection.
- [ ] 11 Post view R: Comments; X collapse parent and verify nested replies hide; X expand; scroll.
- [ ] 12 Post view R again: Media; Left/Right change sample image; X cycles zoom; arrows adjust framing when zoomed; O returns.
- [ ] 13 Triangle bookmark; open Saved; remove bookmark; verify empty state.
- [ ] 14 Start Settings: switch Dark / Light / OLED; check contrast.
- [ ] 15 Settings: change reading font Small / Normal / Large; open a post.
- [ ] 16 Settings: toggle Compact / Cards and navigate.
- [ ] 17 Close via Settings / Exit; relaunch and verify theme, font, layout and saved posts persist.
- [ ] 18 Settings: Clear local bookmarks; check Saved.
- [ ] 19 Settings: About / diagnostics; X or O closes.
- [ ] 20 Settings: Reload local content; home returns with correct mode.
- [ ] 21 Optional: create posts.tsv and PNG as described in README; reload and confirm actual local image and text display.
- [ ] 22 Switch off Wi-Fi; all offline functions continue.
- [ ] 23 Suspend/resume and switch apps; note visual corruption or crashes.
- [ ] 24 Browse for 10 minutes; check sluggishness, touch, focus and text overlap.
- [ ] 25 Exit and reopen multiple times.

## Report
Console model / firmware, Actions run ID, test number, PASS/FAIL, exact steps, expected vs observed, screenshots. Do not include credentials. Report untested items as NOT TESTED.

## Out of scope
Reddit API, online search, real comments, real vote counts, account login, posting/voting, video/GIF decoding, automatic updater and CPU telemetry. Imported PNG is fit-to-screen only; zoom/gallery is a demo illustration test.
