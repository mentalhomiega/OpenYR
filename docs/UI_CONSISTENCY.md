# Interface consistency

The rules below apply to every menu, settings page, lobby and dialog. The modern style follows all of them. The classic style follows the ones marked classic and otherwise keeps the original Red Alert 2 screens.

## Tokens

`ui/kit.rcss` defines the shared sizes on `body`. A screen reads them with `var(--name)`, so a theme or a mod changes every screen by overriding the token in a `body` rule of its own `theme.rcss`. The colours are the `--t-` variables of the tint files.

| Token | Value | Use |
| --- | --- | --- |
| `--font-small`, `--font-body`, `--font-head` | 12, 14, 16 dp | hints and column headings, text and labels, panel titles and big buttons |
| `--gap-1` to `--gap-5` | 4, 8, 12, 16, 24 dp | spacing between controls, between buttons of a pair, between sections |
| `--row-form`, `--row-list`, `--row-setting` | 28, 26, 44 dp | a form row, a list row, a row of a settings page |
| `--btn-big`, `--btn-mid`, `--btn-small` | 40, 32, 26 dp | footer and primary buttons, buttons inside a panel, buttons inside a row |
| `--btn-pair-w`, `--btn-wide-w` | 136, 180 dp | the buttons of a confirm pair, a button with a long name such as Reset to defaults |
| `--radius-btn`, `--radius-field`, `--radius-panel` | 3, 4, 6 dp | buttons, framed fields, panels |
| `--edge-focus` | 2 dp | the keyboard focus edge of a button |

## Rules

1. **Font sizes.** Text is 12, 14 or 16 dp. 16 dp is for panel titles, section headings and big buttons, 14 dp for everything else, 12 dp for hints, column headings and swatch names. No other size is used in the modern style.
2. **Buttons.** A footer or primary button is `big` (40 dp), a button inside a panel is `mid` (32 dp), a button inside a row is 26 dp. A confirm pair has two buttons of 136 dp.
3. **Pairs.** The dismiss button stands left of the confirm button, at the lower right of its panel. The confirm button is the primary one: a thick left edge and an accent border, so it reads without its colour. Every primary button has this one look. The classic style keeps the original order, OK before Cancel (classic).
4. **Wording.** The dismiss button reads Cancel when a confirm button stands beside it, Back when it does not. The confirm button reads OK, Play, Go! or Use this color, by what it does. The map button reads Map on every lobby and carries a drop-down arrow at its right edge, as the drop-downs beside it do, in both styles.
5. **Captions.** A caption has no colon in the modern style. The text keeps it in a `colon` span, which the modern style hides and the classic style shows, as the original screens spell their labels (classic).
6. **Disabled.** A disabled control is flat, with no gradient, no accent edge and dim text. It never relies on its colour alone.
7. **Focus.** A button the keyboard has reached gets a thicker edge, and a check box label an underline, besides the brighter text.
8. **Panels.** A panel has a 1 dp edge, a 6 dp corner and a 16 dp title over a rule.

## What the checks read

`ui audit` lists the font size, size and colours of every control of a screen, and `ui samesize` and `ui order` keep the confirm pair of a screen in one size and one order. [AUTOTEST.md](AUTOTEST.md) describes the steps.
