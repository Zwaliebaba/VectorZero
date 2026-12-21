# Vector:Zero: Words

**Status.** The words of the game's screens: the term table, how the game writes, and what each answer does and risks. They were carried from `Archive/Interface.md` 2.1, 2.2, 5.9 and 5.10 to `UIDesignSystem.md` section 11 and moved here on 18 December 2026 (D341), kept under that number, so that 11.1 of `UIDesignSystem.md`, as cited before, and 11.1 here name the same text; `UIDesignSystem.md` section 11 points here. Where this text cites another section of `UIDesignSystem.md`, it says so.

## 11. Words

### 11.1 The term table

The rows the game still draws bind (D341). The owner's decision of 5 December 2026: plain in-game names for the design's terms, in one table, approved as proposed, "scout them" and "meet them outside" included. The glossary of `GameDesign.md` keeps the design's names and gains the in-game names as aliases. The code's identifiers keep the design's names in any case (`Response::StandTo`); only the strings drawn change. These are the rows the game draws; those of the Ruler's Desk's screens are in `Archive/Interface.md`.

| Design term | In-game name | One-line explainer |
|---|---|---|
| doctrine | **standing orders** | What your commanders do when no order from you can reach them in time. You set them in advance, one per kind of situation, for each region. |
| standing answer | **standing order** | One of a region's standing orders: what it does in one kind of situation. |
| the governor's default | **the default** | What a region does if you never set a standing order. It is the safest answer the rules know. |
| End visit | **Done for now** ("Done" on a phone) | Ends this visit and tells you when the next news is due. |
| act-by | **standing orders act** | The moment the commander there stops waiting for you and does what the standing order says. |
| leave-by | **change by** / **decide by** | The last moment an order can leave you and still arrive before standing orders act. |
| lands | **arrives there** | When your order reaches the place it is for. |
| acknowledged | **confirmed** | When word that your order arrived reaches you. |
| result known | **you hear the result** | The earliest you can know what your order did. |
| there / here | **there** / **here** | "There" is the clock where it happens; "here" is when the news reaches you. |
| accepted odds | **fight only at …** | How far outnumbered a region's forces may be and still fight. Worse than this, they refuse battle. |
| evens | **even odds or better** | Fight only if not outnumbered. |
| 3:2 | **up to 3 to 2 against** | Fight when outnumbered by up to half again. |
| 2:1 | **up to 2 to 1 against** | Fight when outnumbered by up to twice. |
| any | **at any odds** | Always fight. |
| unknown contact inbound | **Unknown ships heading for {place}** | Ships nobody has identified could reach one of your places within a day. The first raid reads **Errand heading for {place}**, by the call sign it answers with (D414). |
| settlement under assault | **{Place} under siege** | Raiders are at the place and its clock is running. |
| settlement threatened | **Help for {place}** | Whether the region's reserve goes to a threatened place, and when. |
| convoy threatened | **{Convoy} in danger** | Something is waiting in the approach your convoy is about to enter. |
| convoy | **the {from}–{to} convoy** | A convoy is named by its route, from where it loaded to where it is bound; where two share a route, by when it left as well: "the Pale Harbor–Halla convoy of Tue 07:00". Its two ends are the bodies it loads at and is bound for, not their regions (the owner's decision of 5 December 2026). |
| supply low | **{Region} running low on {good}** | A store will run dry within 10 days. |
| stand to | **raise the alert** | Freighters stay in port and the guard stays home; the place makes a quarter less until it is over. |
| shadow | **scout them** | One ship flies past them without stopping and reports who they are and how strong. |
| cover the approach | **meet them outside** | The guard goes out and fights them on their way in, if the odds allow. |
| hold | **hold out** | The place waits for help. |
| evacuate and scuttle | **evacuate and burn the stores** | In the siege's last six hours, everyone leaves and the stores are destroyed. |
| buy them off | **pay them to leave** | Raiders only. They take the payment and go. |
| relieve when the clock starts | **send help once the siege starts** | The reserve leaves when a siege begins, so a feint cannot draw it off. |
| relieve at once | **send help at once** | The reserve leaves as soon as the ships are seen. |
| stay (relief) | **keep help at home** | The reserve moves only on your order. |
| press on | **keep going** | The convoy arrives as planned. |
| stand off | **wait outside a day** | The convoy holds back and arrives up to a day late. |
| turn back | **turn back** | The convoy flies home with its cargo. |
| ration | **ration** | Use and output are halved until the next delivery. |
| emergency run | **rush a delivery** | The nearest region with stock sends its spare freighter fast. |
| buy (supply) | **buy from the trader** | The trader sells propellant for materials, delivered at its next call. |
| ground | **Ground** | The body's surface below the home station, seen from above, with its fields (station work, C-61). |
| field | **field {n}** | A place on the ground where a Mine or an Ice works can stand. Each holds its own ore and ice, which thin where it is worked. |
| works | **Mine** / **Ice works** | What stands on a field and makes materials or propellant from it. |
| foot | **the foot** | Where the station stands on the ground. A works far from it draws more power. |
| power | **Power** | What the station gives the ground, by its Command level, and what the works draw from it. |
| run | **run** (**½ day**, **1 day**, **2 days**, **4 days**, **1 week**) | How long a works makes things before it stops. A shorter run pays more for each hour. |
| prospect | **look** ("Look") | A look of the Array spent on a field reads its ore and its ice, with the reading's age. |
| reading | **rich**, **fair**, **poor**, or a figure from Array 2 | What a look found on a field, as old as when it was taken. |
| sky look | **Point the Array here** | A look spent to point the home's Array at another group for a day, where it sees twice as far. |
| parts | **parts** | What the Shipyard makes for the home's higher levels, from level 4 up. |
| Held | **in sight** | Seen now, burning; its course is known. |
| On rails | **dark, course known** | Its drive is off where a sensor would have seen it burn, so it is still on its line. |
| Bounded | **dark, area known** | Its drive is off; it is somewhere inside the circle drawn. |
| Lost | **lost** | Out of all sensor cover since the time shown. |
| presumed | **not yet confirmed** | An order to it should have arrived, and you have not heard that it did. |
| contact | **ships** / **contact {n}** | Something seen that is not yours. |
| strength {a} to {b} | **strength {a} to {b}** | What is seen of a burning force is its size times its thrust, so its strength is known within a point either way. |

Kept as they are, because they are already plain: operation, region, governor, convoy, raid, siege, guard, reserve, strength, propellant, materials, store, trader.

**Where this departs from the first direction** (approved by the owner). Two of the first examples were not taken:

- *Shadow → "follow it".* The ship does not follow: it flies past without braking, looks, and comes back (MvpPlan 13). "Follow" promises a ship that stays with the contact and keeps reporting, which nothing does. **"Scout them"** says what happens.
- *Cover the approach → "intercept".* D37 says there is no interception in mid-flight, and a player who reads "intercept" will expect one. The guard fights near its own settlement, in the last hours of the raiders' flight. **"Meet them outside"** says that, and contrasts with the shield the guard leaves behind (D198).

### 11.2 How the game writes

- **Sentences, not records.** "Raiders could reach Vesper Works from 11:50", not "from 11:50 there · from 11:51 here — They can have arrived".
- **One clock per sentence.** A sentence about a place far away uses that place's clock ("there") and says so once, in a time chip (`UIDesignSystem.md` 6.2).
- **Times** stay as the owner decided (ADR-016): to the minute, rounded down, with the day left out on the same day. "From" marks an earliest bound and nothing else.
- **Durations** as the game writes them: "4 h 44 min", "2 days 22 h".
- **Distances** in a sentence are rounded to two significant figures with their unit ("1.5 million km"); the exact figure is on the map.
- **Names** are capitalised as names ("the Home Squadron", "Vesper Works") and never shortened to ids. A contact with no name is "contact 8" in the map's caption and "unknown ships" in a sentence.
- **No shouting.** "OVERDUE" becomes the word *Overdue* on a tag with its own shape (`UIDesignSystem.md` 6.2).

### 11.3 What each answer does and risks

The words of each answer, as the answer sheet draws them (`UIDesignSystem.md` 6.7): the one line always, Does and Risk when the answer is chosen. Where the rules say an answer would now act as another, its one line is replaced by a short "Now" line ("Now it would stay in: odds over your limit."). `{place}` and `{region}` are filled in; a bracket is drawn only when it applies.

| Answer | One line | Does (chosen) | Risk (chosen) |
|---|---|---|---|
| Raise the alert | Ships stay in port; the guard stays home. | Freighters stay in port and the guard stays home. {Place} makes a quarter less until the ships arrive, turn away or are identified. | You learn nothing more about them, and the output is lost for good. |
| Scout them | One ship flies past and reports back. | One ship of {guard} flies past them without stopping and reports who they are and how strong. | That ship is away for the round trip, and the guard is one smaller meanwhile. [With no guard at {place}: "Now: {place} has no guard, so this would act as Raise the alert."] |
| Meet them outside | The guard goes out to fight on the way in. | The guard goes out and fights them on their way in, if the odds are within your limit. Ships coming in behind it are protected. | The guard fights outside the shield. [Now: "{own} against {low} to {high} is worse than your limit of {limit}, so the guard would stay in and raise the alert."] |
| Hold out | Keep everyone in and wait for help. | {Place} keeps its people and stores and waits for help. | If no help comes before the siege can end, raiders take half the store above the reserve, and {place} makes nothing for a week. |
| Evacuate and burn the stores | Leave in the last six hours; burn the stores. | In the siege's last six hours, the crew and any garrison leave and the stores are destroyed. The raiders get the bare site. | You lose the stores yourself, and {place} makes nothing for a week. |
| Pay them to leave | Raiders take a payment and go. | Raiders only. {Region} pays {price} materials and they leave at once. The siege ends. | The price doubles every time in this region, and it can come out of the reserve. |
| Send help once the siege starts | The reserve leaves when a siege begins. | The reserve leaves when a siege begins, if the odds on arrival are within your limit. | A feint cannot draw it away, but it arrives after the raiders and fights without being dug in. |
| Send help at once | The reserve leaves as soon as they are seen. | The reserve leaves as soon as the ships are seen, for whichever place would fall first. | If it gets there first it fights dug in, but a feint at one place can draw it away from the real target. |
| Keep help at home | The reserve moves only on your order. | The reserve stays where it is unless you order it out. | {Place} gets no help unless you send it yourself. |
| Keep going | The convoy arrives as planned. | The convoy arrives as planned. | If raiders are waiting at {destination}, they meet it there. |
| Wait outside a day | Arrive up to a day late, once it is clear. | The convoy holds its braking burn and arrives up to a day late, once the approach is clear. | Its cargo is late; if the raiders stay longer than a day, it still meets them. |
| Turn back | Fly home with the cargo. | [Only before the halfway point.] The convoy flies home and its cargo goes back into store. | Nothing is delivered. |
| Ration | Halve use and output until the next delivery. | Use and output in {region} are halved, and its forces fly only at low thrust, until the next delivery lands. | Half of {region}'s output is lost for as long as it lasts. |
| Rush a delivery | Another region sends its spare freighter fast. | The nearest region with stock sends its spare freighter fast. 20 of its 30 arrive; the rest burns on the way. | That region's spare freighter is away for the trip. |
| Buy from the trader | 30 propellant for 120 materials. | [Only where the trader calls.] 30 propellant for 120 materials, paid now, delivered at the trader's next call. | It is dear: a quarter of what you pay is lost for good. |

The figures in this table are the catalogue's own (MvpPlan 13): a quarter, six hours, half, a week, 20, 30, 120. `{price}` is drawn only when the model computes it for the region; until then the line reads "20 materials the first time in a region, and double each time after", which is the rule itself.

As a verb phrase, for what standing orders will do: "raise the alert", "send a ship to scout them", "send the guard out to meet them", "hold out", "evacuate and burn the stores", "pay them to leave", "send help once the siege starts", "send help at once", "keep help at home", "keep the convoy going", "hold the convoy outside for a day", "turn the convoy back", "ration", "rush a delivery", "buy from the trader".
