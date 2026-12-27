# SDK Manager for CE

This is a relatively small application for:
- Downloading toolchains
- PATH management

## Using it

Commands are shown as `ce-sdk`; use the name of your built executable.

| Command | What it does |
| --- | --- |
| `ce-sdk list` | Shows installed toolchains |
| `ce-sdk list --available` | Shows toolchains you can download |
| `ce-sdk install <version>` | Downloads and installs a toolchain |
| `ce-sdk install latest` | Installs the newest version |
| `ce-sdk uninstall <version>` | Removes a toolchain, including its PATH entry |
| `ce-sdk path-add <version>` | Puts an installed toolchain on your PATH |
| `ce-sdk path-remove <version>` | Takes it off your PATH |

`install`, `uninstall` and the `path-` commands use your computer's platform unless you pass `--platform <name>`. `list --available` and `install` also accept `--manifest_url <url>`.

`uninstall` and the `path-` commands need an exact version, not `latest`.

### Getting started

    ce-sdk install latest
    ce-sdk list
    ce-sdk path-add <version shown by list>

- **Windows:** open a new terminal. A tool with the same name on the system PATH takes priority.
- **Linux:** `path-add` prints a line starting with `.`. Add it to your shell profile (for example `~/.bashrc`) once, then open a new terminal. fish is not supported.

Only one version per platform is on PATH at a time. Adding another replaces it.

### Where files live

- **Windows:** `%LOCALAPPDATA%\ce_sdk_manager`
- **Linux:** `$XDG_DATA_HOME/ce_sdk_manager`, or `~/.local/share/ce_sdk_manager`

Don't edit the YAML files in there by hand.

### Troubleshooting

| Message | What to do |
| --- | --- |
| Could not lock the toolchain registry | Wait for the other install or uninstall to finish |
| Checksum verification failed | Try again. If it keeps failing, report it to a maintainer |
| Directory exists but is not registered | Delete the folder named in the message, then install again |
| This toolchain has no path.yaml | The package can't be added to PATH automatically |

## Making a package (maintainers)

### 1. Lay out the folder

    my-toolchain/
      path.yaml
      bin/
      lib/

`path.yaml` lists what goes on PATH, relative to the toolchain root:

```yaml
paths:
  - bin
```

A listed file adds the folder containing it. Every entry must exist inside the toolchain.

Rules:
- Symlinks must be relative and stay inside the package. No absolute paths or `..` entries.
- If the archive holds only a single folder at the top, the installer strips it. Keep `path.yaml` at the root.

### 2. Archive it

Linux (`tar.xz` keeps permissions and symlinks):

    tar -C my-toolchain -cJf toolchain-1.0.0-linux-x86_64.tar.xz .

Windows:

    tar -a -c -f toolchain-1.0.0-windows-x86_64.zip -C my-toolchain .

### 3. Get the checksum

    sha256sum <file>                          # Linux
    Get-FileHash <file> -Algorithm SHA256     # PowerShell

### 4. Upload, then add it to the manifest

```yaml
manifest_version: 1
releases:
  - version: "1.0.0"
    platform: linux-x86_64
    url: https://example.com/toolchain-1.0.0-linux-x86_64.tar.xz
    sha256: <64 hex characters>
```

- Each release has exactly these four keys. One bad entry makes the whole manifest fail to load.
- URLs, including redirects, must be HTTPS.
- Platforms: `linux-x86_64`, `linux-arm64`, `windows-x86_64`, `windows-arm64`.
- Versions use letters, digits, `.`, `-`, `_` and `+`, and can't start or end with `.`. Don't name one `latest`.
- For `latest`, `1.10` is newer than `1.9`, and `2.0-rc1` is older than `2.0`.
- Never replace a published file. Release a new version instead.

### 5. Test before announcing

Host a copy of the manifest at a test URL, then:

    ce-sdk install 1.0.0 --manifest_url https://example.com/test.yaml
    ce-sdk path-add 1.0.0

Open a new terminal (on Linux, with `env.sh` sourced) and run one of the tools. Do this on each platform you publish.

## Known limits

- The manifest is not signed, so whoever can edit it controls what users install.
- Older clients can't read manifests with new keys. Plan format changes with a new URL.