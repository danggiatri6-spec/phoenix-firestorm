# Avatar Toolbar Outfit Sets — Firestorm 7.2.5 / InRealm

Target branch: `migration/inrealm-firestorm-7.2.5`

## Product behavior

The Avatar icon in the left-side floating/side panel opens **My Outfits**, a personal outfit-set library. Each saved outfit is a named, grouped, previewable set that can be worn again. Outfit preview thumbnails are stored in the InRealm cloud service so they can sync across the user's supported Viewer installs and appear in future web/mobile outfit galleries.

## Save the current look as an outfit

The primary action is **Save Current Outfit**. Snapshot the currently worn appearance into one outfit folder/set using inventory links or the viewer's native outfit mechanism (do not duplicate asset payloads). Include all currently worn/equipped appearance items supported by the native inventory system:

- Shape/body shape and body appearance settings
- Skin, tattoos, universal layers, body/face details and other worn texture layers
- Hair, eyes and other avatar appearance components
- Clothing across all wearable layers and garment types
- Shoes, socks, gloves and other footwear/accessory wearables
- Attachments and worn accessories
- Any additional wearable type recognized by the viewer at save time

Preserve item links, permissions, asset references and the native replace/attach/detach behavior. Never silently omit a worn item: show an item-count summary and any unsupported or no-copy item warning before saving. Saving an outfit must not unexpectedly change the avatar's current appearance.

## Outfit metadata

Every saved set has editable metadata:

- **Name** — user-defined
- **Group** — user-defined category; create, rename and move between groups; support an uncategorized group
- **Preview image** — user-selected image or a captured avatar preview; change or clear it later
- **Contents** — inspect the saved component list and optionally update from current wear
- **Cloud sync status** — local thumbnail pending upload, uploaded, or upload error

Metadata should remain linked to the native inventory outfit/folder using a stable outfit identifier plus inventory folder UUID where available. Name/group/thumbnail metadata must not rely only on mutable folder display names.

## InRealm cloud preview image storage

Store **only the outfit thumbnail/preview image and non-sensitive display metadata** on InRealm servers. Do not upload SL clothing, skin, shape, texture assets, attachment contents, inventory exports, asset UUID lists or other wearable payloads to the cloud as part of thumbnail sync.

Suggested API contract (versioned, authenticated, user-scoped):

- Upload/replace preview: `PUT /api/v1/users/me/outfits/{outfit_id}/preview`
- Read preview/metadata: `GET /api/v1/users/me/outfits/{outfit_id}`
- Delete preview: `DELETE /api/v1/users/me/outfits/{outfit_id}/preview`
- List cloud-backed outfit cards: `GET /api/v1/users/me/outfits`

Use private object storage (e.g. S3-compatible storage/R2) with opaque object keys; access via authenticated API or short-lived signed URLs, never public bucket listing. Validate MIME type, file signature, pixel dimensions and upload size; re-encode to a safe thumbnail format and strip EXIF/location metadata. Generate a small gallery thumbnail and optionally keep a user-approved higher-resolution preview. Enforce per-user quota and rate limits.

The Viewer should upload only after the user confirms cloud sync, show progress/error/retry, and retain a local cached thumbnail for offline viewing. A cloud failure must not prevent saving or wearing the outfit locally. User can disable sync, delete a cloud image, or request account data deletion. Do not expose private outfit previews to other users unless the owner explicitly shares them.

## My Outfits panel

Opening the left-panel Avatar icon shows a gallery/list with:

- Group navigation and group filtering
- Outfit cards with preview, name and group
- Wear / replace current outfit, edit metadata, update from current wear, duplicate set, delete set
- Detail view listing Shape, Skin, texture layers, Hair, Clothes, Shoes, Accessories, Attachments and other worn items
- Empty-state action to save the current look
- Cloud sync badge and preview upload/retry action

Wear action must use normal SL inventory permissions and native outfit-change flow. Display progress and failure reasons; do not bypass permissions or force-copy assets. Confirm destructive deletion and warn when a saved set references missing inventory items.

## UX and compatibility

- Keep the left-side Avatar icon as the entry point; tooltip and accessible label: **My Outfits**.
- Preserve the existing Avatar/Appearance and Inventory workflows; this gallery is an outfit-set layer, not a replacement for inventory.
- Player mode can browse, save, preview and wear outfits. Creator-only build/edit tools remain gated separately.
- Persist custom preview, name and group across restart and inventory refresh.
- Preview images should be user supplied or locally captured; validate supported image formats and reasonable dimensions.
- Keep SL-native outfit behavior and InRealm avatar extensions compatible; include custom skin/UV overlay references in the local outfit manifest where those extensions are active.

## Acceptance criteria

1. Save Current Outfit creates one reusable set containing all supported currently worn items, including shape, skin, clothing, shoes and attachments.
2. User can set/edit outfit name, preview image and group independently.
3. Preview upload/sync is authenticated, private by default, and works across supported Viewer installs.
4. Grouped outfit cards remain visible after restart and can be filtered by group.
5. Wearing a set restores its saved appearance through native inventory permission and attachment flows.
6. Item detail view makes omissions or missing inventory references visible.
7. Saving metadata or preview never changes the currently worn avatar.
8. No SL asset payloads or inventory item UUID manifests are uploaded; cloud stores thumbnails and minimal user-owned metadata only.
9. Cloud outage does not block local outfit saving, browsing or wearing.
10. Owner can remove cloud preview and disable sync; private previews are never public by default.

## Implementation note

This document defines the requested behavior and acceptance contract. It is not a claim that the UI, InRealm API, storage integration or outfit-wear integration is already implemented or build-verified.


## Native outfit ownership and no-cost save path

The outfit set itself is a **viewer-side organization of SL inventory references**, not a new paid SL asset upload. Saving the current look must use the SL-native outfit/folder/link workflow and must not upload texture, mesh, skin, shape or clothing payloads again. Creating, naming, grouping or updating the outfit metadata is not an SL asset upload operation and must not trigger an SL upload fee.

- **SL Inventory is authoritative** for wearable assets, item permissions, asset availability and native wear/replace behavior.
- The native outfit folder/set stores the inventory references needed to restore the look. Prefer inventory links where supported; do not create duplicate asset payloads.
- **InRealm cloud is a companion metadata/preview service**, not an asset host for SL wearables. It may store user-defined outfit name, group, preview thumbnail, opaque outfit record ID and sync timestamps/status.
- Do not send inventory item UUID lists, asset UUIDs, asset payloads, exported inventory archives or permission-bearing inventory details to InRealm cloud.
- If a cloud record cannot be resolved to the user's current SL inventory outfit, show “Inventory outfit not found / relink required”; never fabricate assets or silently claim the outfit can be worn.
- Across devices, resolve cloud metadata against the authenticated user's SL inventory using a local mapping or supported native outfit identifier. If identifiers differ or are unavailable, offer a user-confirmed relink by selecting the corresponding local outfit folder. Avoid fuzzy auto-matching that could apply the wrong appearance.
- Cloud metadata/preview sync must not be required to save, edit, browse or wear a native outfit. Local/native actions remain available offline; queue metadata sync and show pending/error status.
- Updating an outfit from current wear updates the native outfit references and metadata only; it does not re-upload the underlying SL textures or wearables.
- Preview screenshot upload is a separate optional cloud operation and must never be confused with uploading an SL texture asset.

## Sync and conflict behavior

- Local native inventory changes take precedence for the actual wearable contents; cloud sync never overwrites SL inventory.
- Name/group/preview metadata uses a per-outfit revision or updated-at value. If edits conflict across devices, keep the native outfit untouched and show a metadata conflict resolution choice (keep this device / use cloud metadata).
- Deleting a cloud card or preview must not delete the SL inventory outfit. Deleting the native outfit must not automatically erase cloud metadata unless the user confirms removal of the linked cloud card.
- Cloud account disconnect, API errors or quota exhaustion must not block native outfit operations.
- Clearly label the separate actions: **Save SL Outfit** (native inventory, no asset upload), **Sync Preview & Details** (optional InRealm cloud metadata/thumbnail sync), and **Upload SL Asset** (only when user explicitly chooses an SL asset upload flow).

## Implementation sequence

1. Inventory/Viewer layer: create and restore native outfit references, detect worn items, surface unsupported/missing/no-copy constraints.
2. Local metadata layer: outfit stable local key, custom name/group, preview path and inventory-folder association; persist through restart.
3. Optional InRealm sync: authenticated metadata + preview API, private storage, queued retry and conflict UI.
4. Gallery UX: Avatar toolbar entry, grouped cards, detail/inspect, wear/update/duplicate/delete and sync status.
5. Validation: test no asset upload calls during Save SL Outfit; offline save/wear; account inventory refresh; missing item and permission cases; preview sync failure/retry; cross-device relink.

## Explicit fee boundary

This feature must not advertise “cloud storage avoids SL upload fees” for assets that still need to be uploaded to SL. It can accurately advertise: **“Save and organize SL-native outfits without re-uploading the outfit's existing assets; optionally sync outfit names, groups and preview images through InRealm.”**


## Long-term texture and wearable asset strategy

Use a **SL-native-first asset strategy** for avatar appearance in SL regions. Existing SL inventory textures, skins, shapes, clothing and attachments remain the preferred source whenever the user is wearing SL-native content. InRealm must not re-host, mirror, proxy-download or redistribute SL asset payloads as a way to avoid SL upload fees or asset permissions.

### Asset source tiers

1. **SL-native inventory assets — default for SL mode**
   - Reuse assets already present in the user's SL inventory and the viewer's normal authenticated asset-fetch/render path.
   - Outfit save/update/wear stores or resolves native inventory links; it never re-uploads the referenced texture.
   - Purchased or creator-provided SL wearables can be reused across outfits according to SL permissions.
   - A new user-created texture that must become an SL inventory asset still follows the official SL upload path and its applicable fee/account rules.

2. **InRealm-owned custom assets — optional extension**
   - Only use for InRealm-specific scenes/avatar rendering or explicitly supported custom overlay features that do not claim to be native SL inventory assets.
   - Store only user-supplied or properly licensed files, with private per-user access, quotas, deletion/export controls and clear ownership/permission declarations.
   - Do not imply that an InRealm-hosted texture automatically becomes visible to standard SL viewers or can be worn as a native SL skin.
   - Do not copy SL-fetched textures into InRealm storage. Do not use asset UUIDs as public URLs or assume UUID knowledge grants access.

3. **Cross-mode compatibility**
   - Keep a source/type marker in local viewer state (e.g. SL inventory wearable vs InRealm custom overlay) so rendering and export behavior remain explicit.
   - SL mode resolves SL assets only through supported SL viewer asset services and permissions.
   - InRealm custom overlays are rendered only through the InRealm extension path and are not silently injected into native SL wearables.
   - Web/mobile clients may show the outfit preview and metadata, but must not promise full-resolution SL wearable rendering unless a separately authorized, supported asset-delivery mechanism exists.

### Cost and user messaging

- Saving, grouping, renaming or re-wearing an existing SL outfit does not itself incur a texture upload fee.
- Reusing an already-uploaded SL texture does not require another upload.
- Uploading a newly created texture to SL may incur a fee according to current Linden Lab membership and resolution pricing; show the SL upload confirmation/price through the native upload flow.
- InRealm cloud preview storage is separate from SL texture upload and must never be described as a way to bypass SL fees.
- Prefer reusing existing SL content and avoiding duplicate uploads. Do not make InRealm promise unlimited free texture hosting; any InRealm custom asset storage must have a sustainable quota or paid plan.

### Acceptance criteria for asset-source separation

1. Existing SL skin/texture assets render through the normal SL viewer asset path without a second upload.
2. Saving or switching outfits causes no texture-upload request.
3. New SL texture uploads remain explicit user actions and display the official fee confirmation.
4. InRealm custom textures are clearly marked as InRealm-only unless a supported native SL import path is completed.
5. No SL asset payload is copied into InRealm cloud storage or exposed through a public URL.
6. Web/mobile gallery previews remain available without exposing underlying SL inventory assets.
