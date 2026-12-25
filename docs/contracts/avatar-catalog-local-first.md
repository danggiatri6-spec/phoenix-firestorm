# InRealm Avatar Catalog — Local-First Contract

Target branch: `migration/inrealm-firestorm-7.2.5`

Status: architecture/implementation contract; this file does not claim the UI or runtime behavior is implemented.

## 1. Purpose and relationship to My Outfits

The Avatar Catalog is a **discovery and organization layer** for complete avatar looks. It must not replace or fork Second Life's native appearance system.

- **My Outfits** remains the authoritative gallery and persistence system for the resident's own saved looks in SL Inventory.
- **Avatar Catalog** presents curated, imported, or locally organized look entries and connects each usable entry to an actual SL Inventory outfit folder.
- A catalog card represents one **Full Avatar Look**, not a clothing-only set: body/shape, skin and surface layers, hair, clothing, footwear, accessories, attachments, and other native items captured by the SL outfit mechanism.
- The catalog must never imply that a local metadata package contains wearable assets or can wear them without SL Inventory delivery.

The UI may be exposed as a separate tab in the existing Avatar area, adjacent to My Outfits. Do not replace the existing My Outfits tab or change its native semantics.

## 2. Three independent data layers

### A. SL Inventory — source of truth

SL Inventory owns the actual outfit folder, wearable/attachment links, permissions, assets, and native folder thumbnail. Use the folder UUID as the stable runtime identity. A display name is not a stable key.

A catalog entry is wearable only when its referenced folder exists in the logged-in account's accessible inventory and has completed inventory fetch. The viewer must validate the folder before enabling Wear/Add.

### B. Local catalog manifest — offline-capable metadata

The local catalog stores presentation metadata and a folder reference. It must not contain copies of SL asset payloads, wearable UUID inventories, private asset URLs, or a shadow copy of the outfit.

Suggested storage:
- User-writable catalog directory under the viewer's normal per-account settings/cache area.
- Versioned JSON manifest files, one catalog or pack per file.
- Local thumbnail cache may contain rendered copies for fast display, but the SL folder thumbnail remains authoritative and the cache must be refreshable.
- Export/import copies catalog metadata only. It does not transfer or duplicate SL inventory assets.

### C. Optional InRealm cloud — non-authoritative distribution

Cloud may optionally distribute signed catalog metadata, creator descriptions, tags, ratings, and thumbnail previews. It must not be required for local catalog browsing, SL Inventory browsing, saving outfits, changing outfits, or wearing a folder.

Cloud calls must be asynchronous, cancellable, bounded by timeouts, and isolated from the viewer's main/UI thread. A cloud outage or missing InRealm account must degrade to local catalog content without blocking SL operations.

## 3. Local manifest schema

Use a versioned schema. Example:

```json
{
  "schema_version": 1,
  "catalog_id": "local:personal",
  "title": "My Avatar Looks",
  "entries": [
    {
      "entry_id": "look:summer-evening",
      "title": "Summer Evening",
      "description": "Light summer look",
      "tags": ["summer", "casual"],
      "inventory": {
        "grid_id": "agni",
        "outfit_folder_id": "00000000-0000-0000-0000-000000000000"
      },
      "thumbnail": {
        "source": "sl_inventory_folder",
        "cache_key": "00000000-0000-0000-0000-000000000000"
      },
      "origin": "user"
    }
  ]
}
```

Rules:
- `schema_version` is mandatory; reject unsupported future versions safely and preserve the file.
- `catalog_id` and `entry_id` are local metadata identifiers, not SL inventory identifiers.
- `grid_id` prevents a folder UUID from being accidentally resolved against the wrong grid. For the main Second Life grid use the viewer's canonical grid identifier, not a user-entered label.
- `outfit_folder_id` must be a UUID obtained from the user's inventory or a verified delivery/installation result. Never invent one, resolve by name silently, or assume UUIDs are portable across accounts.
- `thumbnail.source` defaults to `sl_inventory_folder`. A local-only cover may be used for an uninstalled preview, but the UI must mark it as a catalog preview, not as the SL outfit's saved folder image.
- Do not persist credentials, session tokens, capability URLs, or raw SL asset data in the manifest.

## 4. Entry lifecycle

1. **Browse** — show local manifest entries immediately, even before SL Inventory has finished loading. Mark inventory-dependent actions unavailable while logged out or while the folder is unresolved.
2. **Resolve** — once logged into the matching grid, resolve `outfit_folder_id` through the native inventory model. Confirm it is an outfit/category folder and belongs to the current user's inventory or an explicitly supported Library location.
3. **Wear** — invoke the existing native appearance manager with replacement semantics. Preserve normal SL permission, attachment, COF and wearable handling. Show progress and native failure results.
4. **Add** — invoke the existing native appearance manager with append semantics. Do not emulate append by manually editing the COF.
5. **Refresh** — update the card name/path/thumbnail from SL Inventory. If the folder was renamed or moved, retain UUID identity and update presentation metadata.
6. **Missing folder** — show “Not installed / folder unavailable”; offer Locate in Inventory or Re-link to another outfit folder. Never match by name without explicit user confirmation.
7. **Remove from catalog** — removes only the local catalog entry. It must not delete the SL Inventory folder.
8. **Delete outfit** — is a separate, explicit native inventory action with destructive confirmation. It must never be triggered by removing a catalog entry.

## 5. Pack import and delivery boundary

A local `.avatarpack` or JSON catalog package is metadata, not an SL wearable package.

Import may add:
- title, description, creator attribution, tags, category and version;
- a local catalog cover image;
- an optional verified SL grid identifier and outfit folder UUID, if already installed.

Import must not:
- create fake inventory folders or claim to have installed wearable assets;
- bypass SL permissions, Marketplace delivery, inventory offers, or creator restrictions;
- download or re-host SL asset payloads;
- execute scripts or arbitrary HTML/JavaScript from a catalog package.

If a pack refers to a look that is not yet in the user's inventory, the entry remains a preview/uninstalled item. The user must obtain it through a supported SL delivery mechanism (for example, an SL Marketplace purchase, in-world vendor delivery, inventory offer, or a legitimate Library item) and then explicitly link the installed outfit folder to the catalog entry.

A folder UUID from another resident is not a usable reference in the current resident's inventory. Do not assume inventory UUID portability across accounts.

## 6. Wear/Add invocation and security

Preferred implementation for a native Avatar panel: call the existing native appearance-manager API directly after resolving and validating the inventory category. This avoids introducing a web security boundary for a native UI action.

If a future bundled catalog web view is used, the existing Viewer routes are available:
- `secondlife:///app/wear_folder/?folder_id=<UUID>` — replace current outfit.
- `secondlife:///app/add_folder/?folder_id=<UUID>` — add folder contents.

These routes are protected by the command handler's untrusted-browser policy in the audited target branch. Do not weaken `UNTRUSTED_BLOCK`, mark arbitrary remote pages as trusted, or expose a generic JavaScript-to-native command bridge. A web catalog would require a bundled, integrity-checked resource and a narrowly scoped origin/navigation policy; a native panel is preferred for the first implementation.

Never accept a raw SL command URL from a remote catalog server and execute it without parsing, validating the command name, UUID, grid context, inventory ownership and user intent.

## 7. Thumbnail rules

- Installed outfit cards use the native SL Inventory folder thumbnail whenever available.
- The native folder thumbnail is separate from a regular texture item and does not need to be duplicated into the outfit folder.
- Local catalog cover images are permitted for uninstalled/discovery cards only and must be visually distinguished from the SL folder thumbnail.
- Cache is disposable. Refresh from SL Inventory when available.
- If a third-party Viewer does not render folder thumbnails, the outfit remains wearable; only the preview may be absent.

## 8. Offline and cloud-independence behavior

| Situation | Catalog behavior | Wear behavior |
|---|---|---|
| InRealm cloud unavailable | Local catalog remains browsable | Native SL wear works when logged in and inventory is available |
| InRealm account logged out | Local catalog remains browsable | Native SL wear unaffected |
| SL logged out | Local metadata and cached covers remain visible | Wear/Add disabled with clear sign-in message |
| SL inventory still fetching | Show pending state | Disable action until folder is resolved |
| SL inventory unavailable | Show last-known cached cards as stale | Do not claim a wear/sync operation succeeded |
| Folder deleted or inaccessible | Mark entry unresolved | Require re-link or supported delivery |

“Offline-capable” does not mean the viewer can log into Second Life or change a server-side outfit while disconnected from Linden Lab services.

## 9. MVP implementation sequence

1. Add the contract and schema validation tests.
2. Add a local manifest reader/writer with version validation and safe atomic writes.
3. Add an Avatar Catalog panel/tab without altering My Outfits.
4. Resolve inventory folders by UUID and grid; show installed/uninstalled/pending/missing states.
5. Wire Wear and Add to the native appearance manager, preserving native progress/error reporting.
6. Reuse SL folder thumbnails for installed looks; keep local covers for uninstalled cards only.
7. Add explicit re-link and remove-from-catalog actions.
8. Add import/export for metadata-only catalog packages.
9. Add optional cloud catalog distribution only after the local flow works with all InRealm endpoints disabled.

## 10. Acceptance criteria

- A local catalog opens and displays metadata with all InRealm endpoints disabled.
- No catalog action can silently delete or modify the SL outfit folder.
- Installed entries resolve by grid + folder UUID, never by display name alone.
- Wear and Add use native appearance-manager semantics and respect SL permissions.
- A metadata-only pack cannot be mistaken for installed wearable content.
- A missing folder is visible and can be explicitly re-linked.
- Installed outfit thumbnails come from SL Inventory folder metadata.
- Removing an entry from the catalog leaves the SL Inventory outfit intact.
- No remote catalog HTML/JavaScript is trusted or executed.
- Cloud failure never blocks My Outfits, native Inventory, or native outfit changes.

## 11. Source references

- Firestorm target branch: `indra/newview/llappearancemgr.cpp` — native outfit and folder command handling.
- Firestorm target branch: `indra/newview/llcommandhandler.cpp` — untrusted browser command restrictions.
- Firestorm target branch: `indra/newview/llfloateravatarwelcomepack.cpp` and `skins/default/xui/en/floater_avatar_welcome_pack.xml` — existing Welcome Pack web container; not the native My Outfits system.
- Linden Lab documentation: “Saving your avatar's appearance with outfits” — outfit links, gallery thumbnails, and wear/replace behavior.
- Viewer URI namespace documents `wear_folder` and `add_folder`; these are Viewer commands, not a remote asset-delivery API.


## 12. Firestorm 7.2.5 integration seam audit

The target branch was inspected before selecting the first code integration point:

- `LLSidepanelAppearance::onOpen()` in `indra/newview/llsidepanelappearance.cpp` already routes the Avatar area to `my_outfits`, `now_wearing`, `edit_outfit`, and `edit_shape`. Its first-open default is My Outfits.
- `skins/default/xui/en/sidepanel_appearance.xml` defines the existing appearance panel layout. It currently has the outfit filter and action controls; it does not define an Avatar Catalog tab.
- `LLOutfitGallery::wearSelectedOutfit()` in `indra/newview/lloutfitgallery.cpp` delegates to `LLAppearanceMgr::replaceCurrentOutfit()`.
- `LLOutfitListBase::performAction()` and the outfit context menu in `indra/newview/lloutfitslist.cpp` already route replace/add actions through `LLAppearanceMgr`.
- `indra/newview/llappearancemgr.h` exposes the native category wear APIs, including `replaceCurrentOutfit(const LLUUID&)` and `addCategoryToCurrentOutfit(const LLUUID&)`.

### Consequence for implementation

Do not fork or modify the existing Outfit Gallery to make it double as the catalog. Add a separate catalog panel owned by the Avatar appearance area, then route its two primary actions to the existing manager:

- Replace: `LLAppearanceMgr::instance().replaceCurrentOutfit(folder_id)`.
- Add: `LLAppearanceMgr::instance().addCategoryToCurrentOutfit(folder_id)`.

Before either call, resolve the UUID using `gInventory`, verify the category exists and is an allowed outfit folder on the current grid, and wait for required inventory contents to be fetched. The manager remains responsible for the actual appearance transition.

The first UI integration should be additive: preserve the current My Outfits default and all existing tabs/actions. A Catalog entry should not become a new SL inventory folder automatically; it is only a local metadata record linked to an existing folder. The exact XUI container/control design and panel lifecycle still need implementation and build validation.

**Audit scope:** this is source inspection of the named files on `migration/inrealm-firestorm-7.2.5`; no C++ or XUI source was changed in this commit, and no build/runtime test is claimed.


## 13. Local manifest implementation seam audit

The target branch already provides reusable primitives for a JSON-backed local catalog:

- `indra/llcommon/llsdjson.h/.cpp` exposes `LlsdFromJson(const boost::json::value&)` and `LlsdToJson(const LLSD&)`. The JSON schema can therefore be validated and represented as LLSD without introducing a new JSON library.
- The viewer already uses `gDirUtilp->getExpandedFilename(LL_PATH_USER_SETTINGS, ...)` for user-owned settings paths. Catalog files belong under a dedicated viewer-managed subdirectory there, not in the install directory and not in the transient cache directory.
- `indra/llcommon/llfile.h` provides UTF-8-aware file operations, including `LLFile::mkdir`, `LLFile::remove`, `LLFile::rename`, and `llifstream`/`llofstream`.
- `LLInventoryModel` exposes `isInventoryUsable()`, `getCategory(UUID)`, and root-folder accessors. These are the appropriate model-level starting points for resolving a saved folder reference; no HTTP call to InRealm is needed.

### Implementation constraints derived from those primitives

1. Parse JSON with the repository's existing Boost.JSON dependency and convert through `LlsdFromJson`; serialize with `LlsdToJson` and Boost.JSON. Do not introduce another parser dependency.
2. Validate every field and type after parsing. JSON parsing success alone does not make a manifest trustworthy. Enforce a bounded file size, bounded entry count, bounded string lengths, UUID syntax, supported schema version, and known thumbnail/origin enum values.
3. Treat imported manifests as untrusted data. Never use manifest strings as filesystem paths, executable content, URLs to auto-open, or Viewer command URLs.
4. Write to a sibling temporary file, flush/close it, then replace the destination while retaining a recoverable previous copy. `LLFile::rename` documents platform-specific replacement guarantees, so do not describe the operation as universally atomic.
5. Keep account/grid binding explicit. A folder UUID must not be resolved until the current grid is known and the inventory model is usable.
6. Store catalog metadata in user settings, but keep image cache entries disposable and rebuildable. Do not make the cache the source of truth for a card's installed status or thumbnail.
7. The exact per-account directory key and migration policy must be selected from the viewer's established grid/account settings conventions before implementation; do not invent a new account identity scheme.

**Audit scope:** this identifies existing reusable APIs from the target branch. It is not a completed manifest reader/writer, and no parser, persistence, UI, or runtime behavior has yet been implemented or tested.
