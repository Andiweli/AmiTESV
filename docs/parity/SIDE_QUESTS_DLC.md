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

**9 of 113 are played to the end**, 7 more with a hand, 97 are not; 0 are cut.

## Dawnguard: 4 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VQ00 | yes | 200 |  |
| DLC1VQ01MiscObjective | yes | 250 |  |
| DLC1VQ01 | yes | 200 |  |
| DLC1VQ02 | helped | 200 | set down behind the door 528 units on: no way there on foot |
| DLC1HunterBaseIntro | yes | 200 |  |
| DLC1VQ03Hunter | no | 70 | stage 70, running: 2400 s without a new stage, at (2384 2909 1110) cell 00000000 world 02002f64; open objective: 40 "Rescue the Moth Priest"; 45 "Speak to the Moth Priest" |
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
| DLC1VampireBaseIntro | no |  | did not begin |
| DLC1VampireTutorial | no | 30 | the run's time was up at stage 30 |
| DLC1VQ03Vampire | no |  | did not begin |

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
| BYOHHousePale | no | 10 | stage 10, running: no way on, at (25577 -3984 -2981) cell 00000000 world 0001a26f |
| BYOHHouseHjaalmarch | no | 10 | stage 10, running: no way on, at (25577 -3984 -2981) cell 00000000 world 0001a26f |
| BYOHHouseBuilding | no | 10 | the run's time was up at stage 10 |
| BYOHHouseBanditAttack2 | no |  | not played yet |
| BYOHRelationshipAdoptable | no |  | not played yet |

## Dragonborn: 2 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | yes | 200 |  |
| DLC2MQ02 | helped | 200 | set down 3564 units on: no way there on foot |
| DLC2MQ03 | helped | 200 | set down 93713 units on: no way there on foot |
| DLC2MQ03B | yes | 200 |  |
| DLC2MQ04 | helped | 600 | set down behind the door 644 units on: no way there on foot |
| DLC2MQ05 | helped | 1000 | set down behind the door 794 units on: no way there on foot |
| DLC2MQ06 | no | 200 | stage 200, running: 2400 s without a new stage, at (-7541 6613 481) cell 0403109d world 0401c0b2; open objective: 25 "Reach Miraak's Temple" |

## Raven Rock: 0 of 13

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2RR01 | helped | 200 | set down 37990 units on: no way there on foot |
| DLC2RR02 | no |  | did not begin |
| DLC2RR03Intro | no | 20 | the run's time was up at stage 20 |
| DLC2RR03 | no | 40 | stage 40, running: 2400 s without a new stage, at (187380 67896 -12958) cell 00000000 world 0000003c; open objective: 30 "Escape Bloodskal Barrow" |
| DLC2RR03Priest | no |  | not played yet |
| DLC2RRFavor01 | no |  | not played yet |
| DLC2RRFavor02 | no |  | not played yet |
| DLC2RRFavor03 | no |  | not played yet |
| DLC2RRFavor04 | no |  | not played yet |
| DLC2RRFavor05 | no |  | not played yet |
| DLC2RRFavor06 | no |  | not played yet |
| DLC2RRFavor07 | no |  | not played yet |
| DLC2TGQuest | no |  | not played yet |

## Tel Mithryn: 2 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2TT1 | yes | 500 |  |
| DLC2TT1b | yes | 300 |  |
| DLC2TT2 | no |  | did not begin: stage 0, not running: no way on, at (-146367 65863 -7355) cell 00000000 world 0000003c |
| DLC2TTF1 | no | 5 | the run's time was up at stage 5 |
| DLC2TTF2 | no |  |  |
| DLC2TTR1 | no |  | did not begin |
| DLC2TTR2 | no |  | did not begin |
| DLC2TTR3a | no |  | did not begin |
| DLC2TTR3b | no |  | did not begin |
| DLC2TTR4a | no |  | did not begin |
| DLC2TTR4b | no |  | did not begin |
| DLC2TTR5 | no |  | did not begin |
| DLC2TTR7 | no |  | did not begin |
| DLC2TTR8 | no |  | did not begin |

## Thirsk and the Skaal: 0 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MHMisc | no |  | did not begin |
| DLC2MH01 | no |  |  |
| DLC2MH02 | no |  |  |
| DLC2ThirskFFElmus | no |  | not played yet |
| DLC2ThirskFFElmusBack | no |  | not played yet |
| DLC2ThirskFFHalbarn | no |  | not played yet |
| DLC2ThirskFFHilund | no |  | not played yet |
| DLC2SV01 | no | 600 | stage 600, running: 2400 s without a new stage, at (10543 -4857 -832) cell 040142ef world 04000800 |
| DLC2SV02 | no |  | did not begin |
| DLC2SV02Misc | no |  | did not begin |
| DLC2SV02AncarionMerchant | no |  | not played yet |
| DLC2SkaalVillageFreeform1 | no |  | not played yet |
| DLC2SkaalVillageFreeform2 | no |  | not played yet |
| DLC2WB01 | no |  | not played yet |

## Solstheim's dungeons and books: 1 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2BlackBook03Quest | no |  | not played yet |
| DLC2BlackBook04Quest | no |  | not played yet |
| DLC2BlackBook05Quest | no |  | not played yet |
| DLC2BlackBook06Quest | no |  | not played yet |
| DLC2BlackBook07Quest | no |  | not played yet |
| DLC2KagrumezQST | no |  | not played yet |
| DLC2dunHaknirTreasureQSTMisc | yes | 20 |  |
| DLC2dunHaknirTreasureQST | helped | 200 | set down 76659 units on: no way there on foot |
| DLC2dunFrostmoonQSTMisc | no |  | not played yet |
| DLC2dunKolbjornMiscQST | no | 10 | stage 10, running: no way on, at (37989 25712 1645) cell 00000000 world 04000800; open objective: 10 "Speak to Ralis Sedarys at Kolbjorn Barrow" |
| DLC2dunKolbjornQST | no | 10 | the run's time was up at stage 10 |
| DLC2EbonyWarriorQuest | no |  | not played yet |
| DLC2WE06 | no |  | not played yet |
| DLC2WE09 | no |  | not played yet |
