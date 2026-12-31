-- A source of this repository's own, until a public index has xlings' release bundle as a package of the build (`mcpp').
-- It goes, with `packaging/index' and what names it, once that index does.
package = {
    spec = "1",
    name = "xlings-release",
    description = "xlings' release bundle, one for every system: its launchers and images",
    licenses = {"Apache-2.0"},
    repo = "https://github.com/openxlings/xlings",
    type = "package",
    xpm = {
        linux = { ["2026.12.29.2"] = { url = "https://github.com/openxlings/xlings/releases/download/v2026.12.29.2/xlings-2026.12.29.2-openkal-bundle.tar.gz",
                                       sha256 = "bc3a8d9f7fda64d4cbe431da5c304514f3e33847a0584cfd2578792056ee6d8d" } },
        macosx = { ref = "linux" },
        windows = { ref = "linux" },
    },
    -- Data only: one empty unit, so that it is a package of the build and its files are the dependency's directory.
    mcpp = {
        schema = "0.1", language = "c++23", import_std = false,
        generated_files = { ["mcpp_generated/bundle.cpp"] = "// xlings' release bundle: files only\n" },
        sources = { "mcpp_generated/bundle.cpp" },
        targets = { ["xlings-release"] = { kind = "lib" } },
        deps = {},
    },
}
