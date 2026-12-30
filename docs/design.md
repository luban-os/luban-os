# Design of the Luban OS application

The Luban OS application is the interface of Luban OS on computers and phones. It is written with omui; both run the same code and the same semantic tree. What is true of systems, versions, agents and permissions is `luban`'s: the application reads and acts through `luban --json`, learns of changes from `luban events`, and keeps no copy of its own.

## 1. Principles

1. One main screen. It opens as a terminal.
2. The main screen holds only what every visit uses: the Mui avatar, the terminal tabs, a new one.
3. Everything else is in a card one level down; removing, going back a version and taking a permission back are a level further, on pages that take the window.
4. What cannot be taken back first says what is lost. `luban` asks; the application does not answer for the person.
5. The Mui avatar is the logo and shows the state.
6. Simple: one accent colour, hairlines between areas, shadows only under what floats.

## 2. Structure

On a computer the window's title bar, drawn by the application, is the system's status bar. A phone has none: the terminal fills the screen, and what the bar would say drops from a floating Mui button.

```
Main screen                                                     Card (opened by Mui)
┌ (Mui) this machine  dev × +   [⚠ dev asks … once no ⌄]  ☻2 ▣2 ⚙  ─ □ × ┐     ┌ Luban OS ──────────────┐
│ $ _                                                                     │     │ (Mui) 2 systems · 2 agents│
│                                                                         │     │  ● dev        1 running │→ a system
│                                                                         │     │ Agents                2 │→ agents
└─────────────────────────────────────────────────────────────────────────┘     │ Settings                │→ settings
                                                                                └────────────────────────┘

Phone                        Mui tapped                    Mui held
┌ system status bar ────┐   ┌───────────────────────┐   ┌───────────────────────┐
│ $ _                   │   │ ⚠ dev asks to be let   │   │ Mui                   │
│                       │   │ [once] [no]      more  │   │ seven colourings       │
│                (Mui)• │   │ ● sh                 × │   │ keep on the home screen│
│                       │   │ + new terminal         │   │ settings               │
│ Esc /  -  Home ↑ …    │   │ Agents Systems Settings│   └────────────────(Mui)──┘
│ Tab Ctrl Alt ← ↓ …    │   └───────────────(Mui)•──┘
└───────────────────────┘
```

| Page | What is in it |
|---|---|
| Title bar | Mui (opens the first card), terminal tabs, `+`; a status item while an agent asks; agents, systems and settings at the end; the framework draws the window's buttons |
| Floating Mui (phone) | carried anywhere, left at the nearer side. Tapped, a menu above or below it: the question (once, no, more), the terminals, a new one, agents, systems, settings. Held for 0.45 s (a ring is drawn meanwhile), her own settings: colouring, whether she stays on the home screen. Marked while an agent asks |
| Terminal | the terminal; a right-press menu copies, pastes, selects all; `Ctrl+C` copies a selection, else goes to the program |
| `+` menu | a terminal of this machine, one in a system, a new system |
| First card | the systems, agents, settings |
| A system | open a terminal; what runs (stop); versions (go back one); at the foot: remove |
| Agents | the agents with a name and what runs for them (stop) |
| Settings | permissions, this machine, appearance, Mui, about |
| Permissions | what is let for longer (take back) |
| This machine | what it cannot do, and what is done instead |
| A question | who, what, where; no, once, 2 hours, always |

A card is in the middle and as tall as what it says; a system, the permissions and what this machine lacks take the window. A question never changes the main screen's layout. In a wide window its status item offers "once", "no" and "more"; a narrow one says that something is asked and opens the question's page; on a phone Mui is marked, and the menu she drops answers.

### First start

A terminal of the application is a terminal in a Luban system. The first start makes a `core` system and enters it without asking; other editions are made from "new system" in the first card. On a computer a terminal of the machine itself can be opened instead; a phone offers none.

| State | Main screen |
|---|---|
| there never was a system | a terminal that makes `core`, read as it goes, then entered |
| making it failed, or all were removed | the editions: core (recommended), tiny, tiny-musl, agent-workspace |
| `luban` refuses to list | its words, and the editions |
| there is a system | a terminal in the one used last |
| there was a system, and the package is another | a terminal in which the images are unpacked and `xlings` is put in again, which then enters that system |

On a phone the package carries `luban`: its runner and terminal maker as native libraries, its images as an asset. The first start unpacks the images and installs `xlings` in the same terminal, so that what takes time is seen; later starts skip both. A package built without them says that it has no `luban`.

## 3. Texture

| Item | Rule |
|---|---|
| Colour | light: paper `#faf9f6`, ink `#1e1b4b`, indigo `#4f46e5`; dark: ink ground `#13121f`, indigo `#8b85ff`; the brand's |
| Depth | the top bar is on the terminal's ground, a hairline between; shadows only under cards, menus and the floating Mui |
| Corners | controls 10, cards 16, dots and the avatar round |
| Glass | the floating Mui's ground is translucent glass: what is behind shows through it, frosted |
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

The colourings are those of the brand's figure of Mui: indigo (the default; the night colours in a dark appearance), night, cream, black and white, black, white, ginger. The one chosen is used in the title bar, on the floating button and in the first card.

## 4. Motion

omui's style and hanim decide how a change moves; the application states only what is so.

| Change | Shown as |
|---|---|
| a card opens | grows from the middle, the page dimmed; a press outside it or Esc closes it |
| a menu opens | grows from its button |
| a terminal opens or closes | its tab grows in or folds away, the others move to their places |
| a question arrives | the bar drops from the top, the terminal giving it room |
| Mui changes picture | the pixels gather |
| a press | the framework's press, in the button's shape |
| Mui let go | springs to the nearer side |
| Mui held | a ring fills in 0.45 s, then her settings open |
| Mui pressed, carried | smaller while pressed; larger, lifted, while carried |
| Mui left alone | fades after 4 s; a touch brings her back |

With reduced motion the states still change; nothing travels.

## 5. Computer and phone

| | Computer | Phone |
|---|---|---|
| Status bar | the window's own title bar | none; the floating Mui |
| Card | 440 wide | the window's width less 24 |
| Keys | none | Esc, Tab, Ctrl, Alt, arrows, paging |
| Targets | 32 | 40 |

On Android (10 and later) the application is a library a `NativeActivity` loads, rendering on the CPU; the back key is Escape, and with nothing to close it puts the application behind, where its terminals go on. A terminal just shown does not take the keyboard; a tap on it brings the soft keyboard, and the keys stand above it. The terminal's face is JetBrains Mono, carried with the application.

Android 12 and later allow 32 child processes to all applications together and end what is above. Where a program on a phone is ended by force, its terminal says how it ended and names this limit and what lifts it.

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
| 1 | terminal as the main screen, `core` entered at the first start, the pages of the cards, the question bar, Mui and her colourings, light and dark, both layouts, packages for Linux and Android, `luban` carried on Android |
| 2 | composing input methods on Android (Chinese and others); a notification when an agent asks |
| 3 | terminals that go on after the application closes (through `openhal-terminal`); split, find, type size |
| 4 | the `luban` of another machine over the network |
