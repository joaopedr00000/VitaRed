# VitaRed

VitaRed is an independent, native community reader for PlayStation Vita, inspired by [RedReader](https://github.com/QuantumBadger/RedReader) by QuantumBadger and its contributors, and [Infinity for Reddit](https://github.com/Docile-Alligator/Infinity-For-Reddit) by Docile-Alligator and contributors. This initial implementation is original C++ code; it does not reuse their OAuth credentials or source code. Thanks to the VitaSDK and libvita2d contributors.

## Development preview

A native, read-only UI with offline sample content or locally imported posts. No account or network connection is required. Reddit API connectivity is not implemented; approved data access is required for live feeds. Bookmarks are local to the current session.

## Offline reading

Create `ux0:data/VitaRed/posts.tsv` with VitaShell and copy in your own or otherwise authorized content. Each UTF-8 line contains five tab-separated fields: ID, community, author, title, and body. The file is limited to 1 MiB and 200 posts. If no valid posts are loaded, the UI clearly labels fictional sample content. Restart the app after changing the file. Use Up/Down in a post to scroll, and Triangle to bookmark.

## Interface

The card-based layout uses a search header, sidebar shortcuts, an expanded media preview, compact secondary card and controller hints. Square opens local search; touch and directional controls navigate the feed. For imported posts, optionally place a PNG at `ux0:data/VitaRed/media/<id>.png` (up to 1024 x 512 and 2 MiB; IDs must contain only letters, digits, underscores or hyphens). The demo illustration and engagement counts are fictional. No account or network is used.

## Build

GitHub Actions builds the VPK. Download the VitaRed artifact from a successful Actions run and install it with VitaShell. Hardware testing is required before a stable release.

## License

GPL-3.0-or-later. VitaRed is not affiliated with Reddit or Sony.
