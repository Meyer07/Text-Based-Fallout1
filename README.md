# txtFallout

A text-only reimagining of **Fallout 1** that runs in a terminal. C99, no dependencies,
one binary.

> Unofficial fan project. No original Fallout assets, code or text are used; the
> wasteland, factions and story beats are borrowed, the prose is written fresh.

## Build and run

```sh
make
./txtfallout
```

Options: `--no-color` (plain text), `--color` (force colour), `--seed N`
(reproducible random rolls, useful when replaying a test script).

Run the rules tests:

```sh
make test
```

Saves go to `saves/slot1.sav` … `saves/slot3.sav`. Character creation pairs each
vault dweller with a slot: it offers the first empty one, shows who already lives
in the others, and asks before replacing anybody. A bare `save` (or `quicksave`)
writes that dweller's slot and a bare `load` reads it, so several people can play
on one machine without touching each other's run; `save 2` still writes slot 2 by
hand. The load menu lists each slot's dweller, level, town and in-game day.

If you die, the game offers to reload that same slot, so a run only stays dead
if you have never saved or you choose to accept it. Dying also gives a short
account of the fight: what landed the last hit, how long you lasted, and how
many of them you took with you.

## What is in it

The full main quest, not a demo:

- **Character creation**: save slot, difficulty, SPECIAL (5 points to distribute),
  10 traits, 18 skills, 3 tag skills.
- **Vault 13**: the Overseer, the water-chip briefing, the emergency locker.
- **Shady Sands**: Seth, Aradesh, Ian as a companion, Tandi's kidnapping, the
  radscorpion cave, the Khan camp.
- **Vault 15**: rats, a dying scavenger, and the terminal that points you at
  Necropolis.
- **Junktown**: Killian vs Gizmo, Gizmo's ledger, Doc Morbid, Dogmeat, plus
  three side jobs: recovering Killian's stolen medical shipment, investigating
  the disappearances in Doc Morbid's back room, and settling Trish's debt to
  Gizmo by paying it or talking him down.
- **The Hub**: the Water Merchants (an alternate way to keep Vault 13 alive),
  the missing caravans and a deathclaw, Decker, Loxley's thieves, Jake's guns,
  plus Jake's lost crate of gun parts and Martha's Necropolis water sample.
- **Necropolis**: the ghouls, the broken pump, and the water chip under a
  super-mutant-held vault.
- **Brotherhood of Steel**: the gatekeeper's trial — a descent into the Glow
  and back with its technical readout — the Elder's Mariposa errand, power
  armor, energy weapons, and Scribe Vree's workshop. Vree will read the FEV
  holodisk and hires you to find a patrol that vanished at Mariposa.
- **The Glow**: a crater south of the Boneyard, still hot, its research annex
  still powered. A rope gets you down, and the climb warns you what the descent
  will cost and whether Rad-X is in your blood yet. Every trip is hotter than
  the last, so the crater punishes scavenging. The readout at the bottom is what
  buys the Brotherhood's door.
- **The Boneyard**: the Blades vs the Regulators (fight or negotiate), Gun
  Runners, and the Followers' library. Razor's scout is lost in the old subway
  under Adytum, Rook lost a prototype receiver to the radscorpions in the test
  range, and Nicole wants a missing Follower back from the Cathedral.
- **Mariposa**: mutant guards, the FEV vats, the research holodisk, and a
  detention level where the Brotherhood's lost patrol ended up. Rig the reactor
  and run: the base goes up behind you and is a sealed crater afterwards.
- **The Cathedral**: cultists, nightkin, the pilgrims' dormitory, and the
  Master — join him, fight him, or convince him with the Mariposa logs. Speech
  70 with the holodisk in hand will do it; if Vree has analysed the disk for
  you, her reading carries the argument at Speech 45.
- **Reputation and karma**: seven factions keep score (Junktown, the Hub,
  Necropolis, the Brotherhood, Adytum, the Gun Runners and the Followers),
  and your personal karma tracks whether you were decent about it. Standing
  runs from Vilified to Idolized; a faction that likes you charges less in its
  shops and pays more for your loot, and its people open up to you: Killian,
  Razor, Rook, Vree and Nicole each have a one-time favour for a character
  they have come to trust. Companions react when your standing or karma
  changes rank.
- **Terminal art**: every location opens on a drawing of its approach, and
  important characters are illustrated with a portrait when you speak to them.
  Paintings are drawn in plain ASCII, in the spirit of the originals.
- **Epilogues** keyed to what you actually did, plus the Overseer's decision
  about the vault dweller and a closing note on how the wasteland remembers
  you.

## Rules

Fallout 1-derived, with a few documented simplifications:

- SPECIAL 1–10, base skill formulas from F1, tagged skills doubled, skills cap
  at 200%.
- Derived stats: HP `15 + ST + 2×EN`, AP `5 + AG/2`, AC from Agility + armor,
  carry weight `25 + 25×ST`, sequence `2×PE`, crit chance from Luck.
- XP curve `1000 × (level−1) × level / 2`, skill points `5 + 2×IN`, a perk every
  third level, 26 perks in the table.
- Turn-based, gridless combat: Action Points, single shots, aimed shots
  (torso/head/eyes/groin/arms/legs), bursts, movement, reloading, fleeing.
  Hit chance = skill + weapon modifiers − range penalty − target AC −
  conditions. Damage = roll − DT, then reduced by DR%. Criticals can bypass
  armor, stun, cripple or kill outright.
- Companions (Ian, Dogmeat) fight on their own turn.
- The water-chip clock: 150 days, extendable by 100 through the Water
  Merchants, stopped by returning the chip.
- Shops keep their stock and caps between visits, and every seventh day on the
  road the traders restock their opening shelves and caps.
- Chems with timed effects and addiction: Jet (+2 AP, 4 hours, 40% addictive),
  Psycho (+15 DR, +2 damage, 6 hours, 20%), Buffout (+2 ST, +1 EN, 6 hours,
  25%), Mentats (+2 IN, +1 CH, 6 hours, 20%), and Rad-X (+25 rad resistance,
  8 hours, non-addictive). A failed addiction roll leaves a permanent -1 to the
  drug's associated stat until you take another dose or pay Doc Morbid 100 caps
  for treatment. Active chems and withdrawal are shown on the character sheet
  and persist through saves.

- Reputation is a single -100…100 score per faction rather than F1's
  per-quest modifiers, with labels at 10/40/75 (Accepted/Liked/Idolized) and
  their negative mirrors. Karma is independent of faction standing. Prices
  shift by 10% at Liked and 20% at Idolized (and up at Hated/Vilified).

- Combat is tilted in the player's favour, since starting small-guns skill is
  far below a raider's accuracy while most encounters are two or three
  hostiles. Character creation asks for a difficulty and that sets the length of
  the lever: Easy 25, Normal 15, Hard 5, where the number is points of accuracy
  and percent of damage after armour. Your attacks go up by it and incoming
  attacks come down by it. Normal is the previous default. The values are the
  `DIFFICULTY_TABLE` in `src/rules.c` and are stored in the save.

Simplifications: one DT/DR pair per armor instead of per damage type, no hex
grid (distance is tracked in abstract hexes), and burst fire rolls each round
separately rather than using F1's spread formula. A few of Fallout 1's optional
side quests are condensed rather than reproduced one-for-one; the main arc, all
ten locations and the endings are present.

## Interface

Everything is a numbered menu plus short verbs. At any area you can type the
number of an option, or:

```
look  sheet  inv  quests  rep  skills  perks  doctor  map  go north
talk seth  take spear  use stimpak  equip rifle  reload
drop junk  rest  save [1-3]  quicksave  load [1-3]  quit  help
```

Each vault dweller keeps the slot they were created in; bare `save`, `quicksave`
and bare `load` all act on it. Dying offers `Restart from slot N` at the death
screen, which reloads that save and drops you back into play with nothing lost.
`doctor` splints a crippled limb using the Doctor skill. Meals are not the
only thing you can use: `use jet`, `use buffout`, `use mentats`, `use psycho`
and `use radx` dose chems, and `use stimpak` still heals. `rep` lists your
karma and standing with every faction; `sheet` shows the same on the character
sheet. Merchants use Barter for prices (and your faction standing for a
discount); gambling tables use Gambling; the pump and terminals use
Repair/Science; the Brotherhood gate accepts Speech or Science instead of a
fight.

In combat only numbers are accepted. `0` or an empty line backs out; in combat
an empty line ends your turn.

## Layout

```
src/main.c            title screen, new/load/quit
src/charcreate.c      SPECIAL, traits, tags
src/world.c           area loop, commands, world map, travel
src/combat.c          AP combat, aimed shots, bursts, companions
src/dialogue.c        dialogue tree runner
src/shop.c            barter- and reputation-driven buying and selling
src/state.c           inventory, flags, XP, time, save/load
src/rules.c           SPECIAL/skills/derived stats
src/chems.c           timed chem effects, addiction and withdrawal
src/reputation.c      faction standing, karma and the ending epitaph
src/art.c             ASCII area paintings and NPC portraits
src/story.c           flags and quest stage text
src/content/          locations, NPCs, enemies, shops, encounters
tests/test_rules.c    rules, chem, reputation and content-integrity tests
```
