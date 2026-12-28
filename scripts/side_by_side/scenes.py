"""The scenes both games play. A run of the table is one start of each game and should stay under about 90 seconds of play.

What a scene is built with: probe.py, class Scene. Prefer a row in a table here to a new scene."""
# flat grass, nobody near: cell to start in (None: Tamriel), position, heading
PLAIN = (None, -8000, -14000, -3500, 0)
TOWN = ("whiterunorigin", None, None, None, 0)

MELEE = [
    [("wolf", "EncWolf"), ("bear", "EncBear"), ("sabrecat", "EncSabreCat"), ("skeever", "EncSkeever"), ("spider", "EncFrostbiteSpider"),
     ("troll", "EncTroll"), ("mudcrab", "EncMudcrabMedium"), ("giant", "EncGiant01")],
    [("draugr", "EncDraugr01Melee1HHeadM00"), ("skeleton", "EncSkeleton01Melee1H"), ("falmer", "EncFalmer01MeleeA"), ("chaurus", "EncChaurus"),
     ("horker", "EncHorker"), ("mammoth", "EncMammothWild"), ("dog", "EncDog"), ("icewraith", "EncIceWraith")],
    [("bandit", "EncBandit01Melee1HTankNordM"), ("bandit2h", "EncBandit01Melee2HBerserkNordM"), ("dremora", "EncDremoraMelee01"), ("werewolf", "EncWerewolf06"),
     ("spider02", "EncDwarvenSpider02"), ("sphere", "EncDwarvenSphere02"), ("centurion", "EncDwarvenCenturion01"), ("frost", "EncAtronachFrost")]]
CASTERS = [("flame", "EncAtronachFlame"), ("storm", "EncAtronachStorm"), ("spriggan", "EncSpriggan"), ("hagraven", "EncHagraven"), ("wispmother", "EncWispMother"),
           ("priest", "EncDragonPriest"), ("vampire", "EncVampire00NordF"), ("warlock", "EncWarlock01TemplateFire"), ("shaman", "EncFalmer01Shaman"),
           ("dremoramage", "EncDremoraWarlock01"), ("archer", "EncDremoraMissile01")]
TIMID = [("chicken", "EncChicken"), ("cow", "EncCow"), ("deer", "EncDeer"), ("elk", "EncElk"), ("fox", "EncFox"), ("goat", "EncGoatWild"), ("hare", "EncHare"),
         ("horse", "EncHorseBrown"), ("nazeem", "Nazeem"), ("ysolda", "Ysolda")]


def fight(who, radius, name):
    def f(s):
        n = [w[0] for w in who]
        s.step("calm")
        s.ring(who, radius, tame=True), s.wait(3)
        s.step("fight")
        for x in n:
            s.do(x, "StartCombat", "@player")
        s.wait(12)
        s.step("staggered")
        for x in n:
            s.cast("VoiceUnrelentingForce1", "player", x)
        s.wait(3)
        s.step("killed")
        for x in n:
            s.do(x, "Kill", "@player")
        s.wait(4)
    f.__name__ = name
    return f


def timid(s):
    n = [w[0] for w in TIMID]
    s.step("calm"), s.ring(TIMID, 500), s.wait(3)
    s.step("hurt")
    for x in n:
        s.cast("Firebolt", "player", x)
    s.wait(8), s.step("after", 4)


def follower(s):
    s.step("comes")
    s.watch("player"), s.ref("lydia", "HousecarlWhiterunRef")
    s.do("lydia", "Enable", False), s.do("lydia", "MoveTo", "@player", 0.0, 200.0, 0.0, False)
    s.who["quest"] = s.f.cast(s.form("DialogueFollower"), "DialogueFollowerScript")
    s.do("quest", "SetFollower", "@lydia"), s.wait(3)
    s.step("sneaks"), s.do("player", "StartSneaking"), s.wait(4)
    s.step("stands")
    s.f.stat("Game", "DisablePlayerControls", False, False, False, False, True, False, False, False, 0), s.wait(1)
    s.f.stat("Game", "EnablePlayerControls", True, True, True, True, True, True, True, True, 0), s.wait(3)
    s.step("draws"), s.do("player", "DrawWeapon"), s.wait(4)
    s.step("sheathes")
    s.f.stat("Game", "DisablePlayerControls", False, True, False, False, False, False, False, False, 0), s.wait(4)
    s.f.stat("Game", "EnablePlayerControls", True, True, True, True, True, True, True, True, 0)
    s.step("waits"), s.do("quest", "FollowerWait"), s.do("player", "MoveTo", "@player", 0.0, -900.0, 60.0, False), s.wait(5)
    s.step("follows"), s.do("quest", "FollowerFollow"), s.wait(6)
    s.step("trade")
    things = ("DaedricGreatsword", "ArmorDaedricCuirass", "ArmorDaedricHelmet", "ArmorDaedricShield", "IronDagger", "ClothesFarmClothes01")
    for x in things:
        s.do("lydia", "AddItem", "form:" + x, 1, True)
    s.wait(3)
    for x in things:
        s.ask("lydia", "IsEquipped", "form:" + x)
    s.step("trade back")
    for x in things[:4]:
        s.do("lydia", "RemoveItem", "form:" + x, 1, True, "@player")
    s.wait(3)
    for x in things:
        s.ask("lydia", "IsEquipped", "form:" + x)
    s.ask("lydia", "WornHasKeyword", "form:ArmorCuirass"), s.ask("lydia", "GetItemCount", "form:ArmorDaedricCuirass"), s.ask("player", "GetItemCount", "form:ArmorDaedricCuirass")
    s.step("left alone"), s.do("quest", "DismissFollower", 0, 0), s.wait(4)
    s.do("lydia", "Disable", False)


TARGETS = ("Calm Fear Fury Paralyze SoulTrap Firebolt IceSpike LightningBolt Frostbite Sparks Flames Fireball IceStorm ChainLightning HealOther Courage "
           "VoiceUnrelentingForce3 VoiceIceForm3 VoiceDisarm3 VoiceMarkedforDeath3 VoiceKynesPeace3 VoiceDismayingShout3 VampireDrain01").split()


def spells(names, name):
    """each spell on a bandit of its own"""
    def f(s):
        s.step("calm")
        s.ring([(x, "EncBandit01Melee1HTankNordM") for x in names], 900, tame=True), s.wait(2)
        s.step("cast")
        for x in names:
            s.cast(x, "player", x)
        s.wait(6), s.step("later")
        for x in names:
            s.ask(x, "GetActorValue", "Confidence"), s.ask(x, "GetActorValue", "Aggression"), s.ask(x, "IsHostileToActor", "@player")
        s.wait(8), s.step("much later", 6)
    f.__name__ = name
    return f


# the spell, and who comes
SUMMONS = [("ConjureFamiliar", "EncSummonFamiliar"), ("ConjureFlameAtronach", "SummonAtronachFlame"), ("ConjureFrostAtronach", "SummonAtronachFrost"),
           ("ConjureStormAtronach", "SummonAtronachStorm"), ("ConjureDremoraLord", "SummonEncDremoraLord"), ("ConjureDragonPriest", "SummonEncDragonPriest")]


def conjure(s, spell, who, label):
    f = s.f
    s.cast(spell, "player", "player"), s.wait(2.5)
    at = [f.call(s.player, "GetPosition" + a) for a in "XYZ"]
    s.who[label] = f.cast(f.stat("Game", "FindClosestReferenceOfType", s.form(who), *at, 3000.0), "Actor")
    s.watch(label)


def summons(s):
    """one after another: the one before goes; then what they do in a fight"""
    s.spawn("target", "EncBandit01Melee1HTankNordM", 0, 900, tame=True), s.do("target", "SetActorValue", "Health", 3000.0)
    for spell, who in SUMMONS:
        label = spell[7:].lower()
        s.step(label), conjure(s, spell, who, label)
        s.ask(label, "IsPlayerTeammate"), s.do(label, "StartCombat", "@target"), s.wait(6)
    s.step("sent away"), s.do("player", "DispelAllSpells"), s.wait(3)


def expiry(s):
    """a minute later the familiar is gone and the one raised is ashes"""
    s.step("made")
    s.spawn("zombie", "EncBandit01Melee1HTankNordM", 200, 300, tame=True), s.wait(1), s.do("zombie", "Kill", None), s.wait(3)
    s.cast("RaiseZombie", "player", "zombie"), s.wait(1)
    conjure(s, "ConjureFamiliar", "EncSummonFamiliar", "familiar")
    s.wait(46), s.step("nearly over", 5), s.step("over", 14)


def raised(s):
    """the dead that get up, and what is left of them"""
    n = ["zombie", "bandit", "ash"]
    s.step("killed"), s.ring([(x, "EncBandit01Melee1HTankNordM") for x in n], 400, tame=True), s.wait(2)
    for x in n:
        s.do(x, "Kill", "@player")
    s.wait(4), s.step("raised")
    s.cast("RaiseZombie", "player", "zombie")
    s.wait(8), s.step("dies again"), s.do("zombie", "Kill", None), s.wait(5)
    s.ask("zombie", "IsCommandedActor")


def looted(s):
    s.step("alive")
    who = [("nazeem", "Nazeem"), ("bandit", "EncBandit01Melee1HTankNordM"), ("guard", "EncBandit01Melee2HBerserkNordM")]
    s.ring(who, 300), s.tame("bandit", "guard"), s.wait(2)
    worn = ("ArmorCuirass", "ArmorBoots", "ArmorShield", "ClothingBody", "ClothingFeet")
    for n, _ in who:
        for k in worn:
            s.ask(n, "WornHasKeyword", "form:" + k)
    s.step("dead")
    for n, _ in who:
        s.do(n, "Kill", None)
    s.wait(3)
    for n, _ in who:
        for k in worn:
            s.ask(n, "WornHasKeyword", "form:" + k)
    s.step("robbed")
    for n, _ in who:
        s.do(n, "RemoveAllItems", None, False, False)
    s.wait(2)
    for n, _ in who:
        for k in worn:
            s.ask(n, "WornHasKeyword", "form:" + k)
        s.ask(n, "GetEquippedItemType", 1)
    s.step("dressed")
    s.do("bandit", "AddItem", "form:ArmorIronCuirass", 1, True), s.wait(1), s.ask("bandit", "WornHasKeyword", "form:ArmorCuirass")
    s.ask("bandit", "GetItemCount", "form:ArmorIronCuirass")


SEATS = [("chair", "CommonChair01F"), ("bench", "CommonBench01"), ("bed", "CommonBed01"), ("bedroll", "Bedroll01"), ("throne", "WRThrone01"), ("stool", "WoodenBarStool"),
         ("anvil", "CraftingBlacksmithAnvil"), ("grindstone", "CraftingBlacksmithSharpeningWheel"), ("workbench", "CraftingBlacksmithArmorWorkbench"),
         ("alchemy", "CraftingAlchemyWorkbench"), ("enchanting", "CraftingEnchantingWorkbench"), ("cooking", "CraftingCookingPotSm")]


def seats(s):
    s.step("comes")
    n = [x[0] for x in SEATS]
    for i, (label, base) in enumerate(SEATS):
        x, y = (i % 4 - 1.5) * 350, 300 + i // 4 * 350
        s.spawn("furn_" + label, base, x, y, 5.0, False, "ObjectReference"), s.spawn(label, "Ysolda" if i % 2 else "Nazeem", x, y - 130, 5.0)
    s.wait(3), s.step("uses")
    for x in n:
        s.do("furn_" + x, "Activate", "@" + x, False)
    s.wait(14), s.step("gets up")
    for x in n:
        s.do("furn_" + x, "Activate", "@" + x, False)
    s.wait(8)


# what he takes, and the values it changes
DOSES = [("FortifyHealth01", "Health"), ("FortifyMagicka01", "Magicka"), ("FortifyStamina01", "Stamina"), ("FortifyCarry01", "CarryWeight"), ("ResistFire25", "FireResist"),
         ("ResistFrost25", "FrostResist"), ("ResistShock25", "ElectricResist"), ("ResistMagic25", "MagicResist"), ("FortifyHealRate01", "HealRateMult"),
         ("FortifyMagickaRate01", "MagickaRateMult"), ("FortifyStaminaRate01", "StaminaRateMult"), ("FortifySkillOneHanded01", "OneHandedMod"),
         ("FortifySkillSneak01", "SneakingMod"), ("FortifySkillLockpicking01", "LockpickingMod"), ("FortifySkillDestruction01", "DestructionMod"),
         ("WeaknessFire01", "FireResist"), ("WeaknessMagic01", "MagicResist"), ("DamageHealth01", "Health"), ("DamageMagicka01", "Magicka"), ("Skooma", "Stamina"),
         ("Ale", "StaminaRate"), ("FoodVenisonStew", "HealRate"), ("Waterbreathing01", "WaterBreathing"), ("Invisibility01", "Invisibility"), ("FrostbiteVenom", "Health")]
WORN = [("ArmorIronCuirass", "DamageResist"), ("ArmorIronShield", "DamageResist"), ("EnchArmorIronCuirassAlteration03", "AlterationMod"),
        ("EnchRingResistMagic01", "MagicResist"), ("ArmorDaedricCuirass", "SpeedMult")]
SELF = [("Oakflesh", "DamageResist"), ("Ebonyflesh", "DamageResist"), ("PowerHighElfMagickaRegen", "MagickaRateMult"), ("PowerRedguardStaminaRegen", "StaminaRateMult"),
        ("PowerNordBattleCry", "Health"), ("Muffle", "MovementNoiseMult"), ("AltarTalosSpell", "ShoutRecoveryMult"), ("AltarJulianosSpell", "Magicka"),
        ("AltarArkaySpell", "Health"), ("AltarMaraSpell", "RestorationMod"), ("AltarStendarrSpell", "BlockMod"), ("AltarZenitharSpell", "SpeechcraftMod"),
        ("doomWarriorAbility", "OneHanded"), ("DiseaseAtaxia", "LockpickingMod"), ("DiseaseBrainRot", "Magicka"), ("DiseaseRattles", "StaminaRate"),
        ("DiseaseWitbane", "MagickaRate"), ("VoiceBecomeEthereal3", "DamageResist"), ("AbVampire01", "FrostResist"), ("PowerArgonianHistskin", "HealRate")]


def doses(s):
    s.watch("player")
    s.step("nothing")
    for av in sorted({av for _, av in DOSES + WORN + SELF}):
        s.ask("player", "GetActorValue", av)
    for x, av in DOSES:
        s.step(x)
        s.do("player", "AddItem", "form:" + x, 1, True), s.do("player", "EquipItem", "form:" + x, False, True), s.wait(0.6)
        s.ask("player", "GetActorValue", av), s.do("player", "DispelAllSpells"), s.do("player", "RestoreActorValue", "Health", 500.0)


def worn(s):
    s.watch("player")
    for x, av in WORN:
        s.step(x)
        s.do("player", "AddItem", "form:" + x, 1, True), s.do("player", "EquipItem", "form:" + x, False, True), s.wait(0.6)
        s.ask("player", "GetActorValue", av)
        s.do("player", "UnequipItem", "form:" + x, False, True), s.wait(0.4), s.ask("player", "GetActorValue", av, name="off_" + av)


def powers(s):
    s.watch("player")
    for x, av in SELF:
        s.step(x)
        if x.lower().startswith(("doom", "disease", "ab")):
            sp = s.form(x, "Spell")
            s.do("player", "AddSpell", sp, False), s.wait(0.6), s.ask("player", "GetActorValue", av), s.do("player", "RemoveSpell", sp)
        else:
            s.cast(x, "player", "player")
            s.wait(0.8), s.ask("player", "GetActorValue", av), s.do("player", "DispelAllSpells")
        s.wait(0.3)


def regen(s):
    """how fast health, magicka and stamina come back"""
    s.watch("player")
    three = ("Health", "Magicka", "Stamina")
    s.step("hurt")
    for a in three:
        s.do("player", "DamageActorValue", a, 60.0)
        s.ask("player", "GetActorValue", a)
    for i in range(3):
        s.step(f"after{i}", 4)
        for a in three:
            s.ask("player", "GetActorValue", a)


def crime(s):
    s.step("before")
    s.watch("player")
    s.ref("ysolda", "YsoldaREF"), s.ref("nazeem", "NazeemREF"), s.ref("hulda", "HuldaREF")
    s.who["hold"] = s.form("CrimeFactionWhiterun", "Faction")
    s.do("player", "SetActorValue", "Invisibility", 0.0)
    for i, x in enumerate(("ysolda", "nazeem", "hulda")):
        s.do(x, "MoveTo", "@player", (i - 1) * 200.0, 300.0, 0.0, False)
    s.wait(4), s.ask("hold", "GetCrimeGold")
    s.step("theft"), s.do("ysolda", "SendStealAlarm", "@player"), s.wait(2), s.ask("hold", "GetCrimeGold")
    s.step("assault"), s.do("nazeem", "SendAssaultAlarm"), s.wait(3), s.ask("hold", "GetCrimeGold")
    s.step("trespass"), s.do("hulda", "SendTrespassAlarm", "@player"), s.wait(3), s.ask("hold", "GetCrimeGold")
    s.step("hit"), s.cast("Firebolt", "player", "ysolda"), s.wait(6), s.ask("hold", "GetCrimeGold")
    s.step("paid"), s.do("hold", "PlayerPayCrimeGold", False, False), s.wait(3), s.ask("hold", "GetCrimeGold")
    s.ask("ysolda", "GetRelationshipRank", "@player")


def things(s):
    """doors, chests, traps"""
    s.step("placed")
    s.spawn("door", "WRDoor02", 0, 500, 0, t="ObjectReference"), s.spawn("chest", "TreasBanditChestEmpty", 200, 300, 0, t="ObjectReference")
    s.spawn("trap", "BearTrap01", -300, 300, 5, t="ObjectReference")
    s.wait(2)
    s.step("used")
    for x in ("door", "trap"):
        s.do(x, "Activate", "@player", False)
    s.wait(3)
    s.step("used again"), s.do("door", "Activate", "@player", False), s.wait(3)
    s.step("locked"), s.do("door", "SetLockLevel", 50), s.do("door", "Lock", True, False), s.wait(1), s.ask("door", "GetLockLevel")
    s.do("door", "Activate", "@player", False), s.wait(2)
    s.step("chest"), s.do("chest", "AddItem", "form:GemRuby", 5, True), s.do("chest", "RemoveItem", "form:GemRuby", 2, True, "@player"), s.wait(1)
    s.ask("chest", "GetItemCount", "form:GemRuby"), s.ask("player", "GetItemCount", "form:GemRuby")
    s.do("chest", "RemoveAllItems", "@player", False, False), s.wait(1), s.ask("chest", "GetItemCount", "form:GemRuby"), s.ask("player", "GetItemCount", "form:GemRuby")


SCENES = {
    "races1": (PLAIN, fight(MELEE[0], 600, "beasts"), fight(MELEE[1], 600, "monsters")),
    "races2": (PLAIN, fight(MELEE[2], 600, "fighters"), fight(CASTERS, 900, "casters")),
    "people": (PLAIN, follower, timid),
    "spells": (PLAIN, spells(TARGETS[:12], "spells1"), spells(TARGETS[12:], "spells2")),
    "things": (PLAIN, things, looted, raised, seats),
    "values": (PLAIN, doses, worn, powers, regen),
    "crime": (TOWN, crime),
    "summons": (PLAIN, summons),
    "expiry": (PLAIN, expiry),
}
