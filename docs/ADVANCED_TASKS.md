# Advanced Tasks

Advanced Tasks import archive creation commands copied from **PeaZip → Console**.

- Supported backend: `7z.exe a` (create/archive); output formats: `7z` and `zip`.
- ZIP AES-256 requires `-mem=AES256`; 7Z supports password-protected headers.
- Original input paths are replaced with the files selected in Explorer when the command runs.
- The imported archive filename and destination are editable. Use `{name}.7z` or `{name}.zip` to name the archive after the first selected item.
- Destinations: input folder, Downloads, ask each time or a fixed folder.
- Original `-p...` password bytes are discarded; the backend prompts when an encrypted task executes.
- Other backends, file deletion and selection-altering arguments are not supported.

Advanced tasks run through `PeaZipTaskRunner.exe`, outside Explorer. The app preserves compatible compression switches but not all PeaZip Console operations are supported. Validate resulting archives before using custom tasks with important files.
