# Side quests in the test player

Written by `scripts/side_quests.py` (osk-sim, the whole game code on the computer); `scripts/side_quests.py --all` plays the whole set again.
Every quest with a journal entry outside the main quest has its row. No stage is ever set and no quest started for the player.

- **yes**: played from its own start to its end, all by himself.
- **helped**: from its own start to its end, but there was something he could not do himself (get a thing under the crosshair, find the way
  on foot), so that one thing was done for him. The reason names it. Not counted as played.
- *set on along his way*: he made no headway for 25 s (caught at a corner, a shut door, a crowd), and was put down further along the path
  he was walking, in the same place and at most 40 m on. No quest is moved by it, but it is not walking either, so it is counted.
- **no**: the stage it came to, and why it stops there.
- **cut**: cannot be had in the original game either; the reason says what in its data shows it.

What a quest wants him to fetch and the shops sell or the fields grow ("bring me 10 fire salts") is put into his pack when he is asked for
it, for he does not trade. From one place to another he goes as by fast travel, whether he has been there or not. What is to be made is really made at the forge, the workbench, the tanning rack or the table.

**308 of 360 are played to the end**, 9 more with a hand, 43 are not; 25 are cut.

## Companions: 19 of 22

| quest | played to the end | stage | reason |
|---|---|---|---|
| C00 | yes | 150 |  |
| C01 | helped | 200 | set down behind the door 1196 units on: no way there on foot |
| C02 | yes | 200 |  |
| C03 | yes | 200 |  |
| C04 | yes | 200 |  |
| C05 | yes | 200 |  |
| C06 | yes | 200 |  |
| CR01 | yes |  |  |
| CR02 | no | 1 | stage 1, running: no way on, at (27421 -4221 -2567) cell 00000000 world 0001a26f |
| CR03 | cut |  | nothing starts it: no node of the story manager, no script, no dialogue |
| CR04 | yes |  |  |
| CR05 | yes |  |  |
| CR06 | yes | 20 |  |
| CR07 | yes | 20 |  |
| CR08 | no | 1 | stage 1, running: no way on, at (19870 -7589 -3592) cell 00000000 world 0001a26f |
| CR09 | yes | 20 |  |
| CR10 | yes |  |  |
| CR11 | yes |  |  |
| CR12 | yes | 20 |  |
| CR13 | yes |  |  |
| CR14 | yes |  |  |
| DA02KillObj | cut |  | "Boethiah's Bidding": only a property of DA02's script names it, and no line of that script uses it |
| CompanionsMiscObjective | yes |  |  |
| CompanionsRadiantMiscObjective | cut |  | nothing in the game's data sets another stage of it |
| C00VilkasTrainingQuest | yes | 200 |  |

## College of Winterhold: 12 of 31

| quest | played to the end | stage | reason |
|---|---|---|---|
| MG01 | yes | 200 |  |
| MG02 | yes | 200 |  |
| MG03 | yes | 200 |  |
| MG04 | yes | 200 |  |
| MG05 | no |  | did not begin |
| MG07 | no |  | did not begin |
| MG08 | no |  | did not begin |
| MGR21 | no |  | did not begin: stage 0, running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| MGR30 | no |  | did not begin: stage 0, not running: no way on, at (74 -1641 -47) cell 0001380e world 0000003c |
| MGRAppJzargo01 | yes | 200 |  |
| MGRAppOnmund01 | yes | 200 |  |
| MGRArniel01 | yes | 200 |  |
| MGRArniel02 | no | 30 | stage 30, running: no way on, at (458 506 43) cell 000cab91 world 0000003c; open objective: 30 "Deliver the staff to Enthir" |
| MGRArniel03 | no |  | did not begin |
| MGRArniel04 | no |  | did not begin |
| MGRRogue | cut |  | nothing in the game's data starts it |
| MGRejoinQuest | no |  | did not begin: stage 0, not running: no way on, at (-77 516 -384) cell 0001380f world 0000003c |
| MGRitual01 | no |  | did not begin: stage 0, running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| MGRitual02 | no |  | did not begin: stage 0, running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| MGRitual03 | no |  | did not begin: stage 0, running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| MGRitual04 | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| mg06 | no | 30 | stage 30, running: 2400 s without a new stage, at (-2536 6999 2293) cell 00054b6f world 0000003c; open objective: 30 "Reach the Oculory" |
| MG01Pointer | yes |  |  |
| MGR01 | yes | 200 |  |
| MGR02 | yes | 200 |  |
| MGR10 | yes | 200 |  |
| MGR11 | no |  | did not begin: stage 0, running: no way on, at (116384 109701 -7744) cell 00000000 world 0000003c |
| MGR12 | cut |  | nothing in the game's data starts it |
| MGR20 | no |  | did not begin: stage 0, running: no way on, at (117691 112488 -6912) cell 00000000 world 0000003c |
| MGR20B | no |  | did not begin |
| MGRAppBrelyna01 | yes | 200 |  |
| MG03_dunFellglowKeepQST | helped | 255 | helped in a fight: fight with 00091895 over 300 s, beaten down to 10% health |
| MGRitual05 | no |  | did not begin: stage 0, running: 2400 s without a new stage, at (-1034 7426 908) cell 00022f52 world 0000003c |

## Thieves Guild: 18 of 34

| quest | played to the end | stage | reason |
|---|---|---|---|
| TG00MaulHandler | yes |  |  |
| TG00MiscHandler | yes |  |  |
| TG02B | yes | 200 |  |
| TG04EECHandler | yes |  |  |
| TG04Post | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGCrownMisc | yes | 200 |  |
| TGFenceCaravan | no |  | did not begin |
| TGLarceny | no |  | did not begin: stage 0, not running: 2400 s without a new stage, at (-173500 5204 -3415) cell 00000000 world 00016d71 |
| TG03SP | yes |  |  |
| TG00 | yes | 200 |  |
| TG01 | yes | 200 |  |
| TG02 | yes | 200 |  |
| TG03 | yes | 200 |  |
| TG04 | yes | 200 |  |
| TG05 | yes | 200 |  |
| TG06 | yes | 200 |  |
| TG07 | yes | 200 |  |
| TG08A | yes | 200 |  |
| TG08B | yes | 200 |  |
| TG09 | yes | 200 |  |
| TGBan | no |  | did not begin: stage 0, not running: no way on, at (-34 -2932 448) cell 00016784 world 0001691d |
| TGCrown | yes | 200 |  |
| TGLeadership | no |  | did not begin |
| TGRBE | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRDU | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRFO | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRGF | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRHC | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRNT | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGRSL | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| TGTQ01 | no |  | did not begin |
| TGTQ02 | no |  | did not begin |
| TGTQ03 | no |  | did not begin |
| TGTQ04 | no |  | did not begin |

## Dark Brotherhood: 37 of 37

| quest | played to the end | stage | reason |
|---|---|---|---|
| DB01 | yes | 255 |  |
| DB01Misc | yes | 200 |  |
| DB02 | yes | 200 |  |
| DB02a | yes | 255 |  |
| DB03 | yes | 255 |  |
| DB04 | yes | 255 |  |
| DB04a | yes | 200 |  |
| DB05 | yes | 255 |  |
| DB06 | yes | 255 |  |
| DB07 | yes | 255 |  |
| DB08 | yes | 255 |  |
| DB09 | yes | 255 |  |
| DB10 | yes | 255 |  |
| DB11 | yes | 200 |  |
| DBDestroy | yes | 200 |  |
| DBEviction | yes | 255 |  |
| DBRecurringControlQuest | cut | 10 | nothing in the game's data sets another stage of it |
| DBSideContract01 | yes | 255 |  |
| DBSideContract02 | yes | 255 |  |
| DBSideContract03 | yes | 255 |  |
| DBSideContract04 | yes | 255 |  |
| DBSideContract05 | yes | 255 |  |
| DBSideContract06 | yes | 255 |  |
| DBSideContract07 | yes | 255 |  |
| DBSideContract08 | yes | 255 |  |
| DBSideContract09 | yes | 255 |  |
| DBSideContract10 | yes | 255 |  |
| DBSideContract11 | yes | 255 |  |
| DBSideContract12 | yes | 255 |  |
| DBrecurring | yes | 200 |  |
| DarkBrotherhoodSanctuaryRepair | yes | 200 |  |
| DB01MiscObjective | cut |  | the talk about the jester at Whiterun's stables that shows it is begun by a trigger the game places nowhere (what Cicero himself wants is DB01Misc, a quest without a journal entry) |
| DB01Objective | yes |  |  |
| DBOlavaReadingMiscObjective | yes | 255 |  |
| DBOlavaReadingTreasureObjective | yes | 200 |  |
| DBRecurringIntroMisc | cut |  | nothing in the game's data starts it |
| DBTortureTreasureMiscObjective1 | yes | 255 |  |
| DBTortureTreasureMiscObjective2 | yes | 255 |  |
| DBTortureTreasureMiscObjective3 | yes | 255 |  |
| DBTortureTreasureMiscObjective4 | yes | 200 |  |

## Daedric: 22 of 24

| quest | played to the end | stage | reason |
|---|---|---|---|
| DA01 | yes | 100 |  |
| DA02 | yes | 50 |  |
| DA03 | yes | 200 |  |
| DA04 | yes | 200 |  |
| DA05 | yes | 200 |  |
| DA06 | helped | 200 | set down behind the door 862 units on: no way there on foot |
| DA07 | yes | 100 |  |
| DA08 | yes | 60 |  |
| DA09 | helped | 500 | set down behind the door 189 units on: no way there on foot |
| DA10 | yes |  |  |
| DA11 | yes | 100 |  |
| DA13 | yes | 100 |  |
| DA14 | yes | 200 |  |
| DA15 | yes | 200 |  |
| DA16 | yes | 200 |  |
| DA01Intro | yes |  |  |
| DA03Start | yes | 200 |  |
| DA07intro | yes |  |  |
| DA08RumorPointer | yes |  |  |
| DA10MiscObjective | yes |  |  |
| DA11Intro | yes | 200 |  |
| DA14Start | yes |  |  |
| DA15Rumor | yes |  |  |
| Da13Intro | yes | 100 |  |

## Holds and towns: 32 of 37

| quest | played to the end | stage | reason |
|---|---|---|---|
| MQPaarthurnax | helped | 100 | helped in a fight: essential 0003c57d not struck for 25 s: the fight's help now |
| BardsCollegeDrum | yes | 200 |  |
| BardsCollegeFlute | yes | 200 |  |
| BardsCollegeLute | yes | 200 |  |
| MQ201RecoverGearMISC | yes | 100 |  |
| MQ306 | yes | 100 |  |
| MS01MiscObjectives | yes |  |  |
| MS05Rumor | yes | 20 |  |
| MS05Start | yes | 10 |  |
| MS06Rumor | yes |  |  |
| MS07Rumor | yes | 20 |  |
| MS10MiscObjPointer | yes | 20 |  |
| MS13Intro | cut |  | Lucan and Camilla are kept by The Golden Claw, which runs from the start: the original does not start it either |
| T01DegaineFavor | yes | 200 |  |
| T01Intro | yes | 20 |  |
| T03Intro | yes |  |  |
| MS06Start | yes | 250 |  |
| T01 | yes | 200 |  |
| T03 | yes | 200 |  |
| t02 | yes | 200 |  |
| BardsCollegePoeticEdda | cut |  | nothing in the game's data starts it |
| MS01 | helped | 95 | fifty blows and 000d6713 still stands: he strikes harder |
| MS02 | helped | 100 | fifty blows and 000d6713 still stands: he strikes harder |
| MS03 | yes | 275 |  |
| MS04 | yes | 1000 |  |
| MS05 | yes | 300 |  |
| MS06 | yes | 250 |  |
| MS07 | yes | 250 |  |
| MS08 | yes | 200 |  |
| MS09 | yes | 200 |  |
| MS10 | yes | 100 |  |
| MS11 | yes | 250 |  |
| MS11b | helped | 20 | set down behind the door 342 units on: no way there on foot |
| MS12 | yes | 100 |  |
| MS12b | yes | 100 |  |
| MS13 | yes | 100 |  |
| MS14 | yes | 200 |  |
| NN01 | yes | 200 |  |
| VC01 | no |  | did not begin: stage 0, running: no way on, at (-35451 65876 -13913) cell 00000000 world 0000003c |

## Dungeons: 22 of 25

| quest | played to the end | stage | reason |
|---|---|---|---|
| dunAngarvundeQST | yes | 255 |  |
| dunAnsilvundQST | yes | 100 |  |
| dunBlindCliffQST | yes | 100 |  |
| dunFrostflowAbyssQST | yes | 100 |  |
| dunFrostmereToggleQST | yes | 20 |  |
| dunMistwatchQST | yes | 100 |  |
| dunMossMotherQST | yes | 60 |  |
| dunNilheimQST | yes | 100 |  |
| dunRagnvaldQST | yes | 20 |  |
| dunRebelsCairnQST | no |  | stage 0, running: no way on, at (-125481 15510 -4897) cell 00000000 world 0000003c |
| dunRobbersGorgeQST | cut | 50 | nothing in the game's data sets another stage of it |
| dunSleepingTreeCampQST | yes | 4 |  |
| dunSouthfringeQST | no | 50 | stage 50, running: 2400 s without a new stage, at (137565 -66006 9320) cell 00000000 world 00020bfe; open objective: 1 "Help Selveni Nethri escape the cave." |
| dunBleakFallsBarrowQST | no | 90 | stage 90, running: no way on, at (-12886 -47806 4167) cell 00000000 world 0000003c |
| dunForelhostQST | yes | 200 |  |
| dunGauldursonQST | yes | 255 |  |
| dunHighGateRuinsQST | yes | 100 |  |
| dunHillgrundsTombQST | yes | 200 |  |
| dunNchuandZelQst | yes | 110 |  |
| dunShipwreck04QST | cut |  | nothing in the game's data sets another stage of it |
| dunYngolBarrowQST | yes | 100 |  |
| dunDarklightQST | yes | 40 |  |
| dunFrostmereCryptQST | yes | 100 |  |
| dunHunterQST | yes | 100 |  |
| dunTrevasWatchQST | yes | 100 |  |
| dunValthumeQST | yes | 60 |  |
| dunVolunruudQST | yes | 100 |  |

## Civil War: 15 of 15

| quest | played to the end | stage | reason |
|---|---|---|---|
| CW01A | yes | 200 |  |
| CW01B | yes | 200 |  |
| CW02A | yes | 200 |  |
| CW02B | yes | 200 |  |
| CW03 | yes | 255 |  |
| CWCampaignObj | cut |  | belongs to CWCampaign, which only CWScript.StartNewCampaign starts, and nothing calls that (the war's old campaigns) |
| CWFortSiegeCapital | cut | 9999 | the battle for a small hold's capital: CWScript.CreateMissions sends its keyword only when a hold's own counter is at 99, and sets it to 0 itself for every hold but Solitude's and Windhelm's, whose capitals have the other siege (CWFinale only sets stages of it, for its soldiers) |
| CWFortSiegeFort | yes | 9999 |  |
| CWMission03 | yes | 255 |  |
| CWMission04 | yes | 255 |  |
| CWMission07 | yes | 255 |  |
| CWObj | yes | 255 |  |
| CWResolution01 | cut |  | its keyword is sent by CWCampaign alone, which nothing starts |
| CWResolution02 | cut |  | its keyword is sent by CWCampaign alone, which nothing starts |
| CWSiegeAttackObj | cut |  | nothing in the game's data starts it |
| CWSiegeDefendObj | cut |  | nothing in the game's data starts it |
| CWSiegeObj | yes | 9999 |  |
| CW00A | yes | 20 |  |
| CW00B | yes | 20 |  |
| CW01AOutfitImperial | yes | 255 |  |
| CWMiscObj | cut |  | nothing in the game's data starts it |
| CWPostWhiterunObj | yes | 100 |  |

## Freeform and favors: 104 of 107

| quest | played to the end | stage | reason |
|---|---|---|---|
| DarkwaterCrossingDerkeethusRescueQuest | yes | 200 |  |
| DialogueCidhnaMine | yes | 45 |  |
| DialogueSolitudeGuardIntro | yes |  |  |
| Favor001 | yes |  |  |
| Favor013 | yes | 15 |  |
| Favor018 | yes | 15 |  |
| Favor019 | yes | 200 |  |
| Favor104 | yes | 15 |  |
| Favor109 | yes | 15 |  |
| Favor110 | yes | 200 |  |
| Favor151 | yes | 15 |  |
| Favor153 | no | 200 | stopped at stage 200 without being completed |
| Favor154 | yes | 200 | set on along his way 2 times |
| Favor157 | yes | 15 |  |
| Favor158 | helped | 15 | set down behind the door 1596 units on: no way there on foot |
| Favor204 | yes | 15 |  |
| Favor205 | yes | 200 |  |
| Favor250 | yes | 20 |  |
| Favor252 | yes | 20 |  |
| Favor253 | yes |  |  |
| Favor254 | yes |  |  |
| Favor255 | yes | 200 |  |
| Favor256 | yes | 200 |  |
| Favor257 | yes | 20 |  |
| Favor258 | yes | 20 |  |
| FavorJarlsMakeFriends | yes |  |  |
| FavorOrcsIntro | yes |  |  |
| FreeformCaravansA | yes | 200 |  |
| FreeformCidhnaMineA | yes |  |  |
| FreeformDragonBridge01 | yes | 20 |  |
| FreeformDushnikhYalA | yes | 20 |  |
| FreeformFalkreathQuest01 | cut |  | the dialogue that starts it asks for IsInFriendStatewithPlayer >= 75, which never comes about |
| FreeformFalkreathQuest03 | yes | 200 |  |
| FreeformFalkreathQuest03B | yes | 200 |  |
| FreeformHeartwoodMill | yes | 200 |  |
| FreeformHighHrothgarA | yes | 20 |  |
| FreeformIvarstead01 | yes | 200 |  |
| FreeformIvarstead02 | yes | 200 |  |
| FreeformIvarstead03 | yes | 200 |  |
| FreeformIvarstead04 | yes | 200 |  |
| FreeformKarthwastenA | yes | 100 |  |
| FreeformKolskeggrA | yes | 100 |  |
| FreeformKynesgroveA | yes | 200 |  |
| FreeformMarkarthD | yes | 200 |  |
| FreeformMarkarthE | yes | 20 |  |
| FreeformMarkarthJ | yes | 20 |  |
| FreeformMarkarthL | yes | 20 |  |
| FreeformMarkarthM | yes | 20 |  |
| FreeformMarkarthN | yes | 20 |  |
| FreeformMarkarthO | yes | 20 |  |
| FreeformMerryfairFarm | yes | 200 |  |
| FreeformMorthalB | yes | 20 |  |
| FreeformOldHroldanB | yes | 100 |  |
| FreeformRiften01 | yes | 200 |  |
| FreeformRiften02 | yes | 200 |  |
| FreeformRiften03 | yes | 200 |  |
| FreeformRiften04 | yes | 200 |  |
| FreeformRiften05 | yes | 200 |  |
| FreeformRiften06 | yes | 200 |  |
| FreeformRiften07 | yes | 200 |  |
| FreeformRiften08 | yes | 200 |  |
| FreeformRiften09 | yes | 200 |  |
| FreeformRiften10 | yes | 200 |  |
| FreeformRiften11 | yes | 200 |  |
| FreeformRiften12 | yes | 200 |  |
| FreeformRiften13 | yes | 200 |  |
| FreeformRiften14 | yes | 200 |  |
| FreeformRiften15 | yes | 200 |  |
| FreeformRiften16 | yes | 200 |  |
| FreeformRiften17 | yes | 200 |  |
| FreeformRiften18 | yes | 200 |  |
| FreeformRiften19 | yes | 200 |  |
| FreeformRiften20 | yes | 200 |  |
| FreeformRiften21 | yes | 200 |  |
| FreeformRiften22 | yes | 200 |  |
| FreeformRiftenThane | yes | 200 |  |
| FreeformRiverwood01 | yes | 320 |  |
| FreeformSalviusFarmA | yes | 20 |  |
| FreeformSarethiFarm | yes | 200 |  |
| FreeformShipsDawnstar | yes | 200 |  |
| FreeformShipsWindhelm | yes | 200 |  |
| FreeformShorsStone01 | yes | 200 |  |
| FreeformShorsStone02 | yes | 200 |  |
| FreeformSkyHavenTempleB | yes | 100 |  |
| FreeformSkyHavenTempleD | yes | 100 |  |
| FreeformSkyhavenTempleA | yes | 50 |  |
| FreeformSoljundsSinkholeA | yes | 100 |  |
| FreeformStonehillsA | yes | 20 |  |
| FreeformValdDebt | no |  | did not begin: stage 0, not running: no way on, at (25573 -3984 -2982) cell 00000000 world 0001a26f |
| FreeformWhiterunQuest01 | yes | 255 |  |
| FreeformWhiterunQuest02 | yes | 255 |  |
| FreeformWhiterunQuest03 | yes | 255 |  |
| FreeformWhiterunQuest04 | yes | 200 |  |
| FreeformWhiterunQuest05 | yes | 255 |  |
| FreeformWindhelmA | yes | 200 |  |
| FreeformWinterholdA | cut | 20 | Birna's jar, which its last stage asks for, lies only in the developers' own container |
| HousePurchase | yes |  |  |
| JailQuest | yes | 100 |  |
| RelationshipMarriage | yes | 100 |  |
| RelationshipMarriageFIN | yes | 25 |  |
| RoriksteadFreeform | yes | 30 |  |
| SolitudeFreeform01 | yes | 200 |  |
| SolitudeFreeform02 | yes | 200 |  |
| SolitudeFreeform03 | yes | 200 |  |
| SolitudeFreeform04 | yes | 200 |  |
| SolitudeFreeform06 | yes | 200 |  |
| SolitudeFreeform07 | yes | 200 |  |
| TutorialAlchemy | yes | 20 |  |
| TutorialBlacksmithing | yes | 110 |  |
| TutorialEnchanting | cut | 100 | nothing in the game's data starts it |

## Radiant and world events: 25 of 25

| quest | played to the end | stage | reason |
|---|---|---|---|
| BQ01 | yes | 200 |  |
| BQ02 | yes | 200 |  |
| BQ03 | yes |  |  |
| BQ04 | yes | 200 |  |
| WE100ObjA | yes | 255 |  |
| WE100ObjB | yes | 255 |  |
| WE100ObjC | yes | 255 |  |
| WE100ObjD | yes | 255 |  |
| WE100ObjE | yes | 255 |  |
| WE100ObjF | yes | 255 |  |
| WE100ObjG | yes | 255 |  |
| WE100ObjH | yes | 255 |  |
| WE100ObjI | yes | 255 |  |
| WE100ObjJ | yes | 255 |  |
| WEDA02 | yes |  |  |
| WIAddItem07 | yes | 100 |  |
| WIAssault02 | yes | 100 |  |
| WICastMagic02 | yes |  |  |
| WICastMagic03 | yes |  |  |
| WICastMagic04 | yes | 255 |  |
| WIChangeLocation03 | yes | 255 |  |
| WIChangeLocation04 | yes | 255 |  |
| WIGamesHideAndSeek | yes | 255 |  |
| WIGamesTag | yes | 255 |  |
| WIKill04 | yes | 10 |  |

## Hidden helpers with a journal entry: 2 of 3

| quest | played to the end | stage | reason |
|---|---|---|---|
| DialogueFollower | cut |  | "... is waiting for you" is never shown: its script only ever takes the objective down (FollowerFollow), nothing puts it up |
| DialogueTutorial | cut |  | nothing in the game's data sets another stage of it |
| TG00ArrestMonitor | yes | 10 |  |
| TG01ActorKillMonitor | yes | 10 |  |
| TG03ActorKillMonitor | cut |  | starts when Sabjorn or Mallus dies during TG03, and both are essential all through it |
| TG04ActorKiIllMonitor | no |  | did not begin: stage 0, not running: no way on, at (-164 -1054 1) cell 00016a0e world 00037edf |
