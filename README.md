# amteconnect

A launcher that disables encryption in Dark Age of Camelot (DAoC) so the client can connect to a private server such as [Dawn of Light](https://github.com/Dawn-of-Light) or [OpenDAoC](https://github.com/OpenDAOC).

It patches the game's memory at startup to bypass the encryption handshake, then passes connection and account details directly to the game DLL.

---

## Requirements

- Windows (32-bit or 64-bit host — the built executable is 32-bit)
- A DAoC client with `game.dll`
- A running private server (Dawn of Light / OpenDAoC)

---

## Usage

```
launcher.exe [options] game.dll host:port account password [character] [realm]
```

### Positional arguments

| Argument    | Description                                         |
|-------------|-----------------------------------------------------|
| `game.dll`  | Path to the DAoC game DLL (client entry point)      |
| `host:port` | Server address, e.g. `play.myserver.com:10300`      |
| `account`   | Account name                                        |
| `password`  | Account password                                    |
| `character` | *(optional)* Character name to auto-select          |
| `realm`     | *(optional)* Realm: `1` = Albion, `2` = Midgard, `3` = Hibernia |

### Options (flags — any order, anywhere)

| Flag         | Default | Description                                                          |
|--------------|---------|----------------------------------------------------------------------|
| `-l`         | off     | Disable the UI log patch (`ui.log` can freeze the game on load)      |
| `-s <id>`    | `42`    | Set the server ID sent to the client                                 |
| `-n <name>`  | `Amtenael` | Set the server name shown in the client (max 6 characters)        |

Flags and positional arguments can be intermixed freely:

```bat
launcher.exe game.dll play.myserver.com:10300 myaccount mypassword
launcher.exe -s 1 -n MySrv game.dll play.myserver.com:10300 myaccount mypassword Lancelot 1
launcher.exe game.dll -l play.myserver.com:10300 myaccount mypassword
```

---

## Building

### Prerequisites

- [CMake](https://cmake.org/) 3.15+
- Visual Studio 2019 or later with the **Desktop development with C++** workload (MSVC)

### Steps

```bat
cmake -B build -A Win32
cmake --build build --config Release
```

The executable is output to `build\Release\launcher.exe`.

> **Why 32-bit?** DAoC is a 32-bit process. The launcher injects patches using hardcoded memory addresses from the game binary, so it must also be compiled as 32-bit (x86).

---

## Releases

Pre-built binaries are published automatically via GitHub Actions on every version tag.

To create a new release:

```bash
git tag v1.0.0
git push origin v1.0.0
```

The CI pipeline builds the 32-bit executable and attaches it to the GitHub Release.
