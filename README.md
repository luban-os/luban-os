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

Android (API 24 and later): `mcpp build --target x86_64-linux-android`. The soft keyboard is not supported yet; see the
design's §5.

## Layout

| Path | What is there |
|---|---|
| `ui/` | the views, in TypeScript with `openmui`, and the words (`en`, `zh-Hans`) |
| `src/` | what is read from `luban`, the terminals, the avatar, the theme |
| `assets/` | the icon |
| `tests/` | the rows made of `luban`'s answers, the pages without a screen, a terminal |

Apache-2.0.
