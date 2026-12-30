# Luban OS

The app of Luban OS: a terminal, with the systems, agents and permissions of a machine beside it. One interface written with
[omui](https://github.com/meng-engine/omui), the same on Linux, macOS, Windows and Android, each with a thin shell of its own.

**Status:** designed, not yet built. There is nothing here to run.

What it is to be:

- It opens as a terminal. Systems, agents and permissions are loaded after it.
- What it shows comes from `luban --json` or an event on the bus, and what it does is a `luban` command.
- The three desktop platforms come first; Android is another shell around the same interface.

Systems, runs and permissions themselves are [luban](https://github.com/luban-os/luban)'s.

## License

Apache-2.0.
