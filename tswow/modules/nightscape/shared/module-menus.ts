export const MODULE_ID = "nightscape";
export const VERIFIED_BUILD = 12340;

export const GOSSIP_SENDER_MAIN = 1;
export const NPC_FLAG_GOSSIP = 1;
export const GOSSIP_ACTION_INFO_DEF = 1000;
export const GOSSIP_TEXT_DEFAULT = 68;
export const GOSSIP_TEXT_TRAINING_HALL = 910010;
export const GOSSIP_TEXT_LEAGUE = 910011;
export const GOSSIP_MENU_HUB = 58000;
export const GOSSIP_MENU_TRAINING_HALL = 58001;
export const GOSSIP_MENU_LEAGUE = 58002;

export const enum MenuAction {
    Close = 1000,
}

export const enum GuideAction {
    Advisor = 1001,
    Queue = 1002,
    AutoGear = 1003,
    Dungeon = 1004,
    Close = 1005,
}

export const enum QueueAction {
    Overview = 1001,
    RoleTank = 1002,
    RoleHealer = 1003,
    RoleDamage = 1004,
    AutoGear = 1005,
    OpenQueue = 1009,
    TeleportRfc = 1010,
    Close = 1011,
}

export const enum TeleporterAction {
    DestinationBase = 1000,
    InfoBase = 2000,
}

export const enum LeagueAction {
    Overview = 1001,
    Ladder = 1002,
    Dungeons = 1003,
    Capstones = 1004,
    Rewards = 1005,
    Currency = 1006,
    Leaderboard = 1007,
    Recent = 1008,
    Queue = 1009,
    Back = 1010,
    Close = 1011,
}

export const enum RoleCode {
    None = 0,
    Tank = 1,
    Healer = 2,
    Damage = 3,
}

export const ROLE_STORAGE_KEY = "nightscape.queue.role";

export const NPC = {
    DungeonTeleporter: 43283,
    StartHereAdvisor: 43284,
    CapstoneGearArmory: 43285,
    LeagueSteward: 43287,
    CinderSigilVendor: 43288,
    TrainingHallGuide: 43290,
    QueueSteward: 43291,
};

export type HubNpcDefinition = {
    entry: number;
    model: number;
    name: string;
    subname: string;
    gossipMenu: number;
    gossipText: number;
    level: number;
};

export const HUB_NPCS: HubNpcDefinition[] = [
    {
        entry: NPC.DungeonTeleporter,
        model: 1470,
        name: "Dungeon Teleporter",
        subname: "Private Server X",
        gossipMenu: GOSSIP_MENU_HUB,
        gossipText: GOSSIP_TEXT_DEFAULT,
        level: 80,
    },
    {
        entry: NPC.StartHereAdvisor,
        model: 12672,
        name: "Start Here Advisor",
        subname: "First Steps",
        gossipMenu: GOSSIP_MENU_HUB,
        gossipText: GOSSIP_TEXT_DEFAULT,
        level: 60,
    },
    {
        entry: NPC.LeagueSteward,
        model: 1470,
        name: "League Steward",
        subname: "Season Progress",
        gossipMenu: GOSSIP_MENU_LEAGUE,
        gossipText: GOSSIP_TEXT_LEAGUE,
        level: 60,
    },
    {
        entry: NPC.TrainingHallGuide,
        model: 12672,
        name: "Training Hall Guide",
        subname: "Training Hall",
        gossipMenu: GOSSIP_MENU_TRAINING_HALL,
        gossipText: GOSSIP_TEXT_TRAINING_HALL,
        level: 60,
    },
    {
        entry: NPC.QueueSteward,
        model: 1470,
        name: "Queue Steward",
        subname: "Queue and Loadouts",
        gossipMenu: GOSSIP_MENU_TRAINING_HALL,
        gossipText: GOSSIP_TEXT_TRAINING_HALL,
        level: 60,
    },
];

export type NpcTextDefinition = {
    id: number;
    text: string;
};

export const NPC_TEXTS: NpcTextDefinition[] = [
    {
        id: GOSSIP_TEXT_TRAINING_HALL,
        text: "Welcome to the Training Hall, $n.$B$BStart with the Advisor and Guide, then save a role with the Queue Steward. Try the role station, use the Capstone Trial dummy lane for key-level checks, use matchmaking commands or the Dungeon Teleporter, and clear Ragefire Chasm.$B$BThe realm remembers your role per character, so once you set it here the rest of the dungeon platform can use it.",
    },
    {
        id: GOSSIP_TEXT_LEAGUE,
        text: "Season 1: Founding Trials$B$BThis steward is powered by the NightScape TS Wow module. Review your current league, unlock path, dungeons, capstones, rewards, currency, leaderboards, and recent runs here.$B$BThe Y key remains the normal Achievements keybind.",
    },
];

export type HubNpcSpawnDefinition = {
    guid: number;
    entry: number;
    map: number;
    zoneId: number;
    areaId: number;
    x: number;
    y: number;
    z: number;
    o: number;
};

export const HUB_NPC_SPAWNS: HubNpcSpawnDefinition[] = [
    {
        guid: 1022860,
        entry: NPC.LeagueSteward,
        map: 0,
        zoneId: 12,
        areaId: 12,
        x: -8219.15,
        y: -152.5,
        z: 235.735,
        o: 1.2,
    },
    {
        guid: 1022861,
        entry: NPC.LeagueSteward,
        map: 1,
        zoneId: 14,
        areaId: 14,
        x: 2154.9,
        y: -5211.85,
        z: 251.285,
        o: 5.1,
    },
];

export type Destination = {
    name: string;
    status: string;
    map: number;
    x: number;
    y: number;
    z: number;
    o: number;
    active: boolean;
};

export const DUNGEON_DESTINATIONS: Destination[] = [
    {
        name: "Ragefire Chasm",
        status: "Active",
        map: 389,
        x: 2.144678,
        y: -16.33745,
        z: -18.181616,
        o: 4.728135,
        active: true,
    },
    {
        name: "The Deadmines",
        status: "Coming Soon",
        map: 0,
        x: -11208.0,
        y: 1676.41,
        z: 24.5716,
        o: 4.71238,
        active: false,
    },
    {
        name: "Shadowfang Keep",
        status: "Coming Soon",
        map: 0,
        x: -234.675,
        y: 1561.63,
        z: 76.892,
        o: 1.24,
        active: false,
    },
    {
        name: "Wailing Caverns",
        status: "Coming Soon",
        map: 1,
        x: -751.131,
        y: -2213.33,
        z: 17.028,
        o: 2.799,
        active: false,
    },
];

export const STARTING_HUB = {
    map: 0,
    x: -8225.103516,
    y: -138.197281,
    z: 235.701996,
    o: 2.035296,
};

export type AdvisorStep = {
    title: string;
    body: string;
};

export const ADVISOR_STEPS: AdvisorStep[] = [
    {
        title: "Choose a Role",
        body: "Use the nearby Queue Steward to pick Tank, Healer, or DPS. Your selected role follows you into dungeon queue and capstone prep.",
    },
    {
        title: "Prepare Your Character",
        body: "The Training Hall handles role setup and practice. The starting hub has trainers, vendors, rewards, and upgrades.",
    },
    {
        title: "Enter Ragefire Chasm",
        body: "Use .match queue solo for matchmaking, or the Dungeon Teleporter for direct entry. RFC is the active Founding Trial dungeon.",
    },
    {
        title: "Complete the Trial",
        body: "A valid run needs enemy forces and all bosses. Timed clears award stars, rating, and better progression.",
    },
    {
        title: "Claim Rewards",
        body: "Cinder Sigils are account-wide. Physical sigils in your bags are merged into your account balance automatically.",
    },
    {
        title: "Upgrade and Repeat",
        body: "Open the League Steward to review leaderboards, capstones, rewards, recent runs, and what to do next.",
    },
];
