# Side quests in the test player: Dawnguard, Hearthfire and Dragonborn

Written by `scripts/side_quests.py` (osk-sim, the whole game code on the computer); `scripts/side_quests.py --dlc --all` plays the whole set again.
Every quest with a journal entry has its row. No stage is ever set and no quest started for the player.

- **yes**: played from its own start to its end, all by himself.
- **helped**: from its own start to its end, but there was something he could not do himself (get a thing under the crosshair, find the way
  on foot), so that one thing was done for him. The reason names it. Not counted as played.
- *set on along his way*: he made no headway for 25 s (caught at a corner, a shut door, a crowd), and was put down further along the path
  he was walking, in the same place and at most 40 m on. No quest is moved by it, but it is not walking either, so it is counted.
- **no**: the stage it came to, and why it stops there.
- **cut**: cannot be had in the original game either; the reason says what in its data shows it.

What a quest wants him to fetch and the shops sell or the fields grow ("bring me 10 fire salts") is put into his pack when he is asked for
it, for he does not trade. From one place to another he goes as by fast travel, whether he has been there or not. What is to be made is really made at the forge, the workbench, the tanning rack or the table.

**5 of 113 are played to the end**, 4 more with a hand, 104 are not; 0 are cut.

## Dawnguard: 3 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VQ00 | yes | 200 |  |
| DLC1VQ01MiscObjective | yes | 250 |  |
| DLC1VQ01 | yes | 200 |  |
| DLC1VQ02 | no | 40 | stage 40, running: 2400 s without a new stage, at (1049 -2477 7418) cell 02000803 world 0000003c; open objective: 20 "Speak to Harkon" |
| DLC1HunterBaseIntro | no |  | did not begin |
| DLC1VQ03Hunter | no |  | did not begin |
| DLC1VQElder | no |  | did not begin |
| DLC1VQElderHandler | no |  | did not begin |
| DLC1VQ04 | no |  | did not begin |
| DLC1VQ05 | no |  | did not begin |
| DLC1VQ05SoulGemHandler | no |  | not played yet |
| DLC1VQ06 | no |  | did not begin |
| DLC1VQ07 | no |  | did not begin |
| DLC1VQ08 | no |  | did not begin |

## Dawnguard, the vampires' side: 0 of 3

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VampireBaseIntro | no |  | not played yet |
| DLC1VampireTutorial | no |  | not played yet |
| DLC1VQ03Vampire | no |  | not played yet |

## Dawnguard, the hunters' work: 0 of 9

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1HunterBaseStage2 | no |  | not played yet |
| DLC1RH01 | no |  | not played yet |
| DLC1RH02 | no |  | not played yet |
| DLC1RH03 | no |  | not played yet |
| DLC1RH04 | no |  | not played yet |
| DLC1RH05 | no |  | not played yet |
| DLC1RH06 | no |  | not played yet |
| DLC1RH07 | no |  | not played yet |
| DLC1RH08 | no |  | not played yet |

## Dawnguard, the vampires' work: 0 of 11

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1Radiant | no |  | not played yet |
| DLC1RV01 | no |  | not played yet |
| DLC1RV02 | no |  | not played yet |
| DLC1RV03 | no |  | not played yet |
| DLC1RV04 | no |  | not played yet |
| DLC1RV05 | no |  | not played yet |
| DLC1RV06 | no |  | not played yet |
| DLC1RV07 | no |  | not played yet |
| DLC1RV08 | no |  | not played yet |
| DLC1RV09 | no |  | not played yet |
| DLC1RV10 | no |  | not played yet |

## Dawnguard, beside the story: 0 of 8

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC01SoulCairnHorseQuest2 | no |  | not played yet |
| DLC1LD_Misc | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| DLC1LD | no |  | did not begin |
| DLC1Surgery | no |  | not played yet |
| DLC1VQDragon | no |  | not played yet |
| DLC1VQDragonMisc | no |  | not played yet |
| DLC1VQFVBooks | no |  | not played yet |
| DLC1VQSaint | no |  | not played yet |

## Hearthfire: 0 of 6

| quest | played to the end | stage | reason |
|---|---|---|---|
| BYOHHouseFalkreath | no | 10 | stage 10, running: no way on, at (25577 -3984 -2981) cell 00000000 world 0001a26f |
| BYOHHousePale | no |  | not played yet |
| BYOHHouseHjaalmarch | no |  | not played yet |
| BYOHHouseBuilding | no | 10 | the run's time was up at stage 10 |
| BYOHHouseBanditAttack2 | no |  | not played yet |
| BYOHRelationshipAdoptable | no |  | not played yet |

## Dragonborn: 2 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | yes | 200 |  |
| DLC2MQ02 | helped | 200 | set down 8323 units on: no way there on foot |
| DLC2MQ03 | helped | 200 | set down 93713 units on: no way there on foot |
| DLC2MQ03B | yes | 200 |  |
| DLC2MQ04 | helped | 600 | set down behind the door 537 units on: no way there on foot |
| DLC2MQ05 | helped | 1000 | set down 10634 units on: no way there on foot |
| DLC2MQ06 | no | 10 | stage 10, running: no way on, at (74419 70803 2747) cell 00000000 world 04000800; open objective: 10 "Unlock your "Bend Will" Shout" |

## Raven Rock: 0 of 13

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2RR01 | no |  | not played yet |
| DLC2RR02 | no |  | not played yet |
| DLC2RR03Intro | no |  | not played yet |
| DLC2RR03 | no |  | not played yet |
| DLC2RR03Priest | no |  | not played yet |
| DLC2RRFavor01 | no |  | not played yet |
| DLC2RRFavor02 | no |  | not played yet |
| DLC2RRFavor03 | no |  | not played yet |
| DLC2RRFavor04 | no |  | not played yet |
| DLC2RRFavor05 | no |  | not played yet |
| DLC2RRFavor06 | no |  | not played yet |
| DLC2RRFavor07 | no |  | not played yet |
| DLC2TGQuest | no |  | not played yet |

## Tel Mithryn: 0 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2TT1 | no |  | not played yet |
| DLC2TT1b | no |  | not played yet |
| DLC2TT2 | no |  | not played yet |
| DLC2TTF1 | no |  | not played yet |
| DLC2TTF2 | no |  | not played yet |
| DLC2TTR1 | no |  | not played yet |
| DLC2TTR2 | no |  | not played yet |
| DLC2TTR3a | no |  | not played yet |
| DLC2TTR3b | no |  | not played yet |
| DLC2TTR4a | no |  | not played yet |
| DLC2TTR4b | no |  | not played yet |
| DLC2TTR5 | no |  | not played yet |
| DLC2TTR7 | no |  | not played yet |
| DLC2TTR8 | no |  | not played yet |

## Thirsk and the Skaal: 0 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MHMisc | no |  | not played yet |
| DLC2MH01 | no |  | not played yet |
| DLC2MH02 | no |  | not played yet |
| DLC2ThirskFFElmus | no |  | not played yet |
| DLC2ThirskFFElmusBack | no |  | not played yet |
| DLC2ThirskFFHalbarn | no |  | not played yet |
| DLC2ThirskFFHilund | no |  | not played yet |
| DLC2SV01 | no |  | not played yet |
| DLC2SV02 | no |  | not played yet |
| DLC2SV02Misc | no |  | not played yet |
| DLC2SV02AncarionMerchant | no |  | not played yet |
| DLC2SkaalVillageFreeform1 | no |  | not played yet |
| DLC2SkaalVillageFreeform2 | no |  | not played yet |
| DLC2WB01 | no |  | not played yet |

## Solstheim's dungeons and books: 0 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2BlackBook03Quest | no |  | not played yet |
| DLC2BlackBook04Quest | no |  | not played yet |
| DLC2BlackBook05Quest | no |  | not played yet |
| DLC2BlackBook06Quest | no |  | not played yet |
| DLC2BlackBook07Quest | no |  | not played yet |
| DLC2KagrumezQST | no |  | not played yet |
| DLC2dunHaknirTreasureQSTMisc | no |  | not played yet |
| DLC2dunHaknirTreasureQST | no |  | not played yet |
| DLC2dunFrostmoonQSTMisc | no |  | not played yet |
| DLC2dunKolbjornMiscQST | no |  | not played yet |
| DLC2dunKolbjornQST | no |  | not played yet |
| DLC2EbonyWarriorQuest | no |  | not played yet |
| DLC2WE06 | no |  | not played yet |
| DLC2WE09 | no |  | not played yet |
