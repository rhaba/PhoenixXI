# Releasing FarplaneUI

A release goes to two public places: farplane.org and the [PhoenixXI repository](https://github.com/rhaba/PhoenixXI). It isn't finished until both have it. From 0.11.9 to 3.39 the second was forgotten, and it still said "Pending review" weeks after Phoenix staff had approved FarplaneUI.

Each step that others can see (publishing the site, pushing, creating the GitHub release) needs the user's go-ahead.

## 1. Before you build

- Set `kPluginVersion` in `src/version.hpp` and move the changelog's Unreleased entries under the new version.
- **Parchment and Nightfall** were taken out before 3.40 was published, because they use UnboundXI's artwork. Git history has them (`0acacd5`). Don't bring them back, or publish a build that has them, without its owner's written permission.

## 2. farplane.org

`tools\release.ps1 -Publish` builds, tests, makes the installer and publishes it. Signing is in `signing.md`. It leaves two things the next step needs: `release\<version>\` and `out\stage\<version>\`, the exact files the installer carries. When it is done it prints the commands below with this release's values.

## 3. The PhoenixXI repository

In an up-to-date clone of `rhaba/PhoenixXI`:

1. Check that the page is still true. `tools/farplaneui_readme.md` lists the packets FarplaneUI sends, the commands it types and where it connects. Compare it with what changed since the last release (`<last>` is that release's commit), and edit it if needed:

   ```
   git diff <last> <commit> -G"AddOutgoingPacket|QueueCommand|kHost" -- src
   ```

2. Rebuild the source folder and the page. The script leaves out files that aren't ours to publish, and stops if it finds UnboundXI artwork:

   ```
   python tools/publish_farplaneui.py <this repository> <commit> <release date> <SHA-256 of FarplaneUI.dll>
   ```

3. Make the ZIP from the installer's own files:

   ```
   python tools/farplaneui_zip.py <this repository>/out/stage/<version> <version> <output folder>
   ```

4. Commit and push to `main`.
5. Create the GitHub release `farplaneui-v<version>`, titled "FarplaneUI <version>", with three files: `FarplaneUI-Setup-<version>.exe`, `FarplaneUI-<version>.zip`, and a `SHA256SUMS.txt` that covers those two.
6. Download the files again and check them against `SHA256SUMS.txt`. Open the page and follow its download link.

Phoenix staff approved FarplaneUI as a whole on 2026-12-04, updates included, so a new version isn't resubmitted.
