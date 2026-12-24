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
