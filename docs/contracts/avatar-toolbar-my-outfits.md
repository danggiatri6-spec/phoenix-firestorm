# Avatar Toolbar Outfit Sets — Firestorm 7.2.5 / InRealm

Target branch: `migration/inrealm-firestorm-7.2.5`

## Product decision

**SL Inventory is the single source of truth for native SL outfits and their preview images. InRealm cloud is not required.**

The Avatar icon in the left-side toolbar opens **My Outfits**, a gallery for native SL outfit folders. Outfit contents, folder identity, and folder image/thumbnail must use Linden Lab's Inventory capabilities. Do not build a parallel cloud outfit database or upload outfit assets to InRealm.

Second Life Inventory supports images on inventory items and folders. The user can upload an image as a folder image or select an existing inventory texture/snapshot. Linden Lab documents that this inventory-preview feature has no L$ upload charge and supports images up to 256x256. The Viewer must use the native folder-image mechanism rather than inventing a texture UUID sidecar or placing a fake preview item inside the outfit folder.

## Definition: a complete Avatar Look, not a clothing set

In this product, **Outfit means the complete saved Avatar appearance/equipment state** (a Full Avatar Look). It is not limited to garments, and the gallery must never be implemented as a clothing-only wardrobe.

One Outfit is a single named, previewable, restorable set spanning all supported appearance and equipment categories:

1. **Body foundation** — Shape, body/head shape components where separately represented, Skin, eyes, hair base and other native body appearance parts.
2. **Skin and surface layers** — tattoos, universal wearable layers, alpha/physics layers, body and face details, and all other supported wearable texture layers.
3. **Clothing** — every worn clothing wearable and layer, including tops, bottoms, underwear, jackets, gloves, socks and other garment types.
4. **Footwear** — shoes, boots, sandals and any separately worn foot/leg components.
5. **Hair and styling** — hair, eyebrows or other wearable styling components when represented as inventory wearables.
6. **Accessories and attachments** — jewelry, glasses, hats, bags, held objects, HUDs and all other worn attachments, preserving attachment points and native link references.
7. **Other native appearance state** — every additional wearable or appearance component that the SL Viewer exposes as part of the current worn state.

The saved set must be treated as one complete look in the UI: one card, one preview, one name, one folder identity and one Wear/Replace action. The detail view may group its contents by the categories above, but users must not have to save or restore separate body, skin, clothing or shoe sub-outfits to reproduce the look.

Do not silently downgrade a full-look Outfit into a clothing-only set. If a native SL inventory type or runtime state cannot be captured/restored by the standard outfit mechanism, explicitly identify it as unsupported or separately managed before saving, and document whether it is excluded from the restore operation.

**Animation/AO clarification:** AO configuration, animation overrides, gestures, expression settings and viewer-only controls are not automatically assumed to be part of the native SL Outfit folder. If the product later offers a “Complete Look + Behavior” preset, it must label those additional settings separately and preserve the distinction between native SL inventory outfit contents and viewer-local preferences.

## Reuse the official Viewer Outfit Gallery implementation

Do not treat the outfit preview as a newly invented generic folder-image feature. Second Life's official Viewer already documents a dedicated **Outfit Gallery** workflow attached to My Outfits, including per-outfit thumbnails, avatar snapshot capture, local image upload, and selecting an existing inventory texture/snapshot. The selected image is saved by SL as the outfit's folder thumbnail without using the ordinary paid texture-upload path.

Implementation direction:

- Audit Firestorm 7.2.5 for the existing My Outfits / Outfit Gallery floater, thumbnail picker, snapshot capture and inventory folder-image calls.
- Preserve and reuse those native SL outfit-gallery paths wherever possible.
- If the Firestorm fork is missing or behind the current official Viewer implementation, port the corresponding Linden Lab Viewer implementation and its required protocol/capability support; do not replace it with InRealm cloud storage or a custom UUID sidecar.
- Keep **Avatar Welcome Pack** conceptually separate: it is a curated starter-avatar catalog/library. It can provide complete starter looks and pre-styled combinations, while **My Outfits** saves, previews and restores the resident's own complete looks.
- My Outfits must support complete looks spanning body parts, shape, skin, hair, clothing, shoes and attachments. The Welcome Pack's sample outfits are examples/templates, not the definition or limit of an Outfit.
- Maintain the native operations **Wear - Replace Current Outfit** and **Wear - Add to Current Outfit** with their existing SL semantics.

Official behavior reference: Linden Lab's “Saving your avatar's appearance with outfits” knowledge-base article describes complete avatar appearance, link-based outfit contents, Outfit Gallery thumbnails, snapshot capture, local image upload, inventory texture selection, and replace/add operations.

## Save the current look as an outfit

The primary action is **Save Current Outfit**. Create one native SL outfit folder/set using the Viewer’s existing outfit mechanism and inventory links; do not duplicate wearable asset payloads.

Include all currently worn/equipped appearance items supported by the native inventory system:

- Shape/body shape and body appearance settings
- Skin, tattoos, universal layers, body/face details and other worn texture layers
- Hair, eyes and other avatar appearance components
- Clothing across all wearable layers and garment types
- Shoes, socks, gloves and other footwear/accessory wearables
- Attachments and worn accessories
- Any additional wearable type recognized by the Viewer at save time

Preserve item links, permissions, asset references and native wear/replace behavior. Never silently omit a worn item: show an item-count summary and any unsupported or no-copy item warning before saving. Saving an outfit must not unexpectedly change the avatar's current appearance.

## Native folder image / preview

Use the SL Inventory folder-image feature for each outfit folder:

- **Capture preview**: allow the user to capture the current avatar appearance and use that image as the outfit folder image.
- **Upload preview**: allow selecting a local image and assigning it through the native folder-image UI/API.
- **Choose existing texture**: allow selecting an existing SL Inventory texture or snapshot as the folder image.
- **Change / clear**: allow replacing or clearing the folder image without changing outfit contents.
- **Display**: My Outfits gallery reads the folder image from SL Inventory and renders it as the outfit card thumbnail.
- **Cross-device**: the folder image association is stored by SL Inventory; another compatible Viewer logged into the same SL account can retrieve it.
- **Size and fee**: follow Linden Lab's documented inventory-preview limits and fee behavior. The documented maximum is 256x256 and the inventory-preview image operation has no L$ upload charge. Do not route this operation through the general paid texture-upload workflow or claim it is an ordinary user texture upload.

Do not store the preview only in local preferences, an InRealm API, a local sidecar file, an inventory item inserted into the outfit folder, or an undocumented UUID mapping. Do not add an extra texture item to the outfit contents merely to represent the folder image.

Compatibility must be explicit: the folder image is SL-native inventory metadata, but it is displayed only by Viewers that implement the Inventory Item Preview / folder-image capability. If another Viewer does not support that capability, the outfit itself remains usable; the absence of a thumbnail in that Viewer is not data loss.

## Outfit metadata and organization

- **Name** — use the native SL inventory folder name.
- **Group/category** — use native subfolders under the Outfits folder where practical. Do not require a cloud-only category database.
- **Preview image** — use the native SL inventory folder image.
- **Contents** — inspect the native outfit folder and its links.
- **Stable identity** — use the SL inventory folder UUID while available; never identify an outfit by display name alone.
- **Local cache** — cache thumbnails and parsed card data locally for responsiveness, but treat SL Inventory as authoritative and refresh after inventory changes.

If a user wants richer tags, notes, or sorting that SL Inventory cannot represent, keep those as optional local-only metadata with export/import support. They must not be necessary to find, preview, or wear the outfit on another device.

## My Outfits panel

Opening the left-side Avatar icon shows a gallery/list with:

- Outfit cards with native folder image, name and folder path/group
- Folder navigation and group filtering
- Wear / replace current outfit, edit name, change image, update from current wear, duplicate set, delete set
- Detail view listing Shape, Skin, texture layers, Hair, Clothes, Shoes, Accessories, Attachments and other worn items
- Empty-state action to save the current look
- Loading, missing-item and inventory-fetch states

Wear action must use normal SL inventory permissions and native outfit-change flow. Display progress and failure reasons; do not bypass permissions or force-copy assets. Confirm destructive deletion and warn when a saved set references missing inventory items.

## SL-native ownership and cloud independence

- SL Inventory is authoritative for wearable assets, outfit folders, folder images, item permissions and asset availability.
- Saving, renaming, grouping by inventory folders, updating or re-wearing an existing outfit must not upload the underlying wearable assets again.
- Setting an outfit folder image must use the SL inventory-preview feature and its documented fee behavior.
- No InRealm account, API, database, object storage, or network connection may be required to save, view, change, or wear a native SL outfit.
- InRealm must not re-host, mirror, proxy-download or redistribute SL asset payloads.
- If SL Inventory is temporarily unavailable, show cached cards as stale/read-only where possible; do not claim that an offline change has synchronized.
- Cloud outage, DNS failure, account logout from InRealm, or permanent shutdown of InRealm services must not affect native outfit operations.

## InRealm-specific appearance extensions

If InRealm-only custom appearance layers are active, keep their references in a separate local manifest or an explicitly user-exportable package. Do not silently encode InRealm-only assets as native SL wearable assets or imply that standard SL Viewers can render them.

## Acceptance criteria

1. Save Current Outfit creates one reusable native SL outfit folder containing all supported currently worn items through native links/references.
2. Save/update/wear does not re-upload wearable texture, mesh, skin, shape or clothing payloads.
3. User can assign a captured image, local image or existing inventory texture as the native folder image.
4. Folder image is stored and retrieved through SL Inventory, not InRealm cloud or a local-only mapping.
5. Outfit folder image and outfit contents are available after logging into the same SL account from another compatible Viewer/device.
6. Gallery displays the native folder image and gracefully handles missing/unsupported previews.
7. User can change or clear the folder image without changing outfit contents.
8. Wearing a set restores its saved appearance through native inventory permission and attachment flows.
9. Item detail view makes omissions, missing inventory references and permission limitations visible.
10. With InRealm APIs unreachable or permanently removed, native outfit save, browse, preview and wear remain functional when SL services are available.

## Implementation sequence

1. Audit the Firestorm 7.2.5 source for existing Inventory Item Preview / folder-image support and identify the native model, capability and UI entry points.
2. Reuse the native folder-image implementation where present; if missing, port the smallest compatible implementation from the corresponding Linden Lab Viewer code without changing SL inventory semantics.
3. Connect My Outfits cards to the native outfit folder UUID and folder image; do not create a parallel thumbnail service.
4. Add avatar capture as a source for the native folder-image picker, respecting its size and format limits.
5. Test across two clean Viewer installs on the same SL account: assign image on one, relog on the other, confirm the image and outfit contents are visible.
6. Test folder image replacement/clear, existing inventory texture selection, no-mod outfit contents, missing assets, offline SL, and InRealm cloud disabled.

## Implementation status

This file is a product/architecture contract. It does not claim that the folder-image UI, avatar capture integration, or My Outfits gallery changes are implemented or build-verified.
