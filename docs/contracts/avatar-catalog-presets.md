# InRealm Preset Outfit Catalog — Local Distribution Contract

Target branch: `migration/inrealm-firestorm-7.2.5`

## 1. Product definition

A preset Outfit is a complete Avatar Look, not a clothing-only bundle. Its intended appearance may include Shape, Skin, body parts, clothing, footwear, hair, attachments and HUDs. The Catalog card represents the complete look, while the actual wearable contents remain native Second Life Inventory items.

The Catalog and its bundled preset index must work without an InRealm account, InRealm API, or InRealm cloud service.

## 2. What may ship with the Viewer

The installer may include:
- Versioned preset metadata (title, creator/attribution, category, tags, description).
- Preview/cover images that the distributor has permission to redistribute.
- Optional instructions and a suggested Inventory folder path.
- A stable local catalog identifier.

The installer must not include SL asset payloads copied from a user's Inventory, marketplace delivery, or third-party commercial products unless the asset owner has explicitly licensed redistribution in that form. A Copy permission on an in-world item allows the user to copy/use it under SL permissions; it does not grant the Viewer publisher permission to redistribute that asset to every installer.

## 3. Preset source types

Each preset must declare one of these source types:

### A. Viewer metadata preset

Ships only its card metadata and cover. It is browseable offline, but Wear/Add stay disabled until the user binds it to a matching native outfit folder in the current account and grid.

### B. Second Life Library preset

May point to a candidate folder in the logged-in grid's Library inventory. Resolve the folder at runtime by traversing the Library inventory and validating that it is an outfit category with usable contents. Do not hard-code a UUID copied from another account or grid. If the candidate is absent or ambiguous, ask the user to bind a folder manually.

### C. User-installed preset

The user receives or purchases the outfit through normal SL delivery, saves/organizes it as a native My Outfits folder, then binds the local Catalog card to that folder. The Catalog stores only the account/grid-scoped folder binding, not the assets.

### D. Creator-authorized redistributable pack

A future package type may include actual assets only when the creator has explicitly granted redistribution rights and the asset format/licensing permits it. This is not part of the initial implementation. Never infer redistribution permission from Copy/Modify/Transfer flags alone.

## 4. Binding and safety

A binding is scoped to the current grid and account. Before Wear/Replace or Add:
1. Confirm the SL session is logged in and inventory fetch is complete.
2. Resolve the bound category in the current inventory/library model.
3. Confirm it is a valid outfit folder and belongs to the expected source scope.
4. Revalidate at action time; cached bindings are not proof that the folder still exists.
5. Call the existing native appearance-manager operation.

A folder path or display name is only a user-facing hint. Never silently bind by name when multiple folders match. Missing, ambiguous, wrong-grid and not-yet-fetched states must remain distinct.

## 5. Preset actions

- Browse / preview: always available for locally installed metadata.
- Bind Inventory Outfit: available when no valid binding exists.
- Wear / Replace: calls native `LLAppearanceMgr::replaceCurrentOutfit(folder_id)`.
- Add: calls native `LLAppearanceMgr::addCategoryToCurrentOutfit(folder_id)`.
- Remove from Catalog: removes only the local entry.
- Unbind: clears only the local folder association.
- No Catalog action may delete the native SL Inventory folder or its contents.

## 6. Offline behavior

- Bundled metadata and cover art are available offline.
- User-imported catalog metadata remains local.
- Wear/Add require an active SL session and a verified inventory binding.
- No cloud request may block Viewer startup, opening Appearance, browsing presets, My Outfits, or native Outfit operations.

## 7. Initial release scope

Initial release includes only metadata presets and user-installed presets. Library discovery may be added after its behavior is verified against the supported grids. Creator-authorized asset redistribution is explicitly out of scope.

Acceptance criteria:
1. A fresh install can browse bundled preset cards with no InRealm account or network.
2. A metadata-only card cannot pretend to be wearable.
3. A user can bind a card to an outfit folder they actually possess.
4. The same local card can be rebound independently on another account/grid.
5. Wear/Add use native appearance operations and SL permission handling.
6. Removing a card never deletes SL Inventory content.
7. No third-party SL assets are redistributed without explicit authorization.
