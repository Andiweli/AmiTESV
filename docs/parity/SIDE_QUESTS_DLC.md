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

**52 of 110 are played to the end**, 26 more with a hand, 32 are not; 3 are cut.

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

## Dragonborn: 1 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | yes | 200 |  |
| DLC2MQ02 | helped | 200 | set down 3560 units on: no way there on foot |
| DLC2MQ03 | helped | 200 | set down 93713 units on: no way there on foot |
| DLC2MQ03B | helped | 200 | helped in a fight: 04033654 out of his reach 25 s, killed |
| DLC2MQ04 | helped | 600 | set down behind the door 700 units on: no way there on foot |
| DLC2MQ05 | helped | 1100 | set down 16595 units on: no way there on foot |
| DLC2MQ06 | helped | 550 | set down behind the door 2840 units on: no way there on foot |

## Raven Rock: 10 of 12

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2RR01 | yes | 200 |  |
| DLC2RR02 | helped | 200 | set down behind the door 3668 units on: no way there on foot |
| DLC2RR03Intro | yes | 200 |  |
| DLC2RR03 | yes | 200 |  |
| DLC2RR03Priest | cut |  | DLC2Init keeps the mine for itself, and this quest's alias may not take what another keeps: it never starts |
| DLC2RRFavor01 | yes | 200 |  |
| DLC2RRFavor02 | yes | 200 |  |
| DLC2RRFavor03 | yes | 200 |  |
| DLC2RRFavor04 | helped | 200 | set down 8668 units on: no way there on foot |
| DLC2RRFavor05 | yes | 30 |  |
| DLC2RRFavor06 | yes | 200 |  |
| DLC2RRFavor07 | yes | 200 |  |
| DLC2TGQuest | yes | 200 |  |

## Tel Mithryn: 7 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2TT1 | yes | 500 |  |
| DLC2TT1b | yes | 300 |  |
| DLC2TT2 | yes | 600 |  |
| DLC2TTF1 | yes | 310 |  |
| DLC2TTF2 | yes | 500 |  |
| DLC2TTR1 | helped | 300 | set down 16041 units on: no way there on foot |
| DLC2TTR2 | helped | 300 | set down behind the door 503 units on: no way there on foot |
| DLC2TTR3a | helped | 300 | set down behind the door 699 units on: no way there on foot |
| DLC2TTR3b | helped | 300 | set down behind the door 490 units on: no way there on foot |
| DLC2TTR4a | helped | 300 | set down behind the door 568 units on: no way there on foot |
| DLC2TTR4b | no | 300 | failed at stage 300 |
| DLC2TTR5 | yes | 300 |  |
| DLC2TTR7 | helped | 300 | set down behind the door 520 units on: no way there on foot |
| DLC2TTR8 | yes | 100 |  |

## Thirsk and the Skaal: 12 of 13

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MHMisc | cut |  | the one line that starts it, a rumour of Geldis Sadri's, asks that it runs already |
| DLC2MH01 | yes | 200 |  |
| DLC2MH02 | yes | 200 |  |
| DLC2ThirskFFElmus | yes | 200 |  |
| DLC2ThirskFFElmusBack | yes | 200 |  |
| DLC2ThirskFFHalbarn | yes | 200 |  |
| DLC2ThirskFFHilund | yes | 200 |  |
| DLC2SV01 | yes | 703 |  |
| DLC2SV02 | yes | 200 |  |
| DLC2SV02Misc | helped | 200 | set down 101254 units on: no way there on foot |
| DLC2SV02AncarionMerchant | yes | 10 |  |
| DLC2SkaalVillageFreeform1 | yes | 200 |  |
| DLC2SkaalVillageFreeform2 | yes | 200 |  |
| DLC2WB01 | yes | 200 |  |

## Solstheim's dungeons and books: 5 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2BlackBook03Quest | helped | 20 | set down behind the door 9374 units on: no way there on foot |
| DLC2BlackBook04Quest | helped | 20 | set down behind the door 7378 units on: no way there on foot |
| DLC2BlackBook05Quest | helped | 20 | helped in a fight: fight with 04038d0d over 300 s, beaten down to 10% health |
| DLC2BlackBook06Quest | helped | 20 | set down behind the door 4335 units on: no way there on foot |
| DLC2BlackBook07Quest | helped | 20 | set down behind the door 1450 units on: no way there on foot |
| DLC2KagrumezQST | helped | 250 | set down behind the door 463 units on: no way there on foot |
| DLC2dunHaknirTreasureQSTMisc | yes | 20 |  |
| DLC2dunHaknirTreasureQST | helped | 200 | fifty blows and 04037fea still stands: he strikes harder |
| DLC2dunFrostmoonQSTMisc | yes | 20 |  |
| DLC2dunKolbjornMiscQST | yes | 30 |  |
| DLC2dunKolbjornQST | helped | 500 | helped in a fight: 04020e2e out of his reach 25 s, killed |
| DLC2EbonyWarriorQuest | helped | 200 | fifty blows and 04030cc9 still stands: he strikes harder |
| DLC2WE06 | yes | 255 |  |
| DLC2WE09 | yes | 255 |  |
