# Avatar Toolbar Outfit Sets — Firestorm 7.2.5 / InRealm

Target branch: `migration/inrealm-firestorm-7.2.5`

## Product behavior

The Avatar icon in the left-side floating/side panel opens **My Outfits**, a personal outfit-set library. It is not just a shortcut to the currently worn avatar parts. Each saved outfit is a named, grouped, previewable set that can be worn again.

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

- **Name** — user-defined, required, defaulted from date/time only if the user has not entered one
- **Group** — user-defined category; create, rename and move between groups; support an uncategorized group
- **Preview image** — user-selected image or a captured avatar preview; change or clear it later
- **Contents** — inspect the saved component list and optionally update from current wear

Metadata should be stored with the outfit folder/set using a durable viewer-supported representation. Avoid a single global index that can become detached from inventory folders. Keep compatibility with native inventory outfits and inventory sync.

## My Outfits panel

Opening the left-panel Avatar icon shows a gallery/list with:

- Group navigation and group filtering
- Outfit cards with preview, name and group
- Wear / replace current outfit, edit metadata, update from current wear, duplicate set, delete set
- Detail view listing Shape, Skin, texture layers, Hair, Clothes, Shoes, Accessories, Attachments and other worn items
- Empty-state action to save the current look

Wear action must use normal SL inventory permissions and native outfit-change flow. Display progress and failure reasons; do not bypass permissions or force-copy assets. Confirm destructive deletion and warn when a saved set references missing inventory items.

## UX and compatibility

- Keep the left-side Avatar icon as the entry point; tooltip and accessible label: **My Outfits**.
- Preserve the existing Avatar/Appearance and Inventory workflows; this gallery is an outfit-set layer, not a replacement for inventory.
- Player mode can browse, save, preview and wear outfits. Creator-only build/edit tools remain gated separately.
- Persist custom preview, name and group across restart and inventory refresh.
- Preview images should be user supplied or locally captured; validate supported image formats and reasonable dimensions.
- Keep SL-native outfit behavior and InRealm avatar extensions compatible; include custom skin/UV overlay references in the outfit manifest where those extensions are active.

## Acceptance criteria

1. Save Current Outfit creates one reusable set containing all supported currently worn items, including shape, skin, clothing, shoes and attachments.
2. User can set/edit outfit name, preview image and group independently.
3. Grouped outfit cards remain visible after restart and can be filtered by group.
4. Wearing a set restores its saved appearance through native inventory permission and attachment flows.
5. Item detail view makes omissions or missing inventory references visible.
6. Saving metadata or preview never changes the currently worn avatar.
7. Existing inventory and Avatar/Appearance flows continue to work.
8. No local asset payload duplication; outfits use native inventory links/references wherever supported.

## Implementation note

This document defines the requested behavior and acceptance contract. It is not a claim that the UI, inventory persistence or outfit-wear integration is already implemented or build-verified.
