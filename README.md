# HTML Deck 2.0.3
Native, ad-free local web-app runner for iPad and iPhone (iOS 15+). No subscriptions, accounts, app analytics, or paid unlocks. Open only trusted HTML: scripts in imported projects can access their own project resources and can make network requests.

## Install
See START-HERE.txt. Build 2.0.3 exclusively with the official Apple SDK; the previous Linux-linked experimental IPA should not be reused. Run the GitHub Actions workflow or `bash build.sh` on a Mac. This workflow has not yet been run here. The IPA will require re-signing. A minimal startup trace is written to HTMLDeck-launch.log when app code reaches its entry point; it does not capture crashes before main.

## Use
- Import a standalone HTML file, or a full ZIP/folder for projects with relative or root-relative assets. In a project folder, tap Run to open index.html when present, or tap another HTML file. Open HTML via Files' Open In / Share when iOS offers HTML Deck.
- HTML file inputs use WebKit's built-in iOS upload picker; choose files, multiple files, photos or other supported sources as offered by iPadOS. The app does not automatically grant access to arbitrary Files content. JavaScript can use the standard File/Blob APIs on files explicitly selected by the user.
- The read-only HTTP runtime binds to 127.0.0.1 only. Stable project-specific ports support same-origin fetch, ES modules, browser storage and ordinary local media ranges. Single files are served alone; group assets in a project folder. If a port is unavailable or the initial HTTP navigation fails, the viewer falls back to file mode and logs the reason. It is not a PHP/Python/Node server, not a LAN server, and not a complete replacement for Safari. HTTPS, external API CORS, browser feature availability, memory limits, and system permissions still apply. The loopback runtime is not a security boundary against other native local processes.
- Downloads use native WKDownload and are saved to On My iPad > HTML Deck > HTML Deck Downloads (or Manage > Open downloads). Supports ordinary downloads and intended support for generated Blob downloads, subject to WebKit. PDF, screenshots, original-file sharing, current DOM HTML export (not a full offline archive). Downloads aren't guaranteed to continue after leaving the app or closing the page.
- Page tools: fullscreen, page zoom, find, back/forward, reload and return to entry. Developer tools: console/error log (main frame only, last 200 messages), explicit JS evaluation, rendered DOM, source editor with backup for local UTF-8 files up to 2 MB. Cloud copies are read-only in the editor. Safari Web Inspector opt-in on iOS 16.4+ requires a Mac. No general native filesystem JS bridge.
- Private browser sessions are nonpersistent; the setting applies to the next opened page. Persistent storage is based on the project path/origin, not a permanent project UUID. Renaming or moving a project may change the origin; reusing an old name can reuse its browser data. Manage > Clear all browser storage removes all persistent website data, not imported files. Private mode is not a VPN or a network blocker.
- Local library, search within current folder, rename, move, delete, share. Basic Markdown viewer. Choose a dedicated iCloud Drive folder through Manage for a Files-backed library; cloud files are staged in local temporary storage, not live edited; provider sync is managed by iPadOS. Cloud sync is not a dedicated service.
- ZIP import supports stored/deflate UTF-8 names, path and CRC checks; 512 MB compressed/1 GB expanded/256 MB per file/20,000 entries limits. Large imports are synchronous and may temporarily block the UI. Heavy web apps may exhaust memory. No promise of unlimited file size or background execution.

## Tests
Import `HTMLDeck-2.0-test-project.zip` and open `index.html`. Follow the interactive tests on the page. Test with airplane mode, reopen the page to check persistence, and inspect Downloads. The native test suite can be run on Linux:
```
cc -shared -fPIC -O2 LocalServer.c -pthread -o /tmp/libhdserver.so
python3 tests/test_server.py
```
21 tests passed: routing, MIME types, query strings, Unicode-compatible percent decoding, HEAD, ranges, traversal/symlink rejection, host/origin restrictions, missing/empty files, parallel requests, single-file isolation. This does not verify the iOS binary.

## Startup crash mitigation
The 2.0.1 report shows a crash at the call to setWindow: from application:didFinishLaunchingWithOptions:. Version 2.0.3 and later avoid that setter at launch, prefixes native class names to reduce collision risk in a shared process, and logs startup checkpoints. It is a targeted mitigation, not a verified fix. Build with the official iOS SDK, launch outside LiveContainer first if possible, and then test in LiveContainer.
