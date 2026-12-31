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

**24 of 112 are played to the end**, 7 more with a hand, 81 are not; 1 are cut.

## Dawnguard: 5 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VQ00 | yes | 200 |  |
| DLC1VQ01MiscObjective | yes | 250 |  |
| DLC1VQ01 | helped | 200 | helped in a fight: fight with 0201a5a2 over 300 s, beaten down to 10% health |
| DLC1VQ02 | yes | 200 |  |
| DLC1HunterBaseIntro | yes | 200 |  |
| DLC1VQ03Hunter | yes | 200 |  |
| DLC1VQElder | no | 10 | the run's time was up at stage 10 |
| DLC1VQElderHandler | no | 20 | the run's time was up at stage 20 |
| DLC1VQ04 | no | 30 | stage 30, running: 2400 s without a new stage, at (1683 1998 2149) cell 00000000 world 02007202; open objective: 30 "Investigate the moondial" |
| DLC1VQ05 | no |  | did not begin |
| DLC1VQ05SoulGemHandler | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| DLC1VQ06 | no |  | did not begin |
| DLC1VQ07 | no |  | did not begin |
| DLC1VQ08 | no |  | did not begin |

## Dawnguard, the vampires' side: 0 of 3

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VampireBaseIntro | no | 30 | stage 30, running: 2400 s without a new stage, at (-3483 956 6623) cell 02005eab world 0000003c; open objective: 30 "Fill the Chalice from the spring" |
| DLC1VampireTutorial | no | 200 | the run's time was up at stage 200 |
| DLC1VQ03Vampire | no |  | did not begin |

## Dawnguard, the hunters' work: 7 of 9

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1HunterBaseStage2 | yes | 200 |  |
| DLC1RH01 | yes | 255 |  |
| DLC1RH02 | yes | 255 |  |
| DLC1RH03 | yes |  |  |
| DLC1RH04 | yes |  |  |
| DLC1RH05 | yes |  |  |
| DLC1RH06 | no |  | did not begin |
| DLC1RH07 | yes |  |  |
| DLC1RH08 | no |  |  |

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

## Dawnguard, beside the story: 2 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC01SoulCairnHorseQuest2 | no |  | not played yet |
| DLC1LD_Misc | yes | 255 |  |
| DLC1LD | no | 190 | stage 190, running: 2400 s without a new stage, at (13256 7229 1353) cell 02005734 world 0000003c; open objective: 190 "Find the Aetherium Forge" |
| DLC1Surgery | yes | 50 |  |
| DLC1VQDragon | no |  | stage 0, running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| DLC1VQDragonMisc | cut |  | nothing in the game's data starts it |
| DLC1VQFVBooks | no | 30 | stage 30, running: no way on, at (117691 112488 -6912) cell 00000000 world 0000003c; open objective: 10 "Bring Ancient Falmer Tome to Urag-gro Shub" |
| DLC1VQSaint | no |  | stage 0, running: no way on, at (-171943 153692 -12936) cell 00000000 world 0000003c |

## Hearthfire: 3 of 6

| quest | played to the end | stage | reason |
|---|---|---|---|
| BYOHHouseFalkreath | helped | 1010 | the workbench 03003066 (67 away, -2 up) never under the crosshair |
| BYOHHousePale | yes | 130 |  |
| BYOHHouseHjaalmarch | yes | 130 |  |
| BYOHHouseBuilding | yes | 150 |  |
| BYOHHouseBanditAttack2 | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| BYOHRelationshipAdoptable | no |  | stage 0, running: 2400 s without a new stage, at (-84130 7806 -4141) cell 00000000 world 0000003c |

## Dragonborn: 2 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | yes | 200 |  |
| DLC2MQ02 | helped | 200 | set down 3550 units on: no way there on foot |
| DLC2MQ03 | helped | 200 | set down 93713 units on: no way there on foot |
| DLC2MQ03B | yes | 200 |  |
| DLC2MQ04 | no | 530 | stage 530, running: 2400 s without a new stage, at (169 -219 5) cell 04034fd2 world 04000800; open objective: 50 "Release the book from the Dwemer contraption" |
| DLC2MQ05 | no |  | did not begin |
| DLC2MQ06 | no |  | did not begin |

## Raven Rock: 0 of 13

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2RR01 | helped | 200 | set down 38268 units on: no way there on foot |
| DLC2RR02 | no |  | did not begin |
| DLC2RR03Intro | no | 20 | the run's time was up at stage 20 |
| DLC2RR03 | no | 40 | the run's time was up at stage 40 |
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
| DLC2TT2 | no |  | did not begin |
| DLC2TTF1 | no | 200 | stage 200, running: 2400 s without a new stage, at (185477 66690 -14112) cell 00000000 world 0000003c; open objective: 200 "Talk to Talvas" |
| DLC2TTF2 | no |  |  |
| DLC2TTR1 | no |  | did not begin |
| DLC2TTR2 | helped | 300 | set down behind the door 159 units on: no way there on foot |
| DLC2TTR3a | no |  | did not begin |
| DLC2TTR3b | no |  | did not begin |
| DLC2TTR4a | no |  |  |
| DLC2TTR4b | no |  | did not begin |
| DLC2TTR5 | no | 100 | stage 100, running: no way on, at (-119724 26451 1180) cell 00000000 world 0000003c; open objective: 100 "Examine a Briarheart warrior" |
| DLC2TTR7 | no |  |  |
| DLC2TTR8 | no |  | did not begin |

## Thirsk and the Skaal: 1 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MHMisc | no |  | did not begin: stage 0, not running: no way on, at (67605 59103 5308) cell 00000000 world 04000800 |
| DLC2MH01 | yes | 200 |  |
| DLC2MH02 | no |  |  |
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

## Solstheim's dungeons and books: 2 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2BlackBook03Quest | no |  | not played yet |
| DLC2BlackBook04Quest | no |  | not played yet |
| DLC2BlackBook05Quest | no |  | not played yet |
| DLC2BlackBook06Quest | no |  | not played yet |
| DLC2BlackBook07Quest | no |  | not played yet |
| DLC2KagrumezQST | no |  | not played yet |
| DLC2dunHaknirTreasureQSTMisc | yes | 20 |  |
| DLC2dunHaknirTreasureQST | helped | 200 | set down 76572 units on: no way there on foot |
| DLC2dunFrostmoonQSTMisc | no |  | not played yet |
| DLC2dunKolbjornMiscQST | yes | 30 |  |
| DLC2dunKolbjornQST | no | 140 | stage 140, running: 2400 s without a new stage, at (-1802 1022 1690) cell 040142ee world 04000800; open objective: 75 "Wait for a message from Ralis" |
| DLC2EbonyWarriorQuest | no |  | not played yet |
| DLC2WE06 | no |  | not played yet |
| DLC2WE09 | no |  | not played yet |
