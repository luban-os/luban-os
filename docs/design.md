# Design of the Luban OS application

The Luban OS application is the interface of Luban OS on computers and phones. It is written with omui; both run the same code and the same semantic tree. What is true of systems, versions, agents and permissions is `luban`'s: the application reads and acts through `luban --json`, learns of changes from `luban events`, and keeps no copy of its own.

## 1. Principles

1. One main screen. It opens as a terminal.
2. The main screen holds only what every visit uses: the Mui avatar, the terminal tabs, a new one.
3. Everything else is in a second-level sheet; removing, going back a version and taking a permission back are one level deeper.
4. What cannot be taken back first says what is lost. `luban` asks; the application does not answer for the person.
5. The Mui avatar is the logo and shows the state.
6. Simple: one accent colour, hairlines between areas, shadows only under what floats.

## 2. Structure

On a computer the window's title bar, drawn by the application, is the system's status bar; on a phone it is the first row.

```
Main screen                                                     Sheet (opened by Mui)
┌ (Mui) this machine  dev × +   [⚠ dev asks … once no ⌄]  ☻2 ▣2 ⚙  ─ □ × ┐   ┌ (Mui) Luban OS        × ┐
│ $ _                                                                     │   │ Systems                  │
│                                                                         │   │  ● dev         1 running │→ a system
│ (phone: two rows of keys)                                               │   │ Agents                 2 │→ agents
└─────────────────────────────────────────────────────────────────────────┘   │ Settings                 │→ settings
                                                                              └─────────────────────────┘
```

| Page | What is in it |
|---|---|
| Title bar | Mui (opens the sheet), terminal tabs, `+`; a status item while an agent asks; agents, systems and settings at the end; the framework draws the window's buttons |
| Terminal | the terminal; a right-press menu copies, pastes, selects all; `Ctrl+C` copies a selection, else goes to the program |
| `+` menu | a terminal of this machine, one in a system, a new system |
| Sheet | the systems, agents, settings |
| A system | open a terminal; what runs (stop); versions (go back one); at the foot: remove |
| Agents | the agents with a name and what runs for them (stop) |
| Settings | permissions, this machine, appearance, about |
| Permissions | what is let for longer (take back) |
| This machine | what it cannot do, and what is done instead |
| A question | who, what, where; no, once, 2 hours, always |

A question never changes the main screen's layout. In a wide window its status item offers "once", "no" and "more"; on a phone it says that something is asked, and opens the question's page.

## 3. Texture

| Item | Rule |
|---|---|
| Colour | light: paper `#faf9f6`, ink `#1e1b4b`, indigo `#4f46e5`; dark: ink ground `#13121f`, indigo `#8b85ff`; the brand's |
| Depth | the top bar is on the terminal's ground, a hairline between; shadows only under the sheet and menus |
| Corners | controls 10, sheet and cards 16, dots and the avatar round |
| Spacing | 4, 8, 12, 16, 24 |
| Type | sans for the interface; monospace for commands and the terminal |
| State | colour is never alone: words or an icon beside it |

### Mui

The avatar is the brand's pixel picture (16×16) in a circle, neither smoothed nor reshaped.

| Picture | When |
|---|---|
| resting | nothing to say |
| looking | a question waits |
| glad | just answered, about 1.5 s |
| asleep | this machine has no `luban` |

## 4. Motion

omui's style and hanim decide how a change moves; the application states only what is so.

| Change | Shown as |
|---|---|
| the sheet opens | slides in from the edge, the page dimming; reversible midway |
| a menu opens | grows from its button |
| a terminal opens or closes | its tab grows in or folds away, the others move to their places |
| a question arrives | the bar drops from the top, the terminal giving it room |
| Mui changes picture | the pixels gather |
| a press | the framework's press |

With reduced motion the states still change; nothing travels.

## 5. Computer and phone

| | width ≥ 720 | width < 720 |
|---|---|---|
| Sheet | 360 wide | nearly the whole width |
| Keys | none | Esc, Tab, Ctrl, Alt, arrows, paging |
| Targets | 32 | 40 |

On Android the application is a library a `NativeActivity` loads, rendering on the CPU; the back key is Escape. `omui.host.android` has no soft keyboard yet, so a phone types only with the row of keys; the keyboard is to be done in omui.

## 6. With luban

| Read | Act |
|---|---|
| `ls`, `ps`, `agent`, `may`, `history`, `setup --check`, `events --wait` | `allow`, `deny`, `stop`: run by the application |
| | `enter`, `new`, `rm`, `rollback`: run in a terminal tab, where `luban` asks |

The application never adds `--yes`.

## 7. Targets

| Item | Computer | Phone |
|---|---|---|
| cold start to first key taken | ≤ 300 ms | ≤ 800 ms |
| key to picture | ≤ 1 frame | ≤ 1 frame |
| memory per terminal | ≤ 60 MiB | ≤ 60 MiB |

These are targets and have not been measured.

## 8. Stages

| Stage | Content |
|---|---|
| 1 | terminal as the main screen, the sheet's pages, the question bar, Mui, light and dark, both layouts, packages for Linux and Android |
| 2 | the soft keyboard and input methods of Android in omui; a notification when an agent asks |
| 3 | terminals that go on after the application closes (through `openhal-terminal`); split, find, type size |
| 4 | the `luban` of another machine over the network |
