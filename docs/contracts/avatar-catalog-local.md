# InRealm Local Avatar Catalog — Firestorm 7.2.5 Contract

Target repository: `danggiatri6-spec/phoenix-firestorm`
Target branch: `migration/inrealm-firestorm-7.2.5`

## 1. Purpose and non-goals

The Avatar Catalog is a local, offline-capable discovery and organization layer for complete avatar looks. It is not a second appearance engine, a replacement for SL Inventory, or an InRealm-cloud account feature.

A catalog entry represents one **Full Avatar Look** and points to a native SL Inventory outfit folder once that folder exists in the logged-in account. The Viewer remains responsible for inventory permissions, missing-item handling, attachment behavior and applying the appearance.

The catalog must continue to open and display locally cached entries when InRealm services are unavailable. Actual wear/replace still requires a logged-in SL session and accessible SL Inventory.

## 2. Reuse the existing Firestorm Appearance surface

The target branch already has the native Appearance side panel and Outfit Gallery:
- `indra/newview/llsidepanelappearance.cpp/.h`
- `indra/newview/lloutfitgallery.cpp/.h`
- `indra/newview/llpaneloutfitsinventory.cpp/.h`

Do not add a second top-level Avatar toolbar button or a parallel outfit gallery. The target branch's `panel_outfits_inventory.xml` currently declares three tabs: `outfit_gallery_tab` (Outfit Gallery), `outfitslist_tab` (Outfits), and `cof_tab` (Wearing). Add Catalog as a fourth tab in this existing `appearance_tabs` container. Keep the current Avatar/Appearance toolbar entry and all three native tabs unchanged.

The Catalog is a separate view from My Outfits:
- **My Outfits** remains the authoritative browser for native `FT_OUTFIT` folders.
- **Catalog** is a curated/local index of looks, which may include local metadata and cover art, and resolves each installed entry to a native inventory folder before enabling Wear.

The concrete integration points are `indra/newview/skins/default/xui/en/panel_outfits_inventory.xml` (new tab declaration) and `LLPanelOutfitsInventory::initTabPanels()` / `onTabChange()` in `llpaneloutfitsinventory.cpp` (panel registration and tab activation). The current `LLPanelOutfitsInventory::updateListCommands()` and `onWearButtonClick()` assume only the existing outfit list/gallery tabs; Catalog-specific actions should live inside the Catalog panel rather than accidentally inheriting trash/save/wear toolbar actions. `LLSidepanelAppearance` already opens the native inventory panel and should not be replaced.

No new webview is required. Prefer native LLPanel/LLFloater controls and direct C++ calls into the existing appearance manager. Do not expose a generic browser-to-viewer command bridge for catalog actions.

## 3. Catalog entry and local package format

Use a versioned JSON manifest, optionally distributed inside a `.avatarpack` ZIP archive. The package is metadata and presentation only; it is not a container for SL asset payloads.

Example manifest:

```json
{
  "format": "inrealm.avatarpack",
  "format_version": 1,
  "catalog_id": "creator.example.starter-casual",
  "title": "Starter Casual",
  "description": "A complete casual avatar look.",
  "creator": "Example Creator",
  "tags": ["casual", "starter"],
  "cover": "preview/cover.png",
  "inventory_binding": {
    "grid": "agni",
    "folder_id": null,
    "folder_path_hint": "My Outfits/Starter Casual",
    "binding_state": "needs_user_binding"
  }
}
```

Rules:
- `catalog_id` is a package identity, not an SL asset UUID.
- `folder_id` is populated only after the folder is confirmed in the current account's inventory.
- A path hint is for user-assisted matching only. Never resolve a wearable folder by display name/path alone when a UUID is available.
- If the inventory folder UUID is unknown (for example, before a delivered pack is accepted), show **Bind Inventory Outfit**. Let the user select the corresponding native outfit folder.
- Bindings are account/grid scoped. Never reuse an Agni folder UUID as if it were valid on another grid or account.
- Unknown manifest fields must be ignored safely; unsupported future major format versions must be rejected with a clear message.
- Validate archive paths and image dimensions; reject path traversal, executable content and unexpected embedded binaries.

## 4. Inventory delivery is separate from catalog installation

A local `.avatarpack` cannot create or grant SL wearable assets. It must not pretend that a preview image or metadata file is a wearable.

For a catalog entry without a resolved inventory binding:
1. The entry may be browsed and previewed locally.
2. Wear/Replace and Add remain disabled.
3. The UI explains that the corresponding outfit must first exist in SL Inventory.
4. After the user receives or creates the outfit through a legitimate SL delivery/creation flow, the user binds the catalog entry to that native `FT_OUTFIT` folder.

Do not copy, proxy, mirror or re-host SL asset payloads in the package or InRealm cloud.

## 5. Wear operations

Once a binding is verified against the current logged-in inventory:
- **Wear / Replace** calls `LLAppearanceMgr::replaceCurrentOutfit(folder_id)`. The existing implementation resolves the inventory category and delegates to `wearInventoryCategory(category, false, false)`.
- **Add** calls `LLAppearanceMgr::addCategoryToCurrentOutfit(folder_id)`. The existing implementation delegates to `wearInventoryCategory(category, false, true)`.
- These are the exact public native methods already used by the existing Outfit Gallery / appearance code; use them instead of reimplementing wear logic.
- The operation must use the same permission, attachment, wearable and COF update behavior as My Outfits.
- Do not synthesize inventory links or bypass SL permission checks.
- Do not route catalog actions through arbitrary `secondlife:///app/` strings.

The existing Viewer URL handlers `wear_folder` and `add_folder` are documented compatibility routes, but they are marked `UNTRUSTED_BLOCK`. Do not weaken that security boundary or mark arbitrary remote/local web content as trusted to make the Catalog work. A native UI should call the same internal appearance operations directly.

Before enabling a wear action, confirm that the folder exists in the current account's inventory and is an outfit folder. Handle inventory not yet fetched, missing folders, stale bindings and cross-grid mismatch as explicit states.

## 6. Preview images

Catalog cover art and native Outfit Gallery folder thumbnails are distinct:
- A package may carry a local cover image for offline catalog browsing.
- The corresponding native SL outfit folder may independently have its SL Inventory folder thumbnail.
- When available, prefer the native folder thumbnail for the My Outfits view.
- Never upload local catalog cover art to InRealm cloud automatically.
- Do not route SL folder-thumbnail assignment through ordinary paid texture upload. Use the existing native folder-image/thumbnail implementation.

## 7. Local storage and cloud independence

Store imported packages and the catalog index under the Viewer user-data directory, using a versioned local manifest/index. The local index is a cache and presentation layer; SL Inventory remains authoritative for outfit identity and wearable contents.

Required behavior:
- Catalog opens without InRealm login or network access.
- Imported local packages remain browseable offline.
- A catalog entry with a valid cached folder UUID may show stale metadata offline, but Wear is unavailable without a live SL session.
- When logged into SL, revalidate bindings against the current grid/account inventory before performing actions.
- Cloud catalog feeds, creator storefronts, ratings, and synchronization are optional adapters. They must not block startup, Appearance panel opening, My Outfits, outfit save, preview, or wear.
- Cloud adapter failure must time out asynchronously and leave local catalog/My Outfits usable.

## 8. UI states and actions

Each card may show:
- Cover image
- Look name and creator
- Style tags
- Inventory binding state: Installed / Needs binding / Missing from Inventory / Wrong grid
- Wear / Replace and Add actions when eligible

Card actions:
- **Wear / Replace** — replace current look using native appearance flow.
- **Add** — append supported contents using native appearance flow.
- **Bind Inventory Outfit** — user selects an existing native outfit folder.
- **Open in My Outfits** — focus/select the bound native folder in the existing gallery.
- **Remove from Catalog** — remove only the local catalog entry; never delete the SL Inventory folder.
- **Delete Outfit** — not offered from Catalog. Destructive inventory deletion remains in My Outfits with its existing confirmation flow.

Do not add an ambiguous single “Delete” action.

## 9. Acceptance criteria

1. Catalog is accessible from the existing Avatar/Appearance surface; no duplicate top-level Avatar toolbar entry is introduced.
2. My Outfits remains the native inventory-backed gallery and is not replaced.
3. Catalog can import and browse a local `.avatarpack` while offline and without an InRealm account.
4. A package without an inventory binding cannot wear, replace or add anything.
5. Binding requires the user to select/confirm a native outfit folder from the current account/grid.
6. Wear and Add use native appearance-manager operations and do not bypass inventory permissions.
7. A missing or cross-grid binding is clearly reported and never silently remapped by name.
8. Removing a Catalog entry never deletes the corresponding SL Inventory outfit.
9. No SL wearable asset payload is uploaded to InRealm cloud or copied into the package.
10. Cloud/API failure does not block SL login, local catalog browsing, My Outfits, outfit save, preview or wear.

## 10. Implementation status

The first native UI scaffold has been added to the target branch:
- `indra/newview/llpanelavatarcatalog.h/.cpp` defines `LLPanelAvatarCatalog`, a native `LLPanelAppearanceTab` implementation with safe no-op menu/action handlers.
- `indra/newview/skins/default/xui/en/panel_avatar_catalog.xml` provides the initial Catalog tab layout and explains the local/offline and Inventory-ownership model.
- `panel_outfits_inventory.xml` registers Catalog as the fourth tab in the existing Appearance tab container.
- `LLPanelOutfitsInventory` registers the panel, and hides the generic Save/Wear command strip while Catalog is active so existing Outfit actions cannot accidentally target the Catalog.
- `indra/newview/CMakeLists.txt` includes the new C++ source.

This is a UI scaffold only. It does not yet load preset metadata, display real catalog cards, persist local entries, bind Inventory folders, or execute Wear/Add actions. No compile or runtime test is claimed. The next implementation step is a local catalog data provider and safe local persistence, followed by explicit user-assisted binding to verified account/grid-scoped Inventory folders. Built-in preset metadata must remain separate from SL wearable assets; do not build a cloud-backed installer.
