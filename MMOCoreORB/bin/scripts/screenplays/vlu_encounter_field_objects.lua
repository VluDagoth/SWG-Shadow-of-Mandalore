-- A named scene object can serve both the encounter AI and a player's radial action.
-- Actor bindings are resolved again when each round recreates the cast.
local pack="container/general/satchel"
local skull="loot/misc/loot_skull_krayt1"
local radio="loot/tool/comlink_naboo_broken"
local notes="loot/misc/damaged_datapad"
local hatch="ship/interior_components/escape_pod_hatch"
local motor="component/structure/generator_turbine"
local casing="component/food/container_cask"
local ladder="tarkin_custom/decorative/frn_kash_myyydril_rope_ladder"
local lamp="camp/camp_lantern_s1"
local seal="item/kashyyyk/eqp_wookiee_scroll_s01"
local cage="loot/misc/cage_s01"
local charge="loot/quest/quest_satchel_charge"
return {
    tatooine={entry={pack,"Sand-scoured barge hand's satchel","Search the barge hand's effects","Sand spills out through a knife cut in the satchel. Inside is a shift tally: three barge hands taken below. Someone has drawn the Warden's winch with a cross over the cable drum."},
        props={cage1={cage,"Bent prisoner cage"},cage2={cage,"Padlocked prisoner cage"},cage3={cage,"Warden's prisoner cage"},
            gear={motor,"Harpoon winch gearing"},cable={"loot/simple_kit/wiring","Harpoon cable drum"}}},
    rori={entry={cage,"Torn transport cage","Examine the claw marks","The cage bars bow outward. Three sets of runners have scored the mud toward the ford. Beyond it, a landing flare winks through the reeds."},
        props={cage1={cage,"Gualama transport cage"},cage2={cage,"Reinforced beast cage"},cage3={cage,"Bloodied beast cage"},
            ford={pack,"Poacher's blind"},landing={lamp,"Poachers' landing flare"}}},
    mustafar={entry={"furniture/all/frn_all_toolchest_med_s01","Scorched shift locker","Read the foreman's shift orders","A grease pencil note inside the locker reads: ‘Crane first. Never open the ladle with a loader standing on the mold.’ The last word has been underlined twice."},
        props={crane={motor,"Seized crane motor"},ladle={casing,"Ladle release cylinder"},mold={"furniture/decorative/slave_brazier","Glowing casting mold"}}},
    hoth={entry={radio,"Frost-covered survey comlink","Listen for the missing survey team","A voice breaks through the static. ‘Survey Three. It tracks the sound. There are spare beacons in my bag. Please hurry.’ The comlink cable disappears beneath the ice."},
        props={beacons={pack,"Expedition beacon bag"},throw={lamp,"Survey flare in the den"}},
        actors={survey1="escort1",survey2="escort2"}},
    mandalore={entry={"loot/dungeon/death_watch_bunker/jetpack_base","Shattered clan jetpack","Inspect the scorched clan mark","The crest was filed off this pack. Its fuel coupling still smells of propellant. Boot marks lead to the gate. A second trail climbs the ravine above it."},
        props={gate={lamp,"Gate sentry's signal lamp"},ravine={ladder,"Frayed ravine climbing line"},fuel={"loot/dungeon/death_watch_bunker/fuel_injector_tank","Jetpack fuel manifold"},vault={seal,"Oathbreaker's clan writ"}}},
    moraband={entry={"loot/misc/holocron_splinters_sith_s01","Splintered pilgrim's holocron","Listen to the pilgrim's last whisper","Three voices recite the names of the dead. A fourth whispers, ‘I knelt where the light could never touch my face.’ The four statues face different ways."},
        props={stair={"jedi/jedi_holocron_dark","Shadowed keystone beneath the fourth statue"}},scenery={mirror="polishedFloor"}},
    ordmantell={entry={radio,"Freighter distress beacon","Listen to the crew's distress call","‘This is the deckhand. The engineer and navigator are still aboard. They're peeling the roof off over our heads!’ Metal shrieks across the open channel."},
        props={board={hatch,"Buckled boarding hatch"},bridge={radio,"Bridge emergency intercom"},magnet={motor,"Salvage magnet contactor"}},
        actors={crew1="survivor1",crew2="survivor2",crew3="survivor3"}},
    naboo={entry={"loot/collectible/collectible_parts/gong_structure_01","Silt-caked bell fragment","Examine the waterline","The bronze is green below the old waterline. From under the marsh comes a second, deeper note. Two sluice wheels carry the same bell-founder's mark."},
        props={sluice1={motor,"Watch room sluice wheel"},sluice2={motor,"Bell chamber sluice wheel"}},scenery={bell="bellArt"}},
    kashyyyk={entry={pack,"Abandoned slaver's pack","Follow the drag marks","A lift schedule is sewn into the lining. Empty decks descend. Captives come up in pairs. A greasy thumbprint circles the brake at the upper landing."},
        actors={chains="survivor1",chains2="survivor2"},props={ascend={motor,"Lower lift winding gear"},brake={motor,"Upper landing brake drum"}},scenery={descend="deck"}},
    talus={entry={radio,"Crackling field receiver","Listen to the overlapping signals","Two voices repeat the same traffic report with the same burst of static. A third voice breaks in between them: ‘Please. Can anyone actually hear me?’"},
        props={dish1={radio,"Western dish tuner"},dish2={radio,"Eastern dish tuner"},dish3={radio,"Buried relay handset"}},actors={radio="operator"}},
    endor={entry={skull,"Gnawed skull at the roots","Examine the tooth marks","The teeth left grooves as wide as your fingers. Fresh bootprints disappear beneath the split roots. High overhead, something heavy creaks against its lashings."},
        actors={larder="survivor1",larder2="survivor2"},props={climb={ladder,"Vine ladder into the canopy"},log={ladder,"Lashed log release line"}},scenery={rootdoor="roots"}},
    lok={entry={charge,"Split powder satchel","Inspect the fuse cord","Two lengths of fuse leave the same powder stain. One runs toward the magazine, the other toward the cells. There is soot along the edge of a maintenance hatch."},
        props={hatch={hatch,"Bolted maintenance hatch"},cross={hatch,"Open duct collar"}},
        scenery={shell="shellArt",armory="armoryFuse",prison="prisonFuse"}},
    hutta={entry={notes,"Discarded auction invitation","Read the terms of entry","The invitation promises a private viewing to bearers of a brass seal. Beside the vault diagram someone has written, ‘Listen to the lot color before you burn anything.’"},
        props={vault={hatch,"Vault access hatch"},red={seal,"Crimson warrant"},gold={seal,"Golden warrant"},blue={seal,"Cobalt warrant"}},
        actors={pitch="auctioneer",seal="bidder1",raid="bidder2"}},
    dathomir={entry={skull,"Gouged rancor skull","Examine the fresh scoring","A boot heel has scored a long groove between the bones. Something enormous followed it. The hanging ribs knock together in the wind; farther down the canyon, something answers."},
        props={marks={"loot/misc/loot_skull_bol","Half-buried bones on the drag trail"},ribs={"component/weapon/rancor_tooth","Hanging bone striker"}},
        actors={quarry="survivor1"}}
}
