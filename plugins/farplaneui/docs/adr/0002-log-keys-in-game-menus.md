# The log keys in a game menu go only to a Sort box

In the game, a log key (F or numpad +) moves the cursor on to the next open window. Two things depend on that, and they pull against each other: it is how a player gets from a list to the Sort box beside it, and it also moves the cursor to the game log, which FarplaneUI hides, so the arrow keys then scroll something unseen and the menu looks dead. So in a game menu the log keys are kept from the game, except in a list with a Sort box beside it. In the Sort box itself they are kept again, since the next window from there can be the game log.

| Where the cursor is | The log keys |
|---|---|
| No menu open | FarplaneUI's: they start the expanded log and the status icons |
| A list with a Sort box beside it (items, magic) | the game's: the cursor moves to the Sort box |
| The Sort box | kept from the game |
| Any other game menu | kept from the game |
| Typing, Ctrl / Alt / Shift held, or `/fpui chat fkey off` | the game's |

The rule is `HoldsLogKeyFromGame` and `SortBoxBeside` in `src/chatexpand.hpp`; `HeldFromGame` in `tools/test_chatexpand.cpp` checks each menu row. A Sort box is known by its window's name, which ends in `sortw` or `sort2`. It counts even when it is hidden, because ChadcoreMenu hides the game's windows and draws its own.

## Considered Options

- **Pass the log keys to every menu** (before 3.39): the arrow keys went to the hidden game log.
- **Keep them from every menu** (3.39): fixed the arrow keys, and no list could reach its Sort box.

## Before changing this

Both halves have broken once, each time while the other was being fixed. The tests cover the rule, not the game, so also check in game, with ChadcoreMenu on and off:

1. In the item list, F and numpad + each reach the Sort box. A sort works, and Escape goes back.
2. In the main menu and in the Sort box, press each key, then the arrow keys: the menu still answers.
3. With no menu open, F then Enter opens the expanded log.

If another menu turns out to need these keys, add it to the table, the rule and the test together.
