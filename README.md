# Luban OS

The application of Luban OS: a terminal, with the systems, agents and permissions of a machine behind Mui's avatar.
It is written with [omui](https://github.com/meng-engine/omui), and runs the same code on a computer and a phone.

- Design: [docs/design.md](docs/design.md) · [中文](docs/design.zh.md)
- What it asks of the machine goes through `luban`; it keeps no record of its own.

## Build and run

```
xlings install          # mcpp, mtest
mcpp run                # on this computer
mcpp test               # without a screen
```

Without a window, for a picture: `mcpp run -- --headless --png out.png --size 1180x760 [--dark]`.

Android (10 and later): `mcpp pack --target aarch64-linux-android --pkg-format apk` (`x86_64` for an emulator). For a
package that carries `luban`, make its parts for that ABI with `tools/android-payload.sh` and set
`LUBAN_ANDROID_PAYLOAD` to them.

A computer's build and package (`mcpp pack`) carry `luban` and `xlings` beside the application; what the machine already
has is used first. One file for Linux, macOS and Windows: `mcpp build --target x86_64-openkal` (or `aarch64-openkal`),
run by `okrun` ([design §5](docs/design.md#one-file-for-every-system)).

## Layout

| Path | What is there |
|---|---|
| `ui/` | the views, in TypeScript with `openmui`, and the words (`en`, `zh-Hans`) |
| `src/` | what is read from `luban`, the terminals, the avatar, the theme |
| `assets/` | the icon |
| `tests/` | the rows made of `luban`'s answers, the pages without a screen, a terminal |

Apache-2.0.
