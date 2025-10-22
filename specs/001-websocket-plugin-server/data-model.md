# data-model.md

## Entities

### Client
- `client_id` (string, unique)
- `connection_id` (string)
- `display_name` (string)
- `connected_at` (ISO timestamp)
- `metadata` (object, optional)

### Plugin
- `plugin_id` (string, unique, e.g., slug or generated UUID)
- `plugin_name` (string)
- `plugin_version` (string)
- `uploaded_at` (ISO timestamp)
- `status` (enum: `uploaded`, `enabled`, `disabled`, `failed`)
- `manifest` (object, parsed JSON manifest as per spec)
- `path` (string, filesystem path to plugin folder)
- `uploader_ip` (string)

### Command
- `name` (string)
- `description` (string)
- `input_schema` (JSON Schema fragment)
- `output_schema` (JSON Schema fragment)
- `plugin_id` (string)

## Validation rules
- `client_id` MUST be unique among connected clients.
- `plugin_id` MUST be unique for uploaded plugins; if same plugin_id uploaded again, store as versioned folder.
- `manifest` must validate against supported `manifest_version` schemas.

## State transitions
- Plugin lifecycle: `uploaded` -> `enabled` OR `disabled` -> `removed` ; `failed` is a terminal/error state until reuploaded.
