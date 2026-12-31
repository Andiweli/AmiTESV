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

**85 of 109 are played to the end**, 19 more with a hand, 5 are not; 4 are cut.

## Dawnguard: 12 of 14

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
| DLC1VQ04 | yes | 200 |  |
| DLC1VQ05 | helped | 200 | set down behind the door 465 units on: no way there on foot |
| DLC1VQ05SoulGemHandler | yes | 200 |  |
| DLC1VQ06 | yes | 200 |  |
| DLC1VQ07 | helped | 200 | helped in a fight: fight with 02006bdf over 300 s, beaten down to 10% health |
| DLC1VQ08 | yes | 200 |  |

## Dawnguard, the vampires' side: 3 of 3

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1VampireBaseIntro | yes | 200 |  |
| DLC1VampireTutorial | yes | 200 |  |
| DLC1VQ03Vampire | yes | 200 |  |

## Dawnguard, the hunters' work: 9 of 9

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1HunterBaseStage2 | yes | 200 |  |
| DLC1RH01 | yes | 255 |  |
| DLC1RH02 | yes | 255 |  |
| DLC1RH03 | yes | 255 |  |
| DLC1RH04 | yes |  |  |
| DLC1RH05 | yes |  |  |
| DLC1RH06 | yes | 255 |  |
| DLC1RH07 | yes |  |  |
| DLC1RH08 | yes | 255 |  |

## Dawnguard, the vampires' work: 10 of 10

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC1Radiant | cut |  | hands out the errands (DLC1RH, DLC1RV) and never ends |
| DLC1RV01 | yes | 255 |  |
| DLC1RV02 | yes | 255 |  |
| DLC1RV03 | yes | 255 |  |
| DLC1RV04 | yes | 100 |  |
| DLC1RV05 | yes | 100 |  |
| DLC1RV06 | yes | 255 |  |
| DLC1RV07 | yes | 100 |  |
| DLC1RV08 | yes | 255 |  |
| DLC1RV09 | yes | 255 |  |
| DLC1RV10 | yes | 255 |  |

## Dawnguard, beside the story: 3 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC01SoulCairnHorseQuest2 | yes | 255 |  |
| DLC1LD_Misc | yes | 255 |  |
| DLC1LD | helped | 255 | taken to the spot 0200cfe0, 86 away: no way there on foot |
| DLC1Surgery | yes | 50 |  |
| DLC1VQDragon | helped | 60 | set down behind the door 4354 units on: no way there on foot |
| DLC1VQDragonMisc | cut |  | nothing in the game's data starts it |
| DLC1VQFVBooks | helped | 200 | set down behind the door 4027 units on: no way there on foot |
| DLC1VQSaint | helped | 200 | set down behind the door 564 units on: no way there on foot |

## Hearthfire: 1 of 6

| quest | played to the end | stage | reason |
|---|---|---|---|
| BYOHHouseFalkreath | helped | 1120 | the workbench 03003066 (63 away, -2 up) never under the crosshair |
| BYOHHousePale | helped | 1120 | the workbench 0300c3b0 (97 away, -1 up) never under the crosshair |
| BYOHHouseHjaalmarch | helped | 1120 | the workbench 0300a534 (96 away, -9 up) never under the crosshair |
| BYOHHouseBuilding | yes | 150 |  |
| BYOHHouseBanditAttack2 | no |  |  |
| BYOHRelationshipAdoptable | no |  |  |

## Dragonborn: 3 of 7

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2MQ01 | yes | 200 |  |
| DLC2MQ02 | yes | 200 |  |
| DLC2MQ03 | helped | 200 | helped in a fight: 0402bb02 out of his reach 25 s, killed |
| DLC2MQ03B | helped | 200 | helped in a fight: 04033657 out of his reach 25 s, killed |
| DLC2MQ04 | helped | 600 | helped in a fight: 0401b3bf out of his reach 25 s, killed |
| DLC2MQ05 | helped | 1000 | set down behind the door 952 units on: no way there on foot |
| DLC2MQ06 | yes | 550 |  |

## Raven Rock: 12 of 12

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2RR01 | yes | 200 |  |
| DLC2RR02 | yes | 200 |  |
| DLC2RR03Intro | yes | 200 |  |
| DLC2RR03 | yes | 200 |  |
| DLC2RR03Priest | cut |  | DLC2Init keeps the mine for itself, and this quest's alias may not take what another keeps: it never starts |
| DLC2RRFavor01 | yes | 200 |  |
| DLC2RRFavor02 | yes | 200 |  |
| DLC2RRFavor03 | yes | 200 |  |
| DLC2RRFavor04 | yes | 200 |  |
| DLC2RRFavor05 | yes | 30 |  |
| DLC2RRFavor06 | yes | 200 |  |
| DLC2RRFavor07 | yes | 200 |  |
| DLC2TGQuest | yes | 200 |  |

## Tel Mithryn: 9 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2TT1 | yes | 500 |  |
| DLC2TT1b | yes | 300 |  |
| DLC2TT2 | yes | 600 |  |
| DLC2TTF1 | yes |  |  |
| DLC2TTF2 | no |  | did not begin |
| DLC2TTR1 | yes | 300 |  |
| DLC2TTR2 | yes | 300 |  |
| DLC2TTR3a | yes | 300 | set on along his way 1 time |
| DLC2TTR3b | helped | 300 | set down behind the door 915 units on: no way there on foot |
| DLC2TTR4a | yes | 300 |  |
| DLC2TTR4b | no | 300 | the run's time was up at stage 300 |
| DLC2TTR5 | yes | 300 |  |
| DLC2TTR7 | helped | 300 | set down behind the door 5918 units on: no way there on foot |
| DLC2TTR8 | no |  | did not begin |

## Thirsk and the Skaal: 13 of 13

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
| DLC2SV02Misc | yes | 200 |  |
| DLC2SV02AncarionMerchant | yes | 10 |  |
| DLC2SkaalVillageFreeform1 | yes | 200 |  |
| DLC2SkaalVillageFreeform2 | yes | 200 |  |
| DLC2WB01 | yes | 200 |  |

## Solstheim's dungeons and books: 10 of 14

| quest | played to the end | stage | reason |
|---|---|---|---|
| DLC2BlackBook03Quest | yes | 20 |  |
| DLC2BlackBook04Quest | yes | 20 |  |
| DLC2BlackBook05Quest | yes | 20 |  |
| DLC2BlackBook06Quest | yes | 20 |  |
| DLC2BlackBook07Quest | helped | 20 | set down behind the door 263 units on: no way there on foot |
| DLC2KagrumezQST | helped | 250 | set down behind the door 744 units on: no way there on foot |
| DLC2dunHaknirTreasureQSTMisc | yes | 20 |  |
| DLC2dunHaknirTreasureQST | helped | 200 | fifty blows and 04037fea still stands: he strikes harder |
| DLC2dunFrostmoonQSTMisc | yes | 20 |  |
| DLC2dunKolbjornMiscQST | yes | 30 |  |
| DLC2dunKolbjornQST | yes | 550 |  |
| DLC2EbonyWarriorQuest | helped | 200 | fifty blows and 04030cc9 still stands: he strikes harder |
| DLC2WE06 | yes | 255 |  |
| DLC2WE09 | yes | 255 |  |
