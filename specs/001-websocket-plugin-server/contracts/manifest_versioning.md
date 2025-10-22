# Manifest Versioning Policy

Purpose: Describe the expected semantics and server behavior when encountering different `manifest_version` values in uploaded plugin manifests.

Policy (MVP):

- The `manifest_version` is a semantic-version-like string that identifies the manifest schema (e.g., `1.0.0`).
- Server behavior:
  - If `manifest_version` == supported version (e.g., `1.0.0`), validate against the corresponding schema and accept/reject accordingly.
  - If `manifest_version` > supported (a newer schema), reject upload with `error_code: manifest_version_unsupported` and include guidance to upgrade server or contact operator.
  - If `manifest_version` < supported (older schema), attempt to validate using a compatibility shim if available; otherwise, reject with `error_code: manifest_version_deprecated` and provide migration guidance.

- Upgrade strategy:
  - Maintain explicit schema files for each supported manifest_version under `specs/.../contracts/manifest_schemas/`.
  - Provide migration examples and a manifest compatibility test suite.

- Notes:
  - This policy is intentionally conservative for MVP to avoid loading incompatible plugins that may crash the server.
  - Future: implement automatic manifest translation layers for forward/backward compatibility when demand requires it.
