# The decision log

The log is the record that a decision was taken, when, and by which numbers. A row is the record of a ruling, not the place to read the rule: the rule is on its topic's page ([README.md](README.md), "Which says what the rule is"). It was section 12 of [GameDesign.md](GameDesign.md) until 14 December 2026.

## The files

The rows are kept one file per hundred, listed below, oldest first. A new row goes at the end of the last file, and a new file is opened at each hundred: the first of the next hundred opens `D501-D600.md` in `Log/`.

- [D001-D100.md](Log/D001-D100.md)
- [D101-D200.md](Log/D101-D200.md)
- [D201-D300.md](Log/D201-D300.md)
- [D301-D400.md](Log/D301-D400.md)
- [D401-D500.md](Log/D401-D500.md)

## What stands, and what is retired

The files above hold only the rows that stand, and each gives its rule as it stands (D300). A row that was overruled, folded into another row or made obsolete is moved whole to [Retired.md](Log/Retired.md), with why it left and where its rule stands now. A number is never used again, and a retired number still resolves, so a citation in a page, an ADR or the code stays good.

- **A new row that amends an older one** says "Amends Dx". Row Dx is rewritten to the rule as it stands and ends "As amended by Dn".
- **A row that takes another in** ends "Absorbs Dx", and Dx is retired as "Folded into Dn".
- **A row left with nothing standing** is retired as "Overruled by Dn", or as "Obsolete" with the reason.
- **A confirmation** of a reading is written into the row it confirms, with its date.
- **A row's Home** is the page where its rule is written. Every standing row names it in a closing "See `Page.md`" or "See ADR-n", before any "As amended by" or "Absorbs" note, so that a reader of the row can find the rule. `Retired.md` needs none: its rows say where their rule stands now.

`Build/CheckDesign.py` holds the numbers of the files and of `Retired.md` together to be unbroken.
