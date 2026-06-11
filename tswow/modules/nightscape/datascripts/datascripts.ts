import { SQL } from "wow/wotlk";
import { HUB_NPCS, HUB_NPC_SPAWNS, NPC_FLAG_GOSSIP, NPC_TEXTS, VERIFIED_BUILD } from "../shared/module-menus";

function ensureNpcText(id: number): any {
    let row = SQL.npc_text.query({ ID: id });
    if (!row) {
        row = SQL.npc_text.add(id);
    }

    return row;
}

function ensureGossipMenu(menuId: number, textId: number): any {
    let row = SQL.gossip_menu.query({ MenuID: menuId, TextID: textId });
    if (!row) {
        row = SQL.gossip_menu.add(menuId, textId);
    }

    return row;
}

function ensureCreatureTemplate(entry: number): any {
    let row = SQL.creature_template.query({ entry });
    if (!row) {
        row = SQL.creature_template.add(entry);
    }

    return row;
}

function ensureCreatureSpawn(guid: number): any {
    let row = SQL.creature.query({ guid });
    if (!row) {
        row = SQL.creature.add(guid);
    }

    return row;
}

for (let i = 0; i < NPC_TEXTS.length; ++i) {
    const definition = NPC_TEXTS[i];
    ensureNpcText(definition.id)
        .text0_0.set(definition.text)
        .text0_1.set(definition.text)
        .Probability0.set(1)
        .VerifiedBuild.set(VERIFIED_BUILD);
}

for (let i = 0; i < HUB_NPCS.length; ++i) {
    const npc = HUB_NPCS[i];

    ensureGossipMenu(npc.gossipMenu, npc.gossipText)
        .VerifiedBuild.set(VERIFIED_BUILD);

    ensureCreatureTemplate(npc.entry)
        .modelid1.set(npc.model)
        .modelid2.set(0)
        .modelid3.set(0)
        .modelid4.set(0)
        .name.set(npc.name)
        .subname.set(npc.subname)
        .gossip_menu_id.set(npc.gossipMenu)
        .minlevel.set(npc.level)
        .maxlevel.set(npc.level)
        .faction.set(35)
        .npcflag.set(NPC_FLAG_GOSSIP)
        .speed_walk.set(1)
        .speed_run.set(1.14286)
        .scale.set(1)
        .BaseAttackTime.set(2000)
        .RangeAttackTime.set(2000)
        .unit_class.set(1)
        .unit_flags.set(768)
        .type.set(7)
        .HealthModifier.set(1)
        .ManaModifier.set(1)
        .ArmorModifier.set(1)
        .DamageModifier.set(1)
        .ExperienceModifier.set(1)
        .RegenHealth.set(1)
        .flags_extra.set(2)
        .ScriptName.set("")
        .VerifiedBuild.set(VERIFIED_BUILD);
}

for (let i = 0; i < HUB_NPC_SPAWNS.length; ++i) {
    const spawn = HUB_NPC_SPAWNS[i];

    ensureCreatureSpawn(spawn.guid)
        .id.set(spawn.entry)
        .map.set(spawn.map)
        .zoneId.set(spawn.zoneId)
        .areaId.set(spawn.areaId)
        .spawnMask.set(1)
        .phaseMask.set(1)
        .modelid.set(0)
        .equipment_id.set(0)
        .position_x.set(spawn.x)
        .position_y.set(spawn.y)
        .position_z.set(spawn.z)
        .orientation.set(spawn.o)
        .spawntimesecs.set(300)
        .wander_distance.set(0)
        .currentwaypoint.set(0)
        .curhealth.set(1)
        .curmana.set(0)
        .MovementType.set(0)
        .npcflag.set(NPC_FLAG_GOSSIP)
        .unit_flags.set(768)
        .dynamicflags.set(0)
        .ScriptName.set("")
        .VerifiedBuild.set(VERIFIED_BUILD);
}
