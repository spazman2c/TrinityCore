import {
    ADVISOR_STEPS,
    DUNGEON_DESTINATIONS,
    GOSSIP_SENDER_MAIN,
    GOSSIP_TEXT_DEFAULT,
    GOSSIP_TEXT_TRAINING_HALL,
    GuideAction,
    MenuAction,
    NPC,
    QueueAction,
    ROLE_STORAGE_KEY,
    RoleCode,
    STARTING_HUB,
    TeleporterAction,
} from "../shared/module-menus";

const ROLE_MASK_TANK = 1;
const ROLE_MASK_HEALER = 2;
const ROLE_MASK_DAMAGE = 4;

const ADVISOR_STEP_ACTION_BASE = 1200;
const TELEPORTER_HOME_ACTION = TeleporterAction.InfoBase + 10;
const SPELL_CINDERWAKE = 910201;
const SPELL_MOLTEN_COMMAND = 910203;

export function Main(events: TSEvents) {
    registerAdvisor(events);
    registerTrainingGuide(events);
    registerQueueSteward(events);
    registerDungeonTeleporter(events);
}

function addItem(player: TSPlayer, icon: GossipOptionIcon, label: string, action: number): void {
    player.GossipMenuAddItem(icon, label, GOSSIP_SENDER_MAIN, action);
}

function sendMenu(player: TSPlayer, creature: TSCreature, textId: number): void {
    player.GossipSendMenu(textId, creature);
}

function close(player: TSPlayer): void {
    player.GossipComplete();
}

function notify(player: TSPlayer, message: string): void {
    player.SendNotification(message);
}

function roleName(role: number): string {
    switch (role) {
        case RoleCode.Tank:
            return "Tank";
        case RoleCode.Healer:
            return "Healer";
        case RoleCode.Damage:
            return "DPS";
        default:
            return "Not selected";
    }
}

function roleFromAction(action: number): number {
    switch (action) {
        case QueueAction.RoleTank:
            return RoleCode.Tank;
        case QueueAction.RoleHealer:
            return RoleCode.Healer;
        case QueueAction.RoleDamage:
            return RoleCode.Damage;
        default:
            return RoleCode.None;
    }
}

function roleAllowed(player: TSPlayer, role: number): boolean {
    const mask = allowedRoleMask(player.GetClass());
    if (role === RoleCode.Tank) {
        return (mask & ROLE_MASK_TANK) !== 0;
    }

    if (role === RoleCode.Healer) {
        return (mask & ROLE_MASK_HEALER) !== 0;
    }

    if (role === RoleCode.Damage) {
        return (mask & ROLE_MASK_DAMAGE) !== 0;
    }

    return false;
}

function allowedRoleMask(classId: number): number {
    switch (classId) {
        case Class.WARRIOR:
            return ROLE_MASK_TANK | ROLE_MASK_DAMAGE;
        case Class.PALADIN:
            return ROLE_MASK_TANK | ROLE_MASK_HEALER | ROLE_MASK_DAMAGE;
        case Class.HUNTER:
            return ROLE_MASK_DAMAGE;
        case Class.ROGUE:
            return ROLE_MASK_DAMAGE;
        case Class.PRIEST:
            return ROLE_MASK_HEALER | ROLE_MASK_DAMAGE;
        case Class.DEATH_KNIGHT:
            return ROLE_MASK_TANK | ROLE_MASK_DAMAGE;
        case Class.SHAMAN:
            return ROLE_MASK_HEALER | ROLE_MASK_DAMAGE;
        case Class.MAGE:
            return ROLE_MASK_DAMAGE;
        case Class.WARLOCK:
            return ROLE_MASK_DAMAGE;
        case Class.DRUID:
            return ROLE_MASK_TANK | ROLE_MASK_HEALER | ROLE_MASK_DAMAGE;
        default:
            return ROLE_MASK_DAMAGE;
    }
}

function registerAdvisor(events: TSEvents): void {
    events.Creature.OnGossipHello(NPC.StartHereAdvisor, (creature, player, cancel) => {
        cancel.set(true);
        showAdvisorMenu(creature, player);
    });

    events.Creature.OnGossipSelect(NPC.StartHereAdvisor, (creature, player, _menuId, selectionId, cancel) => {
        cancel.set(true);

        if (selectionId >= ADVISOR_STEP_ACTION_BASE && selectionId < ADVISOR_STEP_ACTION_BASE + ADVISOR_STEPS.length) {
            const step = ADVISOR_STEPS[selectionId - ADVISOR_STEP_ACTION_BASE];
            notify(player, step.title + ": " + step.body);
            showAdvisorMenu(creature, player);
            return;
        }

        close(player);
    });
}

function showAdvisorMenu(creature: TSCreature, player: TSPlayer): void {
    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Season 1: Founding Trials", MenuAction.Close);

    for (let i = 0; i < ADVISOR_STEPS.length; ++i) {
        addItem(player, GossipOptionIcon.CHAT, (i + 1) + ". " + ADVISOR_STEPS[i].title, ADVISOR_STEP_ACTION_BASE + i);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", MenuAction.Close);
    sendMenu(player, creature, GOSSIP_TEXT_DEFAULT);
}

function registerTrainingGuide(events: TSEvents): void {
    events.Creature.OnGossipHello(NPC.TrainingHallGuide, (creature, player, cancel) => {
        cancel.set(true);
        notify(player, "Training Hall Guide opened.");
        showTrainingGuideMenu(creature, player);
    });

    events.Creature.OnGossipSelect(NPC.TrainingHallGuide, (creature, player, _menuId, selectionId, cancel) => {
        cancel.set(true);

        switch (selectionId) {
            case GuideAction.Advisor:
                notify(player, "The Start Here Advisor gives the Season 1 loop: choose a role, run RFC, claim rewards, upgrade, and repeat.");
                showTrainingGuideMenu(creature, player);
                return;
            case GuideAction.Queue:
                notify(player, "The Queue Steward saves your role and prepares you for Dungeon Finder.");
                showTrainingGuideMenu(creature, player);
                return;
            case GuideAction.AutoGear:
                notify(player, "Auto Gear remains owned by the current C++ loadout module until that system is ported.");
                showTrainingGuideMenu(creature, player);
                return;
            case GuideAction.Dungeon:
                notify(player, "Use .match queue solo for matchmaking, or the Dungeon Teleporter for direct Ragefire Chasm entry.");
                showTrainingGuideMenu(creature, player);
                return;
            case GuideAction.Close:
            default:
                close(player);
                return;
        }
    });
}

function showTrainingGuideMenu(creature: TSCreature, player: TSPlayer): void {
    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Start Here: speak to the Advisor for season basics.", GuideAction.Advisor);
    addItem(player, GossipOptionIcon.CHAT, "Choose a role with the Queue Steward.", GuideAction.Queue);
    addItem(player, GossipOptionIcon.CHAT, "Use Auto Gear before your first queue.", GuideAction.AutoGear);
    addItem(player, GossipOptionIcon.CHAT, "Use .match queue solo or the Dungeon Teleporter.", GuideAction.Dungeon);
    addItem(player, GossipOptionIcon.CHAT, "Close.", GuideAction.Close);
    sendMenu(player, creature, GOSSIP_TEXT_TRAINING_HALL);
}

function registerQueueSteward(events: TSEvents): void {
    events.Creature.OnGossipHello(NPC.QueueSteward, (creature, player, cancel) => {
        cancel.set(true);
        showQueueMenu(creature, player);
    });

    events.Creature.OnGossipSelect(NPC.QueueSteward, (creature, player, _menuId, selectionId, cancel) => {
        cancel.set(true);

        if (selectionId === QueueAction.Overview) {
            notify(player, "Start Here path: speak to the Advisor, choose a role, open Dungeon Finder, then clear Ragefire Chasm.");
            showQueueMenu(creature, player);
            return;
        }

        if (selectionId === QueueAction.RoleTank || selectionId === QueueAction.RoleHealer || selectionId === QueueAction.RoleDamage) {
            const role = roleFromAction(selectionId);
            if (!roleAllowed(player, role)) {
                notify(player, "That role is not available for your class.");
                showQueueMenu(creature, player);
                return;
            }

            player.SetNumber(ROLE_STORAGE_KEY, role);
            notify(player, "Training role saved: " + roleName(role) + ".");
            showQueueMenu(creature, player);
            return;
        }

        if (selectionId === QueueAction.AutoGear) {
            notify(player, "Auto Gear is still handled by the current C++ loadout module; the TSWoW role menu is ready for that port.");
            showQueueMenu(creature, player);
            return;
        }

        if (selectionId === QueueAction.OpenQueue) {
            notify(player, "Use .match status, .match queue solo, .match accept, and .match leave for Dungeon Finder.");
            showQueueMenu(creature, player);
            return;
        }

        if (selectionId === QueueAction.TeleportRfc) {
            close(player);
            if (!player.Teleport(DUNGEON_DESTINATIONS[0].map, DUNGEON_DESTINATIONS[0].x, DUNGEON_DESTINATIONS[0].y, DUNGEON_DESTINATIONS[0].z, DUNGEON_DESTINATIONS[0].o)) {
                notify(player, "Teleport failed. Please try again in a moment.");
            }
            return;
        }

        close(player);
    });
}

function showQueueMenu(creature: TSCreature, player: TSPlayer): void {
    const savedRole = player.GetNumber(ROLE_STORAGE_KEY, RoleCode.None);
    const mask = allowedRoleMask(player.GetClass());

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Queue role: " + roleName(savedRole), QueueAction.Overview);
    addItem(player, GossipOptionIcon.CHAT, "Start Here: Advisor explains the season and next steps", QueueAction.Overview);

    if ((mask & ROLE_MASK_TANK) !== 0) {
        addItem(player, GossipOptionIcon.CHAT, "Set role: Tank", QueueAction.RoleTank);
    }

    if ((mask & ROLE_MASK_HEALER) !== 0) {
        addItem(player, GossipOptionIcon.CHAT, "Set role: Healer", QueueAction.RoleHealer);
    }

    if ((mask & ROLE_MASK_DAMAGE) !== 0) {
        addItem(player, GossipOptionIcon.CHAT, "Set role: DPS", QueueAction.RoleDamage);
    }

    addItem(player, GossipOptionIcon.VENDOR, "Auto Gear + Save Default Loadout", QueueAction.AutoGear);
    addItem(player, GossipOptionIcon.TAXI, "Show Dungeon Finder commands", QueueAction.OpenQueue);
    addItem(player, GossipOptionIcon.TAXI, "Go to Ragefire Chasm", QueueAction.TeleportRfc);
    addItem(player, GossipOptionIcon.CHAT, "Goodbye.", QueueAction.Close);
    sendMenu(player, creature, GOSSIP_TEXT_TRAINING_HALL);
}

function registerDungeonTeleporter(events: TSEvents): void {
    events.Creature.OnGossipHello(NPC.DungeonTeleporter, (creature, player, cancel) => {
        cancel.set(true);
        showTeleporterMenu(creature, player);
    });

    events.Creature.OnGossipSelect(NPC.DungeonTeleporter, (creature, player, _menuId, selectionId, cancel) => {
        cancel.set(true);

        if (selectionId === TELEPORTER_HOME_ACTION) {
            close(player);
            if (!player.Teleport(STARTING_HUB.map, STARTING_HUB.x, STARTING_HUB.y, STARTING_HUB.z, STARTING_HUB.o)) {
                notify(player, "Teleport failed. Please try again in a moment.");
            }
            return;
        }

        if (selectionId >= TeleporterAction.InfoBase) {
            showTeleporterMenu(creature, player);
            return;
        }

        if (selectionId >= TeleporterAction.DestinationBase && selectionId < TeleporterAction.DestinationBase + DUNGEON_DESTINATIONS.length) {
            const destination = DUNGEON_DESTINATIONS[selectionId - TeleporterAction.DestinationBase];
            close(player);

            if (!destination.active) {
                notify(player, destination.name + " is " + destination.status + " and is not open yet.");
                return;
            }

            if (!player.Teleport(destination.map, destination.x, destination.y, destination.z, destination.o)) {
                notify(player, "Teleport failed. Please report this destination.");
            }
            return;
        }

        close(player);
    });
}

function showTeleporterMenu(creature: TSCreature, player: TSPlayer): void {
    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "League Season 1: Founding Trials", TeleporterAction.InfoBase);
    addItem(player, GossipOptionIcon.CHAT, "Active dungeon: Ragefire Chasm", TeleporterAction.InfoBase + 1);
    addItem(player, GossipOptionIcon.CHAT, "New here? Speak to the Start Here Advisor in the hub or Training Hall.", TeleporterAction.InfoBase + 4);
    addItem(player, GossipOptionIcon.CHAT, "Affix Slot 1: Coming soon", TeleporterAction.InfoBase + 2);
    addItem(player, GossipOptionIcon.CHAT, "Affix Slot 2: Coming soon", TeleporterAction.InfoBase + 3);

    for (let i = 0; i < DUNGEON_DESTINATIONS.length; ++i) {
        const destination = DUNGEON_DESTINATIONS[i];
        let label = destination.name;
        if (destination.active) {
            label = "Enter " + label;
        } else {
            label = label + " - " + destination.status;
        }

        addItem(player, destination.active ? GossipOptionIcon.TAXI : GossipOptionIcon.CHAT, label, TeleporterAction.DestinationBase + i);
    }

    addItem(player, GossipOptionIcon.TAXI, "Return to starting hub", TELEPORTER_HOME_ACTION);
    sendMenu(player, creature, GOSSIP_TEXT_DEFAULT);
}
