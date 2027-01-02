AmiTESV 1.5.1c for AmigaOS 3.x
==============================

This is the real game. What is in it depends on the folder "Data":
  - Data for the whole game (6.5 GB, with the add-ons 8.7 GB): title menu,
    New Game with the cart ride, all places, map and fast travel.
  - Data for Riverwood only (1 GB): the village with its six houses
    and an invisible border around it.

New in 1.5.1c
  - R only draws your weapon and puts it away, however long you hold it.
    Held a little too long it shouted instead. X is the key for shouts.
  - F5 saves and does nothing else. Your left hand struck, blocked or cast
    a spell at the same time. F9 did the same with the right hand when
    there was no quick save to load.
  - Coming from 1.5.1, 1.5.1a or 1.5.1b, replace only the program AmiTESV.
    Nothing has to be converted again.

New in 1.5.1b
  - Dragons in the air beat their wings again and no longer hang there
    with their wings folded.
  - A dragon that lands comes down beating its wings and folds them only
    when it stands. It no longer stops in the air when it speaks meanwhile.
  - Fields and gardens no longer end as if cut with a knife.
  - Whoever attacks your companions has a red dot on the compass, too. The
    dots are no longer hidden behind the pictures of places.
  - Coming from 1.5.1 or 1.5.1a, replace only the program AmiTESV. Nothing
    has to be converted again.

New in 1.5.1a
  - Saadia can be spoken to at the end of "In My Time of Need". She stood
    in the wall behind her room. Saved games with that fault are put right.
  - Voices are no longer heard twice when you speak to somebody who is
    just greeting you.
  - Notes and letters show their written side in the inventory, not their
    thin edge.
  - Coming from 1.5.1, replace only the program AmiTESV. Nothing has to be
    converted again.

New in 1.5.1
  - Based on OpenSK-Vita 1.5.1. Game data made with the converter 1.5.0
    is right for it, nothing has to be converted again.
  - People walk where the original lets them walk. In 1.5.0 many of them
    ran through the towns.
  - A letter with a name in its title and a full bag no longer slow the
    game down.
  - With data from the Special Edition the bars of magicka, health and
    stamina are blue, red and green again and go down when they are used.
    Data converted with 1.5.0 is put right while the game loads it.

New in 1.5.0 (a test version, part of 1.5.1)
  - The add-ons Dawnguard, Hearthfire and Dragonborn: Castle Volkihar,
    Fort Dawnguard, the Soul Cairn, the Forgotten Vale, Solstheim with
    Raven Rock, Apocrypha, homes to build and children to adopt, vampire
    lords, and everything else in them. They need new game data, see
    "The add-ons" below.
  - The converter also takes the Special Edition and the Anniversary
    Edition. The game on the Amiga is the same with either.
  - Coming from any other version, copy the whole package over the old
    folder, "shaders" and "libs" as well. Your saved games and your old
    game data still work. New data is recommended all the same: some of
    what is new is in there.
  - Based on OpenSK-Vita 1.5.0. All 360 side quests of the game were
    played through for it once more, and many that could get stuck
    can be finished.
  - Keys of their own open the inventory (I), magic (P), the map (M) and
    the skills (/, on a German keyboard the key with the -). They close
    what they opened, too. You can change them, and now Q as well, under
    System > Controls.
  - People use what stands around: they hoe, sweep, pray and warm their
    hands. They find the better way to where they go, and they are where
    their day has put them when you come back.
  - Enemies follow you through doors if they are close enough. Who goes
    through a door is behind it from then on, in saved games, too.
  - Guards: murder is arrested as well, you can give up at any bounty,
    and a fight over a crime ends when you put your weapon away.
  - Subtitles for everything that is said nearby, with the name of the
    one who speaks.
  - You hear your own character in a fight: attacks, blows taken, breath.
  - Falling is as fast as in the original, and you can steer a little in
    the air. Whoever gets wedged between two rocks gets out again.
  - Mining, firewood, ore veins, weapon racks, bookshelves and ovens work
    as in the original.
  - Rain and snow stay out from under roofs.
  - The crafting menu and the statistics have the original's lines.
  - In the game menu the lines below "Load" turned grey while there was
    no saved game, as if they could not be chosen.
  - CHANGELOG.md on GitHub has the whole list.

New in 1.4.0d (a test version, part of 1.5.1)
  - During the game nothing is written to the drive any more unless you
    save. The log was written every second. While the microSD card in the
    PiStorm is busy, the whole Amiga waits for it, and that may be why
    the picture sometimes stopped for a moment. The log now waits for a
    menu or a loading screen.
  - When a picture takes longer than 0.4 seconds, Saves/log.txt says
    what the drive, the screen and the memory had to do with it: look
    for lines with "still:".
  - AmiTESV asks for the screen mode at the first start. The list has
    the P96 modes with 32 bits from 640x360 to 1920x1200. The choice
    goes into Settings.txt, where you can change it. To see the list
    again, hold down a Shift key while AmiTESV starts. A small mode like
    854x480 or 1280x720 is the fastest. Before, the game took the mode
    of the Workbench, however large. If a tool like NewMode asks as
    well, tell it to leave AmiTESV alone.
  - The start is much quicker, on one Amiga 1200 about 16 seconds instead
    of 71: the lines of Trace.txt go to the drive every two seconds now,
    no longer one by one. After a start that did not come to its end,
    the next one writes each line at once again and takes longer. That
    start's Trace.txt is the one to send.
  - Without V-Sync everything moves evenly now. At about 40 pictures a
    second the world went on too far and too short by turns, and that
    looked like half as many pictures. With V-Sync the game now follows
    monitors that do not run at 60 Hz, too.
  - The view turns evenly with the mouse. The Amiga asks its mouse 50
    times a second, and at 40 to 50 pictures a second one picture turned
    the view by one step and the next by two. Now each picture turns it
    by what belongs to its own time. The view follows the mouse about
    10 milliseconds later for that; "smooth = 0" in Settings.txt brings
    the old way back.

New in 1.4.0c
  - Coming from 1.4.0b, 1.4.0a or 1.4.0, replace the program and
    AmiTESV.info (the new icon).
  - You can talk to people through the bars of a locked cell: point at
    them, and the crosshair offers to talk instead of the lock. Point
    beside them for the lock. The Alik'r prisoner in the dungeon of
    Dragonsreach could not be asked before.
  - The Alik'r prisoner stays in his cell. He fell through the grate in
    its floor, or walked out through the wall, and then stood in the
    passages below. In saved games where he has fallen already, he is
    back in his cell after loading.
  - The same goes for others who stroll about indoors: they no longer
    walk into walls, fall between the bars of a grate or drop from an
    edge to the storey below.

New in 1.4.0b
  - Coming from 1.4.0a or 1.4.0, replace the program only.
  - Screens that are not 16:9 are filled: 4:3, 5:4 and 16:10 have no
    black bars any more. You see a little less to the left and right
    than at 16:9, as in the original. The menus keep their shape and
    sit in the middle. The old picture: bars = 1 in Settings.txt.
  - All menus work with the mouse, the title menu and the skills
    included. See "The mouse in menus" below.
  - The wheel moves the choice up and down in every menu and in the
    answers of a conversation, and it zooms the map. During the game
    itself it does nothing. It could press keys there before.
  - The map shows an arrow at its edge when the place of your quest or
    your own marker is outside the part you see.
  - High Hrothgar: Master Einarth no longer stands in the wall. When
    the Greybeards teach you a word, it glows on the floor and streams
    into you, and it fades afterwards. The opponents they call for your
    training vanish again.
  - Sounds that belong to one moment are heard once, for example when
    the word fades. They came again every few seconds.
  - An officer stands in a camp of the war only while the camp is there.
    The Legate south of Ustengrav walked about alone: as in the
    original, that camp comes only once the Stormcloaks hold Hjaalmarch.
  - You hear your character's pain when a fall hurts.
  - Burnt ground under a dragon's fire has no bright square around it.
  - Caves and halls: rooms behind some archways appeared only once you
    stood in the archway (Ustengrav and nine other places).
  - Ustengrav: the four statues at the end stay under water until they
    rise.
  - Delphine wears what she should: no bow on her back in the inn, and
    her travelling clothes once she has changed. The same goes for
    others who change their clothes in a quest.

New in 1.4.0a
  - The frame rate no longer drops to 1 frame per second after a long
    walk. Models and textures of places you had left filled the memory
    after about 20 minutes. Now the oldest of them go in time.
  - Coming from 1.4.0, replace the program only.

New in 1.4.0
  - Coming from 1.3.0b, replace the program AmiTESV and the folder
    shaders. The folder libs and your saved games stay.
  - The points marked with * need new game data: nine files, about 140
    MB. Unpack the converter 1.4.0 over the old one, run it again and
    copy what is in Data-new-only into Data on the Amiga. The game also
    runs with the old data.
  - Based on OpenSK-Vita 1.4.0. The banks of clouds around the
    mountains, which are gone there, stay in AmiTESV: Esc, System >
    Settings > Amiga > Clouds and Fog.
  - The short film with the Bethesda logo runs before the title menu,
    with its sound, once everything is loaded*. Any key or mouse button
    ends it. The converter makes it from BGS_Logo.bik in your own
    Skyrim: Data/intro.film. Without that file the game starts as
    before.
  - Saved games have a picture of the place where you saved, in System >
    Save and Load and under Load in the title menu. Quick saves and
    autosaves have one, too. Older saved games load as before, their
    frame stays empty.
  - The lockpick stays in the round part of the keyhole while the lock
    turns.
  - Distant waterfalls and rapids cost less frame rate, for example on
    the road above the falls east of Riverwood. Villages, towns and
    forests cost a little less, too.
  - Merchants sell where and when they should: in their shop or at their
    stall and during its hours, no longer in the street or at the inn.
    Hunters and others without a shop sell what they carry.
  - A merchant whose chest is completely empty gets goods and gold again
    at your next visit, in older saved games, too.
  - Whoever goes through a door with you stands beside you afterwards,
    no longer behind a wall, in the rock or in a counter.
  - In a conversation you look at the face of the person, also when
    they sit, for example Balgruuf on his throne.
  - Guards walk their patrols from post to post, and garrisons stand
    where they belong*.
  - People who wait for you sitting stay where they are, instead of
    following you through every door*.
  - Followers and others keep quiet when they should*.
  - Enemies give up after some distance. Those with both a spell and a
    blade or claws, such as spiders and Falmer, come close instead of
    keeping away for ever.
  - Dragons keep clear of towers and walls, do not bite or breathe
    fire through them, and come down to land instead of dropping out
    of the sky.
  - Perks that cast a spell work, for example Paralyzing Strike,
    Bullseye and Disarming Bash*.
  - Resistances, blessings and two potions of the same kind add up as in
    the original. Harmful food and raw ingredients do harm, and items
    with five or more effects have all of them.
  - Items with a script, such as the Ring of Hircine, notice that you
    put them on, however you got them.
  - What the crosshair is on is what you take, also in a heap, on a set
    table and on a full shelf.
  - Spell tomes that lie about are taken instead of opened.
  - Many quests that could get stuck can be finished, main quest
    included: fights that never ended, scenes that started again and
    again, Odahviing out of reach after Dragonrend, Pavo Attius killed
    on his way home.
  - Odahviing in the trap of Dragonsreach: Irileth and the guards
    leave him alone once he is caught, and the main quest goes on.
  - Gates that stayed shut after loading a saved game open again.
  - The wind on the way to the Throat of the World stops after Clear
    Skies.
  - After 10 or 30 days, places are as new again with everything in
    them: ore veins, traps and ambushes, too.
  - If you fall into a hole nobody can leave, you are put back on the
    last path you stood on.
  - Whoever pays a fine in Whiterun stands in the street before the
    jail afterwards, no longer below it.
  - 25 more lines on the statistics page count.
  - Books and notes show their pictures: treasure maps, the black hand,
    painted letters*. No book has an extra page with stray text at its
    end any more.
  - Animals sleep, graze and lie down*.
  - Hawks fly their rounds, and Dwemer fans and gears turn. So do the
    great Dwemer machines, for example at the Tower of Mzark*.
  - The dead that belong to a place lie as its makers laid them, for
    example in cages and on racks, instead of falling over*.
  - Streams and channels flow along their beds, in Whiterun, Markarth and
    on the tundra. Their waves ran across the bed or uphill.
  - People and animals throw the shadow of their real shape, with
    clothes, armour, shield and sword. It was the shadow of a stick
    figure before. Character Shadows stay off at first.
  - Shallow rivers look like water by night, too, and no longer like a
    dry bed.
  - Ice and snow in ice caves are as bright as they should be.
  - Water in rooms and caves mirrors the room instead of nothing. The
    sky no longer shows a hole behind light bars and hanging roots.
  - Distant land no longer has holes in walled cities, and torches on
    walls keep their flames when much is burning.

New in 1.3.0c (not released on its own, part of 1.4.0)
  - Saved games have a picture. The game's menus have a frame for it
    beside the list of saved games, which used to be empty: in Save and
    Load, and under Load in the title menu. It shows the place where you
    saved, without compass, menus and FPS counter. Quick saves and
    autosaves have one, too.
    Older saved games load as before, their frame stays empty. A saved
    game becomes 72 KB larger.
  - Lockpicking: the pick stays in the round part of the keyhole while
    the lock turns.

New in 1.3.0b
  - Coming from 1.3.0a, replace the program AmiTESV and the folder
    shaders. The game data and your saved games stay. The converter
    1.3.0b makes the same data as 1.3.0a: nothing to convert again.
  - New switches: Esc, System > Settings > Amiga. All are off at first.
    Anti-Aliasing: FXAA smooths jagged edges in the finished picture,
      leaves and grass included, and makes it a little softer. MSAA
      smooths the edges of models and keeps the rest sharp.
    V-Sync: against breaks in the picture when you turn quickly
      (tearing). It needs VideoCore.card 2.0 and gic400.library 1.3 or
      newer to be fast. With an older card driver the processor waits
      for the display at every picture, and the frame rate falls to the
      next step: 30, 20 or 15 at 60 Hz. Measured on an Amiga 1200 with
      a CM4: 35 to 40 frames per second without V-Sync, 25 to 30 with
      it and version 1.5, 33 to 38 with it and version 2.0. FXAA costs
      nothing that can be measured. Version 2.0 is part of Emu68-tools
      26.0: https://github.com/michalsc/Emu68-tools/releases/tag/v26.0
      Start.txt names the versions you have.
    You can change all of them while you play. The picture stops for a
    moment when MSAA or V-Sync goes on or off.

New in 1.3.0a
  - Coming from 1.3.0, replace the program AmiTESV and the folders libs
    and shaders. The game data and your saved games stay. One new file
    makes the distant mountains look better: Data/lod_tex.osk. The
    converter 1.3.0a or newer makes it. The game runs without it, too.
  - Left and right are no longer the wrong way round with AHI's modes for
    Paula. If they are with your sound card, there is a switch: Esc,
    System > Settings > Amiga > Swap Audio L/R.
  - Wind and crickets no longer play behind the title menu and the
    loading screens, and Paula plays quiet sounds with less hiss. If you
    still hear a constant hiss, look at "Sound" below: an 8-bit mode of
    AHI does that.
  - The map works with the mouse: move the pointer to the edges to scroll,
    click a place to travel there or to set the marker, click on free
    ground to set the marker there. The wheel, or + and - on the numeric
    keypad, zoom. Hold the right button to turn the view.
  - The key that opens the character menu (Tab) closes it, too, and also
    the inventory, magic, skills and the map.
  - System > Controls takes more keys: the one below Esc (tilde), Del,
    Help, and * and / on the numeric keypad. The key for the third
    person view is there as well.
  - What belongs to the Amiga only has its own page at the top: Esc,
    System > Settings > Amiga. FPS Counter, Far View, Clouds and Fog,
    the shadows and Particles are there, in the language of your game
    data.
  - Clouds is now Clouds and Fog: it also covers the mist over water,
    in valleys and on the floors of caves.
  - New: Particles. Off, there are no sparks, smoke, spray, dust and
    blown snow. Flames, candles and magic stay.
  - The shadows of people and animals cost less, and they stay when the
    one who throws them is outside the picture. All shadows fade in and
    out softly.
  - New: Object Shadows. Houses, trees, rocks and other things around you
    throw shadows on the ground. Off at first. The sails of windmills
    turn in the shadow, too.
  - When you discover a place, its name is shown. The compass also shows
    places you have not discovered yet once you come near.
  - Houses, fences and scaffolds in the distance no longer have black
    areas where one should see through them.
  - People in the distance keep their shield, weapon, head and hair.
  - Grass, bushes, trees and small things fade in softly when you come
    closer. They no longer appear all at once.
  - ogles3.library 1.3 (release 1.1 of ogles3). It fixes a fault that
    could overwrite another program's graphics memory, and many drawing
    calls take less time in it.

New in 1.3.0
  - Coming from an older version, replace the program AmiTESV AND the
    folder shaders. Your saved games and your old game data still work.
  - Based on OpenSK-Vita 1.3.0. The points marked with * need game data
    made with the converter 1.3.0.
  - Weapons, armour, potions and other things that lie around at random
    were invisible on the Amiga. Now you see them.
  - Some creatures (wisps, flame atronachs) and large ones in thick fog
    could freeze the game. Shaders for them were missing.
  - Learning a word at a word wall: the streams of light between the
    wall and you were often missing. Spells had the same fault.
  - Two new switches (since 1.3.0a under Settings > Amiga):
    Clouds (since 1.3.0a Clouds and Fog): the banks of clouds around the
    mountains *. Off at first, they cost frame rate.
    Far View: on at first. Off, small things and people in the distance
    vanish sooner, which gives some frame rate outdoors.
  - Claw doors: the noise ends when the door is open, and the crosshair
    no longer offers "Outer Ring" afterwards.
  - Moss and ice on rocks *, glowing lichen in Falmer caves *, blood and
    burns on the ground *, falling leaves and drifting snow in the air.
  - Khajiit and Argonians have fur and scales on the body, too.
  - Followers sneak and draw their weapons with you. What you take from
    a dead body is gone from it.
  - People find their way around locked doors.
  - A word of power is shown when you learn it *.
  - CHANGELOG.md on GitHub has the whole list.

New in 1.2.0a
  - Nobody starts to talk any more while the loading screen is still up.
  - The crosshair no longer shows while a place is loading.
  - FPS counter: Esc, System > Settings > Display > FPS Counter (since
    1.3.0a under Settings > Amiga), or the tooltype FPS.
  - System > Controls shows the real keys, and you can change them. It
    also has the keys for the view (first / third person) and for
    waiting. The help texts name the real keys, too.
  - Mist and smoke in caves, cobwebs and the splashes in puddles are
    see-through again, no more solid curtains and bright bars.
  - No more thin gaps between the pieces of walls, floors and ceilings.
  - Picking a lock: the pick stays in the keyhole when you turn it.
  - Claw doors: the claw no longer sticks in the keyhole and sinks into
    the ground with the door.
  - The dead lie on the ground when you enter a room, they no longer
    stand there first and fall over.
  - The loading screen waits until the floor is there.
  - Jarl Balgruuf stays in Dragonsreach until you come back to him.
  - The mouse turns the item you look at in the inventory, in chests and
    at merchants, and the face when you make your character.
  - The game data stays the same: nothing to convert or to copy again.
    Coming from 1.2.0, replace only the program AmiTESV.

New in 1.2.0
  - All files, folders and settings have English names now. The program
    renames your old ones by itself when it starts for the first time.
    You don't have to copy the game data again. See "Coming from 1.1.3a".
  - Error messages are always in English, whatever language the data has.
  - Based on OpenSK-Vita 1.2.0: powers recharge one by one, every armour
    shows on the body (needs new data), people are already where they
    belong when you arrive, and much more.
  - Less work per picture: a faster clock and faster maths, more memory
    for models, loading in small portions, fewer and cheaper drawing
    calls (also in houses and caves), sound mixed at 24 kHz (Paula plays
    no more than 28 kHz).
  - The note about older game data comes only once.
  - AmiTESV has an icon: a double-click starts the game. The stack is
    already set in it.

Coming from 1.1.3a
  Copy AmiTESV, AmiTESV.info, Settings.txt, ReadMe.txt and the folder
  shaders from the ZIP file over your old folder, then start the program
  once. It gives these the new names:
    Daten              is now  Data
    Spielstand         is now  Saves     (your saved games stay)
    Startbild.png      is now  Splash.png
  Delete the old Einstellungen.txt and LiesMich.txt.
  The settings have new names, too:
    ton = sound, maus = mouse, startbild = splash
  To go back to 1.1.3a, rename Data and Saves back first.

New in 1.1.3a
  - New Game no longer shows the compass or the crosshair for a moment
    before the cart ride.
  - The loading screen of a new game is no longer empty when the main
    menu was open for a while.
  - Dust in rays of light is fine instead of made of little blocks.
  - The foam on streams always lies on the water.
  - The player can move again with the data of 1.1.3.
  - The screen behind the menus and skills is no longer red.
  - The controls page says "Move" and "Look" without a "$".

Coming from 0.9.0
  1. Delete the old folder "shaders", then copy everything from the ZIP
     file over the folder AmiTESV. Your saved games stay.
  2. Your old data still works, but the title menu says that it is older.
     New data also has the corrections that are part of the data. The
     AmiTESV-Converter makes it on a PC.

What you need
  - a PiStorm with a CM4 or Pi 4, Emu68, Picasso96 with 32-bit colour
  - for the sound: AHI 4.18, set to 14 bits (see "Sound" below)
  - about 450 MB of free Fast RAM
  - about 9 GB of disk space, 7 GB without the add-ons (Riverwood only:
    1 GB)
  - the folder "Data", made from your own Skyrim on a PC with the
    AmiTESV-Converter: the Skyrim of 2011, with or without its add-ons,
    the Special Edition or the Anniversary Edition

The add-ons
  The converter asks whether you want them if your Skyrim has them. They
  need 2.2 GB more. A saved game from before goes on with them, and their
  quests begin as in the original. The other way round it does not work:
  once you have saved with the add-ons, that saved game needs them from
  then on. Keep a copy of the folder Saves if you are not sure.

How to start
  1. Copy the whole folder "AmiTESV" to the Amiga.
  2. Close other 3D programs.
  3. Open the folder on the Workbench and double-click the icon AmiTESV.
     If the Workbench does not show the folder, choose Window > Show >
     All Files.
     Or open a shell and type (with your own path):
       cd Work:AmiTESV
       Stack 200000
       AmiTESV
  4. It takes a while. The start picture stands on the Workbench, then
     come a loading screen and the title menu (cursor keys, Return).
     With the file Saves/autostart.txt (its content: 1) the game goes
     to Riverwood at once, without the menu.

Keys
  W A S D        walk                  Mouse          look around
  Shift          sprint                left button    right hand
  Space          jump                  right button   left hand
  E or Return    use, talk, OK         R              draw / put away weapon
  Backspace      back                  C or Ctrl      sneak
  F              first / third person  X              shout
  Tab            inventory, magic ...  Q              favourites
  T              wait, rest            Cursor keys    in menus
                 (inventory: charge a weapon)
  I              inventory             P              magic
  M              map                   /              skills (the key
  J              game menu                            left of the right
                                                      Shift key)
  Mouse          in menus: see "The mouse in menus" below
                 on the map: pointer; left button travel or set the
                 marker, right button held turns the view
  Wheel          in menus and conversations: up and down
  Wheel, + and - on the numeric keypad: zoom the map
  Esc            game menu, back, end a conversation
                 pages of the game menu (quests, stats, system): Tab or X
                 forward, Shift back
  F5 / F9        quick save / quick load
  F10            quit at once
  To change a key: Esc, System > Controls, choose a line with E and
  press the new key. If another line had that key, the two swap. Space
  brings back the usual keys. W A S D, Esc, F5, F9, F10 and the cursor
  keys always stay, and so do the keys inside menus. The middle mouse
  button changes the view as well.
  Tab, or the key you chose for it, also closes what it opened.
  To sleep, use a free bed with E.
  You type your character's name on the keyboard: Return is OK, Esc goes
  back.

The mouse in menus
  Left button    chooses what the pointer is on: an entry, a category, a
                 key shown at the bottom of the screen, Yes or No. It
                 uses or takes an item. A weapon or spell goes into the
                 right hand.
  Right button   goes back. On a weapon or spell in the inventory, in
                 magic and in the favourites: into the left hand.
  Wheel          moves the choice up and down. A left click then takes
                 what the wheel has chosen, until you move the pointer
                 elsewhere. It turns the pages of books and sets how
                 many you buy or sell and how long you wait.
  Lists          move on when the pointer rests on the first or last
                 line you see.
  Items          hold the left button beside the lists and move the
                 mouse to turn the item.
  Sliders        click or drag.
  Books          a click on the right or left half turns the page.
  Locks          the mouse moves the pick, the left button turns the
                 lock.
  Conversations  a click chooses an answer or skips what is being said,
                 the right button ends the conversation.
  Map            move the pointer to the edges to scroll. The wheel
                 zooms.

Settings.txt (change it with a text editor)
  sound = 1      0 turns the sound off (it needs AHI)
  mouse = 100    speed of the mouse in percent
  smooth = 1     0 turns the view by every step of the mouse at once,
                 as before 1.4.0d
  splash = 1     0 leaves out the start picture on the Workbench
  intro = 1      0 leaves out the film before the title menu
  bars = 0       1 brings back the black bars on screens that are not
                 16:9, the picture is then 16:9 as before 1.4.0b
  screen = 0     the size of the game's screen, for example
                 screen = 854x480. AmiTESV writes it here when you choose
                 a mode, with the number of the P96 mode behind it. If
                 you change the size, you can leave the number as it is
                 or take it out. 0: AmiTESV asks at the next start.
                 ask: it asks at every start.
  log = 0        1 shows the log in the shell and writes it to
                 Saves/log.txt every second, during the game too
  profile = 0    1 measures where the time goes and writes the file
                 Profile.bin (about 4 MB, no game data in it) when you
                 quit. A virus checker may then report "Level_3
                 Autovector" as changed: that is the measurement.

Sound
  IMPORTANT: set AHI to 14 bits, or you will hear a constant hiss.
  The game plays through unit 0 of AHI. In a mode with 8 bits Paula turns
  everything quiet into hiss and crackle, from the title menu on. Open
  AHI's preferences, select unit 0 and choose
    Paula: Fast 14 bit stereo++ calibrated
  The hiss is almost gone then. With a sound card, choose one of its modes
  with 16 bits. Saves/log.txt names the mode in use in a line that starts
  with "audio: mode".
  If left and right are the wrong way round with your sound card: Esc,
  System > Settings > Amiga > Swap Audio L/R.

More frame rate
  Esc, System > Settings > Amiga: Clouds and Fog, Character Shadows and
  Object Shadows are off at first, because they cost frame rate. With Far
  View off, small things and people in the distance vanish sooner. With
  Particles off, sparks, smoke, spray and blown snow are left out; that
  helps most in the snowy mountains.

FPS counter
  It shows the pictures per second in the top right corner: green, or red
  below 10. In the game: Esc, System > Settings > Amiga > FPS Counter.
  Or with a tooltype in the icon AmiTESV:
  FPS            is on from the start
  (FPS)          leaves it to the switch in the game. The icon comes like
                 this: select it, choose Icons > Information and remove
                 the brackets.

If something goes wrong, please keep these files:
  Start.txt, Trace.txt, Crash.txt, Hang.txt (not always there),
  Saves/log.txt and T:ogles3.log
If the picture freezes, please wait half a minute (two minutes if it stays
black at the start): the program then writes Hang.txt. After that, restart
the Amiga.

Saves/log.txt helps even if all goes well: every five seconds it notes how
many pictures per second your Amiga managed.
During the game it waits in memory. Open a menu before you switch the Amiga
off, or the last minutes are missing. If the Amiga stops dead again and
again, set log = 1 in Settings.txt.

If the picture stops for a moment now and then: copy Saves/log.txt before
you start the game again, because each start begins a new one.
With Emu68 26.0 on a CM4 or Pi 4 you can also let the card work in the
background: dtoverlay=emmc,dma in config.txt. We have not tested that, so
make a copy of the card first.

To save space: the game also runs without Data/voices_generic.osk,
Data/voices_quests.osk and Data/voices_dlc.osk (3.4 GB together). Many
voices are missing then, the text stays.

The folder Data contains parts of your Skyrim: please don't share it. The
program is based on OpenSK-Vita (MIT licence) and uses ogles3.library from
https://github.com/ladislawv/ogles3 (licences in the folder licences).
