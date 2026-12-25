# InRealm Viewer Session Authentication

## Why this is required

The Cloud API's SL-linked endpoints authenticate with an opaque, server-issued
viewer session (Authorization: Bearer ... or X-InRealm-Viewer-Session). They
intentionally do not trust avatar UUID or username headers and do not accept a
shared HMAC secret embedded in a public Viewer.

The Firestorm bridge validates a short-lived viewer session before calling
inventory or parcel-instance endpoints. It checks that the session's
server-returned avatar UUID and username match the currently logged-in SL
avatar. A mismatch or unavailable session leaves SL-linked cloud operations
disabled.

## Provisioning boundary

A trusted operator must provision a session only after independently verifying
the avatar identity. The public Viewer must never receive the provisioning key.

Endpoint: POST /api/v1/admin/viewer-sessions

Example JSON request (replace all placeholders; attestation_ref must refer to
the trusted verification record):

```json
{
  "avatar_uuid": "<verified SL avatar UUID>",
  "username": "<verified SL account name>",
  "label": "Firestorm desktop session",
  "attestation_ref": "<trusted verification reference>"
}
```

Send the request with X-InRealm-Provisioning-Key. The response contains a
one-time session_token; deliver it securely to the matching avatar owner.
The token is a bearer credential and must not be logged, shared, or committed.

## Viewer setup

1. Sign in to the matching SL avatar in the InRealm-enabled Firestorm build.
2. Open Debug Settings and set InRealmCloudApiBase to the Cloud API HTTPS origin.
3. Set InRealmViewerSessionToken to the short-lived token provisioned for that exact avatar.
4. Set InRealmGatewayToken separately when region/parcel scene discovery requires gateway authentication.
5. Toggle/re-query InRealm mode. The Viewer calls GET /api/v1/viewer/session and
   compares the returned avatar UUID and username with the current SL login
   before enabling inventory and parcel-instance API calls.

The token setting is intentionally non-persistent in Viewer settings. It must
be supplied again after restarting the Viewer. Provision/revoke tokens through
the trusted operator workflow; never embed a shared secret in a public build.

## Current limitation

This change aligns the Viewer request format with the hardened Cloud API. It
does not itself establish SL identity attestation or automate token issuance.
The provisioning workflow remains an administrative trust boundary and must
be integrated with a trusted identity-verification source before broad public
rollout. Session expiry requires a newly provisioned token; automatic renewal
is not part of this phase.