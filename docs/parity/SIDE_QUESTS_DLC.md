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

**30 of 112 are played to the end**, 8 more with a hand, 74 are not; 1 are cut.

## Dawnguard: 11 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VQ00 | yes | 200 |  |
| DLC1VQ01MiscObjective | yes | 250 |  |
| DLC1VQ01 | yes | 200 |  |
| DLC1VQ02 | yes | 200 |  |
| DLC1HunterBaseIntro | yes | 200 |  |
| DLC1VQ03Hunter | yes | 200 |  |
| DLC1VQElder | yes | 200 |  |
| DLC1VQElderHandler | yes | 200 |  |
| DLC1VQ04 | yes | 200 | set on along his way 3 times |
| DLC1VQ05 | helped | 200 | set down behind the door 465 units on: no way there on foot |
| DLC1VQ05SoulGemHandler | no |  | not played yet |
| DLC1VQ06 | yes | 200 |  |
| DLC1VQ07 | helped | 200 | set down behind the door 1169 units on: no way there on foot |
| DLC1VQ08 | yes | 200 |  |

## Dawnguard, the vampires' side: 2 of 3

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VampireBaseIntro | yes | 200 |  |
| DLC1VampireTutorial | yes | 200 |  |
| DLC1VQ03Vampire | no | 67 | the run's time was up at stage 67 |

## Dawnguard, the hunters' work: 7 of 9

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1HunterBaseStage2 | yes | 200 |  |
| DLC1RH01 | yes | 255 |  |
| DLC1RH02 | yes | 255 |  |
| DLC1RH03 | yes | 255 |  |
| DLC1RH04 | yes | 255 |  |
| DLC1RH05 | yes | 100 |  |
| DLC1RH06 | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| DLC1RH07 | yes | 255 |  |
| DLC1RH08 | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |

## Dawnguard, the vampires' work: 5 of 10

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1Radiant | cut |  | hands out the errands (DLC1RH, DLC1RV) and never ends |
| DLC1RV01 | yes | 255 |  |
| DLC1RV02 | yes | 255 |  |
| DLC1RV03 | helped | 200 | set down behind the door 1897 units on: no way there on foot |
| DLC1RV04 | no | 10 | stage 10, running: 2400 s without a new stage, at (138196 37640 -12650) cell 00000000 world 0001691d; open objective: 10 "Kill the Vampire at Bloodskal Barrow" |
| DLC1RV05 | yes | 100 |  |
| DLC1RV06 | no | 10 | stage 10, running: 2400 s without a new stage, at (-723 2200 -16) cell 000165a3 world 0001a26f; open objective: 10 "Mesmerize and turn Lydia into a vampire." |
| DLC1RV07 | no | 10 | stage 10, running: no way on, at (1770 2544 172) cell 0009ccdd world 00016bb4; open objective: 10 "Turn Valindor into a vampire" |
| DLC1RV08 | no | 10 | stage 10, running: 2400 s without a new stage, at (137104 36850 -12592) cell 00000000 world 0001691d; open objective: 110 "Retrieve the Ring of The Beast from Gloomreach"; 120 "Retrieve the Ring of the Erudite from Bloodskal Barrow" |
| DLC1RV09 | yes | 255 |  |
| DLC1RV10 | yes | 255 |  |

## Dawnguard, beside the story: 4 of 8

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC01SoulCairnHorseQuest2 | yes | 255 |  |
| DLC1LD_Misc | yes | 255 |  |
| DLC1LD | no | 221 | stage 221, running: 2400 s without a new stage, at (13626 4404 627) cell 02005734 world 0000003c; open objective: 225 "Use the Aetherium Forge" |
| DLC1Surgery | yes | 50 |  |
| DLC1VQDragon | yes | 60 |  |
| DLC1VQDragonMisc | no |  | not played yet |
| DLC1VQFVBooks | helped | 200 | set down behind the door 4008 units on: no way there on foot |
| DLC1VQSaint | helped | 200 | set down behind the door 244 units on: no way there on foot |

## Hearthfire: 1 of 6

| quest | played to the end | stage | reason |
|---|---|---|---|
| BYOHHouseFalkreath | helped | 1120 | the workbench 03003066 (63 away, -2 up) never under the crosshair |
| BYOHHousePale | helped | 1120 | the workbench 0300c3b0 (96 away, -1 up) never under the crosshair |
| BYOHHouseHjaalmarch | helped | 1120 | the workbench 0300a534 (96 away, -9 up) never under the crosshair |
| BYOHHouseBuilding | yes | 150 |  |
| BYOHHouseBanditAttack2 | no |  | not played yet |
| BYOHRelationshipAdoptable | no |  |  |

## Dragonborn: 0 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | no |  | not played yet |
| DLC2MQ02 | no |  | not played yet |
| DLC2MQ03 | no |  | not played yet |
| DLC2MQ03B | no |  | not played yet |
| DLC2MQ04 | no |  | not played yet |
| DLC2MQ05 | no |  | not played yet |
| DLC2MQ06 | no |  | not played yet |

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
