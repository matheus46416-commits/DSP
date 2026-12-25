Shin Megami Tensei III - Lucifer's Call (aka Nocturne)
Demon / Encounter List (version 1.0)


             Contents

     Game Basics
     Party Optimization   A01
     Fusion List          A02
     Skill List           A03
     Enemy List           A04
     Encounter List       A05
      Shinjuku Medical Center
      Shibuya
      Amala Network (temp)
      Ginza
      Great Underpass of Ginza
      Ikebukuro / Mantra HQ
      Assembly of Nihilo (temp)
      Kabukichou Prison
      Ikebukuro Tunnel
      Asakusa
      Obelisk
      Amala Network 2 (temp)
      Yoyogi Park
      Amala Temple
      Mifunashiro
      Yuurakuchou Tunnel
      Diet Building
      Tower of Kagutsuchi
      Labyrinth of Amala - First Kalpa
      Labyrinth of Amala - Second Kalpa
      Labyrinth of Amala - Third Kalpa
      Labyrinth of Amala - Fourth Kalpa
      Labyrinth of Amala - Fifth Kalpa
      Bandou Shrine


  --------------------------------------------------------------------------

                                Game Basics


- Like the previous MegaTen games, SMT3 is an RPG where you recruit demons
to fight by your side. The main character, the Demi-Fiend or MC, does also
participate in battle, and if he falls, it's game over.
- You can get demons to join your party by recruiting them during battle
or by fusing or summoning them in the Cathedral of Shadows. A small number
of demons can also be obtained through other means.
- The total number of demons you can have in your party starts off at
8, but the limit increases as you progress through the game (+2 at Mantra
HQ, another +2 upon completing the Obelisk).
- The Demi-Fiend can switch demons mid-battle at the cost of a single
turn, but only demons part of the active party at the end of battle will
receive Exp.

- Base stats:
   Level      | Power, accuracy, HP, MP
   Strength   | Physical attack power
   Magic      | Magical attack power, magic accuracy, max MP
   Vitality   | Max HP
   Agility    | Turn order
   Luck       | ??

- Max HP = 6(Lv+Vit). Max MP = 3(Lv+Mag).
- Base physical damage is 2,2*Lv+2*Str.
- Potency of magic is determined by the Magic stat, the caster's Level and
likely some kind of base power value.
- Random variation in damage is about +/-10%.
- Physical attacks always have limited accuracy (without support magic),
whereas offensive magic generally has 100% accuracy (except when used by
the enemy). Enemies' physical evade rate varies. The more evasive ones
(eg. Preta, Koppa, Baphomet, etc.) can be rather annoying, but you can
always hit them with magic.
- A subject's chance to hit will be lower if the target is at a higher
level.
- If multiple characters have the same Agility value, their turn order is
defined by their party slot numbers. The Demi-Fiend is always in slot 1.
- Enemies deal less damage than they would if they were a recruited demon.

- When the Demi-Fiend levels up, he gains one Stat Point that you have to
spend on one of the five base stats. There's no way to reset the allocation,
so choose wisely.
- When a demon levels up, one Stat Point is spent randomly, although one
stat is more likely to receive the point than others. Manipulating a
demon's stat gains is certainly worth considering, at least for demons
you intend to use for the rest of the game.
- Base stats can also be increased with the Incense items, which can be
farmed quite easily through the lottery (if you have the money).
- Base stats max out at 40.
- A character's total Exp is not visible. You can find an Exp chart for
the Demi-Fiend here (not complete, but it should be plenty):
https://pastebin.com/u/3vrB257ncl4qg9s?sort=name
- Max level is 255, although the highest level number the game can display
is 99. You're really not intended to reach anywhere close to max level.
Once above 99, you can easily calculate the character's level with
(MP - 3*Mag)/3.
- Demons level up slower than the Demi-Fiend. Eg. Pixie needs 2,666 times
the amount of xp to reach the same level as the Demi-Fiend, whereas Lakshmi
needs 1,78 times the amount. You can roughly calculate the multiplier
using the demon's default level, like so: (160-Lv)/60.
- The game employs Exp scaling, for your grinding pleasure. A multiplier
will be applied to the demon's xp value if the Demi-Fiend has reached
a certain level.
 eLv+ 5<DF | 0,7692
 eLv+11<DF | 5/9
- Furthermore, if the Demi-Fiend is more than 14 levels higher than the
enemy, the enemy may flee when below 61% HP. In practice, this often
means you have to try and take out all the enemy's HP in a single round
lest you lose all their xp (which probably isn't that much, but it all
adds up).

- The game does not feature any equipment in the traditional sense, but
the Magatamas serve a similar purpose, as they provide you with varying
stat bonuses and resistances. Even then, it's only for the MC.
- When you level up, a Magatama may begin to "act violently." Depending
on the Magatama, various effects can occur if you let continue, the most
common of which is the Demi-Fiend getting fully healed.

- Your success in battle against tougher enemies relies heavily on your
skills. There are eight slots for skills, and there's no way to recover
a skill that has been discarded.
- The Demi-Fiend learns new skills by leveling up, with each Magatama
allowing him to learn a number of different skills. These skills have
level requirements, however. If a Magatama is completely motionless or
only moving slightly in the Magatama menu, it means you haven't reached
the required level yet.
- Demons start with a few default skills and can learn a small number
of skills by leveling up, with simple level requirements immediately
following their default level. Through Fusion, however, it's possible
for a demon to learn almost any skill in the game.
 × When a demon levels up, one of their skills may try to mutate. You
 have the option of stopping it when it happens. Unless you know exactly
 what you're doing, you should always stop it.
 × Only certain skills can mutate. You can find a full list at the end
 of the section.

- Magical skills consume a fixed amount of MP, whereas physical skills
consume a proportional amount of HP (between 6%-45%).
 × Physical skills used by the enemy don't consume any HP, but they can
 still run out of MP (even bosses).
- The most common offensive magic are the four, basic, elemental spells
and their variations. When a demon is weak or resistant to all four of
these elements, the game collectively refers to them as 'magic.'
 × A single target spell is more powerful than the multi-target version.
 Fire and Force spells are more powerful than their Ice and Elec equivalents.
 This is to compensate for the fact that Ice and Elec spells also have
 10-30% chance to cause either Freeze or Shock.

          Fire         Ice          Elec         Force     MPs  MPa  MPr
 Lv1 | Agi        | Bufu       | Zio        | Zan        |  3 |  8 |  9 |
 Lv2 | Agilao     | Bufula     | Zionga     | Zanma      |  6 | 15 |  - |
 Lv3 | Agidyne    | Bufudyne   | Ziodyne    | Zandyne    | 10 | 25 | 25 |

- Healing spells:
                    MPs  MPa        Power
 Lv1 | Dia        |  3 | 12 | Lv + 4*Mag       |
 Lv2 | Diarama    |  7 | 20 | 1,8*Lv + 6,5*Mag |
 LvX | Diarahan   | 15 | 35 | 100%             |
 LvX+| Prayer     |  - | 50 | !00% + status    |

- Some skills target enemies in random. More specifically, they'll hit
2-4 targets (usually just two), and a single target can be hit at most
three times (although usually just once). Having a single target won't
increase the odds of getting multiple hits.

- Some of the most potent skills are the buff (-kaja) and debuff (-unda)
spells, which can drastically alter the performance of a party. Buffs and
debuffs stack up to 4 levels, with most spells providing +/-1 level.
- Unlike proper attacks, buffs and debuffs can't be resisted or avoided.
There are, however, skills that can cancel their effects, those being
Dekaja (for canceling buffs) and Dekunda (for canceling debuffs). Using
a buff/debuff with the opposing effect is also an option.
- Taking full advantage of (de-)buffs can trivialize bosses, whereas not
using them at all may leave you at a severe disadvantage. That's just
MegaTen for ya.
- A single War Cry will drop your damage to 75%. Two will drop it to 50%.
- Until you get Dekunda (which is not until Lv30 at earliest), you should
just run away from a normal battle if the enemy debuffs your accuracy or
attack power too much.

- Spells like Riberama and Lightoma have effects that are active on the
field (Riberama increases encounter rate, and Lightoma illuminates dark
places). These effects last until the next new Kagutsuchi.

- SMT3 is the first game in the franchise to employ the 'Press Turn'
combat system, where an attack will grant an additional "half" turn if
it hits a target's weakness (with a magical attack) or rolls a critical
hit (with a physical attack). Conversely, an additional turn will be lost
if the attack is fully resisted or if it misses.
 × When a party has a stock of both full turns and half turns, an action
 will consume a half turn if it does not trigger half turn gain. If it
 does trigger half turn gain, it will consume a full turn. Consequently,
 half turn gain will no longer trigger when no full turns are left.
 × Passing will also give you a half turn when done with a stock of 0
 half turns. Square is set as a hotkey for Pass.
 × All remaining turns will be lost if an attack is absorbed or repelled.
 × Multiple weakness/critical hits in a single turn will only produce
 the gain of one half turn. Likewise, multiple misses or nullifications
 will only result in two turns being lost. If an attack triggers both
 turn gain and turn loss, turn loss will take priority. 
 × Turn loss will not occur if a status ailment inducing skill (like
 Dormina) fails to inflict a status ailment. Turn loss *will* occur if
 Eternal Rest fails to cause instant death. 

- The amount of time it takes to trigger an encounter varies significantly.
- The compass in the lower right corner of the screen doubles as an
encounter countdown indicator, visualized as a pulsing light. As you
move in an area with encounters, it changes color from yellow to orange
to red, with red indicating that an encounter is imminent. Note, however,
that the color is only updated when the pulse is at its peak (in the
2021 version).
- Enemies can ambush you, but you can't ambush the enemy. There are two
types of ambushes: frontal ambushes and back attacks. Frontal ambushes
are pretty common, whereas back attacks are not (thus rendering the Mind's
Eye skill largely insignificant). You don't take increased damage when
attacked from behind, so there's really no difference between the two
types in practice.
- Your chance to run away is affected by level and Agility. No matter how
high your level or Agility, you always have a solid chance of failing
during full Kagutsuchi. Running away will forfeit any spoils you might
have earned in a given battle.

- Enemies don't really have anything particularly interesting to drop.
The single most common item drop by far is the Life Stone, which is a
moderately useful healing item throughout the whole game.
- Many enemies drop gems that can only be used to trade for items at Rag's
Jewelry in Ginza. Rag also has Elementals and Mitamas, but it's best to
create those yourself.
- The post-battle spoils screen only has three slots for dropped items.
I *hope* this doesn't mean you're actually limited to a maximum of three
different item drops, but I really can't say. Then again, unless you had
a long chain, you're not likely to get that many drops anyway.

- The Lunar cycle system from previous games returns, although this time
it's known as the Kagutsuchi cycle. The cycle goes from 0 (New) to 8 (Full)
and then back to 0. The cycle advances as you move. A single phase lasts
5,2 seconds when moving at full speed. In practice, it's a bit longer,
since you slow down a little when you turn or stop. On the overworld, it
advances twice as fast.
 × If the word kagutsuchi doesn't exactly roll off your tongue, you can
 just call it the moon.

- The most common item container is the cache cube. Occasionally, the
cube will be trapped and will damage you or inflict an ailment. It may
also trigger a fixed encounter, in which case the contents will appear
as a dropped item.
- Mystical Chests are less common treasure containers that can give you
one of two items: a Life Stone or something much, *much* more valuable.
In order to get the good stuff, you have to open the chest during full
Kagutsuchi. You have a chance of getting the better item even on lower
phases, but you really shouldn't risk it.

- Press Cancel on the field to bring the camera behind the Demi-Fiend.
If you press and hold Cancel, you can strafe, although you can't move
as fast as when moving forward.

- If a demon dies during battle, they'll be placed in the reserve. You
can revive them while they're in the reserve, but you can't heal them
beyond that without bringing them out. This can make it difficult to
successfully revive demons mid-battle, at least earlier in the game
when you don't have Balms of Rising, since a Revival Bead only brings
them back with single digit HP.

- Healing items
 Medicine       |   50 HP            Chakra Drop   |  25% + 10 MP
 Life Stone     |  25% + 10 HP       Chakra Pot    | 100% MP
 Bead           | 100% HP            Great Chakra  | 100% MP \all
 Bead Chain     | 100% HP \all       Soma Droplet  |  50% HP & MP
 Revival Bead   | Revive w/1%+1 HP   Soma          | 100% HP & MP
 Balm of Rising | Revive w/100% HP   Bead of Life  | 100% HP & MP \all

 Dis-Poison
 Dis-Stun
 Dis-Charm
 Dis-Mute
 Dis-Stone
 Sacred Water   | Bind/Sleep/Panic \all

- Status ailments
 Poison     | Deal ~55% phys. dmg, -1/8 mHP during battle, -1/40 cHP on field
 Sleep      | Unable to act, recover 1/8 HP & MP
 Panic      | May drop money, dismiss itself, or do nothing
 Stun       | Accuracy penalty
 Bind       | Unable to act
 Charm      | Attack own party or do nothing
 Mute       | Unable to use magical skills
 Petrified  | Unable to act. Getting attacked may cause Instant Death.
 Shocked    | Incoming attacks will always crit
 Frozen     | Incoming attacks will always crit
 Cursed     | Likely unable to act + 15% mHP dmg, can't switch Magatama
 Instant Death | Instant Death

- Most ailments fall under one of three types: Curse (Poison, Mute),
Nerve (Stun, Bind), or Mind (Sleep, Panic, Charm). When a demon is weak
or resistant to all three of these types, the game collectively refers
to the three as 'ailments.'
- Petrification is considered a Death-type ailment.
- Most Instant Death attacks are either Expel- (Hama) or Death-type (Mudo,
Hell Gaze). The Tetraja spell can be used to block Expel- and Death-type
skills, and the effect remains until it blocks something.
- Poison, Stun, and Mute will last until healed. Petrification is
removed at the end of battle, but otherwise lasts until healed (or
until the demon is shattered). Panic, Charm, and Bind typically last for
a few rounds (at least one). Sleep lasts until the end of the round or
until the demon is attacked. Shock and Freeze last until the end of the
current phase.
- Characters with the Might skill will always do a critical on enemies
under Sleep or Bind.
- Cursed may be caused by a Magatama when you level up. You can only
remove it at a Fountain of Healing.
- Only the Demi-Fiend can use items during battle.
- Some dungeons have floor tiles that damage you if you walk on them
without levitation. The damage is 3% cHP (current HP).

- When saving the game, the game automatically highlights the most
recent save file. Careful if you ever load a file that isn't the most
recent one.

- You'll get a Lottery Ticket if you spend at least 1000 Macca when
shopping (after reaching the Manikin settlement in the Great Underpass).
If you get 10 tickets, you'll get to play the lottery, where you simply
choose one of three boxes (black, white, or pink) for a random prize.

        Black           White               Pink
  Pearl           Balm of Rising      Life Stone
  Sapphire        Strength Incense    Bead Chain
  Emerald         Magic Incense       Soma Droplet
  Bead            Vitality Incense    Soma
  Diamond         Agility Incense     Chakra Pot
                  Luck Incense        Great Chakra

- The game features multiple endings. The ending you get depends on the
dialog choices you've made at certain points in the game. If you're
skipping dialog quickly and don't want to accidentally choose the wrong
dialog option, use Cancel instead of Confirm.


        Regarding the 2021 version

- The crashing that was particularly prevalent in the PAL-version is no
longer present.
 × The PAL-version had an optimized aspect ratio, but did run slower.
 There was also an NTSC option, which apparently featured less crashing,
 but I never used it, since my TV at the time didn't support NTSC, and
 I didn't feel like playing the game in black and white.
- The game now features a new, casual-friendly difficulty level called
Merciful, without which this guide would never have materialized. This
is how the game is modified when playing on Merciful:
 × Your party's performance is greatly increased: you deal a lot more
 damage, you take a lot less damage, your hits connect much more easily,
 and you evade attacks much more easily.
 × You gain 3x Exp and 5x Macca.
 × Encounter rate is drastically reduced. This largely negates the
 benefits of the increased Exp.
 × Ambushes are uncommon, and follow up encounters don't occur.
 × Running away always succeeds (outside of event battles).
- When fusing demons, you can manually choose which skills carry over.
- Refers to the Expel element as Light and the Death element as Dark.
- Some demon names are longer (eg. Uzume -> Ame-no-Uzume) or (slightly)
  altered (eg. Cai-Zhi -> Xiezhai, Kusi Mitama -> Kushi, Feng Huang ->
  Zhuque, Onkot -> Ongkhot, Pyro Jack -> Jack-o'-Lantern, Beiji-Weng ->
  Beidou Xingjun, Purski -> Pulukishi, Wu Kong -> Qitian Dasheng, Gui
  Xian -> Xuanwu, Rakshasa -> Vetala, Girimehkala -> Girimekhala,
  Gurr -> Gurulu).
 × The one name that *isn't* corrected is Jirae, which is a bastardization
 of Chirei.
- Some skill names have also been changed or altered (eg. Samrecarm ->
Samarecarm, Gonnection [sic] -> Kinspeak).
- Instead of Dante, the game features Raidou Kuzunoha as a guest character.
You can still swap him for Dante by getting the Dante DLC.
- There's some other DLC as well, but I haven't bothered buying any of it.
- The right analog stick is used to control the camera (L1 and R1 can
still be used as well). In the original, the right analog stick was used
to look around, but you couldn't move while doing so.
- Voice acting has been added. (I don't use it, though)
- You get 20 save slots.
 × On the PS2, a single save file takes 171kb of space, and the game
 only supports memory card slot 1.
- The Suspend Save feature allows you to save and quit anywhere.
- The Config menu in the original only featured three items: Vibration,
Menu Memory, and Auto Memory. The 2021 version has:
 - Volume settings for sound effects, music, voice acting, and cutscenes
 - Voice language (Japanese or Japanese)
 - Invert Y-axis
 - Invert X-axis (I have both of these on)
 - Screen brightness
 - Difficulty (Merciful / Normal / Hard)
 - Menu memory
 - Auto memory

- While this guide was written while playing the 2021 version, I still
chose to reference the names used in the original version to make it
more consistent with all the material produced before the 2021 release.


        Magatama List

- Only the most notable skills are listed.
- Don't forget to switch Magatamas before leveling up.
- Iyomante is the Magatama I use the most, to avoid getting Charmed.
- *: A Magatama that may curse you on leveling up.

              PFITOEDCNM      Location            Skills
 Marogare    |          | Default          | Berserk (10), Counter (20)
 Wadatsumi   |  IW      | Forneus          | Fog Breath (21)
 Iyomante    |         I| Shibuya          | Sukunda, Rakunda
 Shiranui    | I  W     | Shibuya          |
 Ankh        |     IW   | Great Underpass  | Media (19)
 Hifumi      | W  I     | Great Underpass  | Tornado (17), War Cry (24)
 Kamudo      |R      WWW| Great Underpass  | Might (29)
 Narukami    |  WI      | Mantra HQ        |
 Gaea        |R   WWW   | Mantra HQ (24 Str) Deathbound (61), Avenge (69)
 Anathema   *|     WI   | Nihilo           | Mana Drain (28), Anti-Death (32)
 Miasma     *| WI       | Kabukichou Prison| Glacial Blast (52)
 Murakumo   *|RWW       | Ikebukuro Tunnel | Void Mind (34)
 Nirvana     |     IW   | Asakusa          | Divine Shot (41), Void Expel (56)
 Gehenna     | AW       | Asakusa          |
 Djed       *|     RRI  | Obelisk          | Sukukaja (43)
 Muspell    *|       RRR| Shibuya 1F       |
 Kamurogi    |RWWWWRR   | Asakusa          | Retaliate (54)
 Vimana      |        I | Asakusa          | Endure (50), Hades Blast (73)
 Sophia      |     I    | Asakusa          | Mediarahan (63)
 Satan      *|     WI   | Kabukichou Prison| Void Death (55), Mana Aid (58)
 Adama       |   EWRR   | Amala Temple     |
 Gundari     |   WA     | North Temple     |
 Geis       *|     I    | Puzzle Boy...    | Mediarama (44), Mana Refill (51)
 Kailash    *|          | Tower of Kagutsuc| Freikugel (80)
 Masakados   |IIIIIIIIII| Bandou Shrine    | Phys Repel


        Demon List

- There are a total of 185 demons that belong in 30 different families,
as seen below.

 Lv    Deity            Megami             Fury              Lady
 38 Horus          18 Uzume          44 Dionysus       24 Kikuri-Hime
 47 Atavaka        30 Sarasvati      54 Wu Kong        41 Kushinada
 56 Amaterasu      48 Sati           61 Beiji-Weng     57 Parvati
 65 Odin           54 Laksmi         95 Shiva          67 Kali
 78 Mithra         64 Scathach                         74 Skadi
 93 Vishnu

      Kishin             Holy             Element           Mitama
 17 Minakata       13 Shiisaa         7 Erthys         25 Ara Mitama
 27 Zouchou        21 Unicorn        11 Aeros          29 Nigi Mitama
 33 Koumoku        27 Senri          15 Aquans         32 Kusi Mitama
 39 Okuninushi     36 Feng Huang     20 Flaemis        35 Saki Mitama
 45 Mikazuchi      43 Baihu
 52 Jikoku         55 Chimera
 63 Futomimi
 72 Bishamon
 76 Thor

       Youma             Fairy            Divine            Fallen
  8 Apsaras         2 Pixie          11 Angel          20 Forneus
 14 Isora           7 Jack Frost     18 Archangel      29 Eligor
 19 Koppa          10 High Pixie     28 Principality   37 Berith
 23 Dis            19 Pyro Jack      33 Power          45 Ose
 28 Karasu         26 Kelpie         41 Virtue         58 Decarabia
 37 Onkot          38 Troll          50 Dominion       68 Flauros
 44 Jinn           43 Setanta        64 Throne
 48 Purski         46 Oberon
 52 Efreet         57 Titania

       Snake             Beast        Jirae/Chirei           Brute
 14 Nozuchi        13 Inugami         3 Kodama          4 Shikigami
 28 Naga           18 Nekomata        5 Hua Po         20 Momunofu
 34 Mizuchi        23 Badb Catha     13 Sudama         25 Oni
 37 Raja Naga      34 Orthrus        35 Sarutahiko     44 Ikusa
 55 Quetzalcoatl   54 Sparna         49 Titan          54 Shiki-Ouji
 66 Yurlungur      61 Cerberus       55 Gogmagog       59 Kin-Ki
                                                       62 Sui-Ki
                                                       66 Fuu-Ki
                                                       81 Ongyou-Ki

       Femme             Vile             Tyrant             Night
  7 Datsue-Ba      30 Arahabaki      52 Loki            8 Lilim
 20 Taraka         33 Baphomet       69 Abaddon        18 Fomor
 32 Shikome        45 Pazuzu         74 Surt           25 Incubus
 43 Yaksini        58 Girimehkala    77 Aciel          37 Succubus
 52 Dakini         65 Tao Tie        84 Beelzebub H    47 Kaiwan
 58 Clotho         73 Samael         91 Mot            53 Loa
 63 Lachesis       83 Mada           95 Beelzebub F    56 Queen Mab
 67 Atropos                                            66 Black Frost
 72 Rangda                                             70 Nyx
                                                       80 Lilith

      Wilder             Haunt              Foul            Seraph
  6 Zhen            4 Preta           1 Will o' Wisp   73 Uriel
 15 Bicorn         11 Choronzon       6 Slime          84 Raphael
 25 Raijuu         17 Yaka            7 Mou-Ryou       87 Gabriel
 31 Nue            20 Chatterskull   16 Blob           90 Michael
 43 Mothman        28 Pisaca         28 Black Ooze     95 Metatron
 75 Hresvelgr      49 Legion         42 Phantom
                   63 Rakshasa       45 Sakahagi
                                     52 Shadow

      Wargod             Genma             Dragon           Avatar
 33 Valkyrie       38 Kurama         24 Gui Xian       22 Makami
 58 Ganesha        46 Hanuman        44 Long           26 Cai-Zhi
                   52 Cu Chulainn                      46 Yatagarasu
                                                       60 Barong

       Avian             Fiend
 63 Garuda         30 Matador
                   37 Daisoujou
      Raptor       42 Hell Biker
 63 Gurr           52 White Rider
                   55 Red Rider
      Entity       61 Black Rider
 64 Albion         63 Pale Rider
                   69 The Harlot
                   77 Trumpeter
                   80 Raidou
                   80 Dante


- When you attempt to recruit a demon, the demon will first ask for
items, money, or some of your life force. If the demon is satisfied,
it'll either join right away or ask you a question, which you can
respond with one of two answers. Choose the correct answer and the
demon will join. The correct answer seems completely random, so it's
essentially just a coin flip. I just choose the first one every time.
Even if you comply with a demon's requests, they might still choose to
just leave, although they might give you an item or heal you.
- Enemies can also be the ones that initiate dialog, either during the
first round of an ambush or when low on HP. In the event of the former,
the demon will ask for an item or ask a coin flip question. If they're
satisfied, they'll give you an (unimpressive) item, some money or some
(useless) information or they'll offer to join.
- Attempts to initiate dialog with a demon while other enemies are still
present are likely to fail.
- Approaching a demon during full Kagutsuchi is also likely to fail, but
if you do succeed, you'll immediately get a coin flip without having to
give anything.
- There are three families of demons (Foul, Haunt, and Wilder) that
can only be approached successfully during full Kagutsuchi. If a demon
from one of these families approaches you asking for an item, they'll
always offer to join should you comply.
 × While full Kagutsuchi only lasts for about 5,5 seconds, you can
 still pretty easily recruit demons from these families by simply
 saving the game right before full moon and then loading the game if
 you don't get the results you want.
- If you anger a demon during negotiation, you won't be able to start
dialog with them again for a few rounds.
- Demons have a very low chance of begging for mercy if their HP is
below 25% after being attacked (single target attacks only). They will
then offer one of four things in exchange for their life: money, an
item, information, or servitude. Even if you agree, there's a small
chance they'll change their mind.
 × Even if an attack deals no damage, the demon may still beg for mercy.
 As such, you could use something like Analyze to try and recruit a
 demon. This is only really potentially useful early in the game, before
 you have access to the Compendium, but even then, you'll get better
 results with full Kagutsuchi recruitment or just regular recruitment.
- When a demon joins your party mid-battle, the battle ends, with no
chance of chaining. You'll still gain spoils from any enemies you
defeated prior to that point.
- There is no way to start dialog with demons from the Vile and Tyrant
families. They may start dialog on their own, but even then, they'll
never offer to join your party.
- You can't obtain a demon that's a higher level than the Demi-Fiend.
 × Except for demons that evolve. The evolution can be triggered once
 the Demi-Fiend is no more than 4 levels below the resulting demon's
 level. The demon still can't be summoned at the Cathedral until you've
 reached its default level.
- You can't have more than one of the same demon in your party at the
same time.
- You can't recruit any of the demons you encounter in the Labyrinth
of Amala or Bandou Shrine.
- The MegaTen wiki refers to the Seraph class as Herald.

- When you obtain any demon for the first time, it gets automatically
registered in the Demon Compendium, which can be viewed in the Cathedral
of Shadows. You can also manually update a demon's entry later (such as
after the demon has leveled up). The Compendium is basically a demon
storage, as you can summon any registered demon to add them to your
party again, albeit for a price. It doesn't become available until you
reach Ikebukuro, however.

- Demon fusion involves fusing two (in some cases three) demons to
create a new one. The resulting demon is strictly defined by the families
and levels of the fused demons. The new demon will also inherit a few
of the skills that the fused demons had. Passing on the desired skills
requires re-rolling in the original PS2-versions, since the skills are
chosen randomly, but, thankfully, in the 2021 version, you can just freely
choose the skills yourself.
- A special type of fusion known as sacrificial fusion becomes available
once you've reached Ginza. It can only be used during full Kagutsuchi
and it involves throwing an additional demon into the mix. The demon type
will still be determined by the first two demons selected (with a few
exceptions), but the skill pool will include the third demon's skills,
and the resulting demon will gain 1,5 times the amount of Exp the third
demon has gained since their default xp value.
 × Mitamas can't be used in sacrificial fusion.
- Fusion error: Fusion has a small chance of resulting in an error, in
which case the result is either a Slime or a random demon of the highest
level you can handle. The demon will have random skills, so they're not
likely to be ideal party members despite their high levels. Fusion error
is much more likely to occur during full Kagutsuchi.

- By far, the easiest way to get new demons in a specific family is by
using Elementals to upgrade (or downgrade) a demon of the same family.

            Ea  Ae  Aq  Fl
 Deity      -   -   -   -
 Megami     -   -   -   -          U: Upgrade
 Fury       -   -   -   -          -: Downgrade
 Lady       U   -   -   -
 Kishin     U   -   -   -
 Holy       -   -   -   U
 Youma      -   U   U   -
 Fairy      U   -   U   -
 Divine     -   -   U   U
 Fallen     -   U   -   U
 Snake      -   -   U   U
 Beast      -   U   -   U
 Jirae      U   U   -   -
 Brute      U   -   U   U
 Femme      U   -   U   U
 Vile       -   -   -   -
 Tyrant     -   -   -   -
 Night      -   U   -   -
 Wilder     -   -   U   U
 Haunt      -   U   -   -
 Foul       -   -   U   -

N/A: Seraph, Wargod, Genma, Dragon, Avatar, Avian, Raptor, Entity, Fiend

- And, yes, there are a bunch of demons that evolve by reaching a certain
level, ie. the level they learn their last skill (with the exception of
High Pixie, who needs one more level after that).
- When creating the pre-evolved demon, use a sacrifice to give them an
Exp boost and Watchful, so they'll only need one level and can get it
in the reserve. I use a Lv67 Throne as a sacrifice myself. For lower
level demons, you can just give them Watchful with a Mitama (fuse a
Koppa/Karasu with another Youma to create an Aquans with Watchful, then
fuse that with Flaemis to create a Saki Mitama with Watchful).

  2 Fa Pixie         8 Nt Lilim        13 Bs Inugami      14 Sn Nozuchi
 10 Fa High Pixie   80 Nt Lilith       22 Av Makami       24 Dr Gui Xian
 56 Nt Queen Mab

 18 Bs Nekomata     19 Yo Koppa        20 Br Momunofu     23 Yo Dis
 27 Ho Senri        28 Yo Karasu       30 Vl Arahabaki    33 Wg Valkyrie
                    38 Ge Kurama

 28 Sn Naga         34 Sn Mizuchi      37 Yo Onkot        43 Fa Setanta
 37 Sn Raja Naga    44 Dr Long         46 Ge Hanuman      52 Ge Cu Chulainn
                                       54 Fu Wu Kong

 44 Yo Jinn         48 Mg Sati         48 Yo Purski       54 Bs Sparna
 52 Yo Efreet       57 La Parvati      58 Wg Ganesha      63 Av Garuda

 55 Ji Gogmagog     64 Dv Throne       64 Mg Scathach     69 Ty Abaddon
 64 En Albion       73 Se Uriel        74 La Skadi        77 Ty Aciel

 84 Ty Beelzebub H
 95 Ty Beelzebub F

- The number of skills you can carry over in fusion depends on the total
number of skills the demons involved have.

   <5  | 1
  5-8  | 2
  9-12 | 3
 13-15 | 4
 16-19 | 5
 20-24 | 6

- Some skills can only be learned by demons with a specific physical
characteristic, such as having a weapon, jaws, or wings, etc. You can
find a list of all the characteristics each demon has in hidora's SMT3
guide on Gamefaqs.
- There are also some unique skills (Godly Light, Fire of Sinai, etc.)
that simply can't be passed on.
- If you're using the Heretic Mansion, note that it has some errors here
and there.
- Completing the Compendium gives you a 50% cut on all summoning costs
as well as a gold Trophy on the PS4.


        Skill Mutation

- If a demon possesses any skills that are eligible for mutation, there's
a 25% chance that one of those skills will attempt to mutate upon leveling
up. When this happens (and you don't stop it), you have a 50-50 chance of
getting either power up mutation or rank up mutation.
- Power up mutation involves single target spells becoming multi-target
and everything else just powering up (ie. Anti -> Void -> Drain, HP +10%
-> +20% -> +30%, Bright/Dark Might -> Might, etc.).
- Rank up mutation turns the skill into a random skill from the next rank.
- Power up mutation can't occur if the demon is set with the no power up
mutation flag. The flag initially becomes active when a demon powers up
any skill, after which it spreads virulently. If the flag is active for
any type of demon, it will then apply to any and all members of that
particular demon. Combined with the fact that the flag is passed on
through fusion (and evolution), the potential for power up mutation is
*very* limited.
- The skills that are eligible for mutation are indeed limited to the
ones that can be powered up. These are marked with '!' on the list.


     Rank 1            Rank 3            Rank 4

 ! Agi               Maragi          ! Agilao
 ! Bufu              Mabufu          ! Bufula
 ! Zio               Mazio           ! Zionga
 ! Zan               Mazan           ! Zanma
 ! Feral Claw      ! Hama              Tetraja
 ! Feral Bite      ! Mudo              Stun Gaze
 ! Needle Rush       Paraladi          Marin Karin
                     Petradi           Toxic Cloud
                     Sukukaja          Last Resort
     Rank 2          Taunt             Riberama
                     Dormina         ! Bright Might
 ! Dia               Pulinpa         ! Dark Might
 ! Patra             Sexy Gaze       ! Life Gain
   Posumudi          Mute Gaze         Life Aid
   Mutudi            Analyze         ! Anti-Fire
   Shibaboo        ! Venom Claw      ! Anti-Ice
   Lullaby         ! Venom Bite      ! Anti-Elec
   Tarunda         ! Toxic Sting     ! Anti-Force
   Rakunda           Hell Thrust       Wooing
 ! Life Bonus        Sacrifice         Brainwash
   Seduce          ! Mana Bonus        Soul Recruit
   Begging         ! Anti-Curse        Threaten
   Haggle          ! Anti-Nerve        Flatter
                   ! Anti-Mind         Persuade
                     Scout             Arbitration
                     Beseech
                     Pester
                     Trade

     Rank 5            Rank 6            Rank 7            Rank 8

   Media           ! Diarama         ! Agidyne           Mediarama
   Me Patra        ! Hamaon          ! Bufudyne        ! Recarm
   Makatora        ! Mudoon          ! Ziodyne           Glacial Blast
 ! Makajam           Mahama          ! Zandyne           Violet Flash
   Fire Breath       Mamudo            Maragion        ! Megido
   Ice Breath        Thunderclap       Mabufula          Evil Gaze
   Shock             Binding Cry       Mazionga          Tetrakarn
   Wing Buffet       Sonic Wave        Mazanma           Makarakarn
   Mana Drain        Eternal Rest      Hellfire          Debilitate
   Focus             War Cry           Tornado           Makajamon
   Tarukaja          Liftoma           Life Drain        Tentarafoo
   Makakaja        ! Stun Bite         Rakukaja          Allure
   Fog Breath        Berserk           Panic Voice       Tempest
   Dekaja            Brutal Slash      Stone Gaze        Heat Wave
   Lightoma          Kamikaze          Dismal Tune       Dark Sword
   Trafuri           Life Surge        Estoma            Hell Fang
   Stun Claw         Mana Aid          Iron Claw         Mana Surge
 ! Charm Bite        Fire Boost        Stone Bite        Void Expel
 ! Stun Needle       Ice Boost         Arid Needle       Void Death
   Mighty Gust       Elec Boost        Guillotine        Watchful
 ! Counter           Force Boost     ! Retaliate
 ! Mana Gain         Void Curse        Might
 ! Anti-Phys         Void Nerve        Drain Attack
 ! Anti-Expel        Void Mind         Mana Refill
 ! Anti-Death        Kidnap          ! Void Fire
   Life Refill       Mischief        ! Void Ice
   Endure            Intimidate      ! Void Elec
   Charisma          Maiden's Plea   ! Void Force
   Lucky Find        Nag
   Dark Pledge       Wine Party
   Gonnection        Stone Hunt
   Detain            Beckon Call

     Rank 9            Rank 10           Rank 11

 ! Diarahan          Maragidyne        Mediarahan
   Recarmdra         Mabufudyne        Prayer
   Bolt Storm        Maziodyne         Samrecarm
   Wind Cutter       Mazandyne         Radiance
   Mahamaon          Prominence        Holy Wrath
   Mamudoon        ! Megidola          Deathbound
   Hell Gaze         Blight            Hassouhappa
   Stasis Blade      Chaos Blade       Hades Blast
   Avenge            Attack All        Phys Drain
   Fire Drain      ! Void Phys
   Ice Drain         Fire Repel
   Elec Drain        Ice Repel
   Force Drain       Elec Repel
                     Force Repel


  --------------------------------------------------------------------------

                             Party Optimization                     A01


- There are, of course, countless different possible party builds, but if
you don't feel like coming up with one of your own, you can just create
the party I use, as detailed in this section.
- If you're playing on Merciful, you don't really need to pay much, if any,
attention to your party build at all.
- Cross-referencing different sections will be easier when the sections
have their own files. You can find just that on my Pastebin (link in the
first section). The file names start with 'SMT3.'

- The attack debuff skills are Tarunda and War Cry. War Cry is preferable,
since it accomplishes in one turn what Tarunda accomplishes in two. A great
choice for the Demi-Fiend, given how vital the skill is. Having another
War Cry on one of your demons isn't really necessary, but you could still
do it just to be safe. Then again, it might not even be available, since
it requires the demon to have a big mouth, figuratively speaking.
- Debilitate is another option, but isn't available until Lv50+.
- You'll need Rakukaja for defense boosting. Get it for at least one demon.
Giving it to the Demi-Fiend is an option, but I choose not to myself.
- Agility (de)buffing (with Sukukaja/Sukunda/Fog Breath) would also help,
but I don't bother with it myself. While it can be very annoying to see
your normal attacks miss on a regular basis, I think you should just try
to get used to it and accept it.

- You should have one demon with Dekunda and another with Dekaja. While
Dekaja can be invoked with a rock, there's just too much use for it, so
you really don't want to rely on a limited supply.

- Tetraja won't be needed as a skill so long as you create a party that's
(largely) natively immune to Expel and Death.
- Here are the gems needed for the rocks:
 Dekaja Rock  | Garnet + Coral
 Tetraja Rock | Garnet + Aquamarine

- Between Mediarahan and Prayer, I'd have to go with Mediarahan. There
are only a couple of bosses where the status healing would really come
in handy, and that's just not enough to warrant giving it a skill slot.

- Mana Aid heals 10% max MP at the end of battle (the proper end, ie. not
when you get a follow up encounter). Running away also triggers the effect.
Highly recommend it for all your demons.
- At very high levels, you'll gain access to Victory Cry, which fully heals
the demon post-battle. Given how late you get it, it might not be worth
the trouble to implement it.
- Mana Refill regenerates 10% MP for every passing lunar phase, but only
when the demon is in your active party. It's clearly better than Mana Aid
*except* when using Riberama. Since I use Riberama pretty much all the
time (gotta get that xp), this isn't a hard choice for me.
- While the Demi-Fiend can learn both Mana Aid and Mana Refill, I'd go
with Mana Drain instead, since you can also use it to fully drain an enemy's
MP. Quite useful in a few bosses. Once you get the Chakra Elixir at the
end of the game, you can replace it with something like Pierce or Avenge.

- Might increases critical hit rate from what feels like 5% to 10%. It
only affects normal attacks, however.
- Bright Might would help quite a bit in bosses, but it's not vital for
your survival the way buffs and debuffs are. That's why I favor the regular
Might, since it can help you in *any* battle.

- Focus (8 MP) increases the damage of your next physical attack by
150%. It's mainly useful, since it allows you to use a physical skill
with increased power at regular HP cost. A popular choice, but I don't
use it myself.

- The Dormina + Eternal Rest combo is my preferred method for handling
tougher normal enemies. Either that or Godly Light.
 - Dormina (9 MP, Mind): Sleep \all. 30% chance.
 - Lullaby (6 MP, Mind): Sleep \single, 70% chance.
- Mind weakness/resistance will multiply the hit rate by 1,5/0,5.
- Godly Light (10 MP) is an Expel-type spell that targets all enemies,
has a 50% chance of hitting and deals 80% cHP damage. Not exactly Instant
Death, but it's close enough.

- You'll want to have some offensive magic for enemies that resist
physicals, Mind, or Expel. I recommend sticking to the Elec and Force
elements (the most common weaknesses), but if you can squeeze in Fire
and Ice as well, that'd be nice.

- The three counterattack skills are quite nice as well. These are, in
order from weakest to strongest: Counter (1,0x), Retaliate (1,6x), Avenge
(1,7x). They all have a 50% activation rate. They won't activate if no
damage is incurred. Counterattacks can't miss or do critical hits. They
also can't be reflected, but the damage is still nullified.

- You should aim to have at least one demon with a physical skill like
Hassouhappa or Deathbound. Many of these require the demon to possess
a weapon.

- Watchful allows a demon to gain Exp while in the reserve (50% of what
active characters receive).

- Pierce allows the character's physical attacks to ignore any type of
resistance other than Repel. The only way to get it is by completing the
Labyrinth of Amala.

- No, you can't learn Dragon Eye. It's only used by the enemy.

- Without a guide, the Analyze skill would be highly useful for checking
a demon's abilities and resistances (although it doesn't work on bosses).
There's also the reusable Spyglass item that lets you use Analyze without
having it as a skill. You can find it in the Obelisk.

- Don't forget that, once you've beaten Daisoujou (and have at least one
Deathstone in your possession), you can't do sacrificial fusion that
results in a Fairy without triggering Daisoujou. Late in the game, you
also can't do sacrificial fusion that results in a Tyrant without getting
a Fiend instead.

- If you're planning on doing power up mutation, don't let the no power
up flag pop up before that.

- Pay attention to skill order when choosing which skills are passed
on. You'll want the most frequently used skills at the top.

- Here's a list of demons that natively learn some notable skills.

   Mediarama             Mana Aid              Mana Refill
 Mi Saki         35    Fo Mou-Ryou      7    Mg Uzume        18
 De Horus        38    Bs Badb Catha   23    Mg Sarasvati    30
 Dv Virtue       41    Av Yatagarasu   46    Wi Nue+         31
 La Kushinada    41    Fi White Rider  52    Ks Mikazuchi    48
                       La Lakshmi      54    Yo Efreet       52
   Mediarahan          Fu Beiji-Weng   61    Se Raphael      84
 La Laksmi       54    Mg Scathach     64
 Fa Titania      57    Vl Tao Tie      65      Might
 Fe Clotho       58                          Ks Zouchou      27
 Av Barong       60      Victory Cry         Yo Karasu       28
 Dv Throne       64    Ty Aciel        77    Wg Valkyrie     33
 Sn Yurlungur    66    Br Ongyou-Ki    81    Yo Onkot        37
 Ks Thor         76    Se Michael      90    Ho Baihu        43
                       Fu Shiva        94    De Atavaka      47
   Prayer              Ty Beelzebub F  95    Mg Scathach     64
 Wi Nue+         31    Se Metatron     95    Ks Futomimi     63
 Fi Daisoujou    37
 De Amaterasu    56      Hassouhappa           Deathbound                      
 Fa Titania      57    Fu Wu Kong      54    De Odin         65
 Se Raphael      84    Fu Shiva        95    La Kali         67
 De Vishnu       93                          Se Michael      90

   Dormina               Eternal Rest          Lullaby
 Fe Datsue-ba     7    Vl Baphomet     33    Yo Apsaras       8
 Yo Apsaras       8    Nt Succubus     37    Yo Isora        14
 Ha Chatterskull 20    Fe Clotho       58    Nt Fomor        18
 Nt Succubus     37    Fl Decarabia    58
 Nt Queen Mab    56    Fi Pale Rider   63
 Fe Lachesis     63    Nt Nyx          70
 Nt Nyx          70

   War Cry               Rakukaja              Debilitate
 Wi Zhen          6    Ji Hua Po        5    Nt Loa          53
 Fo Slime         6    El Erthys        7    De Amaterasu    56
 Ho Shiisaa      13    Sn Nozuchi      14    Wg Ganesha      58
 Br Oni          25    Fe Taraka       20    Vl Girimehkala  58
 Wi Nue          31    Ho Unicorn      21    Dv Throne       64
 Bs Orthrus      34    Fl Eligor       29    Nt Nyx          70
 Fl Ose          45    Fl Ose          45    Fe Rangda       72
 Fo Sakahagi     45    Fo Shadow       52    De Mithra       78
 Ho Chimera      55    Fe Lachesis     63    Vl Mada         83
 Ks Futomimi     63    Sn Yurlungur    66    Se Metatron     95
 Fl Flauros      68
 Ty Surt         74

   Dekunda               Dekaja                Tetraja         
 Ha Pisaca       28    Ks Minakata     17    Ho Unicorn      21
 Fi Matador      30    Ha Chatterskull 20    Yo Dis          23
 De Horus        38    Mi Kushi        32    Ks Koumoku      33
 Fl Ose          45    Fl Berith       37    Fi White Rider  52
 Ks Jikoku       52    Fo Phantom      42    Nt Loa          53
 Nt Loa          53    Fl Ose          45    Nt Queen Mab    56
 Fi Red Rider    55    Br Shiki-Ouji   54    Vl Tao Tie      65
 Fi Harlot       69    Fi Trumpeter    77

   Riberama
 Fo Will o' Wisp  1
 Fl Forneus      20
 Fl Eligor       28
 Ha Pisaca+      28
 Fe Yaksini      43

- Here's the Elemental chart again:

            Ea  Ae  Aq  Fl
 Deity      -   -   -   -
 Megami     -   -   -   -          U: Upgrade
 Fury       -   -   -   -          -: Downgrade
 Lady       U   -   -   -
 Kishin     U   -   -   -
 Holy       -   -   -   U
 Youma      -   U   U   -
 Fairy      U   -   U   -
 Divine     -   -   U   U
 Fallen     -   U   -   U
 Snake      -   -   U   U
 Beast      -   U   -   U
 Jirae      U   U   -   -
 Brute      U   -   U   U
 Femme      U   -   U   U
 Vile       -   -   -   -
 Tyrant     -   -   -   -
 Night      -   U   -   -
 Wilder     -   -   U   U
 Haunt      -   U   -   -
 Foul       -   -   U   -

- Here's how to create Elementals and Mitamas:

 Erthys       | Jirae, Brute, Night, Fallen (2x each)
 Aeros        | Fairy, Divine, Beast, Wilder
 Aquans       | Youma, Snake, Femme
 Flaemis      | Holy, Seraph

 Ara Mitama   | Erthys + Aquans, Aeros + Flaemis
 Nigi Mitama  | Erthys + Aeros
 Kushi Mitama | Erthys + Flaemis, Aeros + Aquans
 Saki Mitama  | Aquans + Flaemis

- Here's how the number of inherited skills is defined again:

   <5  | 1
  5-8  | 2
  9-12 | 3
 13-15 | 4
 16-19 | 5
 20-24 | 6


- Right, so, here's the party build I use:

              Demi-Fiend                              Lakshmi

 17 Tornado      28 Mana Drain/Pierce   ¤ Mediarahan         Rakukaja
 19 Media           61 Deathbound       ¤ Mana Aid           Violet Flash
 24 War Cry         56 Void Expel         Mazionga           Might
 29 Might           55 Void Death         Dormina            Avenge

              Amaterasu                               Wu Kong

  ¤ Prominence         Mana Aid           Tornado        " Rakukaja/Sukukaja
    Lullaby            Might              Dormina            Mana Aid
    Eternal Rest     ¤ Godly Light        Dekaja           " Might
    Dekunda          ¤ Debilitate         Might            ¤ Hassouhappa

- So, yeah, I mostly just blow everything away with Hassouhappa. Still
plenty of use for magic thanks to all the physically resistant enemies.
Late in the game, I have to rely heavily on Godly Light and Eternal Rest,
since the enemies just have too much HP.
- I keep the MC's Agility low, so the turn order comes out as 1. Wu Kong,
2. Amaterasu, 3. Lakshmi, 4. Demi-Fiend. I hang on to all Agility Incenses
in case the turn order becomes compromised. This is sadly inevitable if
you level up high enough (160+).
- I have three of the four, basic elements covered, with Ice missing.
It's hardly an issue at all, but you *could* replace the MC's Tornado
with Glacial Blast or maybe give it to Lakshmi to replace Avenge (just
sacrifice a Quetz).
- Lakshmi will occasionally get owned by Death-type attacks, and Amaterasu
is vulnerable to Charm. Not that big a deal.
- If you want Mana Refill instead of Mana Aid, you can easily get it
from Uzume.
- Wu Kong can have either Rakukaja or Sukukaja. I go with Rakukaja.
- I'd stick to Berserk until you can get Deathbound. Heat Wave is too
inaccurate.
- I get *very* little use out of the MC's Tornado and Deathbound, but
I still don't think I can go without them.
- I replaced Mana Drain with Pierce in my Trophy run, which was indeed
the only full playthrough I did on the PS4, but if I were to do another
one, I'd replace it with Avenge instead, since I wouldn't be triggering
TDE again.
- You'll need a couple of back-up demons who are immune to Curse (this
is for a boss in the final dungeon). I go with Skadi and Metatron. No
need to put that much effort into their skill sets. Just make sure one
of them has Dekunda (I give it to Metatron) and both of them have Watchful.

- Here's how the build progresses:

  2 | Pixie         Hua Po
 18 | Uzume
 20 |               Chatterskull  Koppa
 24 | Kikurihime
 33+|               Baphomet
 37 |                             Onkot
 38+|               Horus
 54 | Lakshmi                     Wu Kong
 56+|               Amaterasu



                       Lakshmi


                 Pixie A  --->  High Pixie     Hua Po  ---
  Pixie B  --\                             \              \
  Kodama A ----> Apsaras  ----> Angel    ----> Uzume    ----> Kikurihime
 [Mouryou] --/               /                            /
                 Lilim   ---/                 [Chatter]---


                 Dominion  -->  Virtue  ---    Dominion --
  Kodama B --->  Erthys   --/              \              \
  Hua Po  --/   [Karasu] --/    Dionysus  ---> Atavaka  ----> Lakshmi
                              /
                 Kikurihime -/
                 Shikigami -/                         []: Sacrifice



    Pixie A         Mou-Ryou        Apsaras         Lilim
  Dia             Pulinpa       # Lullaby         Rakunda
 _Zio            _Toxic Sting     Seduce         _Sexy Gaze
  Seduce          Zan            _Mutudi         (Analyze)
  Rakunda         Death Touch   # Mazio          (Dark Pledge)
  Posumudi      # Mana Aid       (Anti-Mind)     (Tarunda)
  Wing Buffet   # Mazan          (Makajam)       (Mazio)
                                 (Dormina)
                               #+ Mana Aid             #: Pass on
                                + Mazan                +: Inherited
                                + any

 _  High Pixie      Uzume           Hua Po          Kikurihime
  Paraladi      # Media           Agi             Diarama
  Me Patra      #_Mazan          _Pester         _Sexy Gaze
  Pester          Hama            Patra           Maiden Plea
  Lucky Find      Seduce          Nag             Posumudi
  Trafuri         Petradi         Sexy Gaze       Me Patra
                  Life Bonus    # Rakukaja      # Recarm ! Avenge
    Angel         Mana Refill     Maragi        + Media
  Dia          #+ Mazio                         + Mazio
 _Hama       (#)+ Lullaby           Chatter     + Mazan
#+Mazio        #+ Mana Aid      # Dormina      #+ Rakukaja
#+Lullaby       + Zio / any                    #+ Dormina
#+Mana Aid                                      + Mana Aid

    Kodama B        Karasu          Dionysus        Atavaka         Lakshmi
  all (6)       # Watchful        Maragion      # Might           Mediarahan
                                 _Void Fire      _Mighty Gust    _Seduce
    Hua Po          Virtue     #+ Dormina        (Endure)         Mana Aid
  all (7)         Mahama       #+ Rakukaja       (Binding Cry)    Stone Gaze
                  Detain        + Mana Aid       (Retaliate)      Mana Surge
    Erthys       _Mediarama    #+ Avenge         (Chaos Blade)    Samarecarm
  8               Arid Needle                  #+ Dormina         Recarmdra
                  Makarakarn        Dominion   #+ Rakukaja      + Mazionga
                # Mazionga        Diarahan     #+ Avenge        + Dormina
             (#)+ Watchful      #_Violet Flash #+ Mazionga      + Rakukaja
                                                                + Violet Flash
                                                                + Might
                                                                + Avenge/Ret.

- Your first Mouryou should be a regular one you just picked up in the
wild. The second one (for Chatterskull) should be made with a Preta +
Datsueba combo just so you'll get some use out of the Preta you most
likely picked up at the Medical Center.
- If you want to create Kikurihime before Baphomet, you can just use
some other demon to get Dormina. The main reason I wait is because I
want my Amaterasu to descend from my original Hua Po, but that's just
a sentimental thing.
- Mutating Recarm to Avenge could take a while. As an alternative, you
could just take Atavaka's Retaliate and power that up.
- Virtue needs 3 levels to learn Mazionga (~100 pod to all), but a
sacrifice will easily bring that down to one.
- Violet Flash (Expel) does ~200 pod to a single target.



                       Amaterasu


  Apsaras   ----> Shiisaa   --\
  Pixie    ---/   Lilim    -----> Pyro Jack
                                            \
                  Choronzon  ---> Blob    ----> Chatterskull
                  Shikigami --/             /
                                 [Mouryou] -
                  Preta   -----/
                  Datsueba  --/

  Shikigami  -\
  Datsueba   ---> Inugami   ----> Makami
 [Flaemis]  --/


  Chatterskull    Uzume   ------> Horus   ----> Yatagarasu --\
              \   Makami   ---/   Inugami --/   Mikazuchi  ----> Amaterasu
  Hua Po    ---->[Baphomet] -/                  Uzume    ----/



    Apsaras         Pixie           Shiisaa         Pyro Jack       Chatter
  Lullaby         Dia             Shock           Agi             Sukunda
  Seduce         _Zio            _Feral Claw    # Maragi         _Stun Gaze
 _Mutudi         (Seduce)      #+ Mazio          _Nag          (#)Dekaja
# Mazio          (Rakunda)      + any          #+ Mazio        (#)Dormina
                                                                  Last Resort
    Choronzon       Shikigami       Blob            Mouryou       Hell Thrust
  Agi             Zio             Tarunda         Pulinpa      #+ Mazio
 _Sukunda        _Beseech        _Last Resort    _Toxic Sting  #+ Mazan
                  Tarunda       + any 2           Zan           + Maragi
    Lilim                                         Deathtouch   #+ Mana Aid
  Rakunda                                       # Mana Aid      + Zan / any
 _Sexy Gaze                                     # Mazan
                                                + any

    Hua Po          Baphomet        Flaemis         Inugami      _  Makami
  Agi             Makakaja        Maragi          Fire Breath     Void Mind
 _Pester          Beckon Call   # Bright Might   _Feral Bite      Petradi
  Patra          _Dark Pledge     Mabufu          Media           Diarama
  Nag             Evil Gaze       Mazio           Rakunda         Recarm
  Sexy Gaze     # Maragion        Mazan           Fog Breath   #+ Might
# Rakukaja      # Eternal Rest    Dormina         Panic Voice   + any
  Maragi          Dismal Tune     Mana Aid     #+ Bright Might
               #+ Mazio           Void Mind        ! Might
                + Mazan                         + any
                + Rakukaja
               #+ Mana Aid

    Uzume           Horus           Yatagarasu      Mikazuchi       Amaterasu
  Media           Watchful      # Mana Aid        Ziodyne         Tetrakarn
  Mazan          _Mahama         _Violet Flash   _Shock          _Prominence
  Mazio           Mana Gain       Wind Cutter     Arbitration     Godly Light
  Zio           # Dekunda         Mana Gain       Dark Sword      Debilitate
  Me Patra        Liftoma         Force Boost     Mana Refill     Fire Repel
# Lullaby         Mediarama       Recarmdra       Mazionga        Prayer
  Mana Aid        Violet Flash #+ Lullaby                       + Lullaby
  Mana Refill   + Mazio        #+ Eternal Rest                  + Eternal Rest
                + Maragion     #+ Dekunda                       + Dekunda
               #+ Lullaby      #+ Might                         + Mana Aid
               #+ Eternal Rest                                  + Might
                + Mana Aid
               #+ Might


- Instead of catching a Choronzon, you can also just create one (Pixie +
Datsueba, Jack Frost + Wisp).
- Being able to transfer 5 skills when creating Chatterskull is a nice
little bonus, but if you're only getting 4, that's fine.
- If you can't power up Inugami's Bright Might, create a Mitama with
Might (Karasu + Apsaras -> Aquans, etc.).
- You may need to drop Baphomet for a couple of levels to actually be
able to do the fusion for Horus.
- Depending on how long you used Uzume, you won't be able to fuse
Amaterasu until you're maybe Lv58 or so.
- Prominence does ab. 200 pod to random targets.
- Just to be clear, all the other Uzumes after the first one in the
Lakshmi chart are ones you summon at the Cathedral of Shadows after
using the original one to create Kikurihime.



                       Wu Kong


  Apsaras A ---> Nozuchi  ----> Forneus   -----> Koppa  --> Karasu
  Mouryou  --/   Lilim   ---/   High Pixie --/
                               [Mouryou] ---/

  Chatter  -\    Shiisaa  --\   Apsaras B  --\   Shiisaa  --\
  Fairy    --->  Fomor    ----> Pyro Jack  ----> Unicorn   ---> Flaemis
                                                [Mouryou] --/

  Flaemis  --\   Pyro Jack -\   Karasu   ---\
  High Pixie --> Jack Frost --> Aeros     ----> Onkot --> Hanuman --> Wu Kong
                [+ xp]    --/  [Uzume]   ---/



    Mouryou         High Pixie      Forneus         Koppa        _  Karasu
  Pulinpa         Dia             Stun Bite       Wing Buffet     Mana Gain
 _Toxic Sting     Zio            _Riberama        Tarukaja        Connection
  Zan             Seduce         (Bufula)      (#)Watchful        Mahama
  Deathtouch      Rakunda        (Loan)           Shibaboo     (#)Might
# Mana Aid        Posumudi       (Fog Breath)     Makatora      # Tornado
  Mazan           Wing Buffet    (Anti-Elec)      Kamikaze
                                 (Mabufula)       Zanma
    Apsaras A                  #+ Mazio         + Mazio
# Mazio                         + any          #+ Mana Aid

    Chatter         Fomor           Pyro Jack       Unicorn         Flaemis
  Sukunda         Bufu            Agi             Rakukaja        Maragi
  Mazio          _Lullaby         Maragi          Mabufu      (#)_Bright Might
  Mazan        #+ Dekaja         _Nag            _Media           Makakaja
  Maragi       #+ Dormina    (#)+ Dekaja       #+ Dormina         Media
# Dormina      #+ Mana Aid     #+ Dormina      #+ Mana Aid      # Void Mind
# Mana Aid      + any          #+ Mana Aid      + any             Agilao
  Dekaja                                                       #+ Dormina
  Zan / any                                                    #+ Void Mind
                                                               #+ Mana Aid

    Jack Frost      Aeros           Onkot        _  Hanuman
  Bufu            Dia             Might           Rakukaja
  Connection     _Zio             Berserk         Endure
 _Dark Might      Lullaby         Tarukaja        Kidnap
#+Dormina         Marin Karin    _Tetrakarn       Life Surge
#+Void Mind       Anti-Mind       Brutal Slash
#+Mana Aid        Toxic Sting     Stone Hunt     _  Wu Kong
+ any          #+ Dormina         Sukukaja        Hassouhappa
               #+ Dekaja          Last Resort     Dark Pledge
               #+ Void Mind     + Tornado         Attack All
               #+ Mana Aid      + Dormina         Avenge
                                + Dekaja
                                + Void Mind
                                + Mana Aid


- Make sure Koppa/Karasu hangs on to Watchful. Ongkhot doesn't have to
keep it anymore, though.
- You need to create Baphomet before you can create Flaemis and,
subsequently, Aeros. You can at least create the Apsaras in advance.
- Don't forget to register the new Pyro Jack (as you're creating Flaemis).
Otherwise, when creating Aeros, you'll have to sacrifice one of the
earlier demons that was carrying Chatterskull's Dekaja (like Fomor).
Sacrificing Chatterskull itself is not recommended, since it would give
Aeros a far greater Exp boost than needed. It would increase his summoning
cost for no good reason.
- Try to register all the demons right before they evolve, especially
Koppa and Karasu. For Karasu, you need to stop the evolution, then do
the upgrade with Aeros.
- Don't forget that counterattack skills are worthless for demons like
Wu Kong who are immune to physical attacks.

- DON'T FORGET TO REGISTER YOUR DEMONS BEFORE SACRIFICING!



                    Area Notes


        Shinjuku Medical Center

- Pick up all five demons available here (Wisp, Kodama, Hua Po, Preta,
and Shikigami).

        Yoyogi Park

- A good place to farm Chakra Drops and Revival Beads (if needed).

        Shibuya

- Grab a Mouryou and put it in your active party. Mouryou needs 2400 xp
for 3 levels and 3600 xp for 4. 3 levels is enough for Uzume, since she
learns Mazan natively. 3 is also enough for Koppa, since he's got Wing
Buffet.
- Fuse Wisp with Shikigami to create a Zhen. You can fuse it with a
Kodama later to create a Momunofu.

        Amala Network

- Grab a Choronzon if you can. You can also get one in the warehouse.

        Ginza

- With sacrificial fusion now available, creating an Uzume with Mana
Aid should be your first priority (if you're following the party build
outlined above). If you've already hit Lv18, you can do it right away.
- Next is Chatterskull. If you can't be bothered to create one with
Mana Aid yet (requires leveling up another Mouryou), just grab one at
the warehouse. I mean, you'll have to level up another one anyway, so
you can register it, but if you do it now, you'll have to do a third
one, or a *fourth* one if you go all the way and create a Koppa as well.
I'm certainly up for it, but, yeah, you can do it once you reach Ikebukuro
and save yourself some grinding. It really doesn't take that long, though.
There's good xp at the Underpass. Try the Isoras in the water.
- If you work on one demon at a time and don't pick up unnecessary demons,
party space should *not* become an issue.

- DON'T FORGET TO SWITCH MAGATAMAS BEFORE LEVELING UP!

        Great Underpass

- With Chatterskull's Dekaja, Matador shouldn't be an issue.

        Labyrinth of Amala

- Entering the Labyrinth is a bit slow, since you always have to go
through the underwhelming mini-game. You don't really have to do anything
during it if you don't feel like it, although you'll take some damage
from hitting the obstacle spheres. If nothing else, you could try
grabbing the item sphere(s) (the glowing, white spheres) to receive
a random item. There can be 0-2 of these. You can lose the item if
you hit an obstacle before the end. The items aren't anything great,
though (not until the 5th Kalpa).
- Just another reminder that you can't recruit any of the demons you
encounter in the Kalpa dungeons. They won't even beg for mercy. They
can still run away, though.
- In certain locations within the Kalpas, you'll find a pair of lovely
nurses, who offer to heal you for 500 macca. What they really do is warp
you all the way back to the save terminal while also relieving you of
2500-15 500 macca (more the deeper you are). You do get healed too, though.
- Gaining access to any of the Kalpas after the first one requires you
to defeat the optional bosses referred to as Fiends.

 Second | Daisoujou      | Ikebukuro
          Hell Biker     | OW - Ikebukuro (after Assembly of Nihilo)
 Third  | White Rider    | Near any Terminal (after Kabukichou Prison)
          Red Rider      | Great Underpass
          Black Rider    | Shinjuku Medical Center (after Obelisk)
 Fourth | Pale Rider     | Asakusa (after Amala Network 2)
          Harlot         | Yoyogi Park (after boss)
          Trumpeter      | Yuurakuchou Tunnel

- When you encounter a Fiend, you'll be given the choice to either face
the Fiend or try and avoid it. There's no guarantee you'll get away, though.
- Completing the Kalpas is the only way you can obtain Black Frost,
Belzebub H/F, Metatron, Sakahagi, Futomimi and Dante / Raidou and unlock
Marogare's final skill. Also something about an ending? I don't know. I
have no interest in that.
- Within the Labyrinth are Burial Chambers with the graves of the bosses
you've killed. Once you have the Black Visor from the 1st Kalpa (requires
the Moon Key from the 2nd Kalpa), you can re-fight the bosses.

        Ikebukuro / Mantra HQ

- With the Demon Compendium now available, you can further start working
on your build, so long as you have the money and have reached a high
enough level.
- You'll want to level up and register some of the demons you sacrificed
or evolved prior to this point.
- Don't bother with Compendium completion yet. For now, just save your
money for the demons you're actually planning on using in your party.

    !!! DON'T FORGET TO REGISTER YOUR DEMONS BEFORE SACRIFICING !!!

- If you've been pumping most of your stat points into Strength, you can
probably already pick up Gaea. You won't be able to learn any of those
skills until you're level 60+, though.
- You'll want to buy a bunch of Tetraja Rocks (at least 5) for Daisoujou.
He doesn't use his instant death spells much, but you definitely want
that Tetraja nonetheless. If you don't have enough gems for the rocks,
you can either create a Dis just for this one fight, or you can complete
the Assembly of Nihilo first, since you can fairly easily get Aquamarines
there.

        Labyrinth of Amala - First Kalpa

- Don't forget to heal yourself after the mini-game.
- A spirit merchant on the east side of 1F offers you a Pisaca with the
following skills: Life Drain, Trafuri, Estoma, Riberama, Liftoma, Lightoma,
Lucky Find, Watchful. The cost is 15 000 macca. Definitely pick it up to
replace your previous Riberama demon. Lightoma will also come in handy.
Later, you should sacrifice it while creating some other demon, such as
Sarasvati, who has Mana Refill (which won't do anything in the reserve,
but you could always just bring the demon up front for a while).
- This will likely be your first time dealing with enemies immune to
physicals, namely Arahabaki. The immunity comes at a significant cost,
though, as they're weak to three elements as well as ailments. Try not
to let them stand alone to avoid Dragon Eye + Stone Gaze.
- You can safely get past the trap floors on B1 if you move diagonally
between them, although you have to be fairly precise.

        Assembly of Nihilo

- Kaiwan also has instant death spells, but doesn't use them much. Also,
he's not the proper boss and only has 650 HP. When fighting the trio,
you can just pop Tetraja Rocks or just keep trying until you're lucky
enough to not lose anyone. They mostly stick to Mudo.

        Second Kalpa

- You'll fight Hell Biker on your way to the prison. This is one of
those bosses who constantly clears out buffs and debuffs, but it might
still be worth casting them just so he'll waste a turn on Dekunda. He
has his own unique version of Dekaja (Hell Exhaust) that he spams even
if you haven't used any buffs. It actually deals damage, so it's possible
to avoid it, but even so, your buffs won't likely last long. Hifumi
would allow you to negate Hell Exhaust, but then you'll be weak to
Hell Burner.
- Once both Daisoujou and Hell Biker are down, you can access and complete
the Second Kalpa.
- A spirit merchant on B2 (in the northeast sealed room) offers to sell
you a demon for 30 grand, a Nue with the following skills: Prayer, Me Patra,
Mutudi, Posumudi, Paraladi, Petradi, Samrecarm, Mana Refill.
- The area with the (semi-)invisible walls on B3 is split into two sections
that are not directly connected (accessed from the two holes above). The
northern section is the one where you'll find the Moon Key.
- Exploring the cursed area on B2 at this point will net you 250 000 cash.
Moving in a cursed area deals 50% cHP damage to your party at the same
high pace as damage floors, and there's nothing you can do to stop it.
As if that wasn't bad enough, the enemies you encounter in this area
are among the toughest enemies in the game. I suggest giving it a shot
after the prison, since you can level up nicely there. Anyway, it's
really not all that bad, so long as you're not caught at low HP (<300).
No need to heal yourself constantly. That's just a waste. Keep your eye
on the radar, and don't start healing yourself until the radar goes red.
It could be a slow encounter, though, so even if it's red, it could take
a while before you actually get into a battle. Not sure if Estoma makes
any difference, since the enemies are higher level than you.

        Kabukichou Prison

- Grab a Raijuu for Lightoma if you didn't buy the Pisaca in the 1st Kalpa
(you really should, though). Light Balls certainly work too.

        Ikebukuro Tunnel

- Fighting the four Onis is optional, but does net you the Murakumo
magatama.

        Asakusa

- If you triggered the scene with the Four Horsemen at the beginning of
the Third Kalpa, the White Rider will now start appearing near any main
terminal. You might not be able to save before the fight, so be prepared.
God's Bow causes Instant Death (Expel-type). Don't bother killing the
Virtues, since he'll quickly just replace them with new ones. They mostly
use Rakunda, sometimes Makarakarn. You can drain their MP or you can just
keep casting Dekunda.
- Use a video guide for Puzzle Boy. It's incredibly hard, and you can't
save your progress.

        Obelisk

- One of the longest dungeons in the game. Afterwards, you can fight two
optional bosses: Black Rider at the Medical Center (to unlock the Third
Kalpa) and Mara at Shibuya (to obtain Muspell).
- Mara has Diarahan. You can either drain all his MP or just debuff him
to the point that you can take him out in a single round.

        Third Kalpa

- This dungeon features stat-check doors that can only be opened if the
Demi-Fiend's Strength, Magic, or Luck is high enough (~10-20). The Strength
area is west, Magic area east, and Luck area north.
- On B1, there are three doors that can only be opened if you have a
specific 'alignment,' which is determined by the types of Magatama you've
mastered. The alignments are light, dark, and neutral. Each of these rooms
holds a shady broker selling something.
 - Dark (Strength): Preta with Megido, Megidola, Megidolaon, Mediarahan,
 Samrecarm, Tetrakarn, Makarakarn, Recarmdra - 150 000 Mc.
 - Light (Magic): Lv50 Arahabaki with Drain Attack, Tetrakarn, Makarakarn,
 Tetraja, Rakukaja, Sukukaja, Dekaja, Dekunda - 70 000 Mc.
 - Neutral (Luck): Deathstone - 100 000 Mc
- On B2, you'll start a mini-game, where Dante/Raidou chases you around
while you activate switches that open the door to the next level. It's
nothing particularly demanding. Once it's done, have the nurses on B4
warp you out, so you can save before the boss.
- You can pick up Black Frost on B2 later once you've fought him at the
prison.

        Yoyogi Park

- The chain rate is really high here. Good place for xp (and money).
Nothing changes about the encounters after the boss despite what the
dialog might suggest.
- If you still have money left over after filling out the Compendium,
use it for playing the Lottery. While you *could* save when you're at
9 tickets and then reload until you get an Incense, you should get some
Balm of Rising as well.
- After the events here, you can fight Harlot at the west plaza and
Black Frost at Kabukichou Prison.

        Amala Temple

- Aciel has a very non-PC move that leaves your whole party at 1 HP.
While there's no way to prevent that, you *can* (and pretty much need
to) protect yourself from the follow-up attack (just a regular, physical
attack) by using an Attack Mirror. You'll know it's time to use one
when he spends an entire round casting Mana Drain.
- Albion has four goons, each of whom is able to revive Albion should
he fall before the goons, whereas Albion will bring back the goons if
all four of them go down. Draining their MP won't stop this.

        Yuurakuchou Tunnel

- Trumpeter is a tricky one. He alternates between Holy Melody, which
fully heals whoever has the lowest proportional HP, and Evil Melody,
which instantly kills whoever has the lowest proportional HP (except
Trumpeter himself). Use a demon with a physical skill (such as Wu Kong)
to draw in Evil Melody, then bring them back with a Balm of Rising.
Someone else can take Holy Melody (such as the MC).
- An NPC here asks you to give him a demon to help him dig a tunnel.
You won't be getting the demon back, and the demon needs to have high
enough Str (20+). Once the tunnel is done (after 10 or so lunar cycles),
you can choose two of the four treasures at the end. Choose 2 and 4.
You'll get the Kimon Stone either way.

   2 3     | 2: 10 000 mc      3: Sapphire
   1 4     | 1: Kimon Stone    4: Great Chakra

- Use the Kimon Stone to fight Bishamonten at the temple near Asakusa.
This will also unlock his fusion.

        Fourth Kalpa

- There's a small, cursed area at the beginning. Better explore it after
the boss when the curse is gone.
- A spirit merchant on 1F is selling a demon for 50 000 macca, a Lv60
Mothman with Maragidyne, Mabufudyne, Maziodyne, Mazandyne, Mahamaon,
Mamudoon, Megidolaon, Mana Refill.
- The portal on B1 can send you to four different locations depending
on the Kagutsuchi phase. The map is unavailable in each of these areas.
  1\3\5\7 | Road to Hell
      4\8 | Hell's Vault
      2\6 | Hell's Maze (flags that unlock Sakahagi and Futomimi)
        0 | Hell's Hall (boss)

- Beelzebub's Death Flies causes instant death and targets your whole
party. If your (whole) party isn't immune to Death, bring a bunch of
Tetraja Rocks.

        Fifth Kalpa

- The 5th Kalpa is available as soon as you've completed the 4th one, but
you do have to jump through some event flag hoops to get in.
- The item sphere in the mini-game will sometimes give you a Bead of Life.
- The 5th Kalpa also features stat-check doors, but this time they check
the stats of your demons. There are also a few doors that require a specific
demon (Black Frost, Beelzebub F, Metatron)
- One of the doors asks for the demon who has "been with you the longest."
This would be the Pixie, who was the first demon to join you. If you send
the Pixie's descendant through the door, the demon will transform into a
Lv80 Pixie with 30 in all stats and the following five skills: Maziodyne,
Megidolaon, Mediarahan, Samrecarm, Endure. I recommend you pass. There's
nothing else in the room.
- A spirit merchant on B5 (beyond the Metatron door) will sell you a
Girimehkala with the following skills: Binding Cry, Chaos Blade, Might,
Bright Might, Dark Might, Attack All, Focus, Pierce. 200 000 Macca.
- You'll fight Metatron on B5.
- Once you take the Lift to the Abyss on B6, you will be locked on to the
True Demon Ending regardless of any of your prior ending-related choices.
Getting the TDE ending sequence does not have a Trophy nor is it required
for the all endings Trophy. Completing the Fifth Kalpa is, however, required
to unlock Marogare's Pierce, without which you can't get the Magatama master
Trophy.

        Diet Building

- You'll fight Surt almost right away, so better head straight to the
save point.
- Samael is one of those bosses where Prayer would really come in handy,
but you can still manage without it.

        Tower of Kagutsuchi

- Trophy note: One more time: You *must* complete the Fifth Kalpa before
entering the final dungeon or you won't be able to master Marogare.
- After completing the Diet Building and fusing the bosses you fought
there, your Compendium should be 99% complete. Only Thor remains at that
point. You'll fight him on 418F.
- Take the back entrance to the Obelisk to find the Chakra Elixir, an
infinite-use Chakra Drop. You can only use it during battle, though.
- The final dungeon features no fewer than three main terminals. It's
just for convenience, though, and not because the dungeon is massively
larger than any previous one.
- You'll face Ahriman on 223F. This is one of the hardest bosses in the
game. He can deal ~400 pod to your whole party with Apocalypse and ~300
with Tentacle.
- The remaining two Reason bosses can be fought in any order, as they're
not in your direct path leading up.
- You can fight Noah on 329F. He's not hard, but the battle can last for
30 minutes, since you can only use magic of a certain element each round.
- The last main terminal is on 402F, where you'll also find a shop, a
Cathedral and a Fountain of Healing.
- 418F is a lovely warp maze, for which you really should seek out some
graphical assistance.
- You can fight Baal Avatar on 462F. Only demons immune to Curse are
viable when fighting her.
- You can get the Soul-Return if you navigate through the area with trap
floors on the west side of 431F without falling (reached by falling down
from 444F). Unless you're using a map, don't even bother. The Soul-Return
is an infinte-use revival item, but you should already have plenty of Balms
of Rising from Incense farming.
- After beating the game, you'll be given the option of creating a New Game+
save file. On New Game+:
 × You get a slight stat boost depending on which jacket you choose.
 × The Demon Compendium carries over and becomes available immediately.
 Additionally, summoning is no longer restricted by level.

        Bandou Shrine

- Not a big dungeon at all, but there are a lot of split paths, and you're
denied an in-game map, so it can be a bit confusing. There are four bosses,
triggered by examining the four pillars.
- If he has enough turns, Bishamon will use a Focused normal attack on
any character that happens to get shocked by his Thunder spells. It
could easily do more than 300 pod. He uses both Tarukaja and Makakaja a
lot, so don't bother with War Cry. Just use Dekaja to bring him back down
to neutral while also keeping your defense up with Rakukaja.


  --------------------------------------------------------------------------

                               Fusion List                          A02


  P | Physical       E | Expel / Light       W | Weak (1,5x damage)
  F | Fire           D | Death / Dark        R | Resistant (0,5x damage)
  I | Ice            C | Curse               I | Immune
  T | Elec           N | Nerve               A | Absorb
  O | Force          M | Mind                E | Repel

   *: Locked until defeated as a boss
   ¤: Evolves


     Deity     Lv  PFITOEDCNM
 Horus         38 |R    EW   |  Mg Uzume + Av Makami / Wg Valkyrie
 Atavaka       47 |     EE WW|  Fu Dionysus + Dv Power
 Amaterasu     56 | I   II   |  Av Yatagarasu + Ks Mikazuchi + Mg Uzume
 Odin          65 |  I W     |  Wg Ganesha + Av Barong / Beiji-Weng + Dominion
 Mithra        78 |E W  II   |* Fu Wu Kong + Ty Aciel / Beiji Weng + TyAbaddon
 Vishnu        93 |RRRRREIRRR|  Fu Shiva + Mg Scathach / Dv Throne / TyAbaddon

     Megami    Lv  PFITOEDCNM
 Uzume         18 |   WII    |  Fa High Pixie + Dv Angel
 Sarasvati     30 | W     III|  Kikuri + Dv Angel
 Sati          48¤| AW  E    |  Kikuri + Dv Virtue / Ho Unicorn + Fa Troll
 Laksmi        54 |    WE III|  De Atavaka + Dv Dominion
 Scathach      64¤|   WII I  |  La Parvati + Dv Dominion

     Fury      Lv  PFITOEDCNM
 Dionysus      44 | IW  II   |  La Kikuri-Hime + Br Shikigami
 Wu Kong       54 |I    II   |  Ge Hanuman Lv50
 Beiji-Weng    61 |RW   II   |  De Atavaka + Fl Ose
 Shiva         95 |RRRRRIIRRR|  Fe Rangda + Av Barong

     Lady      Lv  PFITOEDCNM
 Kikuri-Hime   24 | W   I  II|  Ho Shiisaa + Fe Datsue-Ba / Mg Uzume + Hua Po
 Kushinada     41 |     EW   |   + El Erthys
 Parvati       57 | AW  E    |  Mg Sati Lv52
 Kali          67 | IW  IE   |
 Skadi         74 |   WII I  |* Mg Scathach Lv69

     Kishin    Lv  PFITOEDCNM
 Minakata      17 | W E I  W |  Br Shikigami + Nt Lilim
 Zouchou       27 |    WI II |   + El Erthys
 Koumoku       33 |   WEI    |
 Okuninushi    39 |     EI   |
 Mikazuchi     45 |   EWI    |
 Jikoku        52 | WE  I    |
 Futomimi      63 |R    IIIII|@ (req. 4th Kalpa Hell's Maze event)
 Bishamon      72 | EW  I    |*
 Thor          76 |   A I WW |* La Skadi + Nt Nyx / Fe Rangda \ Mithra+Fuu-Ki

     Holy      Lv  PFITOEDCNM
 Shiisaa       13 | W A I    |  Yo Apsaras + Fa Pixie
 Unicorn       21 |   W I I I|  Yo Apsaras + Fa Pyro Jack
 Senri         27 |   WAI    |  Bs Nekomata Lv22
 Feng Huang    36 |  WA I    |   + El Flaemis
 Baihu         43 | WI  I    |
 Chimera       55 | A   I  WW|

     Element   Lv  PFITOEDCNM
 Erthys         7 |    WIIr  |  2x Jirae / Rag's shop
 Aeros         11 | RRRRII  r|  2x Fairy / Rag's shop
 Aquans        15 | WE  II r |  2x Youma / Rag's shop
 Flaemis       20 | AW  II  i|  2x Holy  / Rag's shop

     Mitama    Lv  PFITOEDCNM
 Ara Mitama    25 | RRRRIIIII|  El Aeros  + El Flaemis / Rag's shop
 Nigi Mitama   29 | RRRRIIIII|  El Erthys + El Aeros   / Rag's shop
 Kushi Mitama  32 | RRRRIIIII|  El Erthys + El Flaemis / Rag's shop
 Saki Mitama   35 | RRRRIIIII|  El Aquans + El Flaemis / Rag's shop

     Youma     Lv  PFITOEDCNM
 Apsaras        8 | W A     r|  Fa Pixie + Ji Kodama / Wi Zhen
 Isora         14 | WR       |  Fa High Pixie + Ji Hua Po
 Koppa         19¤|    I  W  |  Fa High Pixie + Fl Forneus
 Dis           23¤| A        |   + El Aeros / Aquans
 Karasu        28¤|    E  W  |  Yo Koppa Lv24
 Onkot         37¤|R      WW |
 Jinn          44¤|    A   W |
 Purski        48¤|   WII    |
 Efreet        52 | AW       |  Yo Jinn Lv48

     Fairy     Lv  PFITOEDCNM
 Pixie          2¤|   R      |
 Jack Frost     7 | WA       |   + El Erthys / Aquans
 High Pixie    10¤|   R      |  Fa Pixie Lv6
 Pyro Jack     19 | AW       |
 Kelpie        26 |  R W   i |
 Troll         38 |  A      W|
 Setanta       43¤|    E  wW |
 Oberon        46 |R      W  |
 Titania       57 | RRRREE   |

     Divine    Lv  PFITOEDCNM
 Angel         11 |    WEW   |  Fa Pixie + Bs Inugami
 Archangel     18 |  W  EW   |  Yo Apsaras + Ho Shiisaa
 Principality  28 |     EW  W|   + El Aquans / Flaemis
 Power         33 |     EW W |
 Virtue        41 |    WEW   |
 Dominion      50 |     EWW  |
 Throne        64¤| AW  EW   |

     Fallen    Lv  PFITOEDCNM
 Forneus       20 |  AW  I   |  Yo Isora + Bs Inugami / NtLilim + Sn Nozuchi
 Eligor        29 |R  W  I   |   + El Aeros / Flaemis
 Berith        37 |RAW   I   |
 Ose           45 |      I W |
 Decarabia     58 | RRRR I   |
 Flauros       68 |      E W |

     Snake     Lv  PFITOEDCNM
 Nozuchi       14¤|   WA     |  Yo Apsaras + Foul / Fa Pixie + Nt Lilim
 Naga          28¤| W A      |   + El Aquans / Flaemis
 Mizuchi       34¤| WIA  I   |
 Raja Naga     37 |Rw A      |  Sn Naga Lv32
 Quetzalcoatl  55 |R IW      |
 Yurlungur     66 | IIII  WWW|

     Beast     Lv  PFITOEDCNM
 Inugami       13¤| I  W I   |  Br Shikigami + Fe Datsue-Ba
 Nekomata      18¤|   WA     |   + El Aeros / Flaemis
 Badb Catha    23 |R  W      |
 Orthrus       34 | AW       |
 Sparna        54¤|    E  III|
 Cerberus      61 |REW       |

     Jirae     Lv  PFITOEDCNM
 Kodama         3 | W  R     |
 Hua Po         5 | RW       |
 Sudama        13 | W  R     |  Yo Apsaras + Ha Preta
 Sarutahiko    35 |     II W |   + El Erthys / Aeros
 Titan         49 |   WI     |
 Gogmagog      55¤|IWI   I   |

     Brute     Lv  PFITOEDCNM
 Shikigami      4 | W E   r  |  Ha Preta + Fo Will o' Wisp
 Momunofu      20 |R      WWW|  Yo Apsaras + Fe Datsue-Ba
 Oni           25 |R       W |   + El Erthys / Aquans / Flaemis
 Ikusa         44 |    W   I |
 Shiki-Ouji    54 |IW   EE   |
 Kin-Ki        59 |R      W  |*
 Sui-Ki        62 | WI   I   |*
 Fuu-Ki        66 |    I I   |*
 Ongyou-Ki     81 |I    WII I|* Br Kin-Ki + Sui-Ki + Fuu-Ki

     Femme     Lv  PFITOEDCNM
 Datsue-Ba      7 |   W    II|  Ji Kodama + Fo Will o' Wisp
 Taraka        20 |  W     I |   + El Erthys / Aquans / Flaemis
 Shikome       32 | W    rIIR|
 Yaksini       43 |  iWI     |
 Dakini        52 | RW       |
 Clotho        58 |     II   |* Ho Chimera + Br Shiki-Ouji / Ks Jikoku + NtLoa
 Lachesis      63 |       III|*
 Atropos       67 |     II  I|*
 Rangda        72 |E  W      |

     Vile      Lv  PFITOEDCNM
 Arahabaki     30 |IWEWWIIWWW|  Br Momunofu Lv24
 Baphomet      33 |     WE   |  Ji Hua Po + Ha Chatterskull
 Pazuzu        45 |  W i I   |  Fl Eligor + Fo Phantom
 Girimehkala   58 |E     I   |* Ho Chimera + Ge Kurama + Vile /Oberon+Ose+Vl
 Tao Tie       65 |      IW  |  Dv Throne + Ks Jikoku / Fl Decarabia / Ty Loki
 Samael        73 |e  W EE   |* Mg Sati + Ho Chimera (/ Decarabia) + Vile
 Mada          83 |A     IW  |* De Odin + Nt Lilith / De Mithra + Nt Nyx

     Tyrant    Lv  PFITOEDCNM
 Loki          52 |RRRRR  RRR|  Vl Arahabaki + Fu Dionysus
 Abaddon       69¤| RRRRIE   |  Me Sati + Ra Gurr
 Surt          74 | AW  RIRII|* Ra Gurr + De Mithra / Ks Thor \ Shiva + Pazuzu
 Aciel         77 | RRRRIE   |* Ty Abaddon Lv74
 Beelzebub H   84 |R RRREEIII|* Fu Shiva + Vl Tao Tie / Ra Gurr
 Mot           91 |   W IIIII|* Fu Shiva + Vl Samael / Mada
 Beelzebub F   95 |R RRREEIII|* Ty Beelzebub H Lv86

     Night     Lv  PFITOEDCNM
 Lilim          8¤|  WI      |  Fa Pixie + Br Shikigami
 Fomor         18 |  IW      |  Dv Angel + Ji Hua Po
 Incubus       25 |    W    I|   + El Aeros
 Succubus      37 |     W   I|  Yo Dis + Sn Mizuchi
 Kaiwan        47 | RRRRwI   |
 Loa           53 |     WIII |
 Queen Mab     56 | RRRR     |  Fa High Pixie Lv16
 Black Frost   66 |REA  IEiii|@ (req. 3rd Kalpa B2 event)
 Nyx           70 | RRRR     |
 Lilith        80 | RRRRII   |  Nt Lilim Lv12

     Wilder    Lv  PFITOEDCNM
 Zhen           6 | W    IRRR|  Ji Kodama + Fe Datsue-Ba
 Bicorn        15 |   W  IRRR|   + El Aquans / Flaemis
 Raijuu        25 |   AW I   |
 Nue           31 | WI   I   |
 Mothman       43 | I W  I   |
 Hresvelgr     75 |rWEe  I   |

     Haunt     Lv  PFITOEDCNM
 Preta          4 | WWWWWI   |  Fa Pixie + Fo Will o' Wisp
 Choronzon     11 |RA  WWI   |   + El Aeros
 Yaka          17 |  W  WI   |
 Chatterskull  20 | A   WIW  |  Fa Pyro Jack + Fo Blob
 Pisaca        28 | W    II I|
 Legion        49 |r  W WE   |
 Rakshasa      63 |   W WE   |

     Foul      Lv  PFITOEDCNM
 Will o' Wisp   1 |RWWWWWI   |
 Slime          6 |RWwwwWI   |  Br Shikigami + Ha Preta
 Mou-Ryou       7 |     WI   |   + El Aquans
 Blob          16 |RwWwwWI   |  Ji Hua Po + Nt Lilim
 Black Ooze    28 |RwwWwWI   |
 Phantom       42 |R   WWI   |
 Sakahagi      45 |   iiIIIII|@ (req. 4th Kalpa - Hell's Maze event)
 Shadow        52 |R   WWI   |

     Seraph    Lv  PFITOEDCNM
 Uriel         73 | I   E    |* Dv Throne Lv68
 Raphael       84 | I  IE    |* Se Uriel + Dv Dominion
 Gabriel       87 | I IIE    |* Se Raphael + Dv Throne
 Michael       90 | IIIIE    |  Uriel + Raphael + Gabriel
 Metatron      95 |RR RRIIIII|* Michael + Dv + Tyrant

     Wargod    Lv  PFITOEDCNM
 Valkyrie      33 | A   I    |  Yo Dis Lv27
 Ganesha       58 |  IWII    |  Yo Purski Lv53

     Genma     Lv  PFITOEDCNM
 Kurama        38 |    AI    |  Yo Karasu Lv33
 Hanuman       46¤|R    I    |  Yo Onkot Lv42
 Cu Chulainn   52 |    EI i  |  Fa Setanta Lv48

     Dragon    Lv  PFITOEDCNM
 Gui Xian      24 |  AW E    |  Sn Nozuchi Lv18
 Long          44 | WA  I    |  Sn Mizuchi Lv38

     Avatar    Lv  PFITOEDCNM
 Makami        22 | I   E    |  Bs Inugami Lv17
 Cai-Zhi       26 |  I  I WWW|  La Kikuri-Hime + Ho Unicorn
 Yatagarasu    46 |    EE    |  La Kikurihime + Ho Senri / DeHorus + Inugami
 Barong        60 |   A Ew   |  Bs Sparna + De Horus / Fu Dionysus

     Avian     Lv  PFITOEDCNM
 Garuda        63 |     EWII |  Bs Sparna Lv58

     Raptor    Lv  PFITOEDCNM
 Gurr          63 |     WE II|  La Kikuri-Hime + Ji Titan + Tyrant

     Entity    Lv  PFITOEDCNM
 Albion        64 |I I  I    |* Ji Gogmagog Lv60

     Fiend     Lv  PFITOEDCNM
 Matador       30 |    IIIIII|* (Youma)  [1~4/8] (Fa+Ji)
 Daisoujou     37 |     EEAIA|* (Night)  [5~8/8] (Fa+Br)
 Hell Biker    42 | I  AIIIII|* (Fairy)  [4~7/8] (Br+Ji)
 White Rider   52 | I   IIIII|* (Youma)  [New]
 Red Rider     55 |   IIIIIII|* (Fairy)  [New]
 Black Rider   61 |  A  IIIII|* (Night)  [New]
 Pale Rider    63 |  I  IIIII|* (Tyrant) [New]   (Vl+Fu)
 The Harlot    69 |E  A IIIII|* (Tyrant) [4/8]
 Trumpeter     77 |     IIIII|* (Tyrant) [Full]
 Dante         80 |RRRRRIIIII|@ (5th Kalpa event)
 Raidou        80 |RRRRRIIIII|@ (5th Kalpa event)


  --------------------------------------------------------------------------

                                Skill List                          A03


   Deity      Lv  PFITOEDCNM               Fury       Lv  PFITOEDCNM
Horus         38 |R    EW   |           Dionysus      44 | IW  II   |
   - Watchful       40 Dekunda             - Maragion       46 Dismal Tune
   - Mahama         41 Liftoma             - Void Fire      47 Tempest
  39 Mana Gain      42 Mediarama          45 Wine Party     48 Maragidyne
       26 600       43 Violet Flash            31 200

              Lv  PFITOEDCNM            Qitian DashengLv  PFITOEDCNM
Atavaka       47 |     EE WW|           Wu Kong       54 |I    II   |
   - Might          49 Binding Cry        55 Hassouhappa    57 Attack All
   - Mighty Gust    50 Retaliate          56 Dark Pledge    58 Avenge
  48 Endure         51 Chaos Blade             39 600
       33 600                           Beidou XingjunLv  PFITOEDCNM
              Lv  PFITOEDCNM            Beiji-Weng    61 |RW   II   |
Amaterasu     56 | I   II   |              - Mana Aid       62 Hell Gaze
   - Tetrakarn      58 Debilitate          - Stasis Blade   63 Wooing
   - Prominence     59 Fire Repel          - Thunderclap    64 Mamudoon
  57 Godly Light    60 Prayer                  46 000       65 Holy Wrath
       41 400
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Odin          65 |  I W     |           Shiva         95 |RRRRRIIRRR|
   - Bufudyne       67 Makajamaon          - Victory Cry    96 Bolt Storm
   - Agidyne        68 Seduce              - Hassouhappa    97 Avenge
  66 Deathbound     69 Mabufudyne          - Allure         98 Megidolaon
       50 000       70 Maragidyne              91 100       99 Phys Drain
   
              Lv  PFITOEDCNM               Kishin     Lv  PFITOEDCNM
Mithra        78 |L W  II   |           Take-Minakata 17 | W E I  W |
   - Debilitate     80 Holy Wrath          - Dark Might     18 Intimidate
   - Megidola       81 Fog Breath          - Mazio          19 Stun Gaze
   - Mamudoon       82 Mahamaon            - Zionga         20 Dekaja
  79 Death Pact     83 Mana Surge         18 Makajam        21 Focus
       63 800                                    9600
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Vishnu        93 |RRRRREIRRR|           Zouchouten    27 |    WIrII |
   - Holy Wrath     95 Hades Blast         - Brutal Slash   28 Detain
   - Hell Gaze      96 Radiance            - Agilao         29 Hamaon
  94 Prominence     97 Repel Phys          - Mahama         30 Anti-Death
       88 400                                  14 500       31 Might
   Holy       Lv  PFITOEDCNM
Shiisaa       13 | W A I    |                         Lv  PFITOEDCNM
   - Shock          15 Brainwash        Koumoku       33 |   WEI    |
   - Feral Claw     16 Stone Bite          - Mighty Gust    35 Beseech
  14 War Cry        17 Counter             - Mazanma        36 Mana Bonus
         6800       18 Anti-Fire          34 Life Gain      37 Tetraja
                                               18 000
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Unicorn       21 |   W I I I|           Okuninushi    39 |     EI   |
   - Rakukaja       23 Stun Bite           - Chaos Blade    41 Agidyne
   - Mabufu         24 Tetraja             - Mamudo         42 Makajamon
   - Media          25 Me Patra           40 Wooing         43 Beckon Call
  22 Life Refill    26 Diarama                 21 700
       10 100                                         Lv  PFITOEDCNM
              Lv  PFITOEDCNM            Take-Mikazuchi45 |   EWI    |
Senri         27 |   WAI    |              - Ziodyne        47 Dark Sword
  28 Mazanma        30 Stone Hunt          - Shock          48 Mana Refill
  29 Lucky Find     31 Drain Attack       46 Arbitration    49 Mazionga
       14 500                                  25 900
Zhuque        Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Feng Huang    36 |  WA I    |           Jikoku        52 | WE  I    |
   - Liftoma        37 Recarm              - Stasis Blade   54 Bufudyne
   - Wing Buffet    38 Arbitration         - Diarahan       55 Dark Pledge
   - Fire Breath    39 Mazionga           53 Dekunda        56 Mazandyne
       18 000       40 Life Aid                31 200       57 Bolt Storm

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Baihu         43 | WI  I    |           Futomimi      63 |R    IIIII|
   - Life Aid       44 Might               - Focus           - Lunge
   - Stone Bite     45 Beseech             - War Cry        64 Might
   - Ice Breath     46 Focus               - Mute Gaze      65 Life Surge
       22 400       47 Bufudyne                43 200       66 Mana Surge

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Chimera       55 | A   I  WW|           Bishamonten   72 | EW  I    |
   - Fire Breath    56 Iron Claw           - Thunderclap    74 Fire Boost
   - Fire Boost     57 Kidnap              - Attack All     75 Detain
   - War Cry        58 Kamikaze           73 Prominence     76 Endure
       31 200       59 Sonic Wave              49 000       77 Hassouhappa

                                                      Lv  PFITOEDCNM
                                        Thor          76 | e A I WW |
                                           - Avenge         77 Mediarahan
                                           - Ziodyne        78 Maziodyne
                                           - Hades Blast    79 Stasis Blade
                                               53 000       80 Fire Repel

   Megami     Lv  PFITOEDCNM               Lady       Lv  PFITOEDCNM
Ame-no-Uzume  18 |   WII    |           Kikuri-Hime   24 | W   I  II|
   - Media          20 Seduce              - Diarama        26 Posumudi
   - Mazan          21 Petradi             - Sexy Gaze      27 Me Patra
  19 Hama           22 Life Bonus         25 Maiden Plea    28 Recarm
       10 500       23 Mana Refill             15 600
                                                      Lv  PFITOEDCNM
              Lv  PFITOEDCNM            Kushinada     41 |     EW   |
Sarasvati     30 | W     III|              - Mediarama      42 Maragion
   - Mute Gaze      32 Seduce              - Nag            43 Paraladi
   - Mana Refill    33 Mazanma             - Toxic Sting    44 Lucky Find
  31 Recarm         34 Force Boost             26 600       45 Beseech
       16 800
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Sati          48 | AW  E    |           Parvati       57 | AW  E    |
   - Agidyne        49 Maragidyne         58 Mediarama      60 Thunderclap
   - Recarm         50 Makatora           59 Tetrakarn      61 Radiance
   - Sexy Gaze      51 Pester                 39 600
       28 800       52 Allure

Laksmi        Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Lakshmi       54 |    WE III|           Kali          67 | IW  IE   |
   - Mediarahan     56 Stone Gaze          - Tentarafoo     69 Fog Breath
   - Seduce         57 Mana Surge          - Deathbound     70 Life Surge
  55 Mana Aid       58 Samrecarm          68 Avenge         71 Dark Sword
       33 600       59 Recarmdra               49 000

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Scathach      64 |   WII I  |           Skadi         74 |   WII I  |
   - Might          66 Dark Pledge        75 Makajamon      78 Elec Repel
   - Mazandyne      67 Thunderclap        77 Makakaja       79 Earthquake
  65 Force Repel    68 Mana Aid                56 100
       47 000       69 Wind Cutter

   Element    Lv  PFITOEDCNM               Mitama     Lv  PFITOEDCNM
Erthys         7 |    WIIr  |           Ara Mitama    25 | RRRRIIIII|
   - Zio             9 Anti-Curse          - Tarukaja       26 Life Aid
   - Patra          10 Arbitration         - Bright Might   27 Life Refill
   8 Rakukaja       11 Mazio               - Analyze        28 Counter
         3900                                  13 500       29 Lunge

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Aeros         11 | RRRRII  r|           Nigi Mitama   29 | RRRRIIIII|
   - Dia            13 Marin Karin         - Rakunda        30 Fire Boost
   - Zio            14 Anti-Mind           - Persuade       31 Ice Boost
  12 Lullaby        15 Toxic Sting         - Analyze        32 Elec Boost
         5100                                  15 600       33 Force Boost

              Lv  PFITOEDCNM            Kusi          Lv  PFITOEDCNM
Aquans        15 | WE  II r |           Kushi Mitama  32 | RRRRIIIII|
   - Sukukaja       17 Anti-Nerve          - Sukukaja       33 Anti-Force
   - Anti-Expel     18 Life Bonus          - Dekaja         34 Anti-Ice
  16 Mabufu         19 Bufula              - Analyze        35 Anti-Elec
         6400                                  17 400       36 Anti-Fire

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Flaemis       20 | AW  II  i|           Saki Mitama   35 | RRRRIIIII|
   - Maragi         22 Media               - Dormina        36 Mazanma
   - Bright Might   23 Void Mind           - Trade          37 Mediarama
  21 Makakaja       24 Agilao              - Analyze        38 Mazionga
         8400                                  19 200       39 Tetrakarn

   Youma      Lv  PFITOEDCNM               Fairy      Lv  PFITOEDCNM
Apsaras        8 | W A     r|           Pixie          2 |   R      |
   - Lullaby         9 Mazio               - Dia             4 Rakunda
   - Seduce         10 Anti-Mind           - Zio             5 Posumudi
   - Mutudi         11 Makajam             3 Seduce          6 Wing Buffet
         3900       12 Dormina                   2400
                                                      Lv  PFITOEDCNM
              Lv  PFITOEDCNM            Jack Frost     7 | WA       |
Isora         14 | WR       |              - Bufu            8 Mabufu
   - Analyze        16 Lullaby             - Gonnection[sic] 9 Trade
   - Venom Bite     17 Ice Breath          - Dark Might     10 Ice Breath
  15 Kidnap         18 Media                     3600       11 Life Refill
         5700
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Koppa Tengu   19 |    I  W  |           High Pixie    10 |   R      |
   - Wing Buffet    21 Shibaboo            - Zio            12 Me Patra
   - Tarukaja       22 Makatora            - Wing Buffet    13 Pester
  20 Watchful       23 Kamikaze           11 Paraladi       14 Lucky Find
         8000       24 Zanma                     4500       15 Trafuri

              Lv  PFITOEDCNM            Pyro Jack     Lv  PFITOEDCNM
Dis           23 | A        |           Jack-o'Lantern19 | AW       |
   - Tetraja        24 Diarama             - Agi            20 Stun Gaze
   - Agilao         25 Stone Gaze          - Maragi         21 Lunge
   - Makajam        26 Makatora            - Nag            22 Agilao
       11 000       27 Me Patra                  7600       23 Anti-Ice

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Karasu Tengu  28 |    E  W  |           Kelpie        26 |  R W   i |
   - Wing Buffet    30 Connection          - Pulinpa        27 Stun Bite
   - Tarukaja       31 Mahama              - Arbitration    28 Void Nerve
  29 Mana Gain      32 Might               - Paraladi       29 Marin Karin
       13 500       33 Tornado                 10 500       30 Diarama

Onkot         Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Ongkhot       37 |R      WW |           Troll         38 |  A      W|
   - Might          39 Brutal Slash        - Begging        40 Berserk
   - Berserk        40 Stone Hunt          - Mutudi         41 Life Gain
   - Tarukaja       41 Sukukaja           39 Mabufula       42 Lightoma
  38 Tetrakarn      42 Last Resort             16 800       43 Diarahan
       18 600
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Jinn          44 |    A   W |           Setanta       43 |    E  wW |
   - Force Boost    45 Diarama             - Estoma         45 Taunt
   - Zandyne        46 Kamikaze            - Guillotine     46 Void Curse
   - Mazanma        47 Flatter             - Sukukaja       47 Wooing
       23 100       48 Taunt              44 Retaliate      48 Tempest
                                               22 400
Purski        Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Pulukishi     48 |   WII    |           Oberon        46 |R      W  |
   - Binding Cry    50 Panic Voice         - Heat Wave      48 Diarahan
   - Watchful       51 Force Boost         - Wooing         49 Tornado
   - Scout          52 Chaos Blade         - Mediarama      50 Bufudyne
  49 Stasis Blade   53 Mazandyne          47 Makarakarn     51 Ziodyne
       25 900                                  21 700
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Efreet        52 | AW       |           Titania       57 | RRRREE   |
   - Agidyne        54 Mana Refill         - Glacial Blast  59 Pulinpa
   - Taunt          55 Maragidyne          - Pester         60 Charisma
  53 Makakaja       56 Beckon Call        58 Mediarahan     61 Mana Surge
       28 800       57 Prominence              29 600       62 Prayer

   Divine  Lv  PFITOEDCNM                  Fallen     Lv  PFITOEDCNM
Angel         11 |    WEW   |           Forneus       20 |  AW  I   |
   - Dia            13 Patra               - Stun Bite      22 Loan
   - Hama           14 Petradi             - Riberama       23 Fog Breath
  12 Detain         15 Stun Needle        21 Bufula         24 Anti-Elec
         4800       16 Life Aid                  8000       25 Mabufula

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Archangel     18 |  W  EW   |           Eligor        29 |R  W  I   |
   - Tarukaja       20 Estoma              - Hell Thrust    31 Berserk
   - Mighty Gust    21 Wing Buffet         - Rakukaja       32 Riberama
  19 Hama           22 Persuade            - Dark Might     33 Intimidate
         7200       23 Diarama            30 Mudo           34 Stone Gaze
                                               12 000
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Principality  28 |     EW  W|           Berith        37 |RAW   I   |
   - Bright Might   29 Diarama             - Mudo           39 Maragion
   - Zanma          30 Mana Bonus          - Kidnap         40 Dismal Tune
   - Gonnection[sic]31 Hamaon              - Heat Wave      41 Fire Boost
       10 100       32 Heat Wave          38 Dekaja         42 Hellfire
                                               16 200
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Power         33 |     EW w |           Ose           45 |      I W |
   - Dark Might     34 Guillotine          - Rakukaja       47 Dekunda
   - Brainwash      35 Mahama              - War Cry        48 Threaten
   - Tarukaja       36 Hamaon              - Blight         49 Focus
       14 000       37 Void Nerve         46 Dekaja         50 Makarakarn
                                               21 100
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Virtue        41 |    WEW   |           Decarabia     58 | RRRR I   |
   - Mahama         42 Arid Needle         - Analyze        60 Hell Gaze
   - Detain         43 Makarakarn          - Haggle         61 Eternal Rest
   - Mediarama      44 Mazionga            - Tetrakarn      62 Trafuri
       18 600       45 Thunderclap        59 Sukukaja       63 Megido
                                               30 400
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Dominion      50 |     EWW  |           Flauros       68 |      E W |
   - Diarahan       52 Persuade            - Iron Claw      70 Endure
   - Violet Flash   53 Makakaja            - Threaten       71 Hades Blast
  51 Tetrakarn      54 Makajam             - War Cry        72 Life Surge
       24 500       55 Mahamaon           69 Deathbound     73 Hassouhappa
                                               38 700
              Lv  PFITOEDCNM
Throne        64 | AW  EW   |
   - Mahamaon       65 Mediarahan
   - Prominence     66 Mute Gaze
   - Brainwash      67 Holy Wrath
       38 700       68 Debilitate

   Snake      Lv  PFITOEDCNM               Beast      Lv  PFITOEDCNM
Nozuchi       14 |   WA     |           Inugami       13 | I  W I   |
   - Lunge          16 Flatter             - Fire Breath    15 Rakunda
   - Toxic Cloud    17 Rakukaja            - Feral Bite     16 Fog Breath
  15 Counter        18 Sacrifice          14 Media          17 Panic Voice
         7200                                    6800       99 Yubiyubi
              Lv  PFITOEDCNM
Naga          28 | W A      |                         Lv  PFITOEDCNM
   - Drain Attack   29 Life Gain        Nekomata      18 |   WA     |
   - Tarukaja       30 Fog Breath          - Stun Needle    20 Feral Claw
   - Trade          31 Hell Thrust         - Marin Karin    21 Pester
       13 500       32 Zionga              - Paraladi       22 Mute Gaze
                                          19 Mana Bonus     99 Mogumogu
              Lv  PFITOEDCNM                     8400
Mizuchi       34 | WIA  I   |                         Lv  PFITOEDCNM
   - Bufula         35 Makarakarn       Badb Catha    23 |R  W      |
   - Mabufula       36 Me Patra            - Liftoma        25 Wing Buffet
   - Makakaja       37 Berserk             - Needle Rush    26 Anti-Force
       16 800       38 Fog Breath         24 Detain         27 Mana Aid
                                                 9200
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Raja Naga     37 |Rw A      |           Orthrus       34 | AW       |
   - Drain Attack   39 Shock               - Fire Breath    36 Scout
   - Tarukaja       40 Wooing              - Stun Claw      37 War Cry
  38 Counter        41 Tempest            35 Fire Boost     38 Hell Fang
       19 200       42 Void Fire               14 500

              Lv  PFITOEDCNM            Suparna       Lv  PFITOEDCNM
Quetzalcoatl  55 |R IW      |           Sparna        54 |    E  III|
   - Stone Bite     57 Ice Boost           - Zandyne        55 Mazandyne
   - Gonnection     58 Drain Ice           - Fog Breath     56 Venom Claw
   - Glacial Blast  59 Toxic Cloud         - Sukukaja       57 Stone Hunt
  56 Berserk        60 Recarmdra               31 200       58 Diarahan
       25 200
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Yurlungur     66 | IIII  WWW|           Cerberus      61 |REW       |
   - Ziodyne        67 Elec Boost          - Iron Claw      62 Retaliate
   - Rakukaja       68 Mediarahan          - Binding Cry    63 Detain
   - Bolt Storm     69 Samrecarm           - Fog Breath     64 Hellfire
       36 900       70 Wind Cutter             32 800       65 Attack All

   Jirae      Lv  PFITOEDCNM               Wilder     Lv  PFITOEDCNM
Kodama         3 | W  R     |           Zhen           6 | W    IRRR|
   - Zan             5 Lunge               - Mute Gaze       8 War Cry
   - Gonnection [sic]6 Scout               - Posumudi        9 Wing Buffet
   4 Dia             7 Anti-Force          - Zan            10 Mazan
         2600                              7 Toxic Sting    11 Void Nerve
              Lv  PFITOEDCNM                     3300
Hua Po         5 | RW       |                         Lv  PFITOEDCNM
   - Agi             7 Nag              Bicorn        15 |   W  IRRR|
   - Pester          8 Sexy Gaze           - Sukukaja       17 Bright Might
   6 Patra           9 Rakukaja            - Charm Bite     18 Anti-Nerve
         3100       10 Maragi             16 Maragi         19 Pulinpa
                                                 6100       20 Stun Gaze
              Lv  PFITOEDCNM
Sudama        13 | W  R     |                         Lv  PFITOEDCNM
   - Zan            15 Kamikaze         Raijuu        25 |   AW I   |
   - Begging        16 Makatora            - Zionga         27 Shock
  14 Mazan          17 Makakaja            - Lightoma       28 Needle Rush
         5400       18 Sukukaja           26 Feral Claw     29 Elec Boost
                                                 6100
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Sarutahiko    35 |     II W |           Nue           31 | WI   I   |
   - Berserk        37 Stone Gaze          - Stun Claw      33 Panic Voice
   - Lightoma       38 Counter             - War Cry        34 Ice Boost
  36 Haggle         39 Focus              32 Ice Breath     35 Mamudo
       15 100       40 Hell Thrust             13 000

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Titan         49 |   WI     |           Mothman       43 | I W  I   |
   - Beseech        50 Stun Gaze           - Evil Gaze      45 Panic Voice
   - Guillotine     51 Life Surge          - Stun Claw      46 Fire Breath
   - Taunt          52 Retaliate          44 Trafuri        47 Void Elec
       23 800       53 Fire Breath             19 800

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Gogmagog      55 |IWI   I   |           Hresvelgr     75 |rWEe  I   |
   - Tornado        57 Tarunda             - Mabufudyne     76 Anti-Phys
   - Berserk        58 Evil Gaze           - Ice Boost      77 Iron Claw
   - Diarama        59 Rakunda             - Wing Buffet    78 Life Refill
  56 Life Surge     60 Sukunda                 45 100       79 Elec Repel
       30 400

   Brute      Lv  PFITOEDCNM               Femme      Lv  PFITOEDCNM
Shikigami      4 | W E   r  |           Datsue-Ba      7 |   W    II|
   - Zio             6 Sukunda             - Needle Rush     9 Bufu
   - Beseech         7 Anti-Curse          - Shibaboo       10 Patra
   5 Tarunda         8 Tarukaja            8 Haggle         11 Dormina
         2800                                    3600
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Momunofu      20 |R      WWW|           Taraka        20 |  W     I |
   - Lunge          22 Brutal Slash        - Shibaboo       22 Beseech
   - Focus          23 Persuade            - Taunt          23 Kamikaze
  21 Life Bonus     24 Kamikaze            - Analyze        24 Zionga
         9600                             21 Rakukaja       25 Heat Wave
                                                 8000
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Oni           25 |R       W |           Yomotsu-Shikome32| W    rIIR|
   - Rakunda        27 Estoma              - Loan           33 Anti-Death
   - Haggle         28 Begging             - Stone Gaze     34 Sonic Wave
   - Berserk        29 Life Gain           - Mazanma        35 Stun Needle
  26 War Cry        30 Dark Sword              13 500       36 Drain Attack
       10 100
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Ikusa         44 |    W   I |           Yaksini       43 |  iWI     |
   - Arid Needle    45 Begging             - Kidnap         44 Binding Cry
   - Petradi        46 Dark Pledge         - Guilltine      45 Void Ice
   - Analyze        47 Mighty Gust         - Riberama       46 Tentarafoo
       20 400       48 Mudoon                  19 800       47 Retaliate

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Shiki-Ouji    54 |IW   EE   |           Dakini        52 | RW       |
   - Stun Needle    55 Brainwash           - Dismal Tune    54 Kidnap
   - Mamudoon       56 Mute Gaze           - Life Aid       55 Agidyne
   - Dekaja         57 Mahamaon           53 Mamudo         56 Blight
       27 300       58 Megido                  25 900       57 Endure

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Kin-Ki        59 |R      W  |           Clotho        58 |     II   |
   - Berserk        60 Taunt               - Hell Gaze      59 Mediarahan
   - Focus          61 Last Resort         - Mahama         60 Eternal Rest
   - Rakukaja       62 Loan                - Nag            61 Seduce
       33 600       63 Tempest                 32 800       62 Samrecarm

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Sui-Ki        62 | WI   I   |           Lachesis      63 |       III|
   - Dekaja         63 Evil Gaze           - Makakaja       65 Dormina
   - Glacial Blast  64 Bufudyne            - Rakukaja       66 Tetrakarn
   - Ice Boost      65 Scout               - Makarakarn     67 Rakunda
       36 100       66 Life Aid           64 Sukukaja       68 Trafuri
                                               36 900
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Fuu-Ki        66 |    I I   |           Atropos       67 |     II  I|
   - Mazandyne      68 Chaos Blade         - Ziodyna        69 Force Boost
   - Zandyne        69 Dark Pledge         - Zandyne        70 Ice Boost
  67 Binding Cry    71 Fog Breath          - Bufudyne       71 Mana Surge
       39 600                             68 Elec Boost     72 Megidola
              Lv  PFITOEDCNM                   40 500
Ongyou-Ki     81 |I    WII I|                         Lv  PFITOEDCNM
   - Dark Sword     83 Threaten         Rangda        72 |E  W      |
   - Beckon Call    84 Mudoon              - Debilitate     73 Life Refill
   - Tentarafoo     85 Blight              - Stun Claw      74 Makajamon
  82 Megido         86 Victory Cry         - Dekaja         75 Hellfire
       54 000                                  42 300       76 Avenge

   Vile       Lv  PFITOEDCNM               Tyrant     Lv  PFITOEDCNM
Arahabaki     30 |IWEWWIIWWW|           Loki          52 |RRRRR  RRR|
  31 Mabufula       33 Mudo                - Mabufudyne     54 Charisma
  32 Stone Gaze     34 Panic Voice         - Makajamon      55 Trafuri
       16 800       35 Drain Attack       53 Mischief       56 Mudoon
                                               35 200       57 Mana Gain
              Lv  PFITOEDCNM
Baphomet      33 |     WE   |                         Lv  PFITOEDCNM
   - Makakaja       34 Evil Gaze        Abaddon       69 | RRRRIE   |
   - Beckon Call    35 Maragion            - Attack All     71 Intimidate
   - Dark Pledge    36 Eternal Rest        - Panic Voice    72 Retaliate
       18 600       37 Dismal Tune        70 Mabufudyne     73 Repel Ice
                                               52 000       74 Hades Blast
              Lv  PFITOEDCNM
Pazuzu        45 |  W i I   |                         Lv  PFITOEDCNM
   - Hell Gaze      46 Void Force       Surt          74 | AW  RIRII|
   - Mediarama      47 Arid Needle         - Hellfire       75 Drain Elec
   - Intimidate     48 Tentarafoo          - War Cry        76 Attack All
       26 600       49 Wet Wind            - Heat Wave      77 Wooing
                                               56 100       78 Ragnarok
Girimekhala   Lv  PFITOEDCNM
Girimehkala   58 |E     I   |                         Lv  PFITOEDCNM
   - Binding Cry    60 Shock            Aciel         77 | RRRRIE   |
   - Chaos Blade    61 Debilitate         78 Life Surge     80 Hell Fang
  59 Dismal Tune    62 Tempest            79 Tetrakarn      81 Victory Cry
       36 900                                  61 600
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Tao Tie       65 |      IW  |           Beelzebub H   84 |R RRREEIII|
   - Megido         66 Life Drain          - Maziodyne      85 Watchful
   - Tetraja        67 Hell Gaze           - Megidolaon     86 Elec Boost
   - Loan           68 Mana Aid                76 800
       43 200       69 Makajamon

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Samael        73 |e  W EE   |           Mot           91 |   WaIIIII|
   - Mahamaon       74 Samrecarm           - Maragidyne     92 Beckon Call
   - Mamudoon       75 Tetrakarn           - Mazandyne      93 Intimidate
   - Prominence     76 Avenge              - Makakaja       94 Drain Force
       53 000       77 Repel Phys              75 600       95 Megidolaon

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Mada          83 |A     IW  |           Beelzebub F   95 |R RRREEIII|
   - Debilitate     84 Intoxicate         96 Watchful       98 Death Flies
   - Hades Blast    85 Diarahan           97 Elec Boost     99 Victory Cry
   - Threaten       86 Tarukaja               100 800
       61 600       87 Life Surge

   Haunt      Lv  PFITOEDCNM               Foul       Lv  PFITOEDCNM
Preta          4 | WWWW I   |           Will o' Wisp   1 |RWWWWWI   |
   - Feral Claw      6 Deathtouch          - Needle Rush     4 Deathtouch
   - Sukukaja        7 Venom Claw          2 Zan             5 Last Resort
   5 Agi             8 Fog Breath          3 Riberama        6 Makakaja
         2800                                    2200
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Choronzon     11 |RA  WWI   |           Slime          6 |RWwwwWI   |
   - Agi            13 Berserk             - Deathtouch      8 Last Resort
   - Sukunda        14 Trafuri             - Feral Bite      9 War Cry
  12 Fire Breath    15 Stone Gaze          7 Sukunda        10 Sonic Wave
         4800                                    3300
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Yaka          17 |  W  WI   |           Mou-Ryou       7 |     WI   |
   - Deathtouch     19 Taunt               - Pulinpa         9 Deathtouch
   - Tarunda        20 Dia                 - Toxic Sting    10 Mana Aid
  18 Mazio          21 Venom Claw          8 Zan            11 Mazan
         6800       22 Diarama                   3600

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Chatterskull  20 | A   WIW  |           Blob          16 |RwWwwWI   |
   - Sukunda        22 Dormina             - Tarunda        18 Marin Karin
   - Stun Gaze      23 Last Resort         - Last Resort    19 Mana Drain
  21 Dekaja         24 Hell Thrust        17 Toxic Sting    20 Zanma
         8000                                    6400
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Pisaca        28 | W    II I|           Black Ooze    28 |RwwWwWI   |
   - Venom Bite     30 Life Drain          - Mute Gaze      30 Deathtouch
   - Sukunda        31 Sonic Wave          - Charm Bite     31 Mana Drain
  29 Stun Gaze      32 Dekunda            29 Last Resort    32 Panic Voice
       11 500       33 Mazionga                11 500       33 Anti-Expel

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Legion        49 |r  W WE   |           Phantom       42 |R   WWI   |
   - Tetrakarn      51 Tempest             - Mana Drain     44 Kamikaze
   - Deathtouch     52 Hell Gaze           - Last Resort    45 Tarunda
  50 Anti-Phys      53 Pulinpa            43 Mazionga       46 Dekaja
       23 800       54 Mamudoon                19 200       47 Ziodyne

Vetala        Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Rakshasa      63 |   W WE   |           Sakahagi      45 |   iiIIIII|
   - Stun Claw      65 Rakunda             - Maragion        - Panic Voice
   - Sacrifice      66 Retaliate           - Mabufula        - War Cry
  64 Life Drain     67 Megido              - Mazionga       46 Void Force
       34 400       68 Berserk             - Mazanma        47 Void Elec
                                               28 100
                                                      Lv  PFITOEDCNM
                                        Shadow        52 |R   WWI   |
                                           - Anti-Phys      55 Makakaja
                                           - Mudoon         56 Tarukaja
                                          53 Mazionga       57 Rakukaja
                                          54 Mana Drain     58 Sukukaja
                                               25 900
   Night      Lv  PFITOEDCNM               Wargod     Lv  PFITOEDCNM
Lilim          8 |  WI      |           Valkyrie      33 | A   I    |
   - Rakunda        10 Dark Pledge        34 Guillotine     36 Counter
   - Sexy Gaze      11 Tarunda            35 Soul Recruit   37 Might
   9 Analyze        12 Mazio                   19 800
         3900
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Fomorian      18 |  IW      |           Ganesha       58 |  IWII    |
   - Bufu           20 Life Bonus         59 Endure         61 Debilitate
   - Lullaby        21 Kidnap             60 Drain Force    62 Tempest
  19 Lunge          22 Mabufu                  38 700
         7200       23 Berserk

              Lv  PFITOEDCNM               Genma      Lv  PFITOEDCNM
Incubus       25 |    W    I|           Kurama        38 |    AI    |
   - Flatter        26 Stun Claw          39 Violet Flash   41 Fog Breath
   - Sexy Gaze      27 Wooing             40 Force Boost    42 Wind Cutter
   - Wing Buffet    28 Evil Gaze               23 100       43 Starlight
       10 100       29 Life Drain

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Succubus      37 |     W   I|           Hanuman       46 |R    I    |
   - Dormina        38 Eternal Rest       47 Rakukaja       49 Kidnap
   - Analyze        39 Sexy Gaze          48 Endure         50 Life Surge
   - Nag            40 Life Drain              28 800
       16 200       41 Tentarafoo

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Kaiwan        47 | RRRRwI   |           Cu Chulainn   52 |    EI i  |
   - Mudoon         48 Sukukaja           53 Zandyne        55 Charisma
   - Charm Bite     49 Trade              54 Thunderclap    56 Blight
   - Sonic Wave     50 Evil Gaze               33 600       57 Attack All
       22 400       51 Void Expel

              Lv  PFITOEDCNM               Dragon     Lv  PFITOEDCNM
Loa           53 |     WIII |           Gui Xian/Xuanwu24|  AW E    |
   - Mamudo         55 Stone Gaze         31 Bufula         33 Ice Boost
   - Tetraja        56 Last Resort        32 Estoma         34 Ice Breath
   - Dekunda        57 Mamudoon                12 500
  54 Venom Bite     58 Debilitate
       26 600
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Queen Mab     56 | RRRR     |           Long          44 | WA  I    |
   - Mediarama      58 Makarakarn         45 Life Gain      47 Ice Breath
   - Ziodyne        59 Dormina            46 Stone Bite     48 Violet Flash
   - Tarukaja       60 Tetraja                 21 700
  57 Mediarahan     61 Maziodyne
       28 800
              Lv  PFITOEDCNM               Avian      Lv  PFITOEDCNM
Black Frost   66 |REA  IEiii|           Garuda        63 |     EWII |
   - Mabufudyne     67 Diarama            64 Mahamaon       66 Wind Cutter
   - Mamudoon       68 Void Curse         65 Persuade       67 Endure
   - Berserk        69 Void Nerve              45 100
       51 000       70 Void Mind

              Lv  PFITOEDCNM               Raptor     Lv  PFITOEDCNM
Nyx           70 | RRRR     |           Gurr / Gurulu 63 |     WE II|
   - Dormina        71 Debilitate          - Zandyne        65 Flatter
   - Makarakarn     72 Mana Drain          - Fog Breath     66 Wind Cutter
   - Eternal Rest   73 Glacial Blast       - Mazandyne      67 Bolt Storm
       40 500       74 Fire Drain         64 Mamudoon       68 Avenge
                                               45 100
              Lv  PFITOEDCNM               Entity     Lv  PFITOEDCNM
Lilith        80 | RRRRII   |           Albion        64 |I I  I    |
   - Allure         81 Life Drain         65 Drain Attack   67 Recarmdra
   - Hell Gaze      82 Hell Fang          66 Drain Phys     68 Hades Blast
   - Maziodyne      83 Mana Surge              46 000
       50 000       84 Megidolaon

   Fiend      Lv  PFITOEDCNM               Avatar     Lv  PFITOEDCNM
Matador       30 |    IIIIII|           Makami        22 | I   E    |
   - Mazan          32 Focus              25 Void Mind      27 Diarama
   - Andalucia      33 Taunt              26 Petradi        28 Recarm
  31 Dekunda        34 Red Capote              13 500
       18 000                           Xiezhai       Lv  PFITOEDCNM
              Lv  PFITOEDCNM            Cai-Zhi       26 |  I  I WWW|
Daisoujou     37 |     EEAIA|              - Toxic Cloud    26 Hamaon
   - Meditation     38 Mamudoon            - Mutudi         27 Scout
   - Mahamaon       39 Prayer              - Hell Thrust    28 Paraladi
       22 400       40 Preach                  12 500       29 Mabufula
                                        
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Hell Biker    42 | I  AIIIII|           Yatagarasu    46 |    EE    |
   - Hell Spin      43 Hell Exhaust        - Mana Aid       48 Mana Gain
   - Hell Burner    44 Attack All          - Violet Flash   49 Force Boost
       25 900                             47 Wind Cutter    50 Recarmdra
              Lv  PFITOEDCNM                   24 500
White Rider   52 | I   IIIII|                         Lv  PFITOEDCNM
   - God's Bow      53 Tetraja          Barong        60 |   A Ew   |
   - Prominence     54 Dekaja              - Bolt Storm     62 Mediarahan
       37 800       55 Mana Aid            - Binding Cry    63 Glacial Blast
                                          61 Iron Claw      64 Void Death
              Lv  PFITOEDCNM                   40 500
Red Rider     55 |   IIIIIII|              Seraph     Lv  PFITOEDCNM
   - Terrorblade    56 Bolt Storm       Uriel         73 | I   E    |
   - Wind Cutter    57 Dekunda            74 Heat Wave      76 Megidola
       40 500       58 Avenge             75 Drain Attack   77 Radiance
                                               58 300
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Black Rider   61 |  A  IIIII|           Raphael       84 | I  IE    |
   - Soul Divide    63 Mamudoon            - Makarakarn     85 Prayer
   - Glacial Blast  64 Magidola            - Tetrakarn      86 Mahamaon
  62 Mana Drain     65 Mana Surge          - Mana Refill    87 Stasis Blade
       46 000       66 Megidolaon              70 800       88 Holy Wrath

              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Pale Rider    63 |  I  IIIII|           Gabriel       87 | I IIE    |
   - Pestilence     65 Blight              - Samrecarm      88 Blight
   - Mabufudyne     66 Dark Might          - Ziodyne        89 Persuade
  64 Eternal Rest   67 Bright Might        - Maziodyne      90 Elec Boost
       48 000                                  74 400       91 Radiance
Mother Harlot Lv  PFITOEDCNM
The Harlot    69 |E  A IIIII|                         Lv  PFITOEDCNM
   - Death Lust     70 Dekunda          Michael       90 | IIIIE    |
   - Maziodyne      71 Focus               - Deathbound     92 Tarukaja
   - Makajamon      72 Bolt Storm          - Endure         93 Mana Surge
       48 000       73 Beast Roar         91 Victory Cry    94 Megidolaon
                                               78 100
              Lv  PFITOEDCNM                          Lv  PFITOEDCNM
Trumpeter     77 |     IIIII|           Metatron      95 |RR RRIIIII|
   - Holy Melody     - Mazandyne           - Mahamaon        - Debilitate
   - Maragidyne     78 Makakaja            - Megidolaon     96 Holy Wrath
   - Mabufudyne     79 Dekaja              - Tarukaja       97 Fire of Sinai
   - Maziodyne      80 Megidolaon          - Makakaja       98 Victory Cry
       62 700       81 Evil Melody             91 100

              Lv  PFITOEDCNM
Dante         80 |RRRRRIIIII|
   - E&I             - Never Yield
   - Rebellion       - Intimidate
   - Roundtrip      81 Bullet Time
   - Whirlwind      82 Stinger
   - Holy Star      83 Son's Oath
   - Provoke        84 Showtime
       60 500
              Lv  PFITOEDCNM
Raidou        80 |RRRRRIIIII|
  - Boogie-Woogie       - Endure
  - Enter Yoshitsune    - Arbitration
  - Mishaguuji Raiden  81 Mokoi Boomerang
  - Hitokoto Storm     82 Tokisatsu
  - Raptor Guardian    83 Raidou the Eternal
  - Provoke            84 Jiraiya Dance


  --------------------------------------------------------------------------

                                Enemy List                          A04


  P | Physical       E | Expel / Light       W | Weak (150% damage)
  F | Fire           D | Death / Dark        R | Resistant (50% damage)
  I | Ice            C | Curse               I | Immune
  T | Elec           N | Nerve               A | Absorb
  O | Force          M | Mind                E | Repel

- Enemies that have Dragon Eye and Beast Eye mainly use them when alone.
- Watch out for enemies that can cast Tetrakarn/Makarakarn. They're only
in effect for one round. Makarakarn doesn't reflect debuffs or Mana Drain.
- Try not to let enemies with self-destruct skills act when low on HP.
- Bosses usually get two press turns.
- Weak/Resistant isn't strictly limited to +/-50%. The slime demons in
the Foul family take more than 150% damage from all elements, but only
one of the elements counts as a weakness that triggers turn gain.
- Almighty is a neutral element that only a couple of bosses resist.


        Shinjuku Medical Center

                  Lv    HP  PFITOEDCNM    Skills
Fo Will o' Wisp |  1 |  10 |RWWWWWI   | Deathtouch, Makakaja
Ji Kodama       |  3 |  20 | W  R     | Zan, Dia
Ha Preta        |  4 |  30 | WWWWWI   | Feral Claw
Br Shikigami    |  4 |  48 | W E      | Zio, Sukunda, Tarunda, Tarukaja
Ji Hua Po       |  5 |  50 | RW       | Agi, Maragi, Rakukaja

  Boss          HP     MP   PFITOEDCNM    Skills
Forneus      |  500 |  200 |  AW  I   | Bufu, Mabufu, Icy Death


        OW - Shinjuku / Yoyogi / Shibuya  (Overworld)

                  Lv    HP  PFITOEDCNM    Skills
Fo Will o' Wisp |  1 |  10 |RWWWWWI   | Deathtouch, Makakaja
Wi Zhen         |  6 |  65 | W    IRRR| Toxic Sting, Wing Buffet, War Cry


        Yoyogi Park - West Plaza

                  Lv    HP  PFITOEDCNM    Skills
Fa Pixie        |  2 |  36 |   R      | Zio, Dia


        Shibuya

                  Lv    HP  PFITOEDCNM    Skills
Fo Will o' Wisp |  1 |  10 |RWWWWWI   | Deathtouch, Makakaja
Fa Pixie        |  2 |  36 |   R      | Zio, Dia
Ji Kodama       |  3 |  20 | W  R     | Zan, Dia
Ha Preta        |  4 |  30 | WWWWWI   | Feral Claw
Br Shikigami    |  4 |  48 | W E      | Zio, Sukunda, Tarunda, Tarukaja
Ji Hua Po       |  5 |  50 | RW       | Agi, Maragi, Rakukaja
Fe Datsue-Ba    |  7 |  72 |   W    II| Needle Rush, Dormina, Shibaboo
Fo Slime        |  6 |  54 |RWwwwWI   | Sonic Wave, Gathering, Last Resort
Fo Mou-Ryou     |  7 |  66 |     WI   | Deathtouch, Zan, Mazan, Toxic Sting,
                                         Pulinpa

        Amala Network  (temp)

                  Lv    HP  PFITOEDCNM    Skills
Fo Will o' Wisp |  1 |  10 |RWWWWWI   | Deathtouch, Makakaja
Fo Mou-Ryou     |  7 |  66 |     WI   | Deathtouch, Zan, Mazan, Toxic Sting,
                                         Pulinpa
El Erthys       |  7 |  90 |    WII   | Rakukaja, Zio, Mazio
El Aeros        | 11 | 102 | RRRRII   | Marin Karin, Zio, Dia
Ha Choronzon    | 11 | 156 |RA  WWI   | Stone Gaze, Berserk

  Boss          HP     MP   PFITOEDCNM    Skills
Spectre a    |  148 |  100 | RRRRII II| Deathtouch, Agi, Gather, Foul Union
Spectre b|120\260\550| var | RRRRII II| Agi, Foul Havoc


        Ginza  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Fa Pixie        |  2 |  36 |   R      | Zio, Dia
Ji Kodama       |  3 |  20 | W  R     | Zan, Dia
Ha Preta        |  4 |  30 | WWWWWI   | Feral Claw
Ji Hua Po       |  5 |  50 | RW       | Agi, Maragi, Rakukaja
Fa Jack Frost   |  7 |  78 | WA       | Bufu, Mabufu, Gathering
Yo Apsaras      |  8 |  84 | W A      | Dormina
Nt Lilim        |  8 |  78 |  WI      | Sexy Gaze, Tarunda, Rakunda, Mazio
Dv Angel        | 11 | 108 |    WEW   | Hama, Dia
Ha Choronzon    | 11 | 156 |RA  WWI   | Stone Gaze, Berserk
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Ha Chatterskull | 20 | 156 | A   WIW  | Sukunda, Hell Thrust, Stun Gaze,
                                         Last Resort

  Boss          HP     MP   PFITOEDCNM    Skills
Troll        |  850 |  150 |  A      W| Mabufula, Berserk


        OW - Ginza

                  Lv    HP  PFITOEDCNM    Skills
Wi Zhen         |  6 |  65 | W    IRRR| Toxic Sting, Wing Buffet, War Cry
Dv Angel        | 11 | 108 |    WEW   | Hama, Dia
Nt Fomor        | 18 | 200 |  IW      | Berserk, Lunge, Mabufu, Lullaby


        Harumi Warehouse

                  Lv    HP  PFITOEDCNM    Skills
Ha Preta        |  4 |  30 | WWWWWI   | Feral Claw
Ha Choronzon    | 11 | 156 |RA  WWI   | Stone Gaze, Berserk
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Ha Chatterskull | 20 | 156 | A   WIW  | Sukunda, Hell Thrust, Stun Gaze,
                                         Last Resort

        Great Underpass of Ginza

                  Lv    HP  PFITOEDCNM    Skills
Fo Slime        |  6 |  54 |RWwwwWI   | Sonic Wave, Gathering, Last Resort
Ji Sudama       | 13 |  96 | W  R     | Makakaja, Mazan, Kamikaze
Sn Nozuchi      | 14 | 162 |   WA     | Lunge, Rakukaja, Toxic Cloud,Sacrifice
Fo Blob         | 16 | 156 |RwWwwWI   | Toxic Sting, Zanma
Nt Fomor        | 18 | 200 |  IW      | Berserk, Lunge, Mabufu, Lullaby
Ha Chatterskull | 20 | 156 | A   WIW  | Sukunda, Hell Thrust, Stun Gaze,
                                         Last Resort
Yo Isora        | 14 | 132 | WR       | Venom Bite, Ice Breath, Media

  Boss          HP     MP   PFITOEDCNM    Skills
Matador      | 1000 |  500 |    IIIIII| Dekunda, Red Capote, Mazan, Focus,
                                         Andalucia, Taunt, Beast Eye


        OW - Ikebukuro  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Wi Zhen         |  6 |  65 | W    IRRR| Toxic Sting, Wing Buffet, War Cry
Dv Angel        | 11 | 108 |    WEW   | Hama, Dia
Ji Sudama       | 13 |  96 | W  R     | Makakaja, Mazan, Kamikaze
Sn Nozuchi      | 14 | 162 |   WA     | Lunge, Rakukaja, Toxic Cloud,Sacrifice


        Ikebukuro  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Manikin         | 13 |  34 |     II   |
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Wi Bicorn       | 15 | 150 |   W  IRRR| Charm Bite, Pulinpa, Stun Gaze
Bs Inugami      | 13 | 132 | I  W I   | Feral Bite, Rakunda, Panic Voice
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus
Br Oni          | 25 | 264 |R       W | War Cry, Berserk


        Mantra HQ  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Wi Bicorn       | 15 | 150 |   W  IRRR| Charm Bite, Pulinpa, Stun Gaze
Bs Inugami      | 13 | 132 | I  W I   | Feral Bite, Rakunda, Panic Voice
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Fa Pyro Jack    | 19 | 162 | AW       | Agi, Maragi, Agilao
Fe Taraka       | 20 | 180 |  W     I | Heat Wave, Rakukaja, Shibaboo
Br Oni          | 25 | 264 |R       W | War Cry, Berserk
Bs Orthrus      | 34 | 340 | AW       | War Cry, StunClaw,FireBreath,FireBoost
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet

  Boss          HP     MP   PFITOEDCNM    Skills
Orthrus      | 1000 |  200 | AW  IIRII| Fire Breath, Stun Claw, Maragi,
                                         Agilao, Maragion, Agidyne
Yaksini      | 1200 |  200 |   WIIIRII| Mazan, Zanma, Mazanma, Zandyne
Thor         | 2000 | 3000 |   E EIRII| Dekunda, Dekaja, Mazio, Zionga,
                                         Mazionga, Ziodyne, Diarama
Dante        | 2400 | 3000 |     IIIII| E & I, Rebellion, Holy Star, Provoke,
                                         Bullet Time
Raidou       | 2500 | 3000 |     IIIII| Boogie-Woogie,EnterYoshitsune,Provoke,
                                         Raptor Guardian, Mokoi Boomerang
Daisoujou    | 2500 |  800 |RRRRREEAIA| Mamudoon, Mahamaon,Startle,Meditation,
                                         Preach

        Ginza  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Fa Jack Frost   |  7 |  78 | WA       | Bufu, Mabufu, Gathering
Yo Apsaras      |  8 |  84 | W A      | Dormina
Nt Lilim        |  8 |  78 |  WI      | Sexy Gaze, Tarunda, Rakunda, Mazio
Wi Bicorn       | 15 | 150 |   W  IRRR| Charm Bite, Pulinpa, Stun Gaze
Bs Inugami      | 13 | 132 | I  W I   | Feral Bite, Rakunda, Panic Voice
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Fa Pyro Jack    | 19 | 162 | AW       | Agi, Maragi, Agilao
Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus
Br Oni          | 25 | 264 |R       W | War Cry, Berserk


        Assembly of Nihilo  (temp)

                  Lv    HP  PFITOEDCNM    Skills
Nt Fomor        | 18 | 200 |  IW      | Berserk, Lunge, Mabufu, Lullaby
Yo Koppa        | 19 | 156 |    I  W  | Tarukaja, Wing Buffet, Shibaboo,
                                         Zanma, Gathering, Kamikaze
Fl Forneus      | 20 | 220 |  AW  I   | Bufula, Mabufula, Stun Bite
Yo Dis          | 23 | 198 | A        | Agilao, Makajam, Stone Gaze
Nt Incubus      | 25 | 198 |    W    I| Sexy Gaze, Evil Gaze, Life Drain
Fl Eligor       | 29 | 288 |R  W  I   | Dragon Eye, Beast Eye, Rakukaja,
                                         Mudo, Berserk

  Boss          HP     MP   PFITOEDCNM    Skills
Berith       | 1000 |  100 |RAW  IIIII| Heat Wave, Hellfire, Maragi
Kaiwan x3    |  650 |  288 | IIIIIIRRR| Mudo, Mamudo, Evil Gaze, Death Touch
Ose          | 3800 |  500 |     IIRRR| Dekunda, Dekaja, Heat Wave, Focus,
                                         Sukukaja, Tetrakarn, Makarakarn


        OW - Ikebukuro  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Wi Zhen         |  6 |  65 | W    IRRR| Toxic Sting, Wing Buffet, War Cry
Dv Angel        | 11 | 108 |    WEW   | Hama, Dia
Dv Archangel    | 18 | 156 |  W  EW   | Hama, Mighty Gust, Tarukaja, Diarama
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet


        Kabukichou Prison

                  Lv    HP  PFITOEDCNM    Skills
Ha Preta        |  4 |  30 | WWWWWI   | Feral Claw
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Wi Raijuu       | 25 | 204 |   AW I   | Feral Claw, Needle Rush, Shock
Ha Pisaca       | 28 | 270 | W    II I| Venom Bite, Stun Gaze, Sonic Wave,
                                         Life Drain, Gathering
Sn Naga         | 28 | 264 | W A      | Tarukaja, Hell Thrust, Zionga
Sn Mizuchi      | 34 | 360 | WIA  I   | Fog Breath, Berserk, Bufula,Makarakarn
Fe Yaksini      | 43 | 348 |   WI     | Dragon Eye, Beast Eye, Retaliate,
                                         Guillotine, Binding Cry, Tentarafoo

  Boss          HP     MP   PFITOEDCNM    Skills
Hell Biker   | 3000 | 1000 | I  AIIIII| Dekunda, Hell Exhaust, Hell Throttle,
                                         Hell Spin, Hell Burner
Mizuchi      | 4800 |  500 | WIA IIIII| Dekunda, Bufu, Mabufu,Bufula,Mabufula,
                                         Bufudyne, Mabufudyne, Glacial Blast,
                                         Mirage

        Ikebukuro Tunnel

                  Lv    HP  PFITOEDCNM    Skills
Ji Sudama       | 13 |  96 | W  R     | Makakaja, Mazan, Kamikaze
Fo Blob         | 16 | 156 |RwWwwWI   | Toxic Sting, Zanma
Fa Kelpie       | 26 | 210 |  R W     | Stun Bite, Pulinpa, MarinKarin,Diarama
Fo Black Ooze   | 28 | 264 |RwwWwWI   | Deathtouch, Panic Voice, Mute Gaze,
                                         Gathering
Fe Shikome      | 32 | 246 | W     IIR| Stone Gaze, Stun Needle, Laughter
Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Wi Mothman      | 43 | 416 | I W  I   | Panic Voice, Evil Gaze
Ji Sarutahiko   | 35 | 392 |     II W | Dragon Eye, Beast Eye, Counter, Focus,
                                         Hell Thrust, Berserk

  Boss          HP     MP   PFITOEDCNM    Skills
Kin-Ki       | 3000 | 2000 |IWWWWIIIII| Dragon Eye, Beast Eye, Dekunda,
 (brown)                                 Berserk, Blight, Hell Thrust, Lunge,
                                         Mighty Gust, Tempest, Heat Wave,
                                         Tarukaja, Rakukaja, Tarunda, Rakunda
Sui-Ki       | 3500 | 1500 |RWARRIIIII| Dragon Eye, Beast Eye, Ice Breath,
 (red)                                   Bufula, Mabufula, Glacial Blast,
                                         Hell Thrust, Berserk, Focus
Fuu-Ki       | 3500 | 1000 |R  WAIIIII| Dragon Eye, Beast Eye, Hell Thrust,
 (blue)                                  Berserk, Tempest, Mazan, Zanma,
                                         Zandyne, Tornado, Makakaja
Ongyou-Ki    | 5500 | 1500 |     IIIII| Dragon Eye, Dekunda, Mudoon,Evil Gaze,
                                         Stasis Blade, Dark Sword, Tarukaja,
                                         Rakukaja, Sukukaja, Replicate

        OW - Asakusa

                  Lv    HP  PFITOEDCNM    Skills
Dv Angel        | 11 | 108 |    WEW   | Hama, Dia
Dv Archangel    | 18 | 156 |  W  EW   | Hama, Mighty Gust, Tarukaja, Diarama
Dv Principality | 28 | 222 |     EW  W| Hamaon, Heat Wave, Diarama
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet


        Asakusa  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Ji Sudama       | 13 |  96 | W  R     | Makakaja, Mazan, Kamikaze
Fo Black Ooze   | 28 | 264 |RwwWwWI   | Panic Voice, Mute Gaze, Deathtouch,
                                         Gathering
Ha Pisaca       | 28 | 270 | W    II I| Venom Bite, Stun Gaze, Sonic Wave,
                                         Life Drain, Gathering
Fe Shikome      | 32 | 246 | W     IIR| Stone Gaze, Stun Needle, Laughter
Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Bs Orthrus      | 34 | 340 | AW       | War Cry, StunClaw,FireBreath,FireBoost
Ji Sarutahiko   | 35 | 392 |     II W | Dragon Eye, Beast Eye, Counter, Focus,
                                         Hell Thrust, Berserk
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze

  Boss          HP     MP   PFITOEDCNM    Skills
White Rider  | 4000 | 1500 | I   IIIII| Dragon Eye, Dekaja, God's Bow,
                                         Prominence, Summon Angel
+ nx Virtue  |  400 |  174 |    WEW   | Rakunda, Mahama, Thunderclap,
                                         Mediarama, Makarakarn
Red Rider    | 4300 | 1700 |   IIIIIII| Dragon Eye, Dekunda, Terrorblade, 
                                         Bolt Storm, Wind Cutter,SummonSoldier
+ nx Power   |  320 |  126 |     EWRRR| Tarukaja, Hamaon, Guillotine


        OW - Shiba & OW - Obelisk  (1/2)

                  Lv    HP  PFITOEDCNM    Skills
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet
Dv Archangel    | 18 | 156 |  W  EW   | Hama, Mighty Gust, Tarukaja, Diarama
Dv Principality | 28 | 222 |     EW  W| Hamaon, Heat Wave, Diarama
Dv Power        | 33 | 320 |     EW W | Hamaon, Tarukaja, Guillotine


        Assembly of Nihilo - Secondary Entrance

                  Lv    HP  PFITOEDCNM    Skills
Yo Dis          | 23 | 198 | A        | Agilao, Makajam, Stone Gaze
Nt Incubus      | 25 | 198 |    W    I| Sexy Gaze, Evil Gaze, Life Drain
Nt Succubus     | 37 | 296 |     W   I| Sexy Gaze, Dormina, Eternal Rest


        Obelisk

                  Lv    HP  PFITOEDCNM    Skills
Yo Koppa        | 19 | 156 |    I  W  | Tarukaja, Wing Buffet, Shibaboo,
                                         Zanma, Gathering, Kamikaze
Yo Dis          | 23 | 198 | A        | Stone Gaze, Agilao, Makajam
Yo Karasu       | 28 | 234 |    E  W  | Agilao
Nt Incubus      | 25 | 198 |    W    I| Sexy Gaze, Evil Gaze, Life Drain
Nt Succubus     | 37 | 296 |     W   I| Sexy Gaze, Dormina, Eternal Rest
Vl Baphomet     | 33 | 320 |     WE   | Evil Gaze, Makakaja, Maragion
Fl Eligor       | 29 | 288 |R  W  I   | Dragon Eye, Beast Eye, Rakukaja,
                                         Mudo, Berserk
Fl Berith       | 37 | 360 |RAW   I   | Heat Wave, Hellfire
Vl Arahabaki    | 30 | 294 |IWEWWIIWWW| Dragon Eye, Beast Eye, Stone Gaze,
                                         Mabufula

Fo Phantom      | 42 | 336 |R   WWI   | Tarunda, Dekaja, Mazionga, Ziodyne,
                                         Mana Drain, Kamikaze, Last Resort
Yo Onkot        | 37 | 288 |R      WW | Brutal Slash, Tarukaja, Sukukaja,
                                         Tetrakarn
Vl Pazuzu       | 45 | 432 |  W   I   | Hell Gaze, Arid Needle, Tentarafoo,
                                         Wet Wind, Mediarama

  Boss          HP     MP   PFITOEDCNM    Skills
Clotho 1     | 2200 | 1200 |     IIIII| Mahama, Marin Karin, Dia, Diarama
Lachesis 1   | 2200 | 1200 |     IIIII| Rakunda, Tarukaja, Rakukaja,Tetrakarn,
                                         Makarakarn
Atropos 1    | 2600 | 2000 |     IIIII| Agilao, Bufula, Zionga, Zanma,
                                         Maragion, Mabufula, Mazionga, Mazanma
Clotho 2     | 2000 | 1000 |     IIIII| Dekunda, Dia, Media, Mediarama,
                                         Diarama, Marin Karin
Lachesis 2   | 2000 | 1000 |     IIIII| Rakunda, Makakaja, Rakukaja,Tetrakarn,
                                         Makarakarn
Atropos 2    | 3000 | 1500 |     IIIII| Agilao, Bufula, Zionga, Zanma,
                                         Maragion, Mabufula, Mazionga, Mazanma

Mara         | 2300 | 3000 |     IIIII| Diarahan, Dismal Tune, Hades Blast,
                                         Dekaja, Mazanma, Marin Karin,
                                         Makajamon, Hell Thrust
Black Rider  | 4600 | 1800 |  A  IIIII| Dragon Eye, Soul Divide,Glacial Blast,
                                         Dekaja,Megidola,Megidolaon,Call Souls
+ nx Legion  |  546 |  180 |   W WERRR| Mamudoon, Hell Gaze, Tetrakarn,
                                         Tempest, Makakaja, Deathtouch


        Amala Network 2  (temp)

                  Lv    HP  PFITOEDCNM    Skills
El Aquans       | 15 | 152 | WE  II   | Sukukaja, Mabufu, Bufula
El Flaemis      | 20 | 188 | AW  II   | Makakaja, Maragi, Media
Mi Ara          | 25 | 210 | RRRRIIIII| Tarukaja, Lunge
Mi Nigi         | 29 | 234 | RRRRIIIII| Rakunda
Mi Kushi        | 32 | 240 | RRRRIIIII| Sukukaja
Mi Saki         | 35 | 270 | RRRRIIIII| Mazanma, Mazionga, Tetrakarn,Mediarama
Fo Phantom      | 42 | 336 |R   WWI   | Tarunda, Dekaja, Mazionga, Ziodyne,
                                         Mana Drain, Kamikaze, Last Resort
Ha Legion       | 49 | 546 |r  W WE   | Mamudoon, Hell Gaze, Tetrakarn,
                                         Anti-Phys, Deathtouch

  Boss          HP     MP   PFITOEDCNM    Skills
Specter x6   |  980 |29/300| IIIIIIiII| Dekunda, Mana Drain, Megido

Pale Rider   | 5000 | 2000 |  I  IIIII| Dragon Eye, Eternal Rest, Pestilence,
                                         Blight, Mabufudyne, Call Evil
+ nx Loa     |  414 |  225 |     WIIIR| Debilitate, Dormina, Mamudo, Mamudoon,
                                         Stone Gaze, Venom Bite, Last Resort,
                                         Tetraja

        Asakusa Tunnel

                  Lv    HP  PFITOEDCNM    Skills
Fa Kelpie       | 26 | 210 |  R W     | Stun Bite, Pulinpa, MarinKarin,Diarama
Fe Shikome      | 32 | 246 | W     IIR| Stone Gaze, Stun Needle, Laughter
Sn Naga         | 28 | 264 | W A      | Tarukaja, Hell Thrust, Zionga
Fo Black Ooze   | 28 | 264 |R  W WI   | Panic Voice, Mute Gaze, Deathtouch,
                                         Gathering
Br Ikusa        | 44 | 364 |    W   I | Mudoon, Mighty Gust, Arid Needle
Sn Raja Naga    | 37 | 348 |RW A      | Shock, Tempest, Counter, Gathering
Ji Sarutahiko   | 35 | 392 |     II W | Dragon Eye, Beast Eye, Counter, Focus,
                                         Hell Thrust, Berserk


        Yoyogi Park

                  Lv    HP  PFITOEDCNM    Skills
Fa High Pixie   | 10 |  84 |   R      | Wing Buffet
Fa Pyro Jack    | 19 | 162 | AW       | Agi, Maragi, Agilao
Fa Kelpie       | 26 | 210 |  R W     | Stun Bite, Pulinpa, MarinKarin,Diarama
Fa Troll        | 38 | 354 |  A      W| Berserk, Mabufula, Diarahan
Fa Setanta      | 43 | 400 |    E  WW | Dragon Eye,BeastEye,Tempest,Guillotine
Fa Oberon       | 46 | 354 |R      W  | Heat Wave, Makarakarn, Mediarama
Fa Titania      | 57 | 432 | RRRREE   | Glacial Blast, Pulinpa, Mediarahan

  Boss          HP     MP   PFITOEDCNM    Skills
Girimehkala  | 4000 | 2000 |E    IIIII| Dekunda, Beast Eye, Tarukaja,Sukukaja,
                                         Rakunda, Panic Voice, Binding Cry,
                                         Blight, Toxic Cloud
Sakahagi     | 1600 |  300 |     IIIII| Maragion, Mabufula, Mazionga, Mazanma,
                                         Panic Voice

The Harlot   | 5000 | 2000 |E  A IIIII| Dragon Eye, Dekunda, Focus, Makajamon,
                                         Death Lust, Beast Roar, Bolt Storm,
                                         Maziodyne
Black Frost  | 2950 | 2500 |IIA  IEIII| Mamudoon, Mabufudyne, Bufudyne,
                                         Berserk, Diarama


        Mantra HQ  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Dv Archangel    | 18 | 156 |  W  EW   | Hama, Mighty Gust, Tarukaja, Diarama
Dv Principality | 28 | 222 |     EW  W| Hamaon, Heat Wave, Diarama
Dv Power        | 33 | 320 |     EW W | Hamaon, Tarukaja, Guillotine
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Dv Dominion     | 50 | 390 |     EWW  |Tetrakarn,Violet Flash,Makajam,Diarahan


        Ikebukuro  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Wi Bicorn       | 15 | 150 |   W  IRRR| Charm Bite, Pulinpa, Stun Gaze
Bs Inugami      | 13 | 132 | I  W I   | Feral Bite, Rakunda, Panic Voice
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus
Fe Taraka       | 20 | 180 |  W     I | Heat Wave, Rakukaja, Shibaboo
Br Oni          | 25 | 264 |R       W | War Cry, Berserk


        Amala Network

  Boss          HP     MP   PFITOEDCNM    Skills
Specter x6+  |  700 |  500 | EEEEIIiII| Dekaja, Last Resort, Gathering


        OW - Amala Temple / Diet Building

                  Lv    HP  PFITOEDCNM    Skills
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Dv Dominion     | 50 | 390 |     EWW  |Tetrakarn,Violet Flash,Makajam,Diarahan
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne


        Amala Temple

                  Lv    HP  PFITOEDCNM    Skills
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Fa Oberon       | 46 | 354 |R      W  | Heat Wave, Makarakarn, Mediarama
Dv Dominion     | 50 | 390 |     EWW  |Tetrakarn,Violet Flash,Makajam,Diarahan
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne

Fo Phantom      | 42 | 336 |R   WWI   | Tarunda, Dekaja, Mazionga, Ziodyne,
                                         Mana Drain, Kamikaze, Last Resort
Ty Loki         | 52 | 432 |RRRRR  RRR| Dragon Eye, Beast Eye, Mabufudyne,
                                         Makajamon
Vl Pazuzu       | 45 | 432 |  W   I   | Hell Gaze, Arid Needle, Tentarafoo,
                                         Wet Wind, Mediarama
Sn Quetzalcoatl | 55 | 492 |R IW      | Stone Bite, Berserk, Toxic Cloud
Ha Legion       | 49 | 546 |r  W WE   | Mamudoon, Hell Gaze, Tetrakarn,
                                         Anti-Phys, Deathtouch
Fl Ose          | 45 | 570 |      I W | Dragon Eye, War Cry, Focus, Blight

Fe Yaksini      | 43 | 348 |   WI     | Dragon Eye, Beast Eye, Retaliate,
                                         Guillotine, Binding Cry, Tentarafoo
Fe Dakini       | 52 | 414 | RW       | Mamudo, Blight, Agidyne
Yo Efreet       | 52 | 402 | AW       | Prominence, Maragidyne, Makakaja
Ha Legion       | 49 | 546 |r  W WE   | Mamudoon, Hell Gaze, Tetrakarn,
                                         Anti-Phys, Deathtouch

Fa Titania      | 57 | 432 | RRRREE   | Glacial Blast, Pulinpa, Mediarahan
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze
Ji Gogmagog     | 55 | 456 |IWI   I   | Tarunda, Rakunda, Sukunda, Tornado,
                                         Berserk, Diarama

El Aquans       | 15 | 152 | WE  II   | Sukukaja, Mabufu, Bufula
El Flaemis      | 20 | 188 | AW  II   | Makakaja, Maragi, Media
Mi Ara          | 25 | 210 | RRRRIIIII| Tarukaja, Lunge
Mi Nigi         | 29 | 234 | RRRRIIIII| Rakunda
Mi Kushi        | 32 | 240 | RRRRIIIII| Sukukaja
Mi Saki         | 35 | 270 | RRRRIIIII| Mazanma, Mazionga, Tetrakarn,Mediarama

  Boss          HP     MP   PFITOEDCNM    Skills
Aciel        | 7000 | 2000 |RRRRRIEIII| Dragon Eye, Dekunda, Dekaja, 
                                         Sol N****, Tempest, Mana Drain
Skadi        | 4000 | 3000 |A    IIIII| Dragon Eye,Dekunda, Dekaja, Mazandyne,
                                         Tarukaja, Rakukaja, Earthquake,
                                         Thunderclap, Makajamon
Albion       | 2700 | 1000 |     IIIII| Heat Wave, Hades Blast, Stasis Blade,
                                         Guillotine, Conjuration
Zoa Tharmus  | 1300 |  300 | WE       | Samrecarm, Bufudyne, Mabufudyne
Zoa Luvah    | 1300 |  300 |   WE     | Samrecarm, Zandyne, Mazandyne
Zoa Urizen   | 1300 |  300 | EW       | Samrecarm, Agidyne, Maragidyne
Zoa Urthona  | 1300 |  300 |   EW     | Samrecarm, Ziodyne, Maziodyne


        Asakusa  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Bs Inugami      | 13 | 132 | I  W I   | Feral Bite, Rakunda, Panic Voice
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Fa Kelpie       | 26 | 210 |  R W     | Stun Bite, Pulinpa, MarinKarin,Diarama
Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus
Br Oni          | 25 | 264 |R       W | War Cry, Berserk
Fe Shikome      | 32 | 246 | W     IIR| Stone Gaze, Stun Needle, Laughter
Br Ikusa        | 44 | 364 |    W   I | Mudoon, Mighty Gust, Arid Needle
Sn Raja Naga    | 37 | 348 |RW A      | Shock, Tempest, Counter, Gathering
Dv Archangel    | 18 | 156 |  W  EW   | Hama, Mighty Gust, Tarukaja, Diarama
Dv Principality | 28 | 222 |     EW  W| Hamaon, Heat Wave, Diarama
Dv Power        | 33 | 320 |     EW W | Hamaon, Tarukaja, Guillotine
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Dv Dominion     | 50 | 390 |     EWW  |Tetrakarn,Violet Flash,Makajam,Diarahan
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne
Fa Troll        | 38 | 354 |  A      W| Berserk, Mabufula, Diarahan
Fa Setanta      | 43 | 400 |    E  WW | Dragon Eye,BeastEye,Tempest,Guillotine
Fa Oberon       | 46 | 354 |R      W  | Heat Wave, Makarakarn, Mediarama
Fa Titania      | 57 | 432 | RRRREE   | Glacial Blast, Pulinpa, Mediarahan
Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Ji Sarutahiko   | 35 | 392 |     II W | Dragon Eye, Beast Eye, Counter, Focus,
                                         Hell Thrust, Berserk
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze
Ji Gogmagog     | 55 | 456 |IWI   I   | Tarunda, Rakunda, Sukunda, Tornado,
                                         Berserk, Diarama
Br Shiki-Ouji   | 54 | 420 |IW   EE   | Mahamaon, Mamudoon, Stun Needle


        Mifunashiro

                  Lv    HP  PFITOEDCNM    Skills
Dv Power        | 33 | 320 |     EW W | Hamaon, Tarukaja, Guillotine
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Dv Dominion     | 50 | 390 |     EWW  |Tetrakarn,Violet Flash,Makajam,Diarahan
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze
Ji Sarutahiko   | 35 | 392 |     II W | Dragon Eye, Beast Eye, Counter, Focus,
                                         Hell Thrust, Berserk
Ji Gogmagog     | 55 | 456 |IWI   I   | Tarunda, Rakunda, Sukunda, Tornado,
                                         Berserk, Diarama
Br Shiki-Ouji   | 54 | 420 |IW   EE   | Mahamaon, Mamudoon, Stun Needle

  Boss          HP     MP   PFITOEDCNM    Skills
(Futomimi)   | 5500 | 2000 |R    IIIII| War Cry, Focus, Lunge, Dormina
Raphael      | 3000 | 1000 | RRRREEIII| Diarahan, Tetrakarn, Makarakarn,
                                         Stasis Blade
Uriel        | 3000 | 1000 | RRRREEIII| Beast Eye, Prominence, Megidola
Gabriel      | 3000 | 1500 | RRRREEIII| Holy Wrath, Radiance, Maziodyne


        Yuurakuchou Tunnel

                  Lv    HP  PFITOEDCNM    Skills
Ty Loki         | 52 | 432 |RRRRR  RRR| Dragon Eye, Beast Eye, Mabufudyne,
                                         Makajamon
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze
Fe Dakini       | 52 | 414 | RW       | Mamudo, Blight, Agidyne
Yo Efreet       | 52 | 402 | AW       | Maragidyne, Prominence, Makakaja
Nt Kaiwan       | 47 | 372 | RRRRWI   | Mudoon, Evil Gaze, Rakukaja, Sukukaja,
                                         Gathering, Sonic Wave, Charm Bite
Nt Loa          | 53 | 414 |     WIII | Mamudo, Mamudoon, Debilitate, Tetraja,
                                         Venom Bite, Stone Gaze, Last Resort
Ha Rakshasa     | 63 | 474 |   W WE   | Berserk, Stun Claw, Life Drain
Sn Quetzalcoatl | 55 | 492 |R IW      | Stone Bite, Berserk, Toxic Cloud
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry
Ji Gogmagog     | 55 | 456 |IWI   I   | Tarunda, Rakunda, Sukunda, Tornado,
                                         Berserk, Diarama
Br Shiki-Ouji   | 54 | 420 |IW   EE   | Mahamaon, Mamudoon, Stun Needle

  Boss          HP     MP   PFITOEDCNM    Skills
Trumpeter    |11000 | 5000 |     IIIII| Holy Melody, Evil Melody, Dekaja,
                                         Makakaja, Megidolaon, Maragidyne,
                                         Mabufudyne, Maziodyne, Mazandyne
Bishamon 1   | 4568 |  504 | EW  IIIII| Hassouhappa, Prominence, Holy Wrath,
                                         Focus, Diarahan


        Diet Building

                  Lv    HP  PFITOEDCNM    Skills
Yo Jinn         | 44 | 342 |    A   W |Zandyne,Taunt,Laughter,Kamikaze,Diarama
Yo Purski       | 48 | 390 |   WII    | Binding Cry, Panic Voice, Mazandyne,
                                         Chaos Blade
Yo Efreet       | 52 | 402 | AW       | Maragidyne, Prominence, Makakaja
Nt Kaiwan       | 47 | 372 | RRRRWI   | Mudoon, Evil Gaze, Rakukaja, Sukukaja,
                                         Gathering, Sonic Wave, Charm Bite
Nt Loa          | 53 | 414 |     WIII | Mamudo, Mamudoon, Debilitate, Tetraja,
                                         Venom Bite, Stone Gaze, Last Resort
Nt Queen Mab    | 56 | 571 | RRRR     | Dragon Eye,Dormina,Tarukaja,Maziodyne,
                                      Makarakarn, Diarahan, Mediarama, Tetraja
Fl Decarabia    | 58 | 450 | RRRR I   | Tetrakarn,Sukukaja,Eternal Rest,Megido
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry
Vl Girimehkala  | 58 | 474 |E     I   | Debilitate, Binding Cry

  Boss          HP     MP   PFITOEDCNM    Skills
Surt         | 5000 | 3000 |RA   IIIII| Beast Eye, Dekunda,Retaliate,Hellfire,
                                         Ragnarok, Tempest, Hell Thrust
Mada         | 2500 |  747 |A    IIIII| Beast Eye, Dekunda,Debilitate,Agidyne,
                                         Intoxicate, Hades Blast, Gathering
+ nx Pazuzu  |  432 |  192 |  W   I   | Hell Gaze, Arid Needle, Tentarafoo,
                                         Wet Wind, Mediarama
Mot          | 3500 | 3000 |IIAWEIIIII| Beast Eye, Dekunda, Makakaja, Avenge,
                                         Megidolaon, Mazandyne,Tempest,Diarama
Mithra       | 4500 | 3000 |     IIIII| Dragon Eye, Debilitate, Holy Wrath,
                                         Mudoon, Mamudoon, Hamaon, Mahamaon,
                                         Megidola
Samael       | 8500 | 4000 |     IIIII| Beast Eye, Dekaja, Dekunda, Rakukaja,
                                         God's Curse, Retaliate, Maragidyne,
                                         Megidola, Megidolaon

        OW - Obelisk  (2/2)

                  Lv    HP  PFITOEDCNM    Skills
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne
Nt Queen Mab    | 56 | 571 | RRRR     | Dragon Eye,Dormina,Tarukaja,Maziodyne,
                                      Makarakarn, Diarahan, Mediarama, Tetraja
Fl Decarabia    | 58 | 450 | RRRR I   | Tetrakarn,Sukukaja,Eternal Rest,Megido
Ra Gurr         | 63 | 541 |     WE II| Mamudoon, Avenge, Venom Claw, Zandyne,
                                         Bolt Storm
Wi Hresvelgr    | 75 | 600 |rWE   I   | Mabufudyne, Wing Buffet, Iron Claw,
                                         Anti-Phys


        Tower of Kagutsuchi

                  Lv    HP  PFITOEDCNM    Skills
Yo Purski       | 48 | 390 |   WII    | Binding Cry, Panic Voice, Mazandyne,
                                         Chaos Blade
Fl Decarabia    | 58 | 450 | RRRR I   | Tetrakarn,Sukukaja,Eternal Rest,Megido
Dv Throne       | 64 | 598 | AW  EW   | Mahamaon, Holy Wrath, Prominence,
                                         Mediarahan, Mute Gaze
Vl Tao Tie      | 65 | 567 |      IW  | Hell Gaze, Megido, Life Drain,
                                         Makajamon, Tetraja
Sn Yurlungur    | 66 | 633 | IIII  WWW| Rakukaja, Bolt Storm, Wind Cutter,
                                         Mediarahan
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry
Fl Flauros      | 68 | 574 |      E W | War Cry, Deathbound, Iron Claw
Ra Gurr         | 63 | 541 |     WE II| Mamudoon, Avenge, Venom Claw, Zandyne,
                                         Bolt Storm
Ha Legion       | 49 | 546 |r  W WE   | Mamudoon, Hell Gaze, Tetrakarn,
                                         Anti-Phys, Deathtouch
Fo Shadow       | 52 | 420 |R   WWI   | Mudoon, Tarukaja, Rakukaja, Sukukaja,
                                         Makakaja, Mazionga, Mana Drain
Nt Queen Mab    | 56 | 571 | RRRR     | Dragon Eye,Dormina,Tarukaja,Maziodyne,
                                      Makarakarn, Diarahan, Mediarama, Tetraja
Nt Lilith       | 80 | 720 | RRRRII   | Allure, Hell Gaze, Maziodyne,
                                         Megidola, Mana Drain
Nt Nyx          | 70 | 561 | RRRR     | Dormina, Eternal Rest, Glacial Blast,
                                         Debilitate, Makarakarn, Mana Drain
Ty Abaddon      | 69 | 817 | RRRRIE   | Panic Voice, Hades Blast, Retaliate,
                                         Mabufudyne
Ty Aciel        | 77 | 873 | RRRRIE   | Dragon Eye, Beast Eye, Mabufudyne,
                                         Tetrakarn
Ty Surt         | 74 | 999 | AW  RIRII| War Cry, Hellfire, Ragnarok
Ty Mot          | 91 | 759 |   W IIIII| Maragidyne, Mazandyne, Megidolaon,
                                         Makakaja
Vl Girimehkala  | 58 | 474 |E     I   | Debilitate, Binding Cry
Fe Rangda       | 72 | 607 |E  W      | Debilitate, Hellfire, Stun Claw
Vl Mada         | 83 | 739 |A     IW  | Debilitate, Hades Blast, Intoxicate,
                                         Diarahan

  Boss          HP     MP   PFITOEDCNM    Skills
Ahriman 1    | 6000 | 3000 |     EEIII| Agidyne, Maragidyne, Bufudyne,
                                         Mabufudyne, Ziodyne, Maziodyne,
                                         Zandyne, Mazandyne, Hell's Call
Ahriman 2    |10000 | 6000 |     EEIII| Apocalypse, Megidolaon, Tentacle,
                                         Dekunda, Dekaja
Thor         | 8000 | 3000 |   E EIRII| Dragon Eye, Dekaja, Dekunda, Tarukaja,
                                         Makakaja, Ziodyne, Maziodyne, Focus,
                                         Bolt Storm, Hell Thrust, Guillotine
Noah 1       | 8000 | 4000 |Evar.EEIII| Aurora, Agidyne, Bufudyne, Ziodyne,
                                         Zandyne
Noah 2       |15000 | 5000 |Evar.EEIII| Dekunda, Dekaja, Aurora, Domination,
                                  Maragidyne, Mabufudyne, Maziodyne, Mazandyne
Baal Avatar  |13000 | 5000 |     EIIII| Beast Eye, Bael's Bane, Mahamaon,
                                         Holy Wrath, Radiance, Megidola
Flauros Hallel 6700 | 3000 |     EIIII| Diarahan,Dekaja,Tetrakarn,Hassouhappa,
                                         Tarukaja, Makakaja,Rakukaja,Sukukaja,
                                         Maragidyne, Mazandyne,
Ose Hallel   | 6700 | 3000 |     EIRRR| Diarahan, Dragon Eye, Dekunda, Dekaja,
                                         Tetrakarn, Makarakarn, Rakunda,
                                         Chaos Blade, Maziodyne, Mabufudyne

Kagutsuchi 1 |20000 | 7000 |     IIIII| Dekunda, Vast Light, Phase Shift,
                                         Maragidyne, Mabufudyne, Maziodyne,
                                         Mazandyne, Megidola
Kagutsuchi 2 |40000 |10000 |     IIIII| Dragon Eye, Dekunda, Vast Light,
                                         Infinite Light, Maragidyne,
                                         Mabufudyne, Maziodyne, Mazandyne
Lucifer      |65535 |65535 |RRRRRIIIII| Dekunda, Dekaja, Evil Gleam,
                                         Prominence, Glacial Blast, Megidola


        Labyrinth of Amala - First Kalpa

                  Lv    HP  PFITOEDCNM    Skills
Ha Yaka         | 17 | 150 |  W  WI   | Mazio, Tarunda, Venom Claw,
                                         Deathtouch, Dia, Diarama
Bs Nekomata     | 18 | 156 |   WA     | Marin Karin, Feral Claw, Stun Needle
Yo Koppa        | 19 | 156 |    I  W  | Tarukaja, Wing Buffet, Shibaboo,
                                         Zanma, Gathering, Kamikaze
Yo Dis          | 23 | 198 | A        | Stone Gaze, Agilao, Makajam
Ha Chatterskull | 20 | 156 | A   WIW  | Sukunda, Hell Thrust, Stun Gaze,
                                         Last Resort
Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus

El Flaemis      | 20 | 188 | AW  II   | Makakaja, Maragi, Media
Fa Pyro Jack    | 19 | 162 | AW       | Agi, Maragi, Agilao
Fe Taraka       | 20 | 180 |  W     I | Heat Wave, Rakukaja, Shibaboo
Me Sati         | 48 | 549 | AW  E    | Allure, Agidyne, Maragidyne

Wi Raijuu       | 25 | 204 |   AW I   | Feral Claw, Needle Rush, Shock
Fa Kelpie       | 26 | 210 |  R W     | Stun Bite, Pulinpa, MarinKarin,Diarama
Fl Forneus      | 20 | 220 |  AW  I   | Bufula, Mabufula, Stun Bite
Sn Naga         | 28 | 264 | W A      | Tarukaja, Hell Thrust, Zionga
Fl Eligor       | 29 | 288 |R  W  I   | Dragon Eye, Beast Eye, Rakukaja,
                                         Mudo, Berserk
Vl Arahabaki    | 30 | 294 |IWEWWIIWWW| Dragon Eye, Beast Eye, Stone Gaze,
                                         Mabufula

Yo Karasu       | 28 | 234 |    E  W  | Agilao
Nt Incubus      | 25 | 198 |    W    I| Sexy Gaze, Evil Gaze, Life Drain
Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet
Br Oni          | 25 | 264 |R       W | War Cry, Berserk
Fl Berith       | 37 | 360 |RAW   I   | Heat Wave, Hellfire


        Labyrinth of Amala - Second Kalpa

                  Lv    HP  PFITOEDCNM    Skills
Fo Blob         | 16 | 156 |RwWwwWI   | Toxic Sting, Zanma
Fo Black Ooze   | 28 | 264 |RwwWwWI   | Panic Voice, Mute Gaze, Deathtouch,
                                         Gathering
Fo Phantom      | 42 | 336 |R   WWI   | Tarunda, Dekaja, Mazionga, Ziodyne,
                                         Mana Drain, Kamikaze, Last Resort

Br Momunofu     | 20 | 180 |R      WWW| Lunge, Focus
Br Oni          | 25 | 264 |R       W | War Cry, Berserk
Br Ikusa        | 44 | 364 |    W   I | Mudoon, Mighty Gust, Arid Needle
Br Shiki-Ouji   | 54 | 420 |IW   EE   | Mahamaon, Mamudoon, Stun Needle

Wi Zhen         |  6 |  65 | W    IRRR| Toxic Sting, Wing Buffet, War Cry
Wi Bicorn       | 15 | 150 |   W  IRRR| Charm Bite, Pulinpa, Stun Gaze
Wi Raijuu       | 25 | 204 |   AW I   | Feral Claw, Needle Rush, Shock
Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Wi Mothman      | 43 | 416 | I W  I   | Panic Voice, Evil Gaze
Wi Hresvelgr    | 75 | 600 |rWE   I   | Mabufudyne, Wing Buffet, Iron Claw,
                                         Anti-Phys

Vl Tao Tie      | 65 | 567 |      IW  | Hell Gaze, Megido, Life Drain,
                                         Makajamon, Tetraja
Fl Flauros      | 68 | 574 |      E W | War Cry, Deathbound, Iron Claw
Nt Nyx          | 70 | 561 | RRRR     | Dormina, Eternal Rest, Glacial Blast,
                                         Debilitate, Makarakarn, Mana Drain
Ty Abaddon      | 69 | 817 | RRRRIE   | Panic Voice, Hades Blast, Retaliate,
                                         Mabufudyne

        Labyrinth of Amala - Third Kalpa

                  Lv    HP  PFITOEDCNM    Skills
Nt Succubus     | 37 | 296 |     W   I| Sexy Gaze, Dormina, Eternal Rest
Fa Troll        | 38 | 354 |  A      W| Berserk, Mabufula, Diarahan
Dv Virtue       | 41 | 400 |    WEW   |Mahama,Thunderclap,Makarakarn,Mediarama
Fl Berith       | 37 | 360 |RAW   I   | Heat Wave, Hellfire
Sn Raja Naga    | 37 | 348 |RW A      | Shock, Tempest, Counter, Gathering
Fa Oberon       | 46 | 354 |R      W  | Heat Wave, Makarakarn, Mediarama
Br Ikusa        | 44 | 364 |    W   I | Mudoon, Mighty Gust, Arid Needle
Fa Setanta      | 43 | 400 |    E  WW | Dragon Eye,BeastEye,Tempest,Guillotine
Av Yatagarasu   | 46 | 522 |    EE    | Violet Flash, Wind Cutter, Force Boost
De Amaterasu    | 56 | 756 | I   II   | Debilitate, Tetrakarn, Godly Light,
                                         Prominence, Prayer
                  Lv    HP  PFITOEDCNM
Mi Ara          | 25 | 210 | RRRRIIIII| Tarukaja, Lunge
Yo Onkot        | 37 | 288 |R      WW | Brutal Slash, Tarukaja, Sukukaja,
                                         Tetrakarn
Fe Yaksini      | 43 | 348 |   WI     | Dragon Eye, Beast Eye, Retaliate,
                                         Guillotine, Binding Cry, Tentarafoo
Ji Titan        | 49 | 416 |   WI     | Retaliate, Guillotine, Fire Breath,
                                         Stun Gaze
Fl Ose          | 45 | 570 |      I W | Dragon Eye, War Cry, Blight, Focus
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry

Vl Baphomet     | 33 | 320 |     WE   | Evil Gaze, Makakaja, Maragion
Yo Jinn         | 44 | 342 |    A   W |Zandyne,Taunt,Laughter,Kamikaze,Diarama
Yo Efreet       | 52 | 402 | AW       | Maragidyne, Prominence, Makakaja
Vl Pazuzu       | 45 | 432 |  W   I   | Hell Gaze, Arid Needle, Tentarafoo,
                                         Wet Wind, Mediarama
Nt Queen Mab    | 56 | 571 | RRRR     | Dragon Eye,Dormina,Tarukaja,Maziodyne,
                                      Makarakarn, Diarahan, Mediarama, Tetraja

Ty Loki         | 52 | 432 |RRRRR  RRR| Dragon Eye, Beast Eye, Mabufudyne,
                                         Makajamon
Nt Kaiwan       | 47 | 372 | RRRRWI   | Mudoon, Evil Gaze, Rakukaja, Sukukaja,
                                         Gathering, Sonic Wave, Charm Bite
Nt Loa          | 53 | 414 |     WIII | Mamudo, Mamudoon, Debilitate, Tetraja,
                                         Venom Bite, Stone Gaze, Last Resort
Fl Decarabia    | 58 | 450 | RRRR I   | Tetrakarn,Sukukaja,Eternal Rest,Megido
Vl Arahabaki    | 30 | 294 |IWEWWIIWWW| Dragon Eye, Beast Eye, Stone Gaze,
                                         Mabufula
Ha Pisaca       | 28 | 270 | W    II I| Venom Bite, Stun Gaze, Sonic Wave,
                                         Life Drain, Gathering
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne
Sn Naga         | 28 | 264 | W A      | Tarukaja, Hell Thrust, Zionga

Ks Mikazuchi    | 45 | 558 |   EWI    | Ziodyne,Mazionga,Bolt Storm,Dark Sword
De Atavaka      | 47 | 603 |     EE WW| Retaliate, Mighty Gust, Chaos Blade,
                                         Binding Cry

  Boss          HP     MP   PFITOEDCNM    Skills
Raidou       | 5000 | 3000 |     IIIII| Boogie-Woogie,EnterYoshitsune,Provoke,
                                         Raptor Guardian, Mokoi Boomerang,
                                         Mishaguji Raiden, Hitokoto Storm,
                                         Tekisatsu, Jiraiya Dance
Dante        | 5000 | 3000 |     IIIII| E & I, Rebellion, Holy Star, Provoke,
                                         Bullet Time, Whirlwind, Roundtrip,
                                         Stinger, Showtime

        Labyrinth of Amala - Fourth Kalpa

                  Lv    HP  PFITOEDCNM    Skills
Bs Orthrus      | 34 | 340 | AW       | War Cry, StunClaw,FireBreath,FireBoost
Nt Loa          | 53 | 414 |     WIII | Mamudo, Mamudoon, Debilitate, Tetraja,
                                         Venom Bite, Stone Gaze, Last Resort
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry

Ty Loki         | 52 | 432 |RRRRR  RRR| Dragon Eye, Beast Eye, Mabufudyne,
                                         Makajamon
Fe Dakini       | 52 | 414 | RW       | Mamudo, Blight, Agidyne
Fl Decarabia    | 58 | 450 | RRRR I   | Tetrakarn,Sukukaja,Eternal Rest,Megido
Ho Chimera      | 55 | 639 | A   I  WW| Fire Breath, Iron Claw, Kamikaze
Sn Quetzalcoatl | 55 | 492 |R IW      | Stone Bite, Berserk, Toxic Cloud
Vl Girimehkala  | 58 | 474 |E     I   | Debilitate, Binding Cry

Ha Pisaca       | 28 | 270 | W    II I| Venom Bite, Stun Gaze, Sonic Wave,
                                         Life Drain, Gathering
Ha Legion       | 49 | 546 |r  W WE   | Mamudoon, Hell Gaze, Tetrakarn,
                                         Anti-Phys, Deathtouch
Ha Rakshasa     | 63 | 474 |   W WE   | Berserk, Stun Claw, Life Drain
Ra Gurr         | 63 | 541 |     WE II| Mamudoon, Avenge, Venom Claw, Zandyne,
                                         Bolt Storm
Ty Mot          | 91 | 759 |   W IIIII| Maragidyne, Mazandyne, Megidolaon,
                                         Makakaja

Vl Tao Tie      | 65 | 567 |      IW  | Hell Gaze, Megido, Life Drain,
                                         Makajamon, Tetraja
Fl Flauros      | 68 | 574 |      E W | War Cry, Deathbound, Iron Claw
Nt Nyx          | 70 | 561 | RRRR     | Dormina, Eternal Rest, Glacial Blast,
                                         Debilitate, Makarakarn, Mana Drain
Ty Abaddon      | 69 | 817 | RRRRIE   | Panic Voice, Hades Blast, Retaliate,
                                         Mabufudyne
Ji Gogmagog     | 55 | 456 |IWI   I   | Tarunda, Rakunda, Sukunda, Tornado,
                                         Berserk, Diarama

  Boss          HP     MP   PFITOEDCNM    Skills
Beelzebub F  |16000 |10000 |R RRREEIII| Death Flies, Dekunda, Dekaja, Focus,
                                      Mazanma, Mazionga, Mazandyne, Maziodyne,
                                      Megidolaon

        Labyrinth of Amala - Fifth Kalpa

                  Lv    HP  PFITOEDCNM    Skills
Fe Taraka       | 20 | 180 |  W     I | Heat Wave, Rakukaja, Shibaboo
Yo Dis          | 23 | 198 | A        | Stone Gaze, Agilao, Makajam
Nt Succubus     | 37 | 296 |     W   I| Dormina, Eternal Rest, Sexy Gaze
Fa Titania      | 57 | 432 | RRRREE   | Glacial Blast, Pulinpa, Mediarahan
Fe Yaksini      | 43 | 348 |   WI     | Dragon Eye, Beast Eye, Retaliate,
                                         Guillotine, Binding Cry, Tentarafoo
Me Sati         | 48 | 549 | AW  E    | Allure, Agidyne, Maragidyne
Fe Dakini       | 52 | 414 | RW       | Mamudo, Blight, Agidyne
Me Scathach     | 64 | 729 |   WII I  | Mazandyne, Thunderclap, Wind Cutter
Nt Queen Mab    | 56 | 571 | RRRR     | Dragon Eye,Dormina,Tarukaja,Maziodyne,
                                      Makarakarn, Diarahan, Mediarama, Tetraja
Nt Lilith       | 80 | 720 | RRRRII   | Allure, Hell Gaze, Maziodyne,
                                         Megidola, Mana Drain
Nt Nyx          | 70 | 561 | RRRR     | Dormina, Eternal Rest, Glacial Blast,
                                         Debilitate, Makarakarn, Mana Drain
La Kali         | 69 | 810 | IW  IE   | Fog Breath, Dark Sword, Deathbound,
                                         Avenge, Tentarafoo

Wi Nue          | 31 | 258 | WI   I   | War Cry, Mamudo, Stun Claw,Ice Breath,
                                         Dark Howl
Bs Orthrus      | 34 | 340 | AW       | War Cry, StunClaw,FireBreath,FireBoost
Bs Badb Catha   | 23 | 186 |R  W      | Needle Rush, Wing Buffet
Yo Onkot        | 37 | 288 |R      WW | Brutal Slash, Tarukaja, Sukukaja,
                                         Tetrakarn
Ho Baihu        | 43 | 522 | WI  I    | Stone Bite, Focus, Bufudyne
Av Yatagarasu   | 46 | 522 |    EE    | Violet Flash, Wind Cutter, Force Boost
Ho Chimera      | 55 | 639 | A   I  WW| Fire Breath, Iron Claw, Kamikaze
Bs Sparna       | 54 | 408 |    E  III| Fog Breath, Sukukaja, Zandyne
Bs Cerberus     | 61 | 592 |REW       | IronClaw,Hellfire,Retaliate,BindingCry
Av Barong       | 60 | 684 |   A EW   | Glacial Blast, Binding Cry, Iron Claw,
                                         Bolt Storm, Mediarahan
Ra Gurr         | 63 | 541 |     WE II| Mamudoon, Avenge, Venom Claw, Zandyne,
                                         Bolt Storm
Wi Hresvelgr    | 75 | 600 |rWE   I   | Mabufudyne, Wing Buffet, Iron Claw,
                                         Anti-Phys
Vl Girimehkala  | 58 | 474 |E     I   | Debilitate, Binding Cry

Ty Loki         | 52 | 432 |RRRRR  RRR| Dragon Eye, Beast Eye, Mabufudyne,
                                         Makajamon
Vl Tao Tie      | 65 | 567 |      IW  | Hell Gaze, Megido, Life Drain,
                                         Makajamon, Tetraja
Sn Quetzalcoatl | 55 | 492 |R IW      | Stone Bite, Berserk, Toxic Cloud
Sn Yurlungur    | 66 | 633 | IIII  WWW| Rakukaja, Bolt Storm, Wind Cutter,
                                         Mediarahan
Fl Flauros      | 68 | 574 |      E W | War Cry, Deathbound, Iron Claw
De Odin         | 65 | 648 |  I W     | Deathbound, Bufudyne, Mabufudyne,
                                         Agidyne, Maragidyne, Makajamon
Ty Abaddon      | 69 | 817 | RRRRIE   | Panic Voice, Hades Blast, Retaliate,
                                         Mabufudyne
Ty Aciel        | 77 | 873 | RRRRIE   | Dragon Eye, Beast Eye, Mabufudyne,
                                         Tetrakarn
Ty Surt         | 74 | 999 | AW  RIRII| War Cry, Hellfire, Ragnarok
Ty Mot          | 91 | 759 |   W IIIII| Maragidyne, Mazandyne, Megidolaon,
                                         Makakaja
Vl Mada         | 83 | 739 |A     IW  | Debilitate, Hades Blast, Intoxicate,
                                         Diarahan

  Boss          HP     MP   PFITOEDCNM    Skills
Metatron     |16000 |10000 |RR RRIIIII| Dekaja, Dekunda, Debilitate, Mahamaon,
                                         Tarukaja, Makakaja, Fire of Sinai,
                                         Megidolaon, Holy Wrath

        Bandou Shrine

                  Lv    HP  PFITOEDCNM    Skills
Ho Baihu        | 43 | 522 | WI  I    | Stone Bite, Focus, Bufudyne
Me Sati         | 48 | 549 | AW  E    | Allure, Agidyne, Maragidyne
Ks Mikazuchi    | 45 | 558 |   EWI    | Ziodyne,Mazionga,Bolt Storm,Dark Sword
Ho Chimera      | 55 | 639 | A   I  WW| Fire Breath, Iron Claw, Kamikaze
Av Yatagarasu   | 46 | 522 |    EE    | Violet Flash, Wind Cutter, Force Boost
Av Barong       | 60 | 684 |   A EW   | Glacial Blast, Binding Cry, Iron Claw,
                                         Bolt Storm, Mediarahan
De Atavaka      | 47 | 603 |     EE WW| Retaliate, Mighty Gust, Chaos Blade,
                                         Binding Cry
De Amaterasu    | 56 | 756 | I   II   | Debilitate, Tetrakarn, Godly Light,
                                         Prominence, Prayer
Me Scathach     | 64 | 729 |   WII I  | Mazandyne, Thunderclap, Wind Cutter
De Odin         | 65 | 648 |  I W     | Deathbound, Bufudyne, Mabufudyne,
                                         Agidyne, Maragidyne, Makajamon
La Kali         | 69 | 810 | IW  IE   | Fog Breath, Dark Sword, Deathbound,
                                         Avenge, Tentarafoo
Fu Beiji-Weng   | 61 | 756 |RW   II   | Mamudoon, Hell Gaze, Holy Wrath,
                                         Stasis Blade, Thunderclap

  Boss          HP     MP   PFITOEDCNM    Skills
Bishamon 2   |20000 |10000 | EW  IIIII| Dragon Eye, Dekaja,Debilitate,Tempest,
                                         Tarukaja, Makakaja, Hellfire,
                                         Agidyne, Maragidyne, Prominence,
                                         Megidolaon
Zouchou      |20000 |10000 |    WIIIII| Dragon Eye, Beast Eye,Tarunda,Rakunda,
                                         Tarukaja, Makakaja, Rakukaja, Focus,
                                         Ziodyne, Maziodyne, Bolt Storm,
                                         Megidolaon, Life Drain
Koumoku      |20000 |10000 |   WEIIIII| Dragon Eye, Focus, Deathbound,Berserk,
                                         Makakaja,Rakukaja,Rakunda,Megidolaon,
                                         Zandyne, Mazandyne, Wind Cutter
Jikoku       |20000 |10000 | WE  IIIII| Dragon Eye, Beast Eye,Tetracarn,Focus,
                                         Tarukaja, Makakaja, Rakukaja,Tarunda,
                                         Bufudyne, Mabufudyne, Glacial Blast,
                                         Megidolaon, Rakunda


  --------------------------------------------------------------------------

                              Encounter List                        A05


- The list isn't 100% complete, but it's close enough. Getting the data
on rare encounters is time-consuming, to say the least. I'm not putting
any more time into it, though, so what's there is there.
- The order of the encounters is not very consistent. In some places,
there are encounters that are far more common than others, in which
case I've put these at the top. Conversely, rare encounters will be in
the bottom. Mostly, though, I have similar encounters grouped together.
- Most encounters in the game feature the possibility of follow-up
encounters, meaning one encounter may be followed up by a specific other
encounter. The odds vary depending on the encounter, but in general
they're pretty low (around 10% or so). You can increase the odds with
the Encounter Up effect, in which case you can even get chains that go
beyond just two battles.
- The letters indicate which encounter can be followed up by which. Eg.
D-H means encounter D can chain into H, etc.
- There are some encounters where the follow-up encounter may vary
between two different ones.
- Exp values listed are the minimum figures (ie. 5/9x), since it's
inevitable.

- The following dungeons have a high follow-up rate: Amala Network,
Mantra HQ, Assembly of Nihilo, Kabukichou Prison, Obelisk, Amala Network 2,
Yoyogi Park, Amala Temple, Tower of Kagutsuchi.
- The Second, Third, Fourth, and Fifth Kalpas of the Labyrinth of Amala
are missable, as you can no longer unlock them once you've been to the
final dungeon, the Tower of Kagutsuchi.
- To gain access to Bandou Shrine, you need to collect all Magatama. In
other words, you need to beat the Puzzle Boy mini-game.



                Shinjuku Medical Center

        1F - Lobby

       Exp    Mc
    |    4 |   40 | 2× Fo Will o' Wisp
    |    6 |   48 | 2× Ji Kodama
    |    3 |   24 |    Ji Kodama
    |    2 |   20 |    Fo Will o' Wisp

        1F - East Corridors

    |    2 |   20 |    Fo Will o' Wisp
    |    3 |   24 |    Ji Kodama
    |    4 |   40 | 2× Fo Will o' Wisp
    |    6 |   48 | 2× Ji Kodama

        2F - East & Walkway

    |    3 |   24 |    Ji Kodama
    |    6 |   48 | 2× Ji Kodama
    |    2 |   20 |    Fo Will o' Wisp
    |    4 |   40 | 2× Fo Will o' Wisp

        2F - Annex + 2F Annex Lobby

A-B |    3 |   24 |    Ji Kodama
    |    6 |   48 | 2× Ji Kodama
    |    7 |   64 |    Ji Kodama       2× Fo Will o' Wisp
B   |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
C-D |    2 |   20 |    Fo Will o' Wisp
    |    4 |   40 | 2× Fo Will o' Wisp
D   |    6 |   60 | 3× Fo Will o' Wisp
    |    5 |   27 |    Ha Preta
    |   10 |   54 | 2× Ha Preta

        1F - Annex - East

    |    7 |   64 |    Ji Kodama       2× Fo Will o' Wisp
D   |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
    |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
C-D |    3 |   24 |    Ji Kodama
    |    6 |   48 | 2× Ji Kodama
A-B |    2 |   20 |    Fo Will o' Wisp
    |    4 |   40 | 2× Fo Will o' Wisp
B   |    6 |   60 | 3× Fo Will o' Wisp
    |    5 |   27 |    Ha Preta

        B1 - Underground Facility
    East
A-B |    3 |   24 |    Ji Kodama
    |    6 |   48 | 2× Ji Kodama
    |    7 |   64 |    Ji Kodama       2× Fo Will o' Wisp
B   |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
E-F |    2 |   20 |    Fo Will o' Wisp
    |    4 |   40 | 2× Fo Will o' Wisp
F   |    6 |   60 | 3× Fo Will o' Wisp
C-D |    5 |   27 |    Ha Preta
    |   10 |   54 | 2× Ha Preta
D   |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
    |    9 |   67 |    Ha Preta        2× Fo Will o' Wisp
    |   14 |   94 | 2× Ha Preta        2× Fo Will o' Wisp

    Middle
A-B |    3 |   24 |    Ji Kodama
    |    6 |   48 | 2× Ji Kodama
    |    7 |   64 |    Ji Kodama       2× Fo Will o' Wisp
B   |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
C-D |    5 |   27 |    Ha Preta
    |   10 |   54 | 2× Ha Preta
D   |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
E-F |    2 |   20 |    Fo Will o' Wisp
F   |    6 |   60 | 3× Fo Will o' Wisp
    |    5 |   27 |    Br Shikigami
    |   10 |   54 | 2× Br Shikigami

    West
A-B |    5 |   27 |    Br Shikigami
    |   10 |   54 | 2× Br Shikigami
B   |   15 |   81 | 3× Br Shikigami
    |   12 |   60 | 2× Ji Hua Po
    |   18 |   90 | 3× Ji Hua Po
    |   16 |   84 |    Ji Hua Po       2× Br Shikigami
    |   18 |  108 | 2× Ji Hua Po       2× Ji Kodama
    |   11 |   75 |    Br Shikigami    2× Ji Kodama
    |   16 |  102 | 2× Br Shikigami    2× Ji Kodama
    |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
    |   14 |   94 | 2× Ha Preta        2× Fo Will o' Wisp
    |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
    |    6 |   48 | 2× Ji Kodama

        1F - Annex - West

A-B |   15 |   81 | 3× Br Shikigami
B-C |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
C-D |    5 |   27 |    Br Shikigami
D-K |   14 |   94 | 2× Ha Preta        2× Fo Will o' Wisp
E-C |   16 |   84 |    Ji Hua Po       2× Br Shikigami
F-J |   18 |   90 | 3× Ji Hua Po
G-C |   18 |  108 | 2× Ji Hua Po       2× Ji Kodama
H-K |   16 |  102 | 2× Br Shikigami    2× Ji Kodama
I-K |   11 |   75 |    Br Shikigami    2× Ji Kodama
J-C |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
K-D |   12 |   60 | 2× Ji Hua Po
L-J |   10 |   54 | 2× Br Shikigami

        1F - Annex Lobby

A-B |   15 |   81 | 3× Br Shikigami
B-A |    5 |   27 |    Br Shikigami
C-B |   18 |   90 | 3× Ji Hua Po
D-B |   12 |   60 | 2× Ji Hua Po
E-D |   11 |   75 |    Br Shikigami    2× Ji Kodama
F-C |   16 |  102 | 2× Br Shikigami    2× Ji Kodama
G-D |   16 |   84 | 2× Ji Hua Po       Br Shikigami
H-L |   18 |  108 | 2× Ji Hua Po       2× Ji Kodama
I-B |   10 |   71 |    Ha Preta           Ji Kodama          Fo Will o' Wisp
J-B |   14 |   94 | 2× Ha Preta        2× Fo Will o' Wisp
K-B |   10 |   88 | 2× Ji Kodama       2× Fo Will o' Wisp
L-E |   10 |   54 | 2× Br Shikigami



                OW - Shinjuku / Yoyogi (Overworld)

A-B |   12 |   66 | 2× Wi Zhen
B-E |    6 |   60 | 3× Fo Will o' Wisp
C-G |    4 |   40 | 2× Fo Will o' Wisp
D-A |    8 |   80 | 4× Fo Will o' Wisp
E-A |   10 |   73 |    Wi Zhen         2× Fo Will o' Wisp
F-D |   16 |  106 | 2× Wi Zhen         2× Fo Will o' Wisp
G-F |    6 |   33 |    Wi Zhen


                OW - Shibuya

A-D |   24 |  132 | 4× Wi Zhen
B-H |   12 |   66 | 2× Wi Zhen
C-E |    6 |   33 |    Wi Zhen
D-C |    4 |   40 | 2× Fo Will o' Wisp
E-F |    8 |   80 | 4× Fo Will o' Wisp
F-E |   16 |  106 | 2× Wi Zhen         2× Fo Will o' Wisp
G-B |   10 |   73 |    Wi Zhen         2× Fo Will o' Wisp
H-A |    6 |   60 | 3× Fo Will o' Wisp


                Yoyogi Park - West Plaza

    |    2 |   22 |    Fa Pixie
    |    4 |   44 | 2× Fa Pixie
    |    6 |   66 | 3× Fa Pixie



                Shibuya Underground Mall

        B1 - South

A-E |   16 |  102 | 2× Br Shikigami    2× Ji Kodama
B-D |   20 |  112 | 2× Fo Mou-Ryou     2× Fo Will o' Wisp
C-AI|   16 |   72 | 2× Fo Mou-Ryou
D-G |   10 |   74 |    Ji Hua Po       2× Fa Pixie
E-A |   16 |   72 | 2× Fe Datsue-Ba
F-J |    8 |   36 |    Fe Datsue-Ba
G-B |   14 |   84 |    Fe Datsue-Ba    2× Ji Kodama
H-D |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami
I-C |   14 |   66 | 2× Fo Slime
J-D |   19 |   93 | 2× Fo Slime           Ha Preta
K-J |   11 |   76 |    Ji Hua Po          Ji Kodama          Fa Pixie
L-K |   15 |   81 | 3× Ha Preta

        B1 - North

A-K |   16 |   72 | 2× Fe Datsue-Ba
B-I |   14 |   84 |    Fe Datsue-Ba    2× Ji Kodama
C-J |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami
D-I |   32 |  144 | 4× Fo Mou-Ryou
E-F |    8 |   36 |    Fo Mou-Ryou
F-I |   11 |   76 |    Ji Hua Po          Ji Kodama          Fa Pixie
G-B |   10 |   74 |    Ji Hua Po       2× Fa Pixie
H-A |   14 |   66 | 2× Fo Slime
I-C |   15 |   81 | 3× Ha Preta
J-G |   19 |   93 | 2× Fo Slime           Ha Preta
K-A |   24 |  108 | 3× Fo Mou-Ryou
L-F |   32 |  144 | 4× Fe Datsue-Ba

        B2

A-E |   22 |  120 | 2× Fe Datsue-Ba    2× Ji Kodama
F-J |   20 |  112 | 2× Fo Mou-Ryou     2× Fo Will o' Wisp
B-J |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami
C-K |   16 |   72 | 2× Fo Mou-Ryou
D-E |   40 |  180 | 5× Fo Mou-Ryou
G-B |   36 |  184 | 4× Fo Mou-Ryou     2× Fo Will o' Wisp
H-D |   28 |  168 | 2× Fe Datsue-Ba    4× Ji Kodama
I-C |   32 |  144 | 4× Fe Datsue-Ba
E-F |   16 |  104 | 2× Ji Hua Po       2× Fa Pixie
J-E |   24 |  120 | 2× Fo Slime        2× Ha Preta
K-A |   21 |   99 | 3× Fo Slime
L-C |   28 |  132 | 4× Fo Slime



                Amala Network  (temp)

        B3 & B2 - West

A-C |   16 |  200 | 2× El Erthys
B-E |    8 |  100 |    El Erthys
C-H |   24 |  108 | 3× Fo Mou-Ryou
D-B |    8 |   36 |    Fo Mou-Ryou
E-A |   16 |   72 | 2× Fo Mou-Ryou
F-B |   20 |  112 | 2× Fo Mou-Ryou     2× Fo Will o' Wisp
G-I |   15 |  100 |    El Aeros
H-A |   30 |  200 | 2× El Aeros
I-BF|   38 |  300 |    El Aeros        2× El Erthys

        B2 - East / B1 - West & Middle

A-F |   38 |  300 | 2× El Aeros           El Erthys
B-G |   16 |  200 | 2× El Erthys
C-H |    8 |  100 |    El Erthys
D-IJ|    8 |   36 |    Fo Mou-Ryou
E-F |   15 |  100 |    El Aeros
F-G |   45 |  300 | 3× El Aeros
G-H |   46 |  400 | 2× El Aeros        2× El Erthys
H-A |   32 |  400 | 4× El Erthys
I   |   40 |  180 | 5× Fo Mou-Ryou
J   |   32 |  188 | 3× Fo Mou-Ryou     4× Fo Will o' Wisp

        B1 - South / Northeast & 1F

A-F |   45 |  252 |    Ha Choronzon    2× El Aeros
B-E |   31 |  252 |    Ha Choronzon    2× El Erthys
C-E |   38 |  252 |    Ha Choronzon       El Aeros           El Erthys
D-C |   15 |   52 |    Ha Choronzon
E-AB|   46 |  400 | 2× El Aeros        2× El Erthys
F-B |   38 |  300 | 2× El Aeros           El Erthys
G-J |   15 |  100 |    El Aeros
H-E |   30 |  200 | 2× El Aeros
I-F |   45 |  300 | 3× El Aeros
J-F |   60 |  400 | 4× El Aeros
K-N |    8 |   36 |    Fo Mou-Ryou
L-D |   16 |   72 | 2× Fo Mou-Ryou
M-D |   24 |  108 | 3× Fo Mou-Ryou
N-D |   32 |  144 | 4× Fo Mou-Ryou
O-R |    8 |  100 |    El Erthys
P-E |   16 |  200 | 2× El Erthys
Q-E |   24 |  300 | 3× El Erthys
R-E |   32 |  400 | 4× El Erthys



                Ginza  (temp)

        Fountain Area

A-C |    8 |   36 |    Fa Jack Frost
B-E |   16 |   72 | 2× Fa Jack Frost
C-G |   14 |   66 |    Fa Jack Frost      Ji Hua Po
D-I |   20 |   96 |    Fa Jack Frost   2× Ji Hua Po
E-B |   22 |  102 | 2× Fa Jack Frost      Ji Hua Po
F-I |   12 |   60 | 2× Ji Hua Po
G-B |   18 |   90 | 3× Ji Hua Po
H-J |   10 |   74 |    Ji Hua Po       2× Fa Pixie
I-E |   16 |  104 | 2× Ji Hua Po       2× Fa Pixie
J-D |   11 |   76 |    Ji Hua Po          Ji Kodama          Fa Pixie

        The Rest

A-CD|   15 |   52 |    Dv Angel
B-P |   20 |   80 | 2× Nt Lilim
C-S |   40 |   98 |    Ha Chatterskull
D-T |   50 |  152 |    Ha Chatterskull 2× Ha Preta
E-S |   60 |  206 |    Ha Chatterskull 4× Ha Preta
F-K |   16 |   70 |    Yo Apsaras         Ji Hua Po
G-KE|   22 |  100 |    Yo Apsaras      2× Ji Hua Po
H-N |   24 |  106 |    Yo Apsaras         Fa Jack Frost      Ji Hua Po
I-Q |   26 |  110 | 2× Yo Apsaras         Ji Hua Po
J-H |   20 |   80 | 2× Yo Apsaras
K-G |   30 |  120 | 3× Yo Apsaras
L-N |   10 |   40 |    Nt Lilim
M-P |   30 |  120 | 3× Nt Lilim
N-O |   40 |  160 | 4× Nt Lilim
O-E |   30 |  104 | 2× Dv Angel
P-R |   45 |  156 | 3× Dv Angel
Q-C |   15 |   52 |    Ha Choronzon
R-B |   30 |  104 | 2× Ha Choronzon
S-Q |   50 |  188 |    Ha Yaka         4× Ha Preta
T-D |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami



                OW - Ginza

A-B |   12 |   66 | 2× Wi Zhen
B-H |   30 |  165 | 5× Wi Zhen
C-B |   63 |  190 |    Nt Fomor        2× Dv Angel
D-B |   54 |  171 |    Nt Fomor           Dv Angel           Wi Zhen
E-J |   15 |   52 |    Dv Angel
F-I |   30 |  104 | 2× Dv Angel
G-H |   45 |  156 | 3× Dv Angel
H-G |   66 |  172 | 2× Nt Fomor
I-F |   33 |   86 |    Nt Fomor
J-F |   24 |  132 | 4× Wi Zhen



                Harumi Warehouse

A-E |   50 |  152 |    Ha Chatterskull 2× Ha Preta
B-E |   40 |   98 |    Ha Chatterskull
C-F |   60 |  206 |    Ha Chatterskull 4× Ha Preta
D-B |   15 |   52 |    Ha Choronzon
E-A |   30 |  104 | 2× Ha Choronzon
F-E |   50 |  188 |    Ha Yaka         4× Ha Preta



                Great Underpass of Ginza

        B1 - East End

A-KI|   94 |  306 | 4× Ji Sudama       2× Fo Slime
B-KI|   47 |  153 | 2× Ji Sudama          Fo Slime
C-OD|   54 |  186 | 2× Ji Sudama       2× Fo Slime
D-KH|   60 |  180 | 3× Ji Sudama
E-D |    9 |   72 | 3× Ji Kodama
F-D |   15 |  120 | 5× Ji Kodama
G-DP|    7 |   33 |    Fo Slime
H-D |   14 |   66 | 2× Fo Slime
I-F |   21 |   99 | 3× Fo Slime
J-E |   35 |  165 | 5× Fo Slime
K-QD|   41 |  141 |    Fo Blob         2× Fo Slime
L-DO|   55 |  207 |    Fo Blob         4× Fo Slime
M-G |   81 |  261 |    Fo Blob         2× Ji Sudama       2× Fo Slime
N-K |   61 |  219 | 2× Ji Sudama       3× Fo Slime
O-I |   89 |  312 | 4× Ji Sudama       3× Ji Kodama
P-K |   40 |  120 | 2× Ji Sudama
Q-F |   20 |   60 |    Ji Sudama

        Waters

A-C |   22 |   65 |    Yo Isora
B-A |   44 |  130 | 2× Yo Isora
C-B |   66 |  195 | 3× Yo Isora

        West of Town / Middle Areas

A-E |   81 |  225 | 3× Fo Blob
B-E |  108 |  300 | 4× Fo Blob
C-K |   94 |  270 | 2× Fo Blob         2× Ji Sudama
D-L |  134 |  390 | 2× Fo Blob         4× Ji Sudama
E-L |   60 |  180 | 3× Ji Sudama
F-  |  120 |  360 | 6× Ji Sudama
G-E |   66 |  195 | 3× Sn Nozuchi
H-A |  102 |  305 |    Sn Nozuchi      4× Ji Sudama
I-L |  124 |  370 | 2× Sn Nozuchi      4× Ji Sudama
J-B |   84 |  250 | 2× Sn Nozuchi      2× Ji Sudama
K-B |   40 |   98 |    Ha Chatterskull
L-G |   80 |  196 | 2× Ha Chatterskull

        West Areas

A-DE|  124 |  370 | 2× Sn Nozuchi      4× Ji Sudama
B-F |  106 |  315 | 3× Sn Nozuchi      2× Ji Sudama
C-D |   88 |  260 | 4× Sn Nozuchi
D-JI|   40 |   98 |    Ha Chatterskull
E-JO|   80 |  196 | 2× Ha Chatterskull
F-MI|  120 |  294 | 3× Ha Chatterskull
G-K |   80 |  218 |    Ha Chatterskull 2× Ji Sudama
H-JO|  120 |  338 |    Ha Chatterskull 4× Ji Sudama
I-DF|   77 |  216 |    Nt Fomor        2× Sn Nozuchi
J-EC|   66 |  172 | 2× Nt Fomor
K-M |   99 |  258 | 3× Nt Fomor
L-E |  100 |  300 | 5× Ji Sudama
M-I |   60 |  180 | 3× Ji Sudama
N-I |  121 |  345 | 3× Fo Blob         2× Ji Sudama
O-H |  108 |  300 | 4× Fo Blob
P-  |  121 |  346 |    Nt Fomor        4× Sn Nozuchi



                OW - Ikebukuro  (temp)

A-F |   12 |   66 | 2× Wi Zhen
B-E |   24 |  132 | 4× Wi Zhen
C-A |  124 |  370 | 2× Sn Nozuchi      4× Ji Sudama
D-B |   88 |  260 | 4× Sn Nozuchi
E-I |   45 |  156 | 3× Dv Angel
F-A |   30 |  104 | 2× Dv Angel
G-A |   44 |  130 | 2× Sn Nozuchi
H-F |   62 |  185 |    Sn Nozuchi      2× Ji Sudama
I-E |   84 |  250 | 2× Sn Nozuchi      2× Ji Sudama
J-E |   66 |  195 | 3× Sn Nozuchi



                Ikebukuro  (temp)

        West & Main Hall & East Hall

A-FH|   93 |  246 |    Bs Nekomata     2× Ha Yaka
B-G |  153 |  406 |    Bs Nekomata     4× Ha Yaka
C-M |  116 |  312 | 2× Bs Nekomata     2× Wi Bicorn
D-O |   40 |  120 | 2× Bs Inugami
E-N |   60 |  180 | 3× Bs Inugami
F-D |   80 |  240 | 4× Bs Inugami
G-ON|   65 |  190 |    Wi Bicorn       2× Bs Inugami
H-K |   90 |  260 | 2× Wi Bicorn       2× Bs Inugami
I-C |   25 |   70 |    Wi Bicorn
J-G |   75 |  210 | 3× Wi Bicorn
K-Q |   60 |  160 | 2× Ha Yaka
L-M |  120 |  320 | 4× Ha Yaka
M-FJ|   80 |  196 | 2× Br Momunofu
N-E |  120 |  294 | 3× Br Momunofu
O-I |  160 |  392 | 4× Br Momunofu
P-BJ|   80 |  218 |    Br Momunofu     2× Bs Inugami
Q-A |  120 |  316 | 2× Br Momunofu     2× Bs Inugami
R-A |   90 |  238 |    Br Momunofu     2× Wi Bicorn
S-A |  130 |  336 | 2× Br Momunofu     2× Wi Bicorn
T-D |   98 |  254 |    Br Momunofu        Bs Nekomata        Wi Bicorn

        East Corridors

A-Q |   80 |  218 |    Br Momunofu     2× Bs Inugami
B-L |  120 |  316 | 2× Br Momunofu     2× Bs Inugami
C-J |  130 |  336 | 2× Br Momunofu     2× Wi Bicorn
D-HI|   98 |  254 |    Br Momunofu        Bs Nekomata        Wi Bicorn
E-ON|   80 |  196 | 2× Br Momunofu
F-I |  120 |  294 | 3× Br Momunofu
G-H |  160 |  392 | 4× Br Momunofu
H-M |   40 |  120 | 2× Bs Inugami
I-C |   60 |  180 | 3× Bs Inugami
J-Q |   65 |  190 |    Wi Bicorn       2× Bs Inugami
K-E |   90 |  260 | 2× Wi Bicorn       2× Bs Inugami
L-B |   25 |   70 |    Wi Bicorn
M-E |   75 |  210 | 3× Wi Bicorn
N-I |  100 |  280 | 4× Wi Bicorn
O-H |  116 |  312 | 2× Bs Nekomata     2× Wi Bicorn
P-B |   93 |  246 |    Bs Nekomata     2× Ha Yaka
Q-A |  153 |  406 |    Bs Nekomata     4× Ha Yaka
R   |    2 |   10 |       Manikin
S   |    4 |   20 | 2×    Manikin
 


                Mantra Headquarters  (temp)

        1F

A-H |   58 |  130 |    Br Oni
B-J |  116 |  260 | 2× Br Oni
C-K |  174 |  390 | 3× Br Oni
D-I |  108 |  270 |    Br Oni          2× Wi Bicorn
E-K |  138 |  326 |    Br Oni          2× Fe Taraka
F-J |  118 |  290 |    Br Oni          2× Ha Yaka
G-D |   80 |  196 | 2× Fe Taraka
H-F |  120 |  294 | 3× Fe Taraka
I-G |   66 |  172 | 2× Bs Nekomata
J-B |   99 |  258 | 3× Bs Nekomata
K-C |   73 |  206 |    Bs Nekomata     2× Bs Inugami

        B1

A-LP|  108 |  276 | 3× Fa Pyro Jack
B-IG|  144 |  368 | 4× Fa Pyro Jack
C-FK|  180 |  460 | 5× Fa Pyro Jack
D-F |  166 |  406 |    Br Oni          3× Fa Pyro Jack
E-MQ|  130 |  314 |    Br Oni          2× Fa Pyro Jack
F-B |  124 |  302 |    Br Oni          2× Bs Nekomata
G-C |  108 |  270 |    Br Oni          2× Wi Bicorn
H-B |  118 |  290 |    Br Oni          2× Ha Yaka
I-C |  148 |  370 |    Br Oni          3× Ha Yaka
J-O |   58 |  130 |    Br Oni
K-O |  174 |  390 | 3× Br Oni
L-B |   80 |  196 | 2× Fe Taraka
M-D |  120 |  294 | 3× Fe Taraka
N-PI|  112 |  282 |    Fe Taraka       2× Fa Pyro Jack
O-FH|  148 |  374 |    Fe Taraka       3× Fa Pyro Jack
P-C |   99 |  258 | 3× Bs Nekomata
Q-E |   66 |  172 | 2× Bs Nekomata

        2F & 3F

A-LM|   58 |  130 |    Br Oni
B-JK|  116 |  260 | 2× Br Oni
C-N |  174 |  390 | 3× Br Oni
D-M |  108 |  270 |    Br Oni          2× Wi Bicorn
E-C |  118 |  290 |    Br Oni          2× Ha Yaka
F-I |  148 |  370 |    Br Oni          3× Ha Yaka
G-L |  124 |  302 |    Br Oni          2× Bs Nekomata
H-KI|  138 |  326 |    Br Oni          2× Fe Taraka
I-MH|   73 |  206 |    Bs Nekomata     2× Bs Inugami
J-B |   66 |  172 | 2× Bs Nekomata
K-D |   99 |  258 | 3× Bs Nekomata
L-B |   80 |  196 | 2× Fe Taraka
M-GD|  120 |  294 | 3× Fe Taraka
N-C |  101 |  201 |    Be Orthrus

        60F~64F  (temp)

A-B |   51 |  116 |    Bs Badb Catha
B-A |  204 |  464 | 4× Bs Badb Catha
C-D |  153 |  348 | 3× Bs Badb Catha
D-C |  102 |  232 | 2× Bs Badb Catha

        60F~64F  (after AoN)

    |  102 |  232 | 2× Bs Badb Catha
    |   51 |  116 |    Bs Badb Catha
    |  153 |  348 | 3× Bs Badb Catha



                Ginza  (after Mantra HQ)

        Fountain Area & North Wing

A-I |   80 |  196 | 2× Br Momunofu
B-U |   10 |   40 |    Nt Lilim
C-G |   40 |  160 | 4× Nt Lilim
D-Q |  101 |  201 |    Be Orthrus
E-Q |  108 |  276 | 3× Fa Pyro Jack
F-C |   44 |  128 |    Fa Pyro Jack       Fa Jack Frost
G-J |  124 |  348 | 3× Fa Pyro Jack    2× Fa Jack Frost
H-NW|   24 |  106 |    Yo Apsaras         Fa Jack Frost      Ji Hua Po
I-P |   20 |   80 | 2× Yo Apsaras
J-S |   11 |   76 |    Ji Hua Po          Ji Kodama          Fa Pixie
K-V |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami
L-H |   60 |  180 | 3× Bs Inugami
M-Q |   73 |  206 |    Bs Nekomata     2× Bs Inugami
N-I |  116 |  312 | 2× Bs Nekomata     2× Wi Bicorn
O-H |  148 |  374 |    Fe Taraka       3× Fa Pyro Jack
P-H |  120 |  294 | 3× Fe Taraka
Q-T |   50 |  152 |    Ha Chatterskull 2× Ha Preta
R-MQ|   30 |  104 | 2× Ha Choronzon
S-R |   90 |  238 |    Br Momunofu     2× Wi Bicorn
T-C |  108 |  270 |    Br Oni          2× Wi Bicorn
U-K |  138 |  326 |    Br Oni          2× Fe Taraka
V-B |  174 |  390 | 3× Br Oni
W-  |  106 |  292 | 2× Bs Nekomata     2× Bs Inugami

        West Wing

A-H |   80 |  196 | 2× Br Momunofu
B-V |   10 |   40 |    Nt Lilim
C-C |   40 |  160 | 4× Nt Lilim
D-Q |  101 |  201 |    Be Orthrus
E-Q |  108 |  276 | 3× Fa Pyro Jack
F-Q |   44 |  128 |    Fa Pyro Jack       Fa Jack Frost
G-R |  124 |  348 | 3× Fa Pyro Jack    2× Fa Jack Frost
H-BN|   24 |  106 |    Yo Apsaras         Fa Jack Frost      Ji Hua Po
I-U |   20 |   80 | 2× Yo Apsaras
J-C |   11 |   76 |    Ji Hua Po          Ji Kodama          Fa Pixie
K-B |   18 |   90 |    Fe Datsue-Ba    2× Br Shikigami
L-H |   60 |  180 | 3× Bs Inugami
M-R |   73 |  206 |    Bs Nekomata     2× Bs Inugami
N-B |  116 |  312 | 2× Bs Nekomata     2× Wi Bicorn
O-  |  148 |  374 |    Fe Taraka       3× Fa Pyro Jack
P-H |  120 |  294 | 3× Fe Taraka
Q-C |   50 |  152 |    Ha Chatterskull 2× Ha Preta
R-Q |   30 |  104 | 2× Ha Choronzon
S-R |   90 |  238 |    Br Momunofu     2× Wi Bicorn
T-C |  108 |  270 |    Br Oni          2× Wi Bicorn
U-B |  138 |  326 |    Br Oni          2× Fe Taraka
V-B |  174 |  390 | 3× Br Oni
W-  |  106 |  292 | 2× Bs Nekomata     2× Bs Inugami



                Assembly of Nihilo  (temp)

        B10 - Cube Area

A-G |   73 |  184 |    Fl Forneus         Nt Fomor
B-G |  106 |  270 |    Fl Forneus      2× Nt Fomor
C-J |  112 |  282 |    Fl Forneus      2× Yo Koppa
D-J |  116 |  288 | 2× Fl Forneus         Yo Koppa
E-J |  120 |  294 | 3× Fl Forneus
F-I |   40 |   98 |    Fl Forneus
G-B |  144 |  368 | 4× Yo Koppa
H-B |   72 |  184 | 2× Yo Koppa
I-E |   36 |   92 |    Yo Koppa        2× Nt Fomor
J-E |   99 |  258 | 3× Nt Fomor
K-G |   33 |   86 |    Nt Fomor
L-G |  109 |  276 |    Fl Forneus         Yo Koppa           Nt Fomor

        B10 - Corridor

A-J |  120 |  294 | 3× Fl Forneus
B-I |   80 |  196 | 2× Fl Forneus
C-H |   40 |   98 |    Fl Forneus
D-C |  144 |  368 | 4× Yo Koppa
E-C |  108 |  276 | 3× Yo Koppa
F-B |   72 |  184 | 2× Yo Koppa
G-A |   36 |   92 |    Yo Koppa
H-G |   99 |  258 | 3× Nt Fomor
I-E |   66 |  172 | 2× Nt Fomor
J-D |   33 |   86 |    Nt Fomor

        B11

A-H |  124 |  302 |    Nt Incubus      2× Nt Fomor
B-K |  138 |  326 |    Nt Incubus      2× Fl Forneus
C-G |   94 |  222 |    Nt Incubus         Yo Koppa
D-K |  130 |  314 |    Nt Incubus      2× Yo Koppa
E-H |  174 |  390 | 3× Nt Incubus
F-I |   58 |  130 |    Nt Incubus
G-K |  120 |  294 | 3× Fl Forneus
H-A |  112 |  282 |    Fl Forneus      2× Yo Koppa
I-B |  144 |  368 | 4× Yo Koppa
J-E |   72 |  184 | 2× Yo Koppa
K-E |   99 |  258 | 3× Nt Fomor
L-G |   91 |  216 |    Nt Incubus         Nt Fomor

        B12 & B13

A-F |  153 |  348 | 3× Yo Dis
B-L |   84 |  202 |    Yo Dis             Nt Fomor
C-I |  131 |  312 |    Yo Dis          2× Fl Forneus
D-I |  120 |  294 |    Yo Dis             Yo Koppa           Nt Fomor
E-G |   51 |  116 |    Yo Dis
F-B |  188 |  444 | 2× Nt Incubus      2× Yo Koppa
G-A |  156 |  358 | 2× Nt Incubus         Fl Forneus
H-L |  109 |  246 |    Nt Incubus         Yo Dis
I-K |  174 |  390 | 3× Nt Incubus
J-C |   58 |  130 |    Nt Incubus
K-I |   87 |  208 |    Yo Dis             Yo Koppa
L-A |  144 |  368 | 4× Yo Koppa

        B10~14 - Spiral Staircase

A-G |  192 |  420 |    Fl Eligor       2× Nt Incubus
B-H |  148 |  344 |    Fl Eligor       2× Yo Koppa
C-D |  185 |  406 |    Fl Eligor          Nt Incubus         Yo Dis
D-C |  153 |  348 | 3× Yo Dis
E-A |  102 |  232 | 2× Yo Dis
F-B |   51 |  116 |    Yo Dis
G-B |  174 |  390 | 3× Nt Incubus
H-D |  116 |  260 | 2× Nt Incubus
I-E |   58 |  130 |    Nt Incubus
J-C |  188 |  444 | 2× Nt Incubus      2× Yo Koppa
K-B |  167 |  376 | 2× Nt Incubus         Yo Dis

        B14 & B15

A-D |  192 |  420 |    Fl Eligor       2× Nt Incubus
B-G |  148 |  344 |    Fl Eligor       2× Yo Koppa
C-H |  185 |  406 |    Fl Eligor          Nt Incubus         Yo Dis
D-A |  153 |  348 | 3× Yo Dis
E-B |   51 |  116 |    Yo Dis
F-A |  123 |  300 |    Yo Dis          2× Yo Koppa
G-B |  174 |  390 | 3× Nt Incubus
H-B |  167 |  376 | 2× Nt Incubus         Yo Dis
I-D |  163 |  368 |    Fl Eligor          Yo Dis             Yo Koppa
J-C |  188 |  444 | 2× Nt Incubus      2× Yo Koppa
K-I |  166 |  406 |    Nt Incubus      3× Yo Koppa
L-  |   58 |  130 |    Nt Incubus



                OW - Ikebukuro  (after seeing Gozu-Tennou the second time)

A-C |   66 |  172 | 2× Dv Archangel
B-D |   99 |  258 | 3× Dv Archangel
C-A |  153 |  348 | 3× Bs Badb Catha
D-E |   24 |  132 | 4× Wi Zhen
E-A |   45 |  156 | 3× Dv Angel
F-B |  102 |  232 | 2× Bs Badb Catha



                Kabukichou Prison  (pseudo-temp)

        1F

A-J |   91 |  260 |    Sn Naga         4× Ha Preta
B-J |  152 |  358 | 2× Sn Naga         2× Ha Preta
C-H |  202 |  464 | 2× Sn Naga         2× Ha Yaka
D-J |   71 |  152 |    Sn Naga
E-J |  142 |  304 | 2× Sn Naga
F-H |  213 |  456 | 3× Sn Naga
G-H |   70 |  214 | 2× Ha Yaka         2× Ha Preta
H-E |   25 |  135 | 5× Ha Preta
I-E |   90 |  225 | 3× Ha Yaka
J-F |   60 |  320 | 4× Ha Yaka
K-E |  150 |  400 | 5× Ha Yaka
L-I |   10 |   54 | 2× Ha Preta

        1F - Mirage

A-J |   91 |  260 |    Sn Naga         4× Ha Preta
B-K |  152 |  358 | 2× Sn Naga         2× Ha Preta
C-I |  202 |  464 | 2× Sn Naga         2× Ha Yaka
D-J |   71 |  152 |    Sn Naga
E-N |  142 |  304 | 2× Sn Naga
F-M |  213 |  456 | 3× Sn Naga
G-A |  136 |  308 |    Sn Mizuchi         Ha Yaka            Ha Preta
H-Q |  172 |  353 |    Sn Mizuchi         Sn Naga
I-J |  101 |  201 |    Sn Mizuchi
J-D |   70 |  214 | 2× Ha Yaka         2× Ha Preta
K-  |   90 |  225 | 3× Ha Yaka
L-I |   60 |  320 | 4× Ha Yaka
M-E |  150 |  400 | 5× Ha Yaka
N-M |   10 |   54 | 2× Ha Preta
O-A |   15 |   81 | 3× Ha Preta
P-A |   20 |  108 | 4× Ha Preta
Q-E |   25 |  135 | 5× Ha Preta

        2F

A-F |  177 |  411 | 2× Sn Naga            Ha Yaka            Ha Preta
B-C |  202 |  464 | 2× Sn Naga         2× Ha Yaka
C-L |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
D-J |  213 |  456 | 3× Sn Naga
E-F |   71 |  152 |    Sn Naga
F-J |  209 |  497 | 3× Wi Raijuu          Ha Yaka            Ha Preta
G-I |   58 |  130 |    Wi Raijuu
H-L |  290 |  650 | 5× Wi Raijuu
I-G |   90 |  225 | 3× Ha Yaka
J-D |  150 |  400 | 5× Ha Yaka
K-D |   10 |   54 | 2× Ha Preta
L-D |   25 |  135 | 5× Ha Preta

        2F - Mirage

A-J |  202 |  402 | 2× Sn Mizuchi
B-J |  273 |  554 | 2× Sn Mizuchi         Sn Naga
C-H |  213 |  456 | 3× Sn Naga
D-J |  142 |  304 | 2× Sn Naga
E-J |   71 |  152 |    Sn Naga
F-D |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
G-E |  230 |  483 |    Sn Mizuchi         Sn Naga            Wi Raijuu
H-E |  275 |  591 |    Sn Mizuchi      3× Wi Raijuu
I-B |   58 |  130 |    Wi Raijuu
J-E |  290 |  650 | 5× Wi Raijuu
K-J |  101 |  201 |    Sn Mizuchi
L-  |  174 |  390 | 3× Wi Raijuu

        3F

A-E |  177 |  411 | 2× Sn Naga            Ha Yaka            Ha Preta
B-L |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
C-B |  217 |  492 |    Sn Naga         2× Wi Raijuu          Ha Yaka
D-B |  213 |  456 | 3× Ha Pisaca
E-K |   71 |  152 |    Ha Pisaca
F-A |  245 |  542 |    Ha Pisaca       3× Wi Raijuu
G-A |  213 |  456 |    Ha Pisaca       2× Sn Naga
H-B |  155 |  288 |    Fe Yaksini
I-B |   71 |  152 |    Sn Naga
J-K |   58 |  130 |    Wi Raijuu
K-B |   90 |  225 | 3× Ha Yaka
L-J |   70 |  214 | 2× Ha Yaka         2× Ha Preta

        3F - Mirage

A-B |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
B-L |   71 |  152 |    Ha Pisaca
C-R |  142 |  304 | 2× Ha Pisaca
D-I |  213 |  456 | 3× Ha Pisaca
E-J |  245 |  542 |    Ha Pisaca       3× Wi Raijuu
F-J |  213 |  456 |    Ha Pisaca       2× Sn Naga
G-EI|  213 |  456 | 3× Sn Naga
H-M |   71 |  152 |    Sn Naga
I-R |  101 |  201 |    Sn Mizuchi
J-A |  202 |  402 | 2× Sn Mizuchi
K-H |  303 |  603 | 3× Sn Mizuchi
L-B |  230 |  483 |    Sn Mizuchi         Sn Naga            Wi Raijuu
M-R |  288 |  613 |    Sn Mizuchi         Ha Pisaca       2× Wi Raijuu
N-R |  243 |  505 |    Sn Mizuchi      2× Ha Pisaca
O-B |  275 |  591 |    Sn Mizuchi      3× Wi Raijuu
P-B |  273 |  554 | 2× Sn Mizuchi         Sn Naga
Q-  |  174 |  390 | 3× Wi Raijuu
R-I |  290 |  650 | 5× Wi Raijuu
S-RB|  155 |  288 |    Fe Yaksini

        4F & 5F

A-G |  209 |  497 | 3× Wi Raijuu          Ha Yaka            Ha Preta
B-G |  258 |  564 | 2× Ha Pisaca       2× Wi Raijuu
C-J |   71 |  152 |    Ha Pisaca
D-I |  213 |  456 | 3× Ha Pisaca
E-G |  141 |  366 |    Ha Pisaca       2× Ha Yaka         2× Ha Preta
F-I |   91 |  260 |    Ha Pisaca       4× Ha Preta
G-L |   58 |  130 |    Wi Raijuu
H-E |   71 |  152 |    Sn Naga
I-B |  213 |  456 | 3× Sn Naga
J-J |  217 |  492 |    Sn Naga         2× Wi Raijuu          Ha Yaka
K-J |  155 |  288 |    Fe Yaksini
L-E |   90 |  225 | 3× Ha Yaka

        4F - Mirage

A-A |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
B-Q |   71 |  152 |    Sn Naga
C-H |  213 |  456 | 3× Sn Naga
D-  |  101 |  201 |    Sn Mizuchi
E-A |  202 |  402 | 2× Sn Mizuchi
F-Q |  303 |  603 | 3× Sn Mizuchi
G-P |  243 |  505 |    Sn Mizuchi      2× Ha Pisaca
H-M |  288 |  613 |    Sn Mizuchi         Ha Pisaca       2× Wi Raijuu
I-M |  260 |  532 | 2× Sn Mizuchi         Wi Raijuu
J-L |  273 |  554 | 2× Sn Mizuchi         Sn Naga
K-B |  273 |  554 | 2× Sn Mizuchi         Ha Pisaca
L-K |   71 |  152 |    Ha Pisaca
M-I |  142 |  304 | 2× Ha Pisaca
N-B |  213 |  456 | 3× Ha Pisaca
O-A |  258 |  564 |    Ha Pisaca          Sn Naga         2× Wi Raijuu
P-G |  213 |  456 |    Ha Pisaca       2× Sn Naga
Q-G |  245 |  542 |    Ha Pisaca       3× Wi Raijuu
R-M |  258 |  564 | 2× Ha Pisaca       2× Wi Raijuu
S-OU|  155 |  288 |    Fe Yaksini
T-H |  174 |  390 | 3× Wi Raijuu
U-L |  290 |  650 | 5× Wi Raijuu

        5F - Mirage

A-T |  288 |  613 |    Sn Mizuchi         Sn Naga         2× Wi Raijuu
B-O |  288 |  613 |    Sn Mizuchi         Ha Pisaca       2× Wi Raijuu
C-T |  243 |  505 |    Sn Mizuchi         Ha Pisaca          Sn Naga
D-O |  243 |  505 |    Sn Mizuchi      2× Ha Pisaca
E-O |  260 |  532 | 2× Sn Mizuchi         Wi Raijuu
F-  |  273 |  554 | 2× Sn Mizuchi         Ha Pisaca
G-J |  101 |  201 |    Sn Mizuchi
H-J |  202 |  402 | 2× Sn Mizuchi
I-  |  303 |  603 | 3× Sn Mizuchi
J-D |  245 |  542 |    Ha Pisaca       3× Wi Raijuu
K-R |  200 |  434 |    Ha Pisaca          Sn Naga            Wi Raijuu
L-D |  213 |  456 |    Ha Pisaca       2× Sn Naga
M-R |  258 |  564 | 2× Ha Pisaca       2× Wi Raijuu
N-  |   71 |  152 |    Ha Pisaca
O-J |  142 |  304 | 2× Ha Pisaca
P-T |  213 |  456 | 3× Ha Pisaca
Q-J |   71 |  152 |    Sn Naga
R-T |  213 |  456 | 3× Sn Naga
S-R |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
T-C |  290 |  650 | 5× Wi Raijuu
U-G |  174 |  390 | 3× Wi Raijuu
V-EA|  155 |  288 |    Fe Yaksini



                Kabukichou Prison  (post-boss)

        1F

A-F |   71 |  152 |    Sn Naga
B-G |  213 |  456 | 3× Sn Naga
C-I |   91 |  260 |    Sn Naga         4× Ha Preta
D-J |  152 |  358 | 2× Sn Naga         2× Ha Preta
E-K |  202 |  464 | 2× Sn Naga         2× Ha Yaka
F-H |  101 |  201 |    Sn Mizuchi
G-B |  136 |  308 |    Sn Mizuchi         Ha Yaka            Ha Preta
H-J |  172 |  353 |    Sn Mizuchi         Sn Naga
I-H |   90 |  225 | 3× Ha Yaka
J-F |  150 |  400 | 5× Ha Yaka
K-H |   25 |  135 | 5× Ha Preta
L-F |   10 |   54 | 2× Ha Preta

        2F

A-  |   58 |  130 |    Wi Raijuu
B-K |  290 |  650 | 5× Wi Raijuu
C-J |  209 |  497 | 3× Wi Raijuu          Ha Yaka            Ha Preta
D-K |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
E-I |  202 |  464 | 2× Sn Naga         2× Ha Yaka
F-J |  177 |  411 | 2× Sn Naga            Ha Yaka            Ha Preta
G-B |  101 |  201 |    Sn Mizuchi
H-E |  202 |  402 | 2× Sn Mizuchi
I-F |  275 |  591 |    Sn Mizuchi      3× Wi Raijuu
J-E |  230 |  483 |    Sn Mizuchi         Sn Naga            Wi Raijuu
K-L |  273 |  554 | 2× Sn Mizuchi         Sn Naga
L-G |   25 |  135 | 5× Ha Preta

        3F

A-E |   70 |  214 | 2× Ha Yaka         2× Ha Preta
B-G |  217 |  492 |    Sn Naga         2× Wi Raijuu          Ha Yaka
C-L |  177 |  411 | 2× Sn Naga            Ha Yaka            Ha Preta
D-C |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
E-A |   71 |  152 |    Ha Pisaca
F-B |  245 |  542 |    Ha Pisaca       3× Wi Raijuu
G-B |  213 |  456 |    Ha Pisaca       2× Sn Naga
H-B |  101 |  201 |    Sn Mizuchi
I-D |  230 |  483 |    Sn Mizuchi         Sn Naga            Wi Raijuu
J-B |  243 |  505 |    Sn Mizuchi      2× Ha Pisaca
K-D |  273 |  554 | 2× Sn Mizuchi         Sn Naga
L-G |  155 |  288 |    Fe Yaksini

        4F & 5F

A-E |   58 |  130 |    Wi Raijuu
B-C |  209 |  497 | 3× Wi Raijuu          Ha Yaka            Ha Preta
C-G |  217 |  492 |    Sn Naga         2× Wi Raijuu          Ha Yaka
D-  |  258 |  564 | 2× Sn Naga         2× Wi Raijuu
E-K |  213 |  456 | 3× Sn Naga
F-G |   71 |  152 |    Ha Pisaca
G-C |  258 |  564 | 2× Ha Pisaca       2× Wi Raijuu
H-B |  101 |  201 |    Sn Mizuchi
I-F |  303 |  603 | 3× Sn Mizuchi
J-D |  230 |  483 |    Sn Mizuchi         Sn Naga            Wi Raijuu
K-C |  288 |  613 |    Sn Mizuchi         Ha Pisaca       2× Wi Raijuu
L-C |  243 |  505 |    Sn Mizuchi      2× Ha Pisaca
M-C |  260 |  532 | 2× Sn Mizuchi         Wi Raijuu
N-G |  155 |  288 |    Fe Yaksini



                Ikebukuro Tunnel

        B2 - East Station

A-E |  124 |  274 | 2× Fa Kelpie
B-A |   54 |  150 | 2× Fo Blob
C-J |  186 |  411 | 3× Fa Kelpie
D-H |   20 |   60 |    Ji Sudama
E-A |   40 |  120 | 2× Ji Sudama
F-K |   60 |  180 | 3× Ji Sudama
G-E |    7 |   33 |    Fo Slime
H-I |   14 |   66 | 2× Fo Slime
I-H |   81 |  225 | 3× Fo Blob
J-A |  108 |  300 | 4× Fo Blob
K-G |  135 |  375 | 5× Fo Blob

        B1 - Tunnel / B2 - East

A-D |    7 |   33 |    Fo Slime
B-G |   68 |  216 | 2× Fo Blob         2× Fo Slime
C-B |   54 |  150 | 2× Fo Blob
D-E |   81 |  225 | 3× Fo Blob
E-B |  124 |  274 | 2× Fa Kelpie
F-L |  186 |  411 | 3× Fa Kelpie
G-J |  102 |  257 |    Fa Kelpie       2× Ji Sudama
H-J |  151 |  367 | 2× Fa Kelpie          Ji Sudama          Fo Slime
I-K |  178 |  424 | 2× Fa Kelpie       2× Fo Blob
J-C |   34 |  126 |    Ji Sudama       2× Fo Slime
K-F |   20 |   60 |    Ji Sudama
L-H |   60 |  180 | 3× Ji Sudama

        B3 & B4

A-L |  142 |  304 | 2× Fo Black Ooze
B-D |  284 |  608 | 4× Fo Black Ooze
C-J |  204 |  441 | 2× Fo Black Ooze      Fa Kelpie
D-G |   86 |  176 |    Wi Nue
E-L |  258 |  528 | 3× Wi Nue
F-N |  210 |  450 |    Wi Nue          2× Fa Kelpie
G-J |  314 |  656 | 2× Wi Nue          2× Fo Black Ooze
H-L |  155 |  288 |    Wi Mothman
I-  |  310 |  576 | 2× Wi Mothman
J-D |  465 |  864 | 3× Wi Mothman
K-N |  279 |  562 |    Wi Mothman      2× Fa Kelpie
L-N |  303 |  601 |    Wi Mothman         Wi Nue             Fa Kelpie
M-D |  312 |  616 |    Wi Mothman         Wi Nue             Fo Black Ooze
N-F |  106 |  210 |    Ji Sarutahiko
O-D |  177 |  362 |    Ji Sarutahiko      Fo Black Ooze
P-D |  301 |  636 |    Ji Sarutahiko      Fo Black Ooze   2× Fa Kelpie
Q-T |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
R-N |  416 |  786 |    Ji Sarutahiko   2× Wi Mothman
S-D |  347 |  674 |    Ji Sarutahiko      Wi Mothman         Wi Nue
T-L |  186 |  411 | 3× Fa Kelpie

        B5

A-L |  182 |  368 | 2× Fe Shikome
B-M |  273 |  552 | 3× Fe Shikome
C-M |  258 |  528 | 3× Wi Nue
D-F |  263 |  536 | 2× Wi Nue             Fe Shikome
E-I |  155 |  288 |    Wi Mothman
F-A |  310 |  576 | 2× Wi Mothman
G-M |  465 |  864 | 3× Wi Mothman
H-F |  332 |  648 |    Wi Mothman         Wi Nue             Fe Shikome
I-E |  492 |  944 | 2× Wi Mothman      2× Fe Shikome
J-A |  482 |  928 | 2× Wi Mothman      2× Wi Nue
K-F |  288 |  578 |    Ji Sarutahiko   2× Fe Shikome
L-AL|  278 |  562 |    Ji Sarutahiko   2× Wi Nue
M-E |  416 |  786 |    Ji Sarutahiko   2× Wi Mothman
N-E |  283 |  570 |    Ji Sarutahiko      Wi Nue             Fe Shikome
O-F |  347 |  674 |    Ji Sarutahiko      Wi Mothman         Wi Nue

        B2 - West Tunnels

A-N |  142 |  304 | 2× Fo Black Ooze
B-O |  284 |  608 | 4× Fo Black Ooze
C-J |  266 |  578 | 2× Fo Black Ooze   2× Fa Kelpie
D-E |  275 |  593 | 3× Fo Black Ooze      Fa Kelpie
E-R |   86 |  176 |    Wi Nue
F-N |  172 |  352 | 2× Wi Nue
G-D |  258 |  528 | 3× Wi Nue
H-J |  385 |  808 | 2× Wi Nue          3× Fo Black Ooze
I-Q |  155 |  288 |    Wi Mothman
J-Q |  310 |  576 | 2× Wi Mothman
K-D |  465 |  864 | 3× Wi Mothman
L-V |  482 |  928 | 2× Wi Mothman      2× Wi Nue
M-P |  452 |  880 | 2× Wi Mothman      2× Fo Black Ooze
N-P |  536 | 1016 | 3× Wi Mothman         Fo Black Ooze
O-R |  106 |  210 |    Ji Sarutahiko
P-F |  230 |  484 |    Ji Sarutahiko   2× Fa Kelpie
Q-F |  239 |  499 |    Ji Sarutahiko      Fo Black Ooze      Fa Kelpie
R-E |  301 |  636 |    Ji Sarutahiko      Fo Black Ooze   2× Fa Kelpie
S-V |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
T-F |  347 |  674 |    Ji Sarutahiko      Wi Mothman         Wi Nue
U-V |  416 |  786 |    Ji Sarutahiko   2× Wi Mothman
V-L |  186 |  411 | 3× Fa Kelpie

        B2 - West Station

A-B |  310 |  576 | 2× Wi Mothman
B-E |  106 |  210 |    Ji Sarutahiko
C-E |  142 |  304 | 2× Fo Black Ooze
D-E |  284 |  608 | 4× Fo Black Ooze
E-H |   86 |  176 |    Wi Nue
F-  |  172 |  352 | 2× Wi Nue
G-H |  258 |  528 | 3× Wi Nue
H-E |  155 |  288 |    Wi Mothman
I-E |  465 |  864 | 3× Wi Mothman
J-F |  239 |  499 |    Ji Sarutahiko      Fo Black Ooze      Fa Kelpie
K-E |  301 |  636 |    Ji Sarutahiko      Fo Black Ooze   2× Fa Kelpie
L-H |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
M-B |  416 |  786 |    Ji Sarutahiko   2× Wi Mothman
N-E |  186 |  411 | 3× Fa Kelpie



                OW - Asakusa

A-D |  102 |  232 | 2× Bs Badb Catha
B-D |   30 |  104 | 2× Dv Angel
C-A |   45 |  156 | 3× Dv Angel
D-C |   66 |  172 | 2× Dv Archangel
E-G |   99 |  258 | 3× Dv Archangel
F-C |  142 |  304 | 2× Dv Principality
G-B |  213 |  456 | 3× Dv Principality



                Asakusa

A-N |    6 |   48 | 2× Ji Kodama
B-N |   18 |   90 | 3× Ji Hua Po
C-E |   60 |  180 | 3× Ji Sudama
D-M |   73 |  206 |    Bs Nekomata     2× Bs Inugami
E-O |  213 |  456 | 3× Ha Pisaca
F-O |  213 |  456 | 3× Fo Black Ooze
G-B |  243 |  504 | 2× Wi Nue             Ha Pisaca
H-M |  278 |  562 | 2× Wi Nue             Ji Sarutahiko
I-O |  258 |  528 | 3× Wi Nue
J-C |  151 |  364 |    Fe Shikome      3× Ji Sudama
K-A |  233 |  488 |    Fe Shikome      2× Ha Pisaca
L-G |  273 |  552 | 3× Fe Shikome
M-C |  124 |  285 |    Bs Orthrus         Ji Sudama          Ji Kodama
N-A |  243 |  505 |    Bs Orthrus         Fo Black Ooze      Ha Pisaca
O-C |  278 |  561 |    Bs Orthrus         Wi Nue             Fe Shikome
P-D |  202 |  402 | 2× Bs Orthrus
Q-K |  303 |  603 | 3× Bs Orthrus



                OW - Shiba

A-B |  162 |  364 |    Dv Power        2× Dv Archangel
B-E |  142 |  304 | 2× Dv Principality
C-D |  213 |  456 | 3× Dv Principality
D-B |  102 |  232 | 2× Bs Badb Catha
E-C |  153 |  348 | 3× Bs Badb Catha
F-A |  204 |  464 | 4× Bs Badb Catha



                Assembly of Nihilo - Secondary Entrance

A-IH|  234 |  456 | 2× Nt Succubus
B-OC|  226 |  474 |    Nt Succubus        Nt Incubus         Yo Dis
C-B |  117 |  228 |    Nt Succubus
D-B |  351 |  684 | 3× Nt Succubus
E-C |  168 |  344 |    Nt Succubus        Yo Dis
F-H |  219 |  460 |    Nt Succubus     2× Yo Dis
G-C |  285 |  572 | 2× Nt Succubus        Yo Dis
H-B |  175 |  358 |    Nt Succubus        Nt Incubus
I-K |  233 |  488 |    Nt Succubus     2× Nt Incubus
J-A |  292 |  586 | 2× Nt Succubus        Nt Incubus
K-B |  116 |  260 | 2× Nt Incubus
L-CE|  174 |  390 | 3× Nt Incubus
M-K |  160 |  362 |    Nt Incubus      2× Yo Dis
N-K |  167 |  376 | 2× Nt Incubus         Yo Dis
O-I |  102 |  232 | 2× Yo Dis
P-E |  153 |  348 | 3× Yo Dis



                OW - Obelisk

A-B |  288 |  576 | 3× Dv Power
B-CE|  213 |  456 | 3× Dv Principality
C-D |  153 |  348 | 3× Bs Badb Catha
D-C |   96 |  192 |    Dv Power
E-I |   71 |  152 |    Dv Principality
F-G |  192 |  384 | 2× Dv Power
G-H |  142 |  304 | 2× Dv Principality
H-F |  102 |  232 | 2× Bs Badb Catha
I-B |   51 |  116 |    Bs Badb Catha



                Obelisk

        1F, 15F, 18F, 24F, 26F, 30F, 32F, B2

A-T |  198 |  424 |    Vl Baphomet     2× Yo Dis
B-F |   96 |  192 |    Vl Baphomet
C-F |  192 |  384 | 2× Vl Baphomet
D-H |  288 |  576 | 3× Vl Baphomet
E-T |  243 |  504 |    Fl Eligor          Vl Baphomet        Yo Karasu
F-B |  198 |  428 |    Fl Eligor          Yo Karasu          Yo Dis
G-B |  203 |  436 | 2× Fl Eligor          Yo Dis
H-E |   76 |  160 |    Fl Eligor
I-L |  152 |  320 | 2× Fl Eligor
J-E |  228 |  480 | 3× Fl Eligor
K-P |  223 |  472 |    Vl Arahabaki    2× Yo Karasu
L-I |  228 |  476 |    Vl Arahabaki       Vl Baphomet        Yo Dis
M-I |  208 |  444 |    Vl Arahabaki       Fl Eligor          Yo Dis
N-L |   81 |  168 |    Vl Arahabaki
O-L |  162 |  336 | 2× Vl Arahabaki
P-T |  243 |  504 | 3× Vl Arahabaki
Q-P |  143 |  336 |    Yo Karasu       2× Yo Koppa
R-E |  142 |  304 | 2× Yo Karasu
S-C |  213 |  456 | 3× Yo Karasu
T-E |   51 |  116 |    Yo Dis

        40F, 42F, 50F, 52F, 60F, 61F, 65F, 70F

A-EB|  351 |  684 | 3× Nt Succubus
B-C |  162 |  336 | 2× Vl Arahabaki
C-B |  351 |  684 | 3× Fl Berith
D-K |  142 |  304 | 2× Yo Karasu
E-J |  213 |  456 | 3× Yo Karasu
F-M |  233 |  488 |    Nt Succubus     2× Nt Incubus
G-S |  117 |  228 |    Nt Succubus
H-CQ|  234 |  456 | 2× Nt Succubus
I-E |   96 |  192 |    Vl Baphomet
J-M |  192 |  384 | 2× Vl Baphomet
K-N |  288 |  576 | 3× Vl Baphomet
L-H |  168 |  344 |    Fl Berith          Yo Dis
M-A |  309 |  612 |    Fl Berith       2× Vl Baphomet
N-B |  269 |  548 |    Fl Berith       2× Fl Eligor
O-J |  285 |  572 | 2× Fl Berith          Yo Dis
P-H |  117 |  228 |    Fl Berith
Q-H |  234 |  456 | 2× Fl Berith
R-A |   81 |  168 |    Vl Arahabaki
S-Q |  243 |  504 | 3× Vl Arahabaki

        75F, 77F, 90F, 93F, 95F

A-T |  142 |  304 | 2× Yo Karasu
B-J |  213 |  456 | 3× Yo Karasu
C-L |   96 |  192 |    Vl Baphomet
D-L |  192 |  384 | 2× Vl Baphomet
E-B |  288 |  576 | 3× Vl Baphomet
F-G |  263 |  536 | 2× Vl Baphomet        Yo Karasu
G-Q |  117 |  228 |    Nt Succubus
H-  |  234 |  456 | 2× Nt Succubus
I-M |  351 |  684 | 3× Nt Succubus
J-M |  233 |  488 |    Nt Succubus     2× Nt Incubus
K-B |  309 |  612 |    Nt Succubus     2× Vl Baphomet
L-A |  330 |  648 | 2× Nt Succubus        Vl Baphomet
M-K |   81 |  168 |    Vl Arahabaki
N-L |  162 |  336 | 2× Vl Arahabaki
O-K |  243 |  504 | 3× Vl Arahabaki
P-I |  273 |  552 |    Vl Arahabaki    2× Vl Baphomet
Q-C |  233 |  488 | 2× Vl Arahabaki       Yo Karasu
R-I |  258 |  528 | 2× Vl Arahabaki       Vl Baphomet
S-B |  279 |  564 | 2× Vl Arahabaki       Nt Succubus
T-A |  294 |  588 |    Vl Arahabaki       Nt Succubus        Vl Baphomet
U-N |  168 |  310 |    Vl Pazuzu

        97F, 99F, 101F, 103F, 105F, 114F, 118F, 127F, 128F

A-Q |  142 |  304 | 2× Yo Karasu
B-G |  213 |  456 | 3× Yo Karasu
C-Q |   96 |  192 |    Vl Baphomet
D-T |  192 |  384 | 2× Vl Baphomet
E-P |  288 |  576 | 3× Vl Baphomet
F-L |  117 |  228 |    Nt Succubus
G-O |  234 |  456 | 2× Nt Succubus
H-K |  351 |  684 | 3× Nt Succubus
I-M |  233 |  488 |    Nt Succubus     2× Nt Incubus
J-E |   81 |  168 |    Vl Arahabaki
K-S |  162 |  336 | 2× Vl Arahabaki
L-R |  243 |  504 | 3× Vl Arahabaki
M-I |  296 |  556 | 2× Fo Phantom
N-D |  444 |  834 | 3× Fo Phantom
O-R |  234 |  456 | 2× Yo Onkot
P-R |  351 |  684 | 3× Yo Onkot
Q-HL|  264 |  536 |    Yo Onkot           Vl Baphomet        Yo Dis
R-JC|  168 |  310 |    Vl Pazuzu
S-A |  402 |  766 |    Vl Pazuzu       2× Nt Succubus
T-B |  433 |  816 |    Vl Pazuzu          Yo Onkot           Fo Phantom

        85F, 84F

A-S |  192 |  384 | 2× Vl Baphomet
B-T |  288 |  576 | 3× Vl Baphomet
C-S |  234 |  456 | 2× Nt Succubus
D-T |  351 |  684 | 3× Nt Succubus
E-R |  309 |  612 |    Nt Succubus     2× Vl Baphomet
F-R |  330 |  648 | 2× Nt Succubus        Vl Baphomet
G-S |  296 |  556 | 2× Fo Phantom
H-  |  444 |  834 | 3× Fo Phantom
I-R |  382 |  734 |    Fo Phantom      2× Nt Succubus
J-R |  392 |  748 | 2× Fo Phantom         Vl Baphomet
K-U |  234 |  456 | 2× Yo Onkot
L-T |  351 |  684 | 3× Yo Onkot
M-R |  351 |  684 |    Yo Onkot        2× Nt Succubus
N-H |  330 |  648 |    Yo Onkot           Nt Succubus        Vl Baphomet
O-R |  382 |  734 |    Yo Onkot           Fo Phantom         Nt Succubus
P-R |  351 |  684 | 2× Yo Onkot           Nt Succubus
Q-R |  382 |  734 | 2× Yo Onkot           Fo Phantom
R-EF|  168 |  310 |    Vl Pazuzu
S-BA|  402 |  766 |    Vl Pazuzu       2× Nt Succubus
T-B |  464 |  866 |    Vl Pazuzu       2× Fo Phantom
U-A |  433 |  816 |    Vl Pazuzu          Yo Onkot           Fo Phantom

        140F, 135F, 132F, 142F  (temp)

A-L |  288 |  576 | 3× Vl Baphomet
B-L |  351 |  684 | 3× Nt Succubus
C-J |  309 |  612 |    Nt Succubus     2× Vl Baphomet
D-C |  444 |  834 | 3× Fo Phantom
E-J |  382 |  734 |    Fo Phantom      2× Nt Succubus
F-L |  351 |  684 | 3× Yo Onkot
G-J |  351 |  684 |    Yo Onkot        2× Nt Succubus
H-D |  330 |  648 |    Yo Onkot           Nt Succubus        Vl Baphomet
I-J |  382 |  734 | 2× Yo Onkot           Fo Phantom
J-C |  168 |  310 |    Vl Pazuzu
K-A |  402 |  766 |    Vl Pazuzu       2× Nt Succubus
L-A |  464 |  866 |    Vl Pazuzu       2× Fo Phantom



                Asakusa - North

A-IM|    6 |   48 | 2× Ji Kodama
B-M |   18 |   90 | 3× Ji Hua Po
C-I |   60 |  180 | 3× Ji Sudama
D-E |   73 |  206 |    Bs Nekomata     2× Bs Inugami
E-O |  213 |  456 | 3× Ha Pisaca
F-O |  213 |  456 | 3× Fo Black Ooze
G-K |  258 |  528 | 3× Wi Nue
H-B |  273 |  552 | 3× Fe Shikome
I-  |  245 |  488 |    Fe Shikome         Wi Nue             Ha Pisaca
J-A |  303 |  603 | 3× Bs Orthrus
K-A |  283 |  569 |    Bs Orthrus      2× Fe Shikome
L-  |  196 |  356 |    Ji Titan
M-A |  208 |  416 |    Ji Titan        2× Ji Hua Po
N-E |  353 |  684 |    Ji Titan           Wi Nue             Ha Pisaca
O-A |  303 |  587 |    Ji Titan           Bs Orthrus         Ji Hua Po
P-E |  398 |  758 |    Ji Titan        2× Bs Orthrus
Q-E |  278 |  562 |    Ji Sarutahiko   2× Wi Nue



                Amala Network 2

        B2

A-L |   40 |  180 | 5× Fo Mou-Ryou
B-J |   56 |  252 | 7× Fo Mou-Ryou
C-M |   24 |  300 | 3× El Erthys
D-K |   32 |  400 | 4× El Erthys
E-H |   48 |  344 | 2× El Erthys       4× Fo Mou-Ryou
F-G |   40 |  372 | 3× El Erthys       2× Fo Mou-Ryou
G-F |   60 |  400 | 4× El Aeros
H-E |   75 |  500 | 5× El Aeros
I-G |   39 |  272 |    El Aeros           El Erthys       2× Fo Mou-Ryou
J-C |   39 |  400 |    El Aeros        3× El Erthys
K-D |   62 |  344 | 2× El Aeros        4× Fo Mou-Ryou
L-A |   46 |  400 | 2× El Aeros        2× El Erthys
M-C |   61 |  372 | 3× El Aeros        2× Fo Mou-Ryou
N-G |   53 |  400 | 3× El Aeros           El Erthys

        B1

A-L |  220 |  280 | 4× El Aquans
B-L |  275 |  350 | 5× El Aquans
C-K |  220 |  392 | 4× El Flaemis
D-K |  275 |  490 | 5× El Flaemis
E-H |  220 |  336 | 2× El Flaemis      2× El Aquans
F-H |  275 |  434 | 3× El Flaemis      2× El Aquans
G-J |  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara
H-F |  196 |  356 |    Ha Legion
I-E |  392 |  712 | 2× Ha Legion
J-H |  306 |  496 |    Ha Legion       2× El Aquans
K-H |  306 |  524 |    Ha Legion          El Flaemis         El Aquans
L-H |  306 |  552 |    Ha Legion       2× El Flaemis

        1F

A-O |  220 |  280 | 4× El Aquans
B-Q |  275 |  350 | 5× El Aquans
C-Q |  220 |  392 | 4× El Flaemis
D-O |  275 |  490 | 5× El Flaemis
E-I |  220 |  336 | 2× El Flaemis      2× El Aquans
F-O |  275 |  406 | 2× El Flaemis      3× El Aquans
G-O |  275 |  434 | 3× El Flaemis      2× El Aquans
H-SR|  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara
I-V |  296 |  556 | 2× Fo Phantom
J-S |  444 |  834 | 3× Fo Phantom
K-O |  592 | 1112 | 4× Fo Phantom
L-B |  406 |  696 | 2× Fo Phantom      2× El Aquans
M-R |  406 |  724 | 2× Fo Phantom         El Flaemis         El Aquans
N-R |  406 |  752 | 2× Fo Phantom      2× El Flaemis
O-R |  392 |  712 | 2× Ha Legion
P-Q |  588 | 1068 | 3× Ha Legion
Q-I |  306 |  496 |    Ha Legion       2× El Aquans
R-O |  306 |  552 |    Ha Legion       2× El Flaemis
S-B |  547 |  982 |    Ha Legion       2× Fo Phantom         El Aquans
T-O |  502 |  880 | 2× Ha Legion          El Flaemis         El Aquans
U-R |  688 | 1268 | 2× Ha Legion       2× Fo Phantom
V-B |  743 | 1366 | 2× Ha Legion       2× Fo Phantom         El Flaemis



                Asakusa Tunnel

        B2 - Stations

A-J |   71 |  152 |    Sn Naga
B-J |  142 |  304 | 2× Sn Naga
C-M |  182 |  368 | 2× Fe Shikome
D-N |  273 |  552 | 3× Fe Shikome
E-L |   71 |  152 |    Fo Black Ooze
F-  |  213 |  456 | 3× Fo Black Ooze
G-  |  284 |  608 | 4× Fo Black Ooze
H-L |  161 |  299 |    Br Ikusa
I-N |  343 |  667 |    Br Ikusa        2× Fe Shikome
J-N |  483 |  897 | 3× Br Ikusa
K-M |  644 | 1196 | 4× Br Ikusa
L-H |  117 |  228 |    Sn Raja Naga
M-H |  188 |  380 |    Sn Raja Naga       Sn Naga
N-H |  278 |  527 |    Sn Raja Naga       Br Ikusa
O-  |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
P-L |  372 |  788 |    Ji Sarutahiko   2× Fo Black Ooze   2× Fa Kelpie

        B2 - Tunnels

A-H |  213 |  456 | 3× Sn Naga
B-L |  284 |  608 | 4× Fo Black Ooze
C-  |  172 |  352 | 2× Wi Nue
D-N |  258 |  528 | 3× Wi Nue
E-KM|  161 |  299 |    Br Ikusa
F-J |  483 |  897 | 3× Br Ikusa
G-M |  644 | 1196 | 4× Br Ikusa
H-NL|  343 |  667 |    Br Ikusa        2× Fe Shikome
I-E |  117 |  228 |    Sn Raja Naga
J-E |  234 |  456 | 2× Sn Raja Naga
K-E |  351 |  684 | 3× Sn Raja Naga
L-H |  188 |  380 |    Sn Raja Naga       Sn Naga
M-H |  259 |  532 |    Sn Raja Naga    2× Sn Naga
N-H |  278 |  527 |    Sn Raja Naga       Br Ikusa
O-M |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
P-M |  372 |  788 |    Ji Sarutahiko   2× Fo Black Ooze   2× Fa Kelpie

        B3

A-N |   71 |  152 |    Fo Black Ooze
B-K |  284 |  608 | 4× Fo Black Ooze
C-  |  172 |  352 | 2× Wi Nue
D-J |  258 |  528 | 3× Wi Nue
E-N |  161 |  299 |    Br Ikusa
F-J |  322 |  598 | 2× Br Ikusa
G-  |  483 |  897 | 3× Br Ikusa
H-J |  644 | 1196 | 4× Br Ikusa
I-OL|  343 |  667 |    Br Ikusa        2× Fe Shikome
J-I |  117 |  228 |    Sn Raja Naga
K-G |  234 |  456 | 2× Sn Raja Naga
L-E |  351 |  684 | 3× Sn Raja Naga
M-G |  259 |  532 |    Sn Raja Naga    2× Sn Naga
N-H |  305 |  608 | 2× Sn Raja Naga       Sn Naga
O-IH|  349 |  679 |    Sn Raja Naga       Br Ikusa           Sn Naga
P-L |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
Q-J |  372 |  788 |    Ji Sarutahiko   2× Fo Black Ooze   2× Fa Kelpie



                Yoyogi Park

        East Plaza

A-I |    4 |   44 | 2× Fa Pixie
B-I |    6 |   66 | 3× Fa Pixie
C-G |   16 |   72 | 2× Fa Jack Frost
D-A |  110 |  400 | 2× Fa High Pixie
E-C |   59 |  244 |    Fa High Pixie   2× Fa Pixie
F-A |   71 |  272 |    Fa High Pixie   2× Fa Jack Frost
G-C |   72 |  184 | 2× Fa Pyro Jack
H-A |   40 |  136 |    Fa Pyro Jack    2× Fa Pixie
I-A |  146 |  492 |    Fa Pyro Jack    2× Fa High Pixie

        Construction Site - Southeast

A-K |  246 |  476 | 2× Fa Troll
B-E |  233 |  638 |    Fa Troll        2× Fa High Pixie
C-G |  167 |  366 |    Fa Troll           Fa Pyro Jack       Fa Jack Frost
D-I |  175 |  321 |    Fa Oberon
E-D |  520 |  912 | 2× Fa Titania
F-J |  304 |  584 |    Fa Titania         Fa Pyro Jack       Fa Jack Frost
G-L |  384 |  730 |    Fa Titania      2× Fa Kelpie
H-I |  506 |  932 |    Fa Titania      2× Fa Troll
I-E |  155 |  288 |    Fa Setanta
J-F |  265 |  688 |    Fa Setanta      2× Fa High Pixie
K-H |  279 |  562 |    Fa Setanta      2× Fa Kelpie
L-H |  330 |  609 |    Fa Setanta         Fa Oberon

        Construction Site - Northeast

A-J |  369 |  714 | 3× Fa Troll
B-F |  247 |  512 |    Fa Troll        2× Fa Kelpie
C-H |  299 |  595 |    Fa Oberon       2× Fa Kelpie
D-J |  421 |  797 |    Fa Oberon       2× Fa Troll
E-H |  520 |  912 | 2× Fa Titania
F-C |  506 |  932 |    Fa Titania      2× Fa Troll
G-E |  155 |  288 |    Fa Setanta
H-C |  278 |  526 |    Fa Setanta         Fa Troll
I-B |  453 |  847 |    Fa Setanta         Fa Oberon          Fa Troll
J-D |  477 |  881 |    Fa Setanta         Fa Titania         Fa Kelpie
K-C |  538 |  982 |    Fa Setanta         Fa Titania         Fa Troll

        Construction Site - Northwest

A-J |  369 |  714 | 3× Fa Troll
B-E |  308 |  613 | 2× Fa Troll           Fa Kelpie
C-D |  421 |  797 |    Fa Oberon       2× Fa Troll
D-A |  780 | 1368 | 3× Fa Titania
E-K |  445 |  831 |    Fa Titania         Fa Troll           Fa Kelpie
F-L |  506 |  932 |    Fa Titania      2× Fa Troll
G-H |  695 | 1233 | 2× Fa Titania         Fa Oberon
H-F |  401 |  764 |    Fa Setanta      2× Fa Troll
I-A |  330 |  609 |    Fa Setanta         Fa Oberon
J-I |  477 |  881 |    Fa Setanta         Fa Titania         Fa Kelpie
K-I |  538 |  982 |    Fa Setanta         Fa Titania         Fa Troll
L-C |  675 | 1200 |    Fa Setanta      2× Fa Titania

        Construction Site - Southwest

A-B |  421 |  797 |    Fa Oberon       2× Fa Troll
B-A |  780 | 1368 | 3× Fa Titania
C-I |  384 |  730 |    Fa Titania      2× Fa Kelpie
D-G |  445 |  831 |    Fa Titania         Fa Troll           Fa Kelpie
E-G |  506 |  932 |    Fa Titania      2× Fa Troll
F-K |  695 | 1233 | 2× Fa Titania         Fa Oberon
G-F |  155 |  288 |    Fa Setanta
H-F |  279 |  562 |    Fa Setanta      2× Fa Kelpie
I-E |  330 |  609 |    Fa Setanta         Fa Oberon
J-A |  590 | 1065 |    Fa Setanta         Fa Titania         Fa Oberon
K-A |  675 | 1200 |    Fa Setanta      2× Fa Titania



                Mantra HQ  (after seeing Gozu-Tennou for the last time)

        B1 & 1F

A-L |   66 |  172 | 2× Dv Archangel
B-L |   99 |  258 | 3× Dv Archangel
C-L |   71 |  152 |    Dv Principality
D-  |  142 |  304 | 2× Dv Principality
E-L |  213 |  456 | 3× Dv Principality
F-K |   96 |  192 |    Dv Power
G-K |  192 |  384 | 2× Dv Power
H-K |  288 |  576 | 3× Dv Power
I-K |  162 |  364 |    Dv Power        2× Dv Archangel
J-B |  142 |  268 |    Dv Virtue
K-B |  284 |  536 | 2× Dv Virtue
L-B |  426 |  804 | 3× Dv Virtue

        2F & 3F

A-K |   71 |  152 |    Dv Principality
B-K |  213 |  456 | 3× Dv Principality
C-J |  192 |  384 | 2× Dv Power
D-J |  288 |  576 | 3× Dv Power
E-J |  162 |  364 |    Dv Power        2× Dv Archangel
F-B |  142 |  268 |    Dv Virtue
G-B |  426 |  804 | 3× Dv Virtue
H-D |  204 |  368 |    Dv Dominion
I-D |  408 |  736 | 2× Dv Dominion
J-C |  612 | 1104 | 3× Dv Dominion
K-C |  488 |  904 |    Dv Dominion     2× Dv Virtue

        60F~64F

A-D |   45 |  156 | 3× Dv Angel
B-C |  612 | 1104 | 3× Dv Dominion
C-B |   15 |   52 |    Dv Angel
D-A |  204 |  368 |    Dv Dominion
E-F |   30 |  104 | 2× Dv Angel
F-E |  408 |  736 | 2× Dv Dominion



                Ikebukuro  (after seeing Gozu-Tennou for the last time)

A-  |   40 |  120 | 2× Bs Inugami
B-O |   80 |  240 | 4× Bs Inugami
C   |   25 |   70 |    Wi Bicorn
D-O |  100 |  280 | 4× Wi Bicorn
E-T |   65 |  190 |    Wi Bicorn       2× Bs Inugami
F-K |   60 |  160 | 2× Ha Yaka
G-J |  120 |  320 | 4× Ha Yaka
H-O |   83 |  226 |    Bs Nekomata     2× Wi Bicorn
I-B |   93 |  246 |    Bs Nekomata     2× Ha Yaka
J-Q |   80 |  196 | 2× Br Momunofu
K-O |  160 |  392 | 4× Br Momunofu
L-H |   80 |  218 |    Br Momunofu     2× Bs Inugami
M-I |   90 |  238 |    Br Momunofu     2× Wi Bicorn
N-S |   98 |  254 |    Br Momunofu        Bs Nekomata        Wi Bicorn
O-BP|   80 |  196 | 2× Fe Taraka
P-O |   58 |  130 |    Br Oni
Q-MJ|  116 |  260 | 2× Br Oni
R-K |  108 |  270 |    Br Oni          2× Wi Bicorn
S-L |  124 |  302 |    Br Oni          2× Bs Nekomata
T-E |  138 |  326 |    Br Oni          2× Fe Taraka



                OW - Amala Temple / Diet Building
 
A-K |  192 |  384 | 2× Dv Power
B-K |  288 |  576 | 3× Dv Power
C-E |  198 |  424 |    Dv Power        2× Bs Badb Catha
D-  |  294 |  616 | 2× Dv Power        2× Bs Badb Catha
E-C |  284 |  536 | 2× Dv Virtue
F-C |  426 |  804 | 3× Dv Virtue
G-D |  705 | 1251 | 3× Bs Sparna
H-E |  337 |  649 |    Bs Sparna       2× Bs Badb Catha
I-E |  572 | 1066 | 2× Bs Sparna       2× Bs Badb Catha
J-A |  427 |  801 |    Bs Sparna       2× Dv Power
K-A |  519 |  953 |    Bs Sparna       2× Dv Virtue



                Amala Temple

        Exterior

A-H |  175 |  321 |    Fa Oberon
B-H |  421 |  797 |    Fa Oberon       2× Fa Troll
C-I |  284 |  536 | 2× Dv Virtue
D-  |  426 |  804 | 3× Dv Virtue
E-H |  204 |  368 |    Dv Dominion
F-B |  408 |  736 | 2× Dv Dominion
G-C |  612 | 1104 | 3× Dv Dominion
H-A |  488 |  904 |    Dv Dominion     2× Dv Virtue
I-A |  674 | 1202 |    Dv Dominion     2× Bs Sparna
J-H |  470 |  834 | 2× Bs Sparna
K-H |  705 | 1251 | 3× Bs Sparna
L-E |  519 |  953 |    Bs Sparna       2× Dv Virtue

        Exterior - New/Full Kagutsuchi

A-E |   32 |  400 | 4× El Erthys
B-E |   60 |  400 | 4× El Aeros
C-E |  220 |  280 | 4× El Aquans
D-E |  165 |  294 | 3× El Flaemis
E-C |  111 |  160 |    Mi Nigi
F-I |  666 |  960 | 6× Mi Nigi
G-E |   24 |  108 | 3× Fo Mou-Ryou
H-K |   30 |  104 | 2× Ha Choronzon
I-  |  296 |  556 | 2× Fo Phantom
J-E |  588 | 1068 | 3× Ha Legion
K-H |  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara

        Black Temple - 1F

A-G |  168 |  310 |    Vl Pazuzu
B-E |  560 | 1022 |    Vl Pazuzu       2× Ha Legion
C-E |  928 | 1732 | 2× Vl Pazuzu       4× Fo Phantom
D-E |  822 | 1480 | 2× Vl Pazuzu       2× Sn Quetzalcoatl
E-D |  220 |  392 |    Ty Loki
F-H |  556 | 1012 |    Ty Loki         2× Vl Pazuzu
G-H |  612 | 1104 |    Ty Loki         2× Ha Legion
H-A |  729 | 1290 | 3× Sn Quetzalcoatl
I-A |  168 |  310 |    Fl Ose

        Black Temple - B1 & 2F

A-B |  168 |  310 |    Fl Ose
B-D |  560 | 1022 |    Vl Pazuzu       2× Ha Legion
C-D |  928 | 1732 | 2× Vl Pazuzu       4× Fo Phantom
D-C |  729 | 1290 | 3× Sn Quetzalcoatl
E-C | 1215 | 2150 | 5× Sn Quetzalcoatl
F-B | 1226 | 2250 | 2× Sn Quetzalcoatl 5× Fo Phantom
G-B |  874 | 1562 | 2× Sn Quetzalcoatl    Ty Loki            Vl Pazuzu
H-C |  878 | 1572 | 2× Sn Quetzalcoatl 2× Ha Legion
I-B |  949 | 1682 | 3× Sn Quetzalcoatl    Ty Loki

        Black Temple - New/Full Kagutsuchi

A-E |   32 |  400 | 4× El Erthys
B-E |   60 |  400 | 4× El Aeros
C-E |  220 |  280 | 4× El Aquans
D-F |  165 |  294 | 3× El Flaemis
E-C |  138 |  184 |    Mi Kushi
F-H |  828 | 1104 | 6× Mi Kushi
G-E |   24 |  108 | 3× Fo Mou-Ryou
H-F |   30 |  104 | 2× Ha Choronzon
I-K |  296 |  556 | 2× Fo Phantom
J-K |  588 | 1068 | 3× Ha Legion
K-H |  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara

        Red Temple - 1F

A-I |  155 |  288 |    Fe Yaksini
B-C |  465 |  864 | 3× Fe Yaksini
C-A |  220 |  392 |    Yo Efreet
D-A |  440 |  784 | 2× Yo Efreet
E-F |  530 |  968 |    Yo Efreet       2× Fe Yaksini
F-B |  220 |  392 |    Fe Dakini
G-A |  440 |  784 | 2× Fe Dakini
H-C |  530 |  968 |    Fe Dakini       2× Fe Yaksini
I-A |  612 | 1104 |    Fe Dakini       2× Ha Legion
J-  |  310 |  576 | 2× Fe Yaksini

        Red Temple - 2F

A-E |  660 | 1176 | 3× Fe Dakini
B-D |  530 |  968 |    Fe Dakini       2× Fe Yaksini
C-D |  612 | 1104 |    Fe Dakini       2× Ha Legion
D-B |  660 | 1176 | 3× Yo Efreet
E-A |  530 |  968 |    Yo Efreet       2× Fe Yaksini
F-C |  660 | 1176 |    Yo Efreet       2× Fe Dakini
G-E | 1032 | 1896 | 2× Yo Efreet       4× Fo Phantom
H-F |  595 | 1072 |    Yo Efreet          Fe Dakini          Fe Yaksini

        Red Temple - New/Full Kagutsuchi

A-E |   32 |  400 | 4× El Erthys
B-E |   60 |  400 | 4× El Aeros
C-E |  220 |  280 | 4× El Aquans
D-KF|  165 |  294 | 3× El Flaemis
E-C |   83 |  130 |    Mi Ara
F-I |  415 |  650 | 5× Mi Ara
G-I |  498 |  780 | 6× Mi Ara
H-G |   30 |  104 | 2× Ha Choronzon
I-GK|  296 |  556 | 2× Fo Phantom
J-  |  588 | 1068 | 3× Ha Legion
K-H |  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara

        White Temple - 1F

A-G |  196 |  356 |    Ji Titan
B-D |  588 | 1068 | 3× Ji Titan
C-A |  780 | 1368 | 3× Fa Titania
D-C |  243 |  430 |    Ji Gogmagog
E-A |  486 |  860 | 2× Ji Gogmagog
F-A |  729 | 1290 | 3× Ji Gogmagog
G-C |  635 | 1142 |    Ji Gogmagog     2× Ji Titan
H-A |  930 | 1694 | 2× Ji Gogmagog     3× Fo Phantom
I-  |  392 |  712 | 2× Ji Titan
J-  |  520 |  912 | 2× Fa Titania

        White Temple - 2F

A-L |  392 |  712 | 2× Ji Titan
B-C |  588 | 1068 | 3× Ji Titan
C-B |  520 |  912 | 2× Fa Titania
D-A |  780 | 1368 | 3× Fa Titania
E-G |  652 | 1168 |    Fa Titania      2× Ha Legion
F-G |  716 | 1268 | 2× Fa Titania         Ji Titan
G-D |  486 |  860 | 2× Ji Gogmagog
H-C |  729 | 1290 | 3× Ji Gogmagog
I-  |  635 | 1142 |    Ji Gogmagog     2× Ji Titan
J-A |  699 | 1242 |    Ji Gogamgog        Fa Titania         Ji Titan
K-A |  763 | 1342 |    Ji Gogmagog     2× Fa Titania
L-  |  930 | 1694 | 2× Ji Gogmagog     3× Fo Phantom

        White Temple - New/Full Kagutsuchi

A-E |   32 |  400 | 4× El Erthys
B-E |   60 |  400 | 4× El Aeros
C-E |  220 |  280 | 4× El Aquans
D-E |  165 |  294 | 3× El Flaemis
E-B |  166 |  210 |    Mi Saki
F-I |  996 | 1260 | 6× Mi Saki
G-E |   24 |  108 | 3× Fo Mou-Ryou
H-  |   30 |  104 | 2× Ha Choronzon
I-FK|  296 |  556 | 2× Fo Phantom
J-  |  588 | 1068 | 3× Ha Legion
K-B |  498 |  684 |    Mi Saki        Mi Kushi       Mi Nigi        Mi Ara



                Asakusa  (after Amala Temple)

A-X |   80 |  218 |    Br Momunofu     2× Bs Inugami
B-R |  124 |  302 |    Br Oni          2× Bs Nekomata
C-X |   99 |  258 | 3× Dv Archangel
D-R |  213 |  456 | 3× Dv Principality
E-X |  288 |  576 | 3× Dv Power
F-N |  162 |  364 |    Dv Power        2× Dv Archangel
G-R |  343 |  667 |    Br Ikusa        2× Fe Shikome
H-R |  299 |  595 |    Fa Oberon       2× Fa Kelpie
I-X |  351 |  684 | 3× Sn Raja Naga
J-U |  186 |  450 |    Ji Sarutahiko   4× Ji Sudama
K-N |  278 |  562 |    Ji Sarutahiko   2× Wi Nue
L-F |  432 |  832 | 2× Ji Titan        2× Ji Sudama
M-F |  392 |  712 | 2× Ji Titan
N-B |  588 | 1068 | 3× Ji Titan
O-N |  426 |  804 | 3× Dv Virtue
P-A |  488 |  904 |    Dv Dominion     2× Dv Virtue
Q-B |  674 | 1202 |    Dv Dominion     2× Bs Sparna
R-B |  612 | 1104 | 3× Dv Dominion
S-C |  538 |  982 |    Fa Setanta         Fa Titania         Fa Troll
T-A |  526 |  980 | 2× Ji Gogmagog     2× Ji Sudama
U-W |  729 | 1290 | 3× Ji Gogmagog
V-U |  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami
W-U |  235 |  417 |    Br Shiki-Ouji
X-W |  705 | 1251 | 3× Br Shiki-Ouji



                Mifunashiro

        Entrance

 -  |    6 |   30 | 3× Manikin (ambush)

        The Rest

A-N |  192 |  384 | 2× Dv Power
B-N |  288 |  576 | 3× Dv Power
C-M |  408 |  736 | 2× Dv Dominion
D-N |  488 |  904 |    Dv Dominion     2× Dv Virtue
E-N |  236 |  476 |    Ji Titan        2× Ji Sudama
F-K |  432 |  832 | 2× Ji Titan        2× Ji Sudama
G-M |  392 |  712 | 2× Ji Titan
H-M |  588 | 1068 | 3× Ji Titan
I-C |  146 |  330 |    Ji Sarutahiko   2× Ji Sudama
J-K |  186 |  450 |    Ji Sarutahiko   4× Ji Sudama
K-M |  486 |  860 | 2× Ji Gogmagog
L-N |  526 |  980 | 2× Ji Gogmagog     2× Ji Sudama
M-HN|  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami
N-SB|  235 |  417 |    Br Shiki-Ouji
O-S |  470 |  834 | 2× Br Shiki-Ouji
P-GE|  705 | 1251 | 3× Br Shiki-Ouji
Q-N |    4 |   20 | 2×    Manikin
R-N |    4 |   20 | 2×    Manikin
S-N |    6 |   30 | 3×    Manikin



                Yuurakuchou Tunnel

        East Stations

A-C |  220 |  392 |    Yo Efreet
B-  |  440 |  784 | 2× Yo Efreet
C-E |  660 | 1176 | 3× Yo Efreet
D-J |  660 | 1176 |    Yo Efreet       2× Fe Dakini
E-A |  949 | 1682 | 3× Sn Quetzalcoatl    Ty Loki
F-I |  729 | 1290 | 3× Sn Quetzalcoatl
G-I |  972 | 1720 | 4× Sn Quetzalcoatl
H-J | 1215 | 2150 | 5× Sn Quetzalcoatl
I-A |  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami
J-L |  235 |  417 |    Br Shiki-Ouji
K-  |  470 |  834 | 2× Br Shiki-Ouji
L-H |  705 | 1251 | 3× Br Shiki-Ouji

        B2 & B3 - East & B4 - South

A-G |  364 |  664 | 2× Nt Kaiwan
B-U |  546 |  996 | 3× Nt Kaiwan
C-D |  227 |  404 |    Nt Loa
D-O |  454 |  808 | 2× Nt Loa
E-U |  681 | 1212 | 3× Nt Loa
F-R |  722 | 1276 |    Ha Rakshasa        Nt Loa             Nt Kaiwan
G-OU|  808 | 1412 | 2× Ha Rakshasa        Nt Kaiwan
H-G |  626 | 1080 | 2× Ha Rakshasa
I-G |  939 | 1620 | 3× Ha Rakshasa
J-R |  660 | 1176 |    Yo Efreet       2× Fe Dakini
K-C |  660 | 1176 | 3× Yo Efreet
L-C |  949 | 1682 | 3× Sn Quetzalcoatl    Ty Loki
M-H |  729 | 1290 | 3× Sn Quetzalcoatl
N-H |  972 | 1720 | 4× Sn Quetzalcoatl
O-A | 1215 | 2150 | 5× Sn Quetzalcoatl
P-F |  439 |  786 |    Ji Gogmagog        Ji Titan
Q-C |  635 | 1142 |    Ji Gogmagog     2× Ji Titan
R-F |  486 |  860 | 2× Ji Gogmagog
S-C |  729 | 1290 | 3× Ji Gogmagog
T-R |  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami
U-T |  470 |  834 | 2× Br Shiki-Ouji
V-A |  705 | 1251 | 3× Br Shiki-Ouji

        B5 & B4 - North

A-H |  454 |  808 | 2× Nt Loa
B-H |  364 |  664 | 2× Nt Kaiwan
C-D |  626 | 1080 | 2× Ha Rakshasa
D-I |  808 | 1412 | 2× Ha Rakshasa        Nt Kaiwan
E-I |  722 | 1276 |    Ha Rakshasa        Nt Loa             Nt KaiwaN
F-B |  439 |  786 |    Ji Gogmagog        Ji Titan
G-B |  635 | 1142 |    Ji Gogmagog     2× Ji Titan
H-E |  486 |  860 | 2× Ji Gogmagog
I-D |  729 | 1290 | 3× Ji Gogmagog
J-H |  681 | 1212 | 3× Nt Loa
K-  |  546 |  996 | 3× Nt Kaiwan
L-I |  939 | 1620 | 3× Ha Rakshasa

        B6 & B5 - Northwest & B4 - Northwest & B3 - West & B2 - West

A-J |  454 |  808 | 2× Nt Loa
B-  |  681 | 1212 | 3× Nt Loa
C-L |  364 |  664 | 2× Nt Kaiwan
D-L |  546 |  996 | 3× Nt Kaiwan
E-G |  626 | 1080 | 2× Ha Rakshasa
F-G |  939 | 1620 | 3× Ha Rakshasa
G-I |  808 | 1412 | 2× Ha Rakshasa        Nt Kaiwan
H-I |  722 | 1276 |    Ha Rakshasa        Nt Loa             Nt Kaiwan
I-G |  295 |  512 |    Bs Cerberus
J-A |  659 | 1176 |    Bs Cerberus     2× Nt Kaiwan
K-E |  704 | 1248 |    Bs Cerberus        Nt Loa             Nt Kaiwan
L-C |  749 | 1320 |    Bs Cerberus     2× Nt Loa

        West Station

A-H |  440 |  784 | 2× Yo Efreet
B-H |  660 | 1176 | 3× Yo Efreet
C-F |  660 | 1176 |    Yo Efreet       2× Fe Dakini
D-F |  949 | 1682 | 3× Sn Quetzalcoatl    Ty Loki
E-H |  729 | 1290 | 3× Sn Quetzalcoatl
F-D |  295 |  512 |    Bs Cerberus
G-A |  659 | 1176 |    Bs Cerberus     2× Nt Kaiwan
H-A |  704 | 1248 |    Bs Cerberus        Nt Loa             Nt Kaiwan
I-A |  749 | 1320 |    Bs Cerberus     2× Nt Loa
J-G |  705 | 1251 | 3× Br Shiki-Ouji
K-F |  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami
L-  | 1215 | 2150 | 5× Sn Quetzalcoatl



                Diet Building

        1F/2F - Lobby & 1F - West Wing - Corridors & Stairways

A-FJ|  440 |  784 | 2× Yo Efreet
B-IH|  220 |  392 |    Yo Efreet
C-IJ|  546 |  996 | 3× Nt Kaiwan
D-IH|  364 |  664 | 2× Nt Kaiwan
E-H |  660 | 1176 | 3× Yo Efreet
F-I |  295 |  512 |    Bs Cerberus
G-B |  659 | 1176 |    Bs Cerberus     2× Nt Kaiwan
H-B |  704 | 1248 |    Bs Cerberus        Nt Loa             Nt Kaiwan
I-B |  749 | 1320 |    Bs Cerberus     2× Nt Loa
J-G |  189 |  344 |    Yo Purski
K-FB|  378 |  688 | 2× Yo Purski
L-C |  322 |  598 | 2× Yo Jinn
M-G |  454 |  808 | 2× Nt Loa

        1F - West Wing Rooms & 2F - West Wing

A-Q |  189 |  344 |    Yo Purski
B-Q |  378 |  688 | 2× Yo Purski
C-R |  567 | 1032 | 3× Yo Purski
D-F |  322 |  598 | 2× Yo Jinn
E-O |  483 |  897 | 3× Yo Jinn
F-E |  227 |  404 |    Nt Loa
G-E |  454 |  808 | 2× Nt Loa
H-K |  681 | 1212 | 3× Nt Loa
I-R |  364 |  664 | 2× Nt Kaiwan
J-  |  546 |  996 | 3× Nt Kaiwan
K-HQ|  536 |  940 | 2× Fl Decarabia
L-K |  440 |  784 | 2× Yo Efreet
M-D |  660 | 1176 | 3× Yo Efreet
N-HQ|  252 |  443 |    Nt Queen Mab
O-K |  295 |  512 |    Bs Cerberus
P-A |  659 | 1176 |    Bs Cerberus     2× Nt Kaiwan
Q-A |  704 | 1248 |    Bs Cerberus        Nt Loa             Nt Kaiwan
R-A |  749 | 1320 |    Bs Cerberus     2× Nt Loa

        1F - East Wing (and a bit of 2F West Wing)

A-E |  483 |  897 | 3× Yo Jinn
B-I |  268 |  470 |    Fl Decarabia
C-B |  536 |  940 | 2× Fl Decarabia
D-E |  804 | 1410 | 3× Fl Decarabia
E-I |  252 |  443 |    Nt Queen Mab
F-B |  630 | 1131 |    Nt Queen Mab    2× Yo Purski
G-A |  709 | 1257 |    Nt Queen Mab       Fl Decarabia       Yo Purski
H-A |  788 | 1383 |    Nt Queen Mab    2× Fl Decarabia
I-A |  704 | 1248 |    Bs Cerberus        Nt Loa             Nt Kaiwan
J-E |  536 |  940 | 2× Vl Girimehkala

        1F - East Wing Rooms & 2F - East Wing & 6F

A-B |  536 |  940 | 2× Fl Decarabia
B-A |  646 | 1158 |    Vl Girimehkala  2× Yo Purski
C-A |  725 | 1284 |    Vl Girimehkala     Fl Decarabia       Yo Purski
D-A |  804 | 1410 |    Vl Girimehkala  2× Fl Decarabia
E-A |  536 |  940 | 2× Vl Girimehkala
F-A |  788 | 1383 | 2× Vl Girimehkala     Nt Queen Mab
G-A |  804 | 1410 | 3× Vl Girimehkala
H-A |  788 | 1383 |    Nt Queen Mab    2× Fl Decarabia



                OW - Obelisk  (after Diet Building)

A-E |  268 |  470 |    Fl Decarabia
B-F |  804 | 1410 | 3× Fl Decarabia
C-F |  788 | 1383 |    Nt Queen Mab    2× Fl Decarabia
D-A |  488 |  904 |    Dv Dominion     2× Dv Virtue
E-A |  674 | 1202 |    Dv Dominion     2× Bs Sparna
F-D |  470 |  834 | 2× Bs Sparna
G-D |  705 | 1251 | 3× Bs Sparna
H-A |  626 | 1080 | 2× Ra Gurr
I-A | 1159 | 2012 | 3× Ra Gurr            Fo Shadow
J-A |  581 |  730 |    Wi Hresvelgr
K-F | 1743 | 2190 | 3× Wi Hresvelgr



                Obelisk  (after the final dungeon appears)

        132F, 135F, 140F, 142F

A-I |  268 |  470 |    Fl Decarabia
B-E |  804 | 1410 | 3× Fl Decarabia
C-I |  252 |  443 |    Nt Queen Mab
D-  |  709 | 1257 |    Nt Queen Mab       Fl Decarabia       Yo Purski
E-J |  788 | 1383 |    Nt Queen Mab    2× Fl Decarabia
F-C |  646 | 1158 |    Vl Girimehkala  2× Yo Purski
G-A |  725 | 1284 |    Vl Girimehkala     Fl Decarabia       Yo Purski
H-A |  804 | 1410 |    Vl Girimehkala  2× Fl Decarabia
I-A |  788 | 1383 | 2× Vl Girimehkala     Nt Queen Mab
J-C |  536 |  940 | 2× Vl Girimehkala
K-  |  804 | 1410 | 3× Vl Girimehkala



                Tower of Kagutsuchi

        160F, 162F, 167F

A-V |  196 |  356 |    Ha Legion
B-V |  392 |  712 | 2× Ha Legion
C-W |  588 | 1068 | 3× Ha Legion
D-U |  220 |  392 |    Fo Shadow
E-  |  864 | 1502 |    Fo Shadow       2× Dv Throne
F-U |  660 | 1176 | 3× Fo Shadow
G-U | 1100 | 1960 | 5× Fo Shadow
H-S | 1540 | 2744 | 7× Fo Shadow
I-K |  322 |  555 |    Dv Throne
J-C |  762 | 1339 |    Dv Throne       2× Fo Shadow
K-I |  804 | 1410 |    Vl Girimehkala  2× Fl Decarabia
L-N |  536 |  940 | 2× Vl Girimehkala
M-S |  804 | 1410 | 3× Vl Girimehkala
N-V |  357 |  616 |    Fl Flauros
O-C |  797 | 1400 |    Fl Flauros      2× Fo Shadow
P-A |  313 |  540 |    Ra Gurr
Q-  |  691 | 1228 |    Ra Gurr         2× Yo Purski
R-C |  753 | 1324 |    Ra Gurr         2× Fo Shadow
S-AO|  569 |  713 |    Ty Surt
T-  | 1073 | 1599 |    Ty Surt         2× Nt Queen Mab
U-DF|  961 | 1425 |    Ty Surt         2× Ha Legion
V-B | 1009 | 1497 |    Ty Surt         2× Fo Shadow
W-C | 1449 | 2281 |    Ty Surt         4× Fo Shadow

        175F, 179F, 186F, 187F, 188F, 196F, 201F, 205F, 209F,
        211F, 215F, 223F, 231F

A-T |  588 | 1068 | 3× Ha Legion
B-I |  864 | 1502 |    Fo Shadow       2× Dv Throne
C-Q |  331 |  570 |    Vl Tao Tie
D-J |  939 | 1622 |    Bs Cerberus     2× Dv Throne
E-C |  804 | 1410 |    Vl Girimehkala  2× Fl Decarabia
F-O |  322 |  555 |    Dv Throne
G-J |  948 | 1635 |    Dv Throne       2× Ra Gurr
H-B |  691 | 1228 |    Ra Gurr         2× Yo Purski
I-F |  626 | 1080 | 2× Ra Gurr
J-M |  939 | 1620 | 3× Ra Gurr
K-N | 1159 | 2012 | 3× Ra Gurr            Fo Shadow
L-A | 1506 | 2648 | 2× Ra Gurr         4× Fo Shadow
M-R |  861 | 1502 |    Fl Flauros      2× Nt Queen Mab
N-R |  714 | 1232 | 2× Fl Flauros
O-F | 1154 | 2016 | 2× Fl Flauros      2× Fo Shadow
P-R | 1594 | 2800 | 2× Fl Flauros      4× Fo Shadow
Q-N | 1889 | 3065 |    Ty Surt         6× Fo Shadow
R-CF| 1195 | 1793 |    Ty Surt         2× Ra Gurr
S-C | 1204 | 1808 |    Ty Surt            Dv Throne          Ra Gurr
T-I | 1239 | 1869 |    Ty Surt            Fl Flauros         Ra Gurr
U-I | 1578 | 2210 | 2× Ty Surt         2× Fo Shadow

        285F, 298F, 302F - North

A-R |  867 | 1510 |    Vl Tao Tie      2× Vl Girimehkala
B-R |  957 | 1650 |    Vl Tao Tie      2× Ra Gurr
C-H | 1045 | 1802 |    Vl Tao Tie      2× Fl Flauros
D-H | 1322 | 2316 | 2× Vl Tao Tie      3× Fo Shadow
E-R | 1762 | 3100 | 2× Vl Tao Tie      5× Fo Shadow
F-G |  993 | 1710 | 3× Vl Tao Tie
G-L |  939 | 1622 |    Bs Cerberus     2× Dv Throne
H-D |  644 | 1110 | 2× Dv Throne
I-Q |  966 | 1665 | 3× Dv Throne
J-L | 1084 | 1894 | 2× Dv Throne       2× Fo Shadow
K-R | 1304 | 2286 | 2× Dv Throne       3× Fo Shadow
L-D |  340 |  585 |    Sn Yurlungur
M-K | 1020 | 1755 | 3× Sn Yurlungur
N-  | 1220 | 2153 |    Sn Yurlungur    4× Fo Shadow
O-E | 1071 | 1848 | 3× Fl Flauros
P-S | 1291 | 2240 | 3× Fl Flauros         Fo Shadow
Q-R | 1511 | 2632 | 3× Fl Flauros      2× Fo Shadow
R-K |  366 |  632 |    Ty Abaddon
S-D |  520 |  648 |    Nt Nyx
T-R | 1073 | 1599 |    Ty Surt         2× Nt Queen Mab
U-I | 1213 | 1823 |    Ty Surt            Ra Gurr            Vl Tao Tie
V-S | 1283 | 1945 |    Ty Surt         2× Fl Flauros
W-S | 1707 | 2139 | 3× Ty Surt

        302F - Rest, 345F

A-E | 1653 | 2886 | 3× Vl Tao Tie      3× Fo Shadow
B-E |  876 | 1525 |    Sn Yurlungur    2× Fl Decarabia
C-E | 1120 | 1954 | 2× Sn Yurlungur    2× Fo Shadow
D-S | 1383 | 1872 |    Bs Cerberus     2× Fe Rangda
E-S |  581 |  730 |    Wi Hresvelgr
F-M | 1028 | 1771 |    Fl Flauros         Sn Yurlungur       Vl Tao Tie
G-E |  870 | 1518 |    Ty Abaddon      2× Nt Queen Mab
H-N | 1028 | 1772 |    Ty Abaddon      2× Vl Tao Tie
I-N |  732 | 1264 | 2× Ty Abaddon
J-T | 1200 | 1818 |    Nt Nyx          2× Sn Yurlungur
K-R | 1083 | 1630 |    Nt Nyx             Vl Girimehkala     Bs Cerberus
L-G | 1560 | 1944 | 3× Nt Nyx
M-T | 1700 | 2472 | 2× Nt Nyx          3× Fo Shadow
N-T | 1000 | 1434 |    Nt Lilith          Fl Flauros
O-A | 1163 | 1466 |    Nt Lilith          Nt Nyx
P-T | 1213 | 1823 |    Ty Surt         2× Dv Throne
Q-  | 1213 | 1823 |    Ty Surt            Ra Gurr            Vl Tao Tie
R-E | 1239 | 1869 |    Ty Surt            Fl Flauros         Ra Gurr
S-E | 1927 | 2531 | 3× Ty Surt            Fo Shadow
T-F |  544 |  680 |    Fe Rangda
U-N |  884 | 1265 |    Fe Rangda          Sn Yurlungur
V-N | 1584 | 1976 |    Fe Rangda       2× Nt Nyx

        322F/329F - Exterior

A-F | 1653 | 2886 | 3× Vl Tao Tie      3× Fo Shadow
B-F |  876 | 1525 |    Sn Yurlungur    2× Fl Decarabia
C-  | 1120 | 1954 | 2× Sn Yurlungur    2× Fo Shadow
D-U | 1560 | 2738 | 2× Sn Yurlungur    4× Fo Shadow
E-  | 1383 | 1872 |    Bs Cerberus     2× Fe Rangda
F-T |  581 |  730 |    Wi Hresvelgr
G-P | 1028 | 1771 |    Fl Flauros         Sn Yurlungur
H-F |  870 | 1518 |    Ty Abaddon      2× Nt Queen Mab
I-D | 1028 | 1772 |    Ty Abaddon      2× Vl Tao Tie
J-D |  732 | 1264 | 2× Ty Abaddon
K-U | 1200 | 1818 |    Nt Nyx          2× Sn Yurlungur
L-  | 1083 | 1630 |    Nt Nyx             Vl Girimehkala     Bs Cerberus
M-A | 1226 | 1865 |    Nt Nyx             Ty Abaddon         Sn Yurlungur
N-A | 1208 | 1834 |    Nt Nyx             Fl Flauros         Vl Tao Tie
O-H | 1560 | 1944 | 3× Nt Nyx
P-U | 1700 | 2472 | 2× Nt Nyx          3× Fo Shadow
Q-U | 1213 | 1823 |    Ty Surt         2× Dv Throne
R-D | 1213 | 1823 |    Ty Surt            Ra Gurr            Vl Tao Tie
S-F | 1239 | 1869 |    Ty Surt            Fl Flauros         Ra Gurr
T-F | 1927 | 2531 | 3× Ty Surt            Fo Shadow
U-G |  544 |  680 |    Fe Rangda
V-D |  884 | 1265 |    Fe Rangda          Sn Yurlungur
W-D | 1584 | 1976 |    Fe Rangda       2× Nt Nyx

        402F, 418F

A-F | 1383 | 1872 |    Bs Cerberus     2× Fe Rangda
B-IF| 1190 | 1773 |    Nt Lilith          Bs Cerberus        Nt Queen Mab
C-IF| 1323 | 1988 |    Nt Lilith       2× Sn Yurlungur
D-G | 1261 | 1900 |    Wi Hresvelgr    2× Sn Yurlungur
E-N | 1621 | 2026 |    Wi Hresvelgr    2× Nt Nyx
F-G | 1743 | 2190 | 3× Wi Hresvelgr
G-R | 1080 | 1864 |    Ty Abaddon      2× Fl Flauros
H-I | 1392 | 2440 | 2× Ty Abaddon      3× Fo Shadow
I-B |  606 |  764 |    Ty Aciel
J-N | 1338 | 2028 |    Ty Aciel        2× Ty Abaddon
K-P | 1694 | 2124 |    Ty Aciel        2× Fe Rangda
L-R | 1927 | 2531 | 3× Ty Surt            Fo Shadow
M-P | 1658 | 2596 |    Ty Mot          4× Fo Shadow
N-B | 1556 | 2056 | 2× Ty Mot
O-N | 1276 | 1944 |    Fe Rangda       2× Ty Abaddon
P-M | 1632 | 2040 | 3× Fe Rangda
Q-I | 1768 | 2530 | 2× Fe Rangda       2× Sn Yurlungur
R-L | 1360 | 1744 | 2× Vl Mada
S-N | 1842 | 2332 |    Vl Mada         2× Wi Hresvelgr
T-L | 1768 | 2232 |    Vl Mada         2× Fe Rangda
U-I | 2002 | 2580 |    Vl Mada            Fe Rangda          Ty Mot

        431F, 444F, 475F

A-R | 1560 | 2738 | 2× Sn Yurlungur    4× Fo Shadow
B-U | 1083 | 1630 |    Nt Nyx             Vl Girimehkala     Bs Cerberus
C-G | 2199 | 2874 |    Nt Lilith       2× Ty Mot
D-S | 2003 | 2562 |    Nt Lilith       2× Vl Mada
E-R | 1117 | 1670 |    Wi Hresvelgr    2× Vl Girimehkala
F-U | 1313 | 1994 |    Wi Hresvelgr    2× Ty Abaddon
G-X | 1162 | 1460 | 2× Wi Hresvelgr
H-R | 1686 | 2984 |    Ty Abaddon      6× Fo Shadow
I-X | 1098 | 1896 | 3× Ty Abaddon
J-U | 1110 | 1650 |    Ty Aciel        2× Nt Queen Mab
K-R | 1646 | 2060 |    Ty Aciel        2× Nt Nyx
L-R | 1615 | 2214 |    Ty Aciel           Ty Abaddon         Nt Lilith
M-U | 1966 | 2508 |    Ty Aciel        2× Vl Mada
N-M | 1341 | 2010 |    Ty Mot             Vl Girimehkala     Bs Cerberus
O-M | 2236 | 3226 | 2× Ty Mot          2× Sn Yurlungur
P-G | 2656 | 4016 | 2× Ty Mot          5× Fo Shadow
Q-M | 2994 | 4260 | 3× Ty Mot          3× Fo Shadow
R-LH| 2334 | 3084 | 3× Ty Mot
S-U | 1455 | 1968 |    Fe Rangda          Vl Girimehkala     Nt Lilith
T-M | 1903 | 2438 |    Fe Rangda          Ty Mot             Wi Hresvelgr
U-SW| 1088 | 1360 | 2× Fe Rangda
V-G | 1700 | 2627 |    Vl Mada         3× Sn Yurlungur
W-U | 1652 | 2268 |    Vl Mada            Ty Aciel           Ty Abaddon
X-G | 1216 | 1812 |    Vl Mada         2× Vl Girimehkala
Y-  | 2064 | 2664 |    Vl Mada            Ty Mot             Ty Aciel
Z-G | 2002 | 2580 |    Vl Mada            Fe Rangda          Ty Mot
@-X | 2040 | 2616 | 3× Vl Mada




                Labyrinth of Amala - First Kalpa

        1F - South

A-Q |   90 |  240 | 3× Ha Yaka
B-E |  120 |  320 | 4× Ha Yaka
C-I |   93 |  246 |    Bs Nekomata     2× Ha Yaka
D-J |  123 |  326 |    Bs Nekomata     3× Ha Yaka
E-H |   99 |  258 | 3× Bs Nekomata
F-JC|   91 |  214 |    Ha Chatterskull    Yo Dis
G-  |  127 |  306 |    Ha Chatterskull    Yo Dis             Yo Koppa
H-F |   40 |   98 |    Ha Chatterskull
I-B |   80 |  196 | 2× Ha Chatterskull
J-M |   96 |  252 |    Yo Koppa        2× Ha Yaka
K-H |  156 |  412 |    Yo Koppa        4× Ha Yaka
L-P |  129 |  338 |    Yo Koppa           Bs Nekomata     2× Ha Yaka
M-A |  102 |  264 |    Yo Koppa        2× Bs Nekomata
N-B |  105 |  270 | 2× Yo Koppa           Bs Nekomata
O-P |  108 |  276 | 3× Yo Koppa
P-O |   51 |  116 |    Yo Dis
Q-A |  102 |  232 | 2× Yo Dis
R-PH|   80 |  196 | 2× Br Momunofu
S-BA|  120 |  294 | 3× Br Momunofu

        1F - North

A-O |  130 |  338 |    Ha Chatterskull 3× Ha Yaka
B-Q |  106 |  270 |    Ha Chatterskull 2× Bs Nekomata
C-H |  112 |  282 |    Ha Chatterskull 2× Yo Koppa
D-N |  127 |  306 |    Ha Chatterskull    Yo Dis             Yo Koppa
E-L |  124 |  300 |    Ha Chatterskull    Yo Dis             Bs Nekomata
F-M |  151 |  374 |    Ha Chatterskull    Yo Dis          2× Ha Yaka
G-N |  142 |  330 |    Ha Chatterskull 2× Yo Dis
H-C |  131 |  312 | 2× Ha Chatterskull    Yo Dis
I-P |  140 |  356 | 2× Ha Chatterskull 2× Ha Yaka
J-O |   80 |  196 | 2× Ha Chatterskull
K-M |  120 |  294 | 3× Ha Chatterskull
L-  |  141 |  356 |    Yo Dis          3× Ha Yaka
M-K |  117 |  288 |    Yo Dis          2× Bs Nekomata
N-G |  123 |  300 |    Yo Dis          2× Yo Koppa
O-J |  162 |  392 | 2× Yo Dis          2× Ha Yaka
P-I |  102 |  232 | 2× Yo Dis
Q-C |  153 |  348 | 3× Yo Dis
R-JP|   80 |  196 | 2× Br Momunofu
S-NL|  120 |  294 | 3× Br Momunofu

        B1 - East

A-I |   72 |  220 | 2× Ha Yaka         2× Ji Hua Po
B-J |   52 |  162 |    Fa Pyro Jack       Nt Lilim           Ji Hua Po
C-Q |   76 |  212 |    Fa Pyro Jack       Ha Yaka            Nt Lilim
D-O |   84 |  244 | 2× Fa Pyro Jack    2× Ji Hua Po
E-S |  132 |  344 | 2× Fa Pyro Jack    2× Ha Yaka
F-R |  108 |  276 | 3× Fa Pyro Jack
G-  |   71 |  168 |    El Flaemis         Nt Lilim           Ji Hua Po
H-S |   95 |  218 |    El Flaemis         Ha Yaka            Nt Lilim
I-KA|  146 |  288 | 2× El Flaemis         Fa Pyro Jack
J-E |  165 |  294 | 3× El Flaemis
K-  |   56 |  168 |    Fe Taraka          Nt Lilim           Ji Hua Po
L-F |   76 |  208 |    Fe Taraka          Ha Yaka            Ji Hua Po
M-G |  112 |  282 |    Fe Taraka       2× Fa Pyro Jack
N-AL|  131 |  288 |    Fe Taraka          El Flaemis         Fa Pyro Jack
O-C |  150 |  294 |    Fe Taraka       2× El Flaemis
P-H |  116 |  288 | 2× Fe Taraka          Fa Pyro Jack
Q-D |  135 |  294 | 2× Fe Taraka          El Flaemis
R-F |   40 |   98 |    Fe Taraka
S-HA|  120 |  294 | 3× Fe Taraka
T-B |  189 |  344 |    Mg Sati

        B2 - East

A-N |   81 |  168 |    Vl Arahabaki
B-M |  162 |  336 | 2× Vl Arahabaki
C-A |  324 |  672 | 4× Vl Arahabaki
D-L |  139 |  298 |    Vl Arahabaki       Wi Raijuu
E-A |  197 |  428 |    Vl Arahabaki    2× Wi Raijuu
F-  |  143 |  305 |    Vl Arahabaki       Fa Kelpie
G-A |  201 |  435 |    Vl Arahabaki       Fa Kelpie          Wi Raijuu
H-A |  205 |  442 |    Vl Arahabaki    2× Fa Kelpie
I-E |  121 |  266 |    Vl Arahabaki       Fl Forneus
J-K |  161 |  364 |    Vl Arahabaki    2× Fl Forneus
K-J |  152 |  320 |    Vl Arahabaki       Sn Naga
L-A |  223 |  472 |    Vl Arahabaki    2× Sn Naga
M-R |  152 |  320 |    Vl Arahabaki       Ha Pisaca
N-FD|  223 |  472 |    Vl Arahabaki       Ha Pisaca          Sn Naga
O-A |  223 |  472 |    Vl Arahabaki    2× Ha Pisaca
P-  |  157 |  328 |    Vl Arahabaki       Fl Eligor
Q-A |  197 |  426 |    Vl Arahabaki       Fl Eligor          Fl Forneus
R-M |  233 |  488 |    Vl Arahabaki    2× Fl Eligor
S-  |  282 |  603 | 2× Vl Arahabaki       Fa Kelpie          Wi Raijuu

        B1 - West & B2

A-P |  143 |  336 |    Yo Karasu       2× Yo Koppa
B-I |  151 |  348 |    Yo Karasu       2× Ha Chatterskull
C-P |   71 |  152 |    Yo Karasu
D-O |  213 |  456 | 3× Yo Karasu
E-T |  188 |  408 |    Wi Nue          2× Bs Badb Catha
F-D |  188 |  408 |    Wi Nue          2× Yo Dis
G-L |  215 |  458 |    Wi Nue             Nt Incubus         Yo Karasu
H-  |   86 |  176 |    Wi Nue
I-S |  258 |  528 | 3× Wi Nue
J-E |  187 |  412 |    Br Oni             Nt Incubus         Yo Karasu
K-D |  160 |  362 |    Br Oni          2× Bs Badb Catha
L-T |  138 |  326 |    Br Oni          2× Ha Chatterskull
M-S |  215 |  458 |    Br Oni             Wi Nue             Yo Karasu
N-B |  202 |  436 |    Br Oni             Wi Nue             Nt Incubus
O-D |   58 |  130 |    Br Oni
P-R |  174 |  390 | 3× Br Oni
Q-M |  160 |  362 |    Nt Incubus      2× Yo Dis
R-J |  160 |  362 |    Nt Incubus      2× Bs Badb Catha
S-I |   58 |  130 |    Nt Incubus
T-H |  174 |  390 | 3× Nt Incubus
U-SC|  269 |  548 |    Fl Berith       2× Fl Eligor



                Labyrinth of Amala - Second Kalpa

        1F & B1

A-K |    8 |   80 | 4× Fo Will o' Wisp
B-J |   20 |  112 | 2× Fo Mou-Ryou     2× Fo Will o' Wisp
C-H |   32 |  144 | 4× Fo Mou-Ryou
D-P |   28 |  132 | 4× Fo Slime
E-M |  108 |  300 | 4× Fo Blob
F-O |   68 |  216 | 2× Fo Blob         2× Fo Slime
G-AD|  114 |  299 |    Fo Black Ooze      Fo Blob         2× Fo Mou-Ryou
H-C |  156 |  370 | 2× Fo Black Ooze   2× Fo Slime
I-C |  176 |  412 | 2× Fo Black Ooze      Fo Blob            Fo Slime
J-B |  196 |  454 | 2× Fo Black Ooze   2× Fo Blob
K-A |  213 |  456 | 3× Fo Black Ooze
L-AD|  160 |  354 |    Fo Phantom         Fo Mou-Ryou     2× Fo Will o' Wisp
M-E |  300 |  596 | 2× Fo Phantom      2× Fo Will o' Wisp
N-E |  306 |  612 | 2× Fo Phantom         Fo Mou-Ryou        Fo Will o' Wisp
O-F |  312 |  628 | 2× Fo Phantom      2× Fo Mou-Ryou
P-D |  444 |  834 | 3× Fo Phantom

        B2

A-P |   15 |   81 | 3× Br Shikigami
B-O |  120 |  294 | 3× Br Momunofu
C-H |   58 |  130 |    Br Oni
D-G |  174 |  390 | 3× Br Oni
E-F |   63 |  157 |    Br Oni             Br Shikigami
F-B |   68 |  184 |    Br Oni          2× Br Shikigami
G-D |   98 |  228 |    Br Oni             Br Momunofu
H-  |  138 |  326 |    Br Oni          2× Br Momunofu
I-N |  161 |  299 |    Br Ikusa
J-M |  322 |  598 | 2× Br Ikusa
K-L |  166 |  326 |    Br Ikusa           Br Shikigami
L-A |  171 |  353 |    Br Ikusa        2× Br Shikigami
M-J |  201 |  397 |    Br Ikusa           Br Momunofu
N-I |  241 |  495 |    Br Ikusa        2× Br Momunofu
O-E |  219 |  429 |    Br Ikusa           Br Oni
P-K |  277 |  559 |    Br Ikusa        2× Br Oni
Q-I |  235 |  417 |    Br Shiki-Ouji
R-  |  245 |  471 |    Br Shiki-Ouji   2× Br Shikigami

        B3 & B4

A-B |   24 |  132 | 4× Wi Zhen
B-F |   75 |  210 | 3× Wi Bicorn
C-M |   95 |  266 |    Wi Raijuu          Wi Bicorn       2× Wi Zhen
D-C |  174 |  390 | 3× Wi Raijuu
E-B |   98 |  242 |    Wi Nue          2× Wi Zhen
F-B |  104 |  275 |    Wi Nue          3× Wi Zhen
G-A |  111 |  246 |    Wi Nue             Wi Bicorn
H-  |  136 |  316 |    Wi Nue          2× Wi Bicorn
I-B |  144 |  306 |    Wi Nue             Wi Raijuu
J-B |  202 |  436 |    Wi Nue          2× Wi Raijuu
K-A |  258 |  528 | 3× Wi Nue
L-C |  167 |  354 |    Wi Mothman      2× Wi Zhen
M-C |  173 |  387 |    Wi Mothman      3× Wi Zhen
N-D |  180 |  358 |    Wi Mothman         Wi Bicorn
O-  |  205 |  428 |    Wi Mothman      2× Wi Bicorn
P-C |  213 |  418 |    Wi Mothman         Wi Raijuu
Q-C |  271 |  548 |    Wi Mothman      2× Wi Raijuu
R-B |  241 |  464 |    Wi Mothman         Wi Nue
S-D |  291 |  604 |    Wi Mothman         Wi Nue          2× Wi Bicorn
T-C |  327 |  640 |    Wi Mothman      2× Wi Nue
U-D |  310 |  576 | 2× Wi Mothman
V-  |  581 |  730 |    Wi Hresvelgr

        B2 - (Un-)Cursed Corridor

A-I |  993 | 1710 | 3× Vl Tao Tie
B-G | 1045 | 1802 |    Vl Tao Tie      2× Fl Flauros
C-E | 1071 | 1848 | 3× Vl Flauros
D-F | 1028 | 1772 |    Ty Abaddon      2× Vl Tao Tie
E-C | 1080 | 1864 |    Ty Abaddon      2× Fl Flauros
F-  | 1098 | 1896 | 3× Ty Abaddon
G-B | 1182 | 1788 |    Nt Nyx          2× Vl Tao Tie
H-J | 1208 | 1834 |    Nt Nyx             Fl Flauros         Vl Tao Tie
I-  | 1243 | 1896 |    Nt Nyx             Ty Abaddon         Fl Flauros
J-H | 1560 | 1944 | 3× Nt Nyx



                Labyrinth of Amala - Third Kalpa

        1F - Neutral Area

A-S |  123 |  238 |    Fa Troll
B-U |  369 |  714 | 3× Fa Troll
C-T |  234 |  456 | 2× Fl Berith
D-L |  357 |  694 | 2× Fl Berith          Fa Troll
E-P |  234 |  456 | 2× Nt Succubus
F-S |  357 |  694 | 2× Nt Succubus        Fa Troll
G-S |  142 |  268 |    Dv Virtue
H-R |  426 |  804 | 3× Dv Virtue
I-C |  388 |  744 |    Dv Virtue       2× Fa Troll
J-H |  376 |  724 |    Dv Virtue       2× Fl Berith
K-T |  376 |  724 |    Dv Virtue       2× Nt Succubus
L-E |  407 |  774 | 2× Dv Virtue          Fa Troll
M-I |  234 |  456 | 2× Sn Raja Naga
N-  |  357 |  694 | 2× Sn Raja Naga       Fa Troll
O-  |  376 |  724 | 2× Sn Raja Naga       Dv Virtue
P-D |  401 |  764 |    Fa Setanta      2× Fa Troll
Q-  |  389 |  744 |    Fa Setanta      2× Fl Berith
R-I |  389 |  744 |    Fa Setanta      2× Nt Succubus
S-D |  420 |  794 |    Fa Setanta         Dv Virtue          Fa Troll
T-M |  439 |  824 |    Fa Setanta      2× Dv Virtue
U-L |  389 |  744 |    Fa Setanta      2× Sn Raja Naga
V-B |  427 |  764 |    De Amaterasu       Av Yatagarasu

        1F & B1 - Strength Area

A-H |  283 |  488 |    Yo Onkot        2× Mi Ara
B-F |  355 |  646 |    Fe Yaksini         Yo Onkot           Mi Ara
C-I |  362 |  616 |    Ji Titan        2× Mi Ara
D-H |  313 |  584 |    Ji Titan           Yo Onkot
E-G |  351 |  644 |    Ji Titan           Fe Yaksini
F-B |  364 |  666 |    Fl Ose             Ji Titan
G-E |  368 |  668 |    Fl Ose             Yo Onkot           Mi Ara
H-D |  406 |  728 |    Fl Ose             Fe Yaksini         Mi Ara
I-C |  440 |  826 |    Fl Ose             Fe Yaksini         Yo Onkot
J-  |  378 |  642 |    Bs Cerberus        Mi Ara

        1F & B1 - Magic Area

A-F |  136 |  312 |    Vl Baphomet     2× Ji Sudama
B-I |  483 |  897 | 3× Yo Jinn
C-K |  277 |  551 |    Yo Jinn            Vl Baphomet        Ji Sudama
D-B |  260 |  512 |    Yo Efreet       2× Ji Sudama
E-I |  316 |  584 |    Yo Efreet          Vl Baphomet
F-G |  381 |  691 |    Yo Efreet          Yo Jinn
G-  |  360 |  694 |    Vl Pazuzu       2× Vl Baphomet
H-B |  284 |  562 |    Vl Pazuzu          Vl Baphomet        Ji Sudama
I-E |  349 |  669 |    Vl Pazuzu          Yo Jinn            Ji Sudama
J-D |  425 |  801 |    Vl Pazuzu          Yo Jinn            Vl Baphomet
K-C |  388 |  702 |    Vl Pazuzu          Yo Efreet
L-H |  272 |  503 |    Nt Queen Mab       Ji Sudama

        1F & B1 - Luck Area

A   |  364 |  664 | 2× Nt Kaiwan
B   |  546 |  996 | 3× Nt Kaiwan
C-B |  220 |  392 |    Ty Loki
D-F |  268 |  470 |    Fl Decarabia
E-F |  227 |  404 |    Nt Loa
F-A |  243 |  504 | 3× Vl Arahabaki
G-BA|   25 |  135 | 5× Ha Preta
H-I |  120 |  294 | 3× Br Momunofu
I-F |   99 |  258 | 3× Nt Fomor
J-K |  186 |  411 | 3× Fa Kelpie
K-L |  213 |  456 | 3× Ha Pisaca
L-M |  350 |  642 | 2× Av Yatagarasu
M-N |  235 |  417 |    Bs Sparna
N-G |  213 |  456 | 3× Sn Naga

        B1

A-B |  602 | 1085 |    De Amaterasu    2× Av Yatagarasu
B-B |  322 |  598 | 2× Br Ikusa
C-B |  483 |  897 | 3× Br Ikusa
D-B |  407 |  775 |    Br Ikusa        2× Fa Troll
E-B |  336 |  620 |    Br Ikusa           Fa Oberon
F-B |  445 |  835 |    Br Ikusa        2× Dv Virtue
G-B |  421 |  797 |    Fa Oberon       2× Fa Troll
H-B |  459 |  857 |    Fa Oberon       2× Dv Virtue
I-B |  497 |  919 |    Fa Oberon       2× Br Ikusa
J-B |  330 |  609 |    Fa Setanta         Fa Oberon
K-B |  420 |  794 |    Fa Setanta         Dv Virtue          Fa Troll
L-B |  477 |  886 |    Fa Setanta      2× Br Ikusa

        B2

    |  421 |  797 |    Fa Oberon       2× Fa Troll
    |  459 |  857 |    Fa Oberon       2× Dv Virtue
    |  322 |  598 | 2× Br Ikusa
    |  483 |  897 | 3× Br Ikusa
    |  336 |  620 |    Br Ikusa           Fa Oberon
    |  445 |  835 |    Br Ikusa        2× Dv Virtue
    |  420 |  794 |    Fa Setanta         Dv Virtue          Fa Troll
    |  477 |  886 |    Fa Setanta      2× Br Ikusa
    |  602 | 1085 |    De Amaterasu    2× Av Yatagarasu

        B3 & B4 & B5

    |  414 |  786 |    Ks Mikazuchi    2× Fa Troll
    |  452 |  846 |    Ks Mikazuchi    2× Dv Virtue
    |  518 |  952 |    Ks Mikazuchi    2× Av Yatagarasu
    |  525 |  963 | 3× Av Yatagarasu
    |  420 |  794 |    Fa Setanta         Dv Virtue          Fa Troll
    |  323 |  598 |    Fa Setanta         Ks Mikazuchi
    |  428 |  808 |    De Atavaka      2× Fa Troll
    |  466 |  868 |    De Atavaka      2× Dv Virtue
    |  532 |  974 |    De Atavaka      2× Av Yatagarasu
    |  525 |  963 |    De Atavaka         Av Yatagarasu      Ks Mikazuchi
    |  337 |  620 |    De Atavaka         Fa Setanta
    |  602 | 1085 |    De Amaterasu    2× Av Yatagarasu



                Labyrinth of Amala - Fourth Kalpa

        1F - (Un-)Cursed Area

A-J |  303 |  603 | 3× Bs Orthrus
B-H |  227 |  404 |    Nt Loa
C-G |  681 | 1212 | 3× Nt Loa
D-J |  429 |  806 |    Nt Loa          2× Bs Orthrus
E-I |  782 | 1413 | 3× Nt Loa             Bs Orthrus
F-C |  295 |  512 |    Bs Cerberus
G-C |  396 |  713 |    Bs Cerberus        Bs Orthrus
H-B |  497 |  914 |    Bs Cerberus     2× Bs Orthrus
I-A |  522 |  916 |    Bs Cerberus        Nt Loa
J-A |  749 | 1320 |    Bs Cerberus     2× Nt Loa

        1F - Non-cursed Areas

A-U |  268 |  470 |    Fl Decarabia
B-X |  708 | 1254 |    Fl Decarabia    2× Fe Dakini
C-R |  754 | 1330 |    Fl Decarabia    2× Ho Chimera
D-R |  754 | 1330 |    Fl Decarabia    2× Sn Quetzalcoatl
E-  |  804 | 1410 | 3× Fl Decarabia
F-M |  243 |  430 |    Ho Chimera
G-Q |  683 | 1214 |    Ho Chimera      2× Ty Loki
H-K |  779 | 1370 |    Ho Chimera      2× Fl Decarabia
I-K |  779 | 1370 |    Ho Chimera      2× Vl Girimehkala
J-L |  729 | 1290 | 3× Ho Chimera
K-  |  243 |  430 |    Sn Quetzalcoatl
L-H |  683 | 1214 |    Sn Quetzalcoatl 2× Ty Loki
M-G |  779 | 1370 |    Sn Quetzalcoatl 2× Fl Decarabia
N-J |  486 |  860 |    Sn Quetzalcoatl    Ho Chimera
O-J |  754 | 1330 |    Sn Quetzalcoatl    Ho Chimera         Fl Decarabia
P-  |  779 | 1370 |    Sn Quetzalcoatl 2× Vl Girimehkala
Q-G |  729 | 1290 | 3× Sn Quetzalcoatl
R-D |  268 |  470 |    Vl Girimehkala
S-C |  708 | 1254 |    Vl Girimehkala  2× Fe Dakini
T-E |  536 |  940 |    Vl Girimehkala     Fl Decarabia
U-B |  754 | 1330 |    Vl Girimehkala  2× Ho Chimera
V-E |  779 | 1370 |    Vl Girimehkala     Sn Quetzalcoatl    Fl Decarabia
W-A |  754 | 1330 |    Vl Girimehkala  2× Sn Quetzalcoatl
X-B |  804 | 1410 | 3× Vl Girimehkala

        Road to Hell / Hell's Vault

A-G |   35 |  160 |    Ha Choronzon    4× Ha Preta
B-  |  141 |  366 |    Ha Pisaca       2× Ha Yaka         2× Ha Preta
C-L |  196 |  356 |    Ha Legion
D-M |  266 |  570 |    Ha Legion       2× Ha Yaka         2× Ha Preta
E-N |  226 |  460 |    Ha Legion       2× Ha Choronzon
F-C |  822 | 1436 |    Ha Legion       2× Ha Rakshasa
G-J |  822 | 1436 |    Ha Legion       2× Ra Gurr
H-P |  588 | 1068 | 3× Ha Legion
I-G |  313 |  540 |    Ha Rakshasa
J-F |  403 |  780 |    Ha Rakshasa     3× Ha Yaka
K-H |  444 |  852 |    Ha Rakshasa        Ha Pisaca       2× Ha Yaka
L-A |  705 | 1252 |    Ha Rakshasa     2× Ha Legion
M-E |  939 | 1620 |    Ha Rakshasa     2× Ra Gurr
N-D |  939 | 1620 | 3× Ha Rakshasa
O-S |  313 |  540 |    Ra Gurr
P-R |  333 |  648 |    Ra Gurr         4× Ha Preta
Q-T |  455 |  844 |    Ra Gurr         2× Ha Pisaca
R-W |  705 | 1252 |    Ra Gurr         2× Ha Legion
S-K |  822 | 1436 |    Ra Gurr            Ha Rakshasa        Ha Legion
T-B |  939 | 1620 |    Ra Gurr         2× Ha Rakshasa
U-Q |  939 | 1620 | 3× Ra Gurr
V-  | 1556 | 2056 | 2× Ty Mot
W-  | 2334 | 3084 | 3× Ty Mot

        Hell's Maze

A-B |  226 |  460 |    Ha Legion       2× Ha Choronzon
B-F |  822 | 1436 |    Ha Legion       2× Ha Rakshasa
C-A |  822 | 1436 |    Ha Legion       2× Ra Gurr
D-L |  588 | 1068 | 3× Ha Legion
E-C |  313 |  540 |    Ha Rakshasa
F-H |  403 |  780 |    Ha Rakshasa     3× Ha Yaka
G-D |  444 |  852 |    Ha Rakshasa        Ha Pisaca       2× Ha Yaka
H-V |  705 | 1252 |    Ha Rakshasa     2× Ha Legion
I-U |  939 | 1620 |    Ha Rakshasa     2× Ra Gurr
J-T |  939 | 1620 | 3× Ha Rakshasa
K-  |  313 |  540 |    Ra Gurr
L-  |  333 |  648 |    Ra Gurr         4× Ha Preta
M-R |  705 | 1252 |    Ra Gurr         2× Ha Legion
N-  |  822 | 1436 |    Ra Gurr            Ha Rakshasa        Ha Legion
O-V |  939 | 1620 |    Ra Gurr         2× Ha Rakshasa
P-S |  939 | 1620 | 3× Ra Gurr
Q-  | 1556 | 2056 | 2× Ty Mot
R-  | 2334 | 3084 | 3× Ty Mot
S-O |    4 |   20 | 2×    Manikin (Ma, Fa)
T-I |    4 |   20 | 2×    Manikin (Ma, Fb)
U-J |    4 |   20 | 2×    Manikin (Ma, Mb)
V-P |    6 |   30 | 3×    Manikin

        Hell's Hall - (Un)Cursed Area

A-E |  202 |  402 | 2× Bs Orthrus
B-D |  303 |  603 | 3× Bs Orthrus
C-B |  295 |  512 |    Bs Cerberus
D-C |  396 |  713 |    Bs Cerberus        Bs Orthrus
E-A |  497 |  914 |    Bs Cerberus     2× Bs Orthrus

        B2

    |  486 |  860 | 2× Ji Gogmagog
    |  940 | 1632 |    Ty Abaddon         Vl Tao Tie         Ji Gogmagog 
    | 1028 | 1772 |    Ty Abaddon      2× Vl Tao Tie
    | 1080 | 1864 |    Ty Abaddon      2× Fl Flauros
    |  732 | 1264 | 2× Ty Abaddon
    | 1182 | 1788 |    Nt Nyx          2× Vl Tao Tie
    | 1208 | 1834 |    Nt Nyx             Fl Flauros         Vl Tao Tie
    | 1243 | 1896 |    Nt Nyx             Ty Abaddon         Fl Flauros
    | 1040 | 1296 | 2× Nt Nyx
    | 1556 | 2056 | 2× Ty Mot



                Labyrinth of Amala - Fifth Kalpa

        1F & B1

A-R |   16 |  104 | 2× Ji Hua Po       2× Fa Pixie
B-U |   59 |  244 |    Fa High Pixie   2× Fa Pixie
C-V |   22 |  100 |    Yo Apsaras      2× Ji Hua Po
D-T |   26 |  110 | 2× Yo Apsaras         Ji Hua Po
E-P |   45 |  156 | 3× Dv Angel
F-S |   45 |  146 |    Bs Nekomata     2× Ji Hua Po
G-V |   56 |  168 |    Fe Taraka          Nt Lilim           Ji Hua Po
H-P |  117 |  288 |    Yo Dis          2× Bs Nekomata
I-T |  142 |  320 |    Nt Succubus        Dv Angel           Nt Lilim
J-U |  219 |  460 |    Nt Succubus     2× Yo Dis
K-R |  285 |  572 | 2× Nt Succubus        Yo Dis
L-S |  351 |  684 | 3× Nt Succubus
M-X |  780 | 1368 | 3× Fa Titania
N-X |  530 |  968 |    Fe Dakini       2× Fe Yaksini
O-W |  660 | 1176 | 3× Fe Dakini
P-E |  732 | 1291 |    Fe Dakini          Nt Queen Mab       Fa Titania
Q-W |  516 |  944 |    La Kali            Nt Succubus        Yo Dis
R-G |  578 | 1032 |    La Kali            Fe Dakini          Nt Lilim
S-L |  723 | 1280 |    La Kali            Fe Dakini          Fe Yaksini
T-Q |  898 | 1336 |    Nt Nyx          2× Mg Sati
U-I | 1560 | 1944 | 3× Nt Nyx
V-N | 1313 | 1973 |    Nt Lilith          La Kali            Mg Scathach
W-O | 1163 | 1466 |    Nt Lilith          Nt Nyx
X-M | 1683 | 2114 |    Nt Lilith       2× Nt Nyx

        B2 & B3 & B4

A-S |   90 |  260 | 2× Wi Bicorn       2× Bs Inugami
B-T |  113 |  282 |    Nt Fomor        2× Fl Forneus
C-Q |   84 |  228 |    Fl Forneus      2× Yo Isora
D-O |  136 |  316 |    Wi Nue          2× Wi Bicorn
E-U |  210 |  450 |    Wi Nue          2× Fa Kelpie
F-L |  188 |  408 |    Wi Nue          2× Bs Badb Catha
G-K |  572 | 1066 | 2× Bs Sparna       2× Bs Badb Catha
H-J |  573 | 1039 |    Ho Chimera         Ho Baihu           Av Yatagarasu
I-J |  779 | 1370 |    Ho Chimera      2× Vl Girimehkala
J-F |  957 | 1650 |    Vl Tao Tie      2× Ra Gurr
K-D |  867 | 1510 |    Vl Tao Tie      2× Vl Girimehkala
L-H |  604 | 1088 |    Vl Girimehkala     Bs Sparna          Bs Orthrus
M-N |  754 | 1330 |    Vl Girimehkala  2× Ho Chimera
N-M |  497 |  914 |    Bs Cerberus     2× Bs Orthrus
O-G |  639 | 1143 |    Bs Cerberus        Ho Chimera         Bs Orthrus
P-  |  655 | 1170 |    Bs Cerberus        Ho Chimera         Yo Onkot
Q-C |  680 | 1210 |    Bs Cerberus        Vl Girimehkala     Yo Onkot
R-B |  991 | 1468 |    Wi Hresvelgr       Bs Sparna          Av Yatagarasu
S-E | 1153 | 1726 |    Wi Hresvelgr    2× Av Barong
T-C | 1117 | 1670 |    Wi Hresvelgr    2× Vl Girimehkala
U-F | 1743 | 2190 | 3× Wi Hresvelgr

        B5 & B2 - TDE Treasure Room

A-M |  949 | 1682 | 3× Sn Quetzalcoatl    Ty Loki
B-N |  931 | 1616 |    Fl Flauros         Ty Odin            Sn Quetzalcoatl
C-  | 1054 | 1817 |    Sn Yurlungur    2× Fl Flauros
D-G | 1080 | 1864 |    Ty Abaddon      2× Fl Flauros
E-  | 1046 | 1548 |    Ty Aciel        2× Ty Loki
F-M | 1192 | 1788 |    Ty Aciel           Ty Abaddon         Ty Loki
G-D | 1338 | 2028 |    Ty Aciel        2× Ty Abaddon
H-P |  789 | 1105 |    Ty Surt            Ty Loki
I-R | 1120 | 1675 |    Ty Surt            Ty Odin            Ty Loki
J-E | 1283 | 1945 |    Ty Surt         2× Fl Flauros
K-N | 1541 | 2109 |    Ty Surt            Ty Aciel           Ty Abaddon
L-S | 1567 | 2133 |    Ty Mot             Ty Surt            Ty Loki
M-F | 1458 | 2198 |    Ty Mot          2× Sn Yurlungur
N-K | 2236 | 3226 | 2× Ty Mot          2× Sn Yurlungur
O-G | 1700 | 2627 |    Vl Mada         3× Sn Yurlungur
P-H | 1652 | 2268 |    Vl Mada            Ty Aciel           Ty Abaddon
Q-P | 1589 | 2170 |    Vl Mada            Ty Surt            Sn Yurlungur
R-E | 2064 | 2664 |    Vl Mada            Ty Mot             Ty Aciel
S-  | 1966 | 2508 | 2× Vl Mada            Ty Aciel



                Bandou Shrine

A-Q |  465 |  864 | 3× Ho Baihu
B-M |  700 | 1284 | 4× Av Yatagarasu
C-G |  740 | 1306 |    Ks Mikazuchi    2× Av Barong
D-H |  573 | 1039 |    Ho Chimera         Av Yatagarasu      Ho Baihu
E-U |  729 | 1290 | 3× Ho Chimera
F-O |  643 | 1152 |    Av Barong          Ks Mikazuchi       Me Sati
G-C |  858 | 1494 | 3× Av Barong
H-X |  252 |  443 |    De Amaterasu
I-  |  562 | 1019 |    De Amaterasu    2× Ho Baihu
J-W |  322 |  555 |    Me Scathach
K-  |  672 | 1197 |    Me Scathach     2× Av Yatagarasu
L-H |  729 | 1286 |    Me Scathach        De Amaterasu       Ho Baihu
M-B |  903 | 1566 |    De Odin         2× Av Barong
N-O |  765 | 1345 |    De Odin            De Amaterasu       De Atavaka
O-V |  348 |  600 |    La Kali
P-E |  658 | 1176 |    La Kali         2× Ho Baihu
Q-B |  834 | 1460 |    La Kali         2× Ho Chimera
R-T |  705 | 1254 |    La Kali            Ks Mikazuchi       Me Sati
S-O |  768 | 1353 |    La Kali            De Amaterasu       Ks Mikazuchi
T-R |  295 |  512 |    Fu Beiji-Weng
U-G |  781 | 1372 |    Fu Beiji-Weng   2× Ho Chimera
V-J |  806 | 1411 |    Fu Beiji-Weng      Me Scathach        Me Sati
W-J |  869 | 1510 |    Fu Beiji-Weng      Me Scathach        De Amaterasu
X-T |  832 | 1456 |    Fu Beiji-Weng      La Kali            Me Sati
