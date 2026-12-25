# LUCXSTORE

Independent PlayStation 3 homebrew catalog.

## Alpha 0.2

- Native package metadata uses `CATEGORY=HG` (standard HDD application in the Game column).
- Branded XMB icon (`ICON0.PNG`) and background (`PIC1.PNG`).
- Native DualShock 3 navigation with category, catalog and details screens.
- Original cover art and a web catalog with source links.
- Curated homebrew games, utilities and ports; empty/unverified fixes are not shown as fake entries.

## Important limitations

This alpha is a browsable catalog, **not yet an in-app downloader/installer**. The native PS3 screen displays catalog entries and their source names. Network downloads, remote cover retrieval and package installation from inside LUCXSTORE are not implemented yet. Use the source links in the web catalog to read the official install steps.

The PKG is built with PSL1GHT. A successful GitHub Actions build does not replace testing on a physical PS3.

## XMB placement

The PKG is configured as a standard HDD application (CATEGORY HG), so it should appear in the PS3 Game column after installation. Exact ordering among webMAN MOD custom entries is controlled by webMAN/XMB configuration and cannot be guaranteed by the PKG alone. This project does not overwrite `category_game.xml` or other system XMB files.

## Catalog sources

- SGT Puzzles: https://store.brewology.com/ps3/sgt-puzzles/
- Winters End: https://store.brewology.com/ahomebrew.php?brewid=96
- PKGi PS3: https://github.com/bucanero/pkgi-ps3/releases
- Apollo Save Tool: https://github.com/bucanero/apollo-ps3/releases
- webMAN MOD: https://github.com/aldostools/webMAN-MOD/releases
- Ports: Brewology PS3 homebrew catalog

Ports may require game data supplied separately by the user. LUCXSTORE does not host commercial game data or keys.

Credits: Lucas / LucXMB; PSL1GHT contributors (license in `ps3/PSL1GHT-LICENSE.txt`).
