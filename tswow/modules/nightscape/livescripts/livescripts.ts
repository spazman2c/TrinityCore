import {
    ADVISOR_STEPS,
    DUNGEON_DESTINATIONS,
    GOSSIP_SENDER_MAIN,
    GOSSIP_TEXT_DEFAULT,
    GOSSIP_TEXT_TRAINING_HALL,
    GuideAction,
    LeagueAction,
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
const LEAGUE_ROW_ACTION_BASE = 2000;
const DUNGEON_ROW_ACTION_BASE = 3000;
const CAPSTONE_ROW_ACTION_BASE = 4000;
const REWARD_ROW_ACTION_BASE = 5000;
const LEADERBOARD_ROW_ACTION_BASE = 6000;
const RECENT_ROW_ACTION_BASE = 7000;
const CURRENCY_ROW_ACTION_BASE = 8000;
const SPELL_CINDERWAKE = 910201;
const SPELL_MOLTEN_COMMAND = 910203;

export function Main(events: TSEvents) {
    registerAdvisor(events);
    registerTrainingGuide(events);
    registerQueueSteward(events);
    registerDungeonTeleporter(events);
    registerLeagueSteward(events);
}

function addItem(player: TSPlayer, icon: GossipOptionIcon, label: string, action: number): void {
    player.GossipMenuAddItem(icon, label, GOSSIP_SENDER_MAIN, action);
}

function sendMenu(player: TSPlayer, creature: TSCreature, textId: number): void {
    player.GossipSendMenu(textId, creature);
}

function sendTextMenu(player: TSPlayer, creature: TSCreature, text: string): void {
    player.GossipSendTextMenu(creature, text);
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

type SeasonSummary = {
    seasonId: number;
    name: string;
    status: string;
    currentLeagueId: number;
    currentLeagueName: string;
    highestLeagueId: number;
    highestLeagueName: string;
    rating: number;
    bestScore: number;
    coreClears: number;
    capstoneClears: number;
    highestCapstoneTier: number;
    failedRuns: number;
    abandonedRuns: number;
    lastRun: string;
    foundingMarks: number;
    cinderSigils: number;
};

type LeagueRequirement = {
    coreClears: number;
    rating: number;
    capstoneDungeonId: number;
    capstoneTier: number;
    requireTimed: boolean;
    maxDeaths: number;
    toLeagueId: number;
};

type DungeonStats = {
    runs: number;
    bestScore: number;
    bestTime: number;
    bestStars: number;
    bestCapstone: number;
};

type CapstoneStats = {
    unlocked: boolean;
    bestScore: number;
    bestTime: number;
    bestStars: number;
    deaths: number;
};

function firstWorld(sql: string): TSDatabaseResult | undefined {
    const result = QueryWorld(sql);
    if (!result.GetRow()) {
        return undefined;
    }

    return result;
}

function firstCharacters(sql: string): TSDatabaseResult | undefined {
    const result = QueryCharacters(sql);
    if (!result.GetRow()) {
        return undefined;
    }

    return result;
}

function sqlQuote(value: string): string {
    let escaped = "";
    for (let i = 0; i < value.length; ++i) {
        const ch = value.charAt(i);
        escaped += ch === "'" ? "''" : ch;
    }

    return "'" + escaped + "'";
}

function formatDuration(seconds: number): string {
    if (seconds <= 0) {
        return "-";
    }

    const minutes = Math.floor(seconds / 60);
    const remaining = seconds - minutes * 60;
    return minutes + "m " + remaining + "s";
}

function getActiveSeasonSummary(player: TSPlayer): SeasonSummary {
    let seasonId = 1;
    let seasonName = "Season 1: Founding Trials";
    let status = "active";

    const season = firstWorld("SELECT season_id, name, status FROM dl_seasons WHERE status = 'active' ORDER BY season_id DESC LIMIT 1");
    if (season) {
        seasonId = season.GetUInt32(0);
        seasonName = season.GetString(1);
        status = season.GetString(2);
    }

    const accountId = player.GetAccountID();
    let currentLeagueId = 1;
    let highestLeagueId = 1;
    let rating = 0;
    let bestScore = 0;
    let coreClears = 0;
    let capstoneClears = 0;
    let highestCapstoneTier = 0;
    let failedRuns = 0;
    let abandonedRuns = 0;
    let lastRun = "none";

    const profile = firstCharacters(
        "SELECT current_league_id, highest_league_id, rating, best_score, core_clears, capstone_clears, highest_capstone_tier, failed_runs, abandoned_runs, " +
        "COALESCE(DATE_FORMAT(last_run_at, '%Y-%m-%d %H:%i'), 'none') " +
        "FROM dl_account_season_progress WHERE account_id = " + accountId + " AND season_id = " + seasonId + " LIMIT 1"
    );
    if (profile) {
        currentLeagueId = Math.max(1, profile.GetUInt32(0));
        highestLeagueId = Math.max(currentLeagueId, profile.GetUInt32(1));
        rating = profile.GetUInt32(2);
        bestScore = profile.GetUInt32(3);
        coreClears = profile.GetUInt32(4);
        capstoneClears = profile.GetUInt32(5);
        highestCapstoneTier = profile.GetUInt32(6);
        failedRuns = profile.GetUInt32(7);
        abandonedRuns = profile.GetUInt32(8);
        lastRun = profile.GetString(9);
    }

    return {
        seasonId: seasonId,
        name: seasonName,
        status: status,
        currentLeagueId: currentLeagueId,
        currentLeagueName: getLeagueName(seasonId, currentLeagueId),
        highestLeagueId: highestLeagueId,
        highestLeagueName: getLeagueName(seasonId, highestLeagueId),
        rating: rating,
        bestScore: bestScore,
        coreClears: coreClears,
        capstoneClears: capstoneClears,
        highestCapstoneTier: highestCapstoneTier,
        failedRuns: failedRuns,
        abandonedRuns: abandonedRuns,
        lastRun: lastRun,
        foundingMarks: getCurrencyBalance(accountId, seasonId, "founding_mark"),
        cinderSigils: getCurrencyBalance(accountId, seasonId, "cinder_sigil"),
    };
}

function getCurrencyBalance(accountId: number, seasonId: number, currencyKey: string): number {
    const row = firstCharacters(
        "SELECT balance FROM dl_account_currency WHERE account_id = " + accountId +
        " AND season_id = " + seasonId + " AND currency_key = " + sqlQuote(currencyKey) + " LIMIT 1"
    );
    if (!row) {
        return 0;
    }

    return row.GetInt64(0);
}

function getLeagueName(seasonId: number, leagueId: number): string {
    const row = firstWorld("SELECT name FROM dl_leagues WHERE season_id = " + seasonId + " AND league_id = " + leagueId + " LIMIT 1");
    if (!row) {
        return "League " + leagueId;
    }

    return row.GetString(0);
}

function getDungeonName(seasonId: number, dungeonId: number): string {
    const row = firstWorld("SELECT display_name FROM dl_dungeons WHERE season_id = " + seasonId + " AND dungeon_id = " + dungeonId + " LIMIT 1");
    if (!row) {
        return "Dungeon " + dungeonId;
    }

    return row.GetString(0);
}

function getLeagueRequirement(seasonId: number, leagueId: number): LeagueRequirement {
    const row = firstWorld(
        "SELECT required_core_clears, required_rating, COALESCE(required_capstone_dungeon_id, 0), required_capstone_tier, require_timed_clear, " +
        "COALESCE(max_deaths, 4294967295), to_league_id " +
        "FROM dl_league_unlock_rules WHERE season_id = " + seasonId + " AND from_league_id = " + leagueId +
        " AND enabled = 1 ORDER BY to_league_id LIMIT 1"
    );

    if (!row) {
        return {
            coreClears: 0,
            rating: 0,
            capstoneDungeonId: 0,
            capstoneTier: 0,
            requireTimed: false,
            maxDeaths: 4294967295,
            toLeagueId: 0,
        };
    }

    return {
        coreClears: row.GetUInt32(0),
        rating: row.GetUInt32(1),
        capstoneDungeonId: row.GetUInt32(2),
        capstoneTier: row.GetUInt32(3),
        requireTimed: row.GetUInt32(4) !== 0,
        maxDeaths: row.GetUInt32(5),
        toLeagueId: row.GetUInt32(6),
    };
}

function describeRequirement(seasonId: number, requirement: LeagueRequirement): string {
    if (requirement.toLeagueId === 0) {
        return "Top league";
    }

    let text = "Unlocks " + getLeagueName(seasonId, requirement.toLeagueId);
    if (requirement.coreClears > 0) {
        text += ", " + requirement.coreClears + " clears";
    }

    if (requirement.rating > 0) {
        text += ", " + requirement.rating + " rating";
    }

    if (requirement.capstoneDungeonId > 0 && requirement.capstoneTier > 0) {
        text += ", +" + requirement.capstoneTier + " " + getDungeonName(seasonId, requirement.capstoneDungeonId);
    }

    if (requirement.requireTimed) {
        text += ", timed";
    }

    if (requirement.maxDeaths !== 4294967295) {
        text += ", " + requirement.maxDeaths + " deaths max";
    }

    return text;
}

function getAccountLeagueCoreClears(accountId: number, seasonId: number, leagueId: number): number {
    const row = firstCharacters(
        "SELECT core_clears FROM dl_account_league_progress WHERE account_id = " + accountId +
        " AND season_id = " + seasonId + " AND league_id = " + leagueId + " LIMIT 1"
    );
    return row ? row.GetUInt32(0) : 0;
}

function getAccountLeagueRating(accountId: number, seasonId: number, leagueId: number): number {
    const row = firstCharacters(
        "SELECT rating FROM dl_account_league_progress WHERE account_id = " + accountId +
        " AND season_id = " + seasonId + " AND league_id = " + leagueId + " LIMIT 1"
    );
    return row ? row.GetUInt32(0) : 0;
}

function hasCapstoneGate(accountId: number, seasonId: number, leagueId: number, requirement: LeagueRequirement): boolean {
    if (requirement.capstoneDungeonId === 0 || requirement.capstoneTier === 0) {
        return true;
    }

    let query = "SELECT 1 FROM dl_capstone_unlocks WHERE account_id = " + accountId +
        " AND season_id = " + seasonId +
        " AND league_id = " + leagueId +
        " AND capstone_dungeon_id = " + requirement.capstoneDungeonId +
        " AND capstone_tier >= " + requirement.capstoneTier;

    if (requirement.requireTimed) {
        query += " AND timed = 1";
    }

    if (requirement.maxDeaths !== 4294967295) {
        query += " AND deaths <= " + requirement.maxDeaths;
    }

    query += " LIMIT 1";
    return firstCharacters(query) !== undefined;
}

function getDungeonStats(accountId: number, seasonId: number, dungeonId: number): DungeonStats {
    const row = firstCharacters(
        "SELECT COUNT(*), COALESCE(MAX(e.score), 0), COALESCE(MIN(NULLIF(e.duration_seconds, 0)), 0), COALESCE(MAX(e.stars), 0), COALESCE(MAX(e.capstone_tier), 0) " +
        "FROM dl_leaderboard_entries e JOIN dl_run_members m ON m.run_id = e.run_id " +
        "WHERE m.account_id = " + accountId + " AND e.season_id = " + seasonId + " AND e.dungeon_id = " + dungeonId +
        " AND e.state = 'completed' AND e.is_valid = 1 AND e.archived = 0"
    );

    if (!row) {
        return { runs: 0, bestScore: 0, bestTime: 0, bestStars: 0, bestCapstone: 0 };
    }

    return {
        runs: row.GetUInt32(0),
        bestScore: row.GetUInt32(1),
        bestTime: row.GetUInt32(2),
        bestStars: row.GetUInt32(3),
        bestCapstone: row.GetUInt32(4),
    };
}

function getCapstoneStats(accountId: number, seasonId: number, dungeonId: number, tier: number): CapstoneStats {
    const row = firstCharacters(
        "SELECT score, clear_time_seconds, stars, deaths FROM dl_capstone_unlocks " +
        "WHERE account_id = " + accountId + " AND season_id = " + seasonId + " AND capstone_dungeon_id = " + dungeonId +
        " AND capstone_tier >= " + tier + " ORDER BY capstone_tier ASC, score DESC LIMIT 1"
    );

    if (!row) {
        return { unlocked: tier === 1, bestScore: 0, bestTime: 0, bestStars: 0, deaths: 0 };
    }

    return {
        unlocked: true,
        bestScore: row.GetUInt32(0),
        bestTime: row.GetUInt32(1),
        bestStars: row.GetUInt32(2),
        deaths: row.GetUInt32(3),
    };
}

function leagueStateLabel(leagueId: number, currentLeagueId: number, highestLeagueId: number): string {
    if (leagueId < currentLeagueId) {
        return "Complete";
    }

    if (leagueId === currentLeagueId) {
        return "Current";
    }

    if (leagueId <= highestLeagueId) {
        return "Unlocked";
    }

    return "Locked";
}

function addLeagueNavigation(player: TSPlayer): void {
    addItem(player, GossipOptionIcon.CHAT, "Overview", LeagueAction.Overview);
    addItem(player, GossipOptionIcon.CHAT, "League ladder and unlocks", LeagueAction.Ladder);
    addItem(player, GossipOptionIcon.TAXI, "Dungeons", LeagueAction.Dungeons);
    addItem(player, GossipOptionIcon.CHAT, "Capstones", LeagueAction.Capstones);
    addItem(player, GossipOptionIcon.VENDOR, "Rewards", LeagueAction.Rewards);
    addItem(player, GossipOptionIcon.CHAT, "Currency ledger", LeagueAction.Currency);
    addItem(player, GossipOptionIcon.CHAT, "Leaderboard", LeagueAction.Leaderboard);
    addItem(player, GossipOptionIcon.CHAT, "Recent runs", LeagueAction.Recent);
    addItem(player, GossipOptionIcon.TAXI, "Matchmaking commands", LeagueAction.Queue);
    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
}

function registerLeagueSteward(events: TSEvents): void {
    events.Creature.OnGossipHello(NPC.LeagueSteward, (creature, player, cancel) => {
        cancel.set(true);
        showLeagueOverview(creature, player);
    });

    events.Creature.OnGossipSelect(NPC.LeagueSteward, (creature, player, _menuId, selectionId, cancel) => {
        cancel.set(true);

        if (selectionId >= CURRENCY_ROW_ACTION_BASE) {
            showCurrencyDetail(player, selectionId - CURRENCY_ROW_ACTION_BASE);
            showLeagueCurrency(creature, player);
            return;
        }

        if (selectionId >= RECENT_ROW_ACTION_BASE) {
            showRecentRunDetail(player, selectionId - RECENT_ROW_ACTION_BASE);
            showLeagueRecent(creature, player);
            return;
        }

        if (selectionId >= LEADERBOARD_ROW_ACTION_BASE) {
            showLeaderboardDetail(player, selectionId - LEADERBOARD_ROW_ACTION_BASE);
            showLeagueLeaderboard(creature, player);
            return;
        }

        if (selectionId >= REWARD_ROW_ACTION_BASE) {
            showRewardDetail(player, selectionId - REWARD_ROW_ACTION_BASE);
            showLeagueRewards(creature, player);
            return;
        }

        if (selectionId >= CAPSTONE_ROW_ACTION_BASE) {
            showCapstoneDetail(player, selectionId - CAPSTONE_ROW_ACTION_BASE);
            showLeagueCapstones(creature, player);
            return;
        }

        if (selectionId >= DUNGEON_ROW_ACTION_BASE) {
            showDungeonDetail(player, selectionId - DUNGEON_ROW_ACTION_BASE);
            showLeagueDungeons(creature, player);
            return;
        }

        if (selectionId >= LEAGUE_ROW_ACTION_BASE) {
            showLeagueRowDetail(player, selectionId - LEAGUE_ROW_ACTION_BASE);
            showLeagueLadder(creature, player);
            return;
        }

        switch (selectionId) {
            case LeagueAction.Overview:
            case LeagueAction.Back:
                showLeagueOverview(creature, player);
                return;
            case LeagueAction.Ladder:
                showLeagueLadder(creature, player);
                return;
            case LeagueAction.Dungeons:
                showLeagueDungeons(creature, player);
                return;
            case LeagueAction.Capstones:
                showLeagueCapstones(creature, player);
                return;
            case LeagueAction.Rewards:
                showLeagueRewards(creature, player);
                return;
            case LeagueAction.Currency:
                showLeagueCurrency(creature, player);
                return;
            case LeagueAction.Leaderboard:
                showLeagueLeaderboard(creature, player);
                return;
            case LeagueAction.Recent:
                showLeagueRecent(creature, player);
                return;
            case LeagueAction.Queue:
                notify(player, "Use .match status, .match queue solo, .match accept, and .match leave. The Y key remains Achievements.");
                showLeagueOverview(creature, player);
                return;
            case LeagueAction.Close:
            default:
                close(player);
                return;
        }
    });
}

function showLeagueOverview(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const bagCinders = player.GetItemCount(13652, false);

    player.GossipClearMenu();
    addLeagueNavigation(player);

    let text = summary.name + " (" + summary.status + ")$B$B" +
        "Current league: " + summary.currentLeagueName + " | Highest: " + summary.highestLeagueName + "$B" +
        "Rating: " + summary.rating + " | Best score: " + summary.bestScore + "$B" +
        "Core clears: " + summary.coreClears + " | Capstone clears: " + summary.capstoneClears + " | Best capstone: +" + summary.highestCapstoneTier + "$B" +
        "Last run: " + summary.lastRun + "$B$B" +
        "Founding Marks: " + summary.foundingMarks + " | Cinder Sigils: " + summary.cinderSigils;

    if (bagCinders > 0) {
        text += " (" + bagCinders + " still in bags)";
    }

    text += "$B$BLeague menus are served by TS Wow gossip. Y opens the normal Achievements panel.";
    sendTextMenu(player, creature, text);
}

function showLeagueLadder(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT league_id, slug, name, rank_order, min_rating, base_hp_multiplier, base_damage_multiplier, max_affixes " +
        "FROM dl_leagues WHERE season_id = " + summary.seasonId + " ORDER BY rank_order LIMIT 20"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (rows.GetRow()) {
        const leagueId = rows.GetUInt32(0);
        const name = rows.GetString(2);
        const requirement = getLeagueRequirement(summary.seasonId, leagueId);
        const coreDone = getAccountLeagueCoreClears(accountId, summary.seasonId, leagueId);
        const rating = getAccountLeagueRating(accountId, summary.seasonId, leagueId);
        const capstoneDone = hasCapstoneGate(accountId, summary.seasonId, leagueId, requirement);
        let label = leagueStateLabel(leagueId, summary.currentLeagueId, summary.highestLeagueId) + ": " + name;

        if (requirement.toLeagueId !== 0) {
            label += " - clears " + coreDone + "/" + requirement.coreClears +
                ", rating " + rating + "/" + requirement.rating +
                ", capstone " + (capstoneDone ? "done" : "needed");
        } else {
            label += " - highest rung";
        }

        addItem(player, GossipOptionIcon.CHAT, label, LEAGUE_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No league rows are configured for this season.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "League Ladder$B$BSelect a league row to inspect its unlock rule and your current progress.");
}

function showLeagueDungeons(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT dungeon_id, display_name, map_id, mode, target_time_seconds, enabled, is_capstone " +
        "FROM dl_dungeons WHERE season_id = " + summary.seasonId + " ORDER BY enabled DESC, is_capstone ASC, display_name LIMIT 20"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (rows.GetRow()) {
        const dungeonId = rows.GetUInt32(0);
        const name = rows.GetString(1);
        const targetTime = rows.GetUInt32(4);
        const enabled = rows.GetUInt32(5) !== 0;
        const stats = getDungeonStats(accountId, summary.seasonId, dungeonId);
        let label = (enabled ? "Active: " : "Planned: ") + name + " - target " + formatDuration(targetTime);
        if (stats.runs > 0) {
            label += " - best " + stats.bestScore + " (" + formatDuration(stats.bestTime) + ")";
        }

        addItem(player, enabled ? GossipOptionIcon.TAXI : GossipOptionIcon.CHAT, label, DUNGEON_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No dungeons are configured for this season.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Season Dungeons$B$BRows come from dl_dungeons and your valid leaderboard history.");
}

function showLeagueCapstones(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT c.tier, c.display_name, c.item_entry, c.health_multiplier, c.damage_multiplier, c.creature_kill_count_required, c.one_star_time_seconds, " +
        "c.dungeon_id, d.display_name " +
        "FROM dl_capstones c JOIN dl_dungeons d ON d.season_id = c.season_id AND d.dungeon_id = c.dungeon_id AND d.enabled = 1 " +
        "WHERE c.season_id = " + summary.seasonId + " AND c.enabled = 1 ORDER BY d.league_id ASC, d.dungeon_id ASC, c.tier ASC LIMIT 30"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (rows.GetRow()) {
        const tier = rows.GetUInt32(0);
        const name = rows.GetString(1);
        const dungeonId = rows.GetUInt32(7);
        const stats = getCapstoneStats(accountId, summary.seasonId, dungeonId, tier);
        let label = "+" + tier + " " + name + " - " + (stats.unlocked ? "unlocked" : "locked");
        if (stats.bestScore > 0) {
            label += " - best " + stats.bestScore + " / " + stats.bestStars + " stars";
        }

        addItem(player, GossipOptionIcon.CHAT, label, CAPSTONE_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No capstones are configured for this season.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Capstones$B$BSelect a capstone row to inspect its scaling and your best proof.");
}

function showLeagueRewards(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT reward_key, name, reward_type, COALESCE(currency_key, ''), currency_cost, quantity, COALESCE(item_entry, 0), " +
        "COALESCE(required_league_id, 0), required_rating, enabled " +
        "FROM dl_reward_catalog WHERE season_id = " + summary.seasonId + " ORDER BY enabled DESC, reward_id LIMIT 30"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (rows.GetRow()) {
        const rewardKey = rows.GetString(0);
        const name = rows.GetString(1);
        const rewardType = rows.GetString(2);
        const currencyKey = rows.GetString(3);
        const cost = rows.GetUInt32(4);
        const requiredLeague = rows.GetUInt32(7);
        const requiredRating = rows.GetUInt32(8);
        const enabled = rows.GetUInt32(9) !== 0;
        const claimed = getRewardClaimCount(accountId, summary.seasonId, rewardKey);
        let label = (enabled ? "Reward: " : "Disabled: ") + name + " - " + rewardType;
        if (cost > 0) {
            label += " - " + cost + " " + currencyKey;
        }
        if (requiredLeague > 0) {
            label += " - league " + requiredLeague;
        }
        if (requiredRating > 0) {
            label += " - " + requiredRating + " rating";
        }
        if (claimed > 0) {
            label += " - claimed";
        }

        addItem(player, GossipOptionIcon.VENDOR, label, REWARD_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No rewards are configured for this season.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Season Rewards$B$BRows come from dl_reward_catalog and account claim history.");
}

function showLeagueCurrency(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const balances = QueryCharacters(
        "SELECT currency_key, balance, total_earned, total_spent FROM dl_account_currency " +
        "WHERE account_id = " + accountId + " AND season_id = " + summary.seasonId + " ORDER BY currency_key LIMIT 20"
    );
    const ledger = QueryCharacters(
        "SELECT COALESCE(DATE_FORMAT(created_at, '%Y-%m-%d %H:%i'), ''), currency_key, delta_amount, balance_after, source_type, COALESCE(reason, '') " +
        "FROM dl_account_currency_ledger WHERE account_id = " + accountId + " AND season_id = " + summary.seasonId +
        " ORDER BY created_at DESC, ledger_id DESC LIMIT 12"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (balances.GetRow()) {
        addItem(
            player,
            GossipOptionIcon.CHAT,
            "Balance: " + balances.GetString(0) + " = " + balances.GetInt64(1) +
                " (earned " + balances.GetUInt64(2) + ", spent " + balances.GetUInt64(3) + ")",
            LeagueAction.Currency
        );
    }

    while (ledger.GetRow()) {
        const label = ledger.GetString(0) + " - " + ledger.GetString(1) + " " + ledger.GetInt64(2) +
            " -> " + ledger.GetInt64(3) + " (" + ledger.GetString(4) + ")";
        addItem(player, GossipOptionIcon.CHAT, label, CURRENCY_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No currency ledger entries yet.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Currency$B$BAccount balances and the last twelve ledger entries.");
}

function showLeagueLeaderboard(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const rows = QueryCharacters(
        "SELECT e.party_display, e.score, e.duration_seconds, e.deaths, e.dungeon_id, e.league_id, e.capstone_tier, e.run_id, e.stars, e.completion_percent, " +
        "e.bosses_killed, e.bosses_required, COALESCE(e.affixes, '') " +
        "FROM dl_leaderboard_entries e " +
        "WHERE e.season_id = " + summary.seasonId + " AND e.state = 'completed' AND e.is_valid = 1 AND e.archived = 0 " +
        "AND NULLIF(TRIM(e.party_display), '') IS NOT NULL AND LOWER(TRIM(e.party_display)) NOT IN ('unknown party', 'unknown') " +
        "ORDER BY e.score DESC, e.duration_seconds ASC, e.deaths ASC, e.completed_at ASC LIMIT 10"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let rank = 1;
    while (rows.GetRow()) {
        const label = "#" + rank + " " + rows.GetString(0) +
            " - " + rows.GetUInt32(1) + " pts - " + formatDuration(rows.GetUInt32(2)) +
            " - " + getDungeonName(summary.seasonId, rows.GetUInt32(4)) +
            " - " + getLeagueName(summary.seasonId, rows.GetUInt32(5));
        addItem(player, GossipOptionIcon.CHAT, label, LEADERBOARD_ROW_ACTION_BASE + (rank - 1));
        ++rank;
    }

    if (rank === 1) {
        addItem(player, GossipOptionIcon.CHAT, "No completed leaderboard runs yet.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Leaderboard$B$BTop valid, unarchived completed runs for the active season.");
}

function showLeagueRecent(creature: TSCreature, player: TSPlayer): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryCharacters(
        "SELECT e.score, e.duration_seconds, e.deaths, COALESCE(DATE_FORMAT(e.completed_at, '%Y-%m-%d %H:%i'), ''), e.dungeon_id, e.league_id, " +
        "e.capstone_tier, e.state, e.is_valid, COALESCE(e.invalid_reason, ''), COALESCE(NULLIF(e.party_composition, ''), 'No roles'), " +
        "e.completion_percent, e.bosses_killed, e.bosses_required, e.stars, COALESCE(e.affixes, ''), e.run_id " +
        "FROM dl_leaderboard_entries e JOIN dl_run_members m ON m.run_id = e.run_id " +
        "WHERE e.season_id = " + summary.seasonId + " AND m.account_id = " + accountId + " AND e.archived = 0 " +
        "ORDER BY e.completed_at DESC LIMIT 12"
    );

    player.GossipClearMenu();
    addItem(player, GossipOptionIcon.CHAT, "Back to overview", LeagueAction.Back);

    let count = 0;
    while (rows.GetRow()) {
        const label = rows.GetString(3) + " - " + getDungeonName(summary.seasonId, rows.GetUInt32(4)) +
            " - " + rows.GetString(7) + " - " + rows.GetUInt32(0) + " pts - " + formatDuration(rows.GetUInt32(1));
        addItem(player, GossipOptionIcon.CHAT, label, RECENT_ROW_ACTION_BASE + count);
        ++count;
    }

    if (count === 0) {
        addItem(player, GossipOptionIcon.CHAT, "No recent account runs yet.", LeagueAction.Back);
    }

    addItem(player, GossipOptionIcon.CHAT, "Close.", LeagueAction.Close);
    sendTextMenu(player, creature, "Recent Runs$B$BRecent account runs for the active season.");
}

function getRewardClaimCount(accountId: number, seasonId: number, rewardKey: string): number {
    const row = firstCharacters(
        "SELECT COUNT(*) FROM dl_reward_claims WHERE account_id = " + accountId + " AND season_id = " + seasonId +
        " AND reward_key = " + sqlQuote(rewardKey) + " AND status IN ('claimed', 'delivered')"
    );
    return row ? row.GetUInt32(0) : 0;
}

function showLeagueRowDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT league_id, name, rank_order, min_rating, base_hp_multiplier, base_damage_multiplier, max_affixes " +
        "FROM dl_leagues WHERE season_id = " + summary.seasonId + " ORDER BY rank_order LIMIT 20"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            const leagueId = rows.GetUInt32(0);
            const requirement = getLeagueRequirement(summary.seasonId, leagueId);
            const coreDone = getAccountLeagueCoreClears(accountId, summary.seasonId, leagueId);
            const rating = getAccountLeagueRating(accountId, summary.seasonId, leagueId);
            const capstoneDone = hasCapstoneGate(accountId, summary.seasonId, leagueId, requirement);
            player.SendBroadcastMessage(
                rows.GetString(1) + ": " + leagueStateLabel(leagueId, summary.currentLeagueId, summary.highestLeagueId) +
                ". HP x" + rows.GetString(4) + ", damage x" + rows.GetString(5) + ", max affixes " + rows.GetUInt32(6) +
                ". " + describeRequirement(summary.seasonId, requirement) +
                ". Progress: " + coreDone + "/" + requirement.coreClears + " clears, " +
                rating + "/" + requirement.rating + " rating, capstone " + (capstoneDone ? "done" : "needed") + "."
            );
            return;
        }

        ++index;
    }
}

function showDungeonDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT dungeon_id, display_name, map_id, mode, target_time_seconds, enabled, is_capstone, COALESCE(notes, '') " +
        "FROM dl_dungeons WHERE season_id = " + summary.seasonId + " ORDER BY enabled DESC, is_capstone ASC, display_name LIMIT 20"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            const stats = getDungeonStats(accountId, summary.seasonId, rows.GetUInt32(0));
            player.SendBroadcastMessage(
                rows.GetString(1) + ": map " + rows.GetUInt32(2) + ", mode " + rows.GetString(3) +
                ", target " + formatDuration(rows.GetUInt32(4)) + ", " + (rows.GetUInt32(5) !== 0 ? "active" : "planned") +
                ". Your runs: " + stats.runs + ", best score " + stats.bestScore +
                ", best time " + formatDuration(stats.bestTime) + ", best stars " + stats.bestStars +
                ", best capstone +" + stats.bestCapstone + "."
            );
            return;
        }

        ++index;
    }
}

function showCapstoneDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT c.tier, c.display_name, c.item_entry, c.health_multiplier, c.damage_multiplier, c.creature_kill_count_required, c.one_star_time_seconds, " +
        "c.dungeon_id, d.display_name " +
        "FROM dl_capstones c JOIN dl_dungeons d ON d.season_id = c.season_id AND d.dungeon_id = c.dungeon_id AND d.enabled = 1 " +
        "WHERE c.season_id = " + summary.seasonId + " AND c.enabled = 1 ORDER BY d.league_id ASC, d.dungeon_id ASC, c.tier ASC LIMIT 30"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            const stats = getCapstoneStats(accountId, summary.seasonId, rows.GetUInt32(7), rows.GetUInt32(0));
            player.SendBroadcastMessage(
                rows.GetString(1) + " for " + rows.GetString(8) + ": item " + rows.GetUInt32(2) +
                ", HP x" + rows.GetString(3) + ", damage x" + rows.GetString(4) +
                ", forces " + rows.GetUInt32(5) + ", one-star " + formatDuration(rows.GetUInt32(6)) +
                ". Status: " + (stats.unlocked ? "unlocked" : "locked") +
                ", best score " + stats.bestScore + ", time " + formatDuration(stats.bestTime) +
                ", stars " + stats.bestStars + ", deaths " + stats.deaths + "."
            );
            return;
        }

        ++index;
    }
}

function showRewardDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryWorld(
        "SELECT reward_key, name, reward_type, COALESCE(currency_key, ''), currency_cost, quantity, COALESCE(item_entry, 0), " +
        "COALESCE(required_league_id, 0), required_rating, enabled, COALESCE(description, '') " +
        "FROM dl_reward_catalog WHERE season_id = " + summary.seasonId + " ORDER BY enabled DESC, reward_id LIMIT 30"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            const key = rows.GetString(0);
            player.SendBroadcastMessage(
                rows.GetString(1) + " (" + key + "): " + rows.GetString(2) +
                ", quantity " + rows.GetUInt32(5) + ", item " + rows.GetUInt32(6) +
                ", cost " + rows.GetUInt32(4) + " " + rows.GetString(3) +
                ", required league " + rows.GetUInt32(7) + ", rating " + rows.GetUInt32(8) +
                ", claimed " + getRewardClaimCount(accountId, summary.seasonId, key) + ". " + rows.GetString(10)
            );
            return;
        }

        ++index;
    }
}

function showCurrencyDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryCharacters(
        "SELECT COALESCE(DATE_FORMAT(created_at, '%Y-%m-%d %H:%i'), ''), currency_key, delta_amount, balance_after, source_type, COALESCE(reason, '') " +
        "FROM dl_account_currency_ledger WHERE account_id = " + accountId + " AND season_id = " + summary.seasonId +
        " ORDER BY created_at DESC, ledger_id DESC LIMIT 12"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            player.SendBroadcastMessage(
                rows.GetString(0) + " " + rows.GetString(1) + ": " + rows.GetInt64(2) +
                ", balance after " + rows.GetInt64(3) + ", source " + rows.GetString(4) +
                ". " + rows.GetString(5)
            );
            return;
        }

        ++index;
    }
}

function showLeaderboardDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const rows = QueryCharacters(
        "SELECT e.party_display, e.score, e.duration_seconds, e.deaths, e.dungeon_id, e.league_id, e.capstone_tier, e.run_id, e.stars, e.completion_percent, " +
        "e.bosses_killed, e.bosses_required, COALESCE(e.affixes, '') " +
        "FROM dl_leaderboard_entries e " +
        "WHERE e.season_id = " + summary.seasonId + " AND e.state = 'completed' AND e.is_valid = 1 AND e.archived = 0 " +
        "AND NULLIF(TRIM(e.party_display), '') IS NOT NULL AND LOWER(TRIM(e.party_display)) NOT IN ('unknown party', 'unknown') " +
        "ORDER BY e.score DESC, e.duration_seconds ASC, e.deaths ASC, e.completed_at ASC LIMIT 10"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            player.SendBroadcastMessage(
                "Run " + rows.GetUInt64(7) + ": " + rows.GetString(0) + ", " + rows.GetUInt32(1) + " score, " +
                formatDuration(rows.GetUInt32(2)) + ", " + rows.GetUInt32(3) + " deaths, " +
                getDungeonName(summary.seasonId, rows.GetUInt32(4)) + ", " +
                getLeagueName(summary.seasonId, rows.GetUInt32(5)) + ", +" + rows.GetUInt32(6) +
                ", " + rows.GetUInt32(8) + " stars, " + rows.GetUInt32(9) + "%, bosses " +
                rows.GetUInt32(10) + "/" + rows.GetUInt32(11) + ", affixes " + rows.GetString(12) + "."
            );
            return;
        }

        ++index;
    }
}

function showRecentRunDetail(player: TSPlayer, offset: number): void {
    const summary = getActiveSeasonSummary(player);
    const accountId = player.GetAccountID();
    const rows = QueryCharacters(
        "SELECT e.score, e.duration_seconds, e.deaths, COALESCE(DATE_FORMAT(e.completed_at, '%Y-%m-%d %H:%i'), ''), e.dungeon_id, e.league_id, " +
        "e.capstone_tier, e.state, e.is_valid, COALESCE(e.invalid_reason, ''), COALESCE(NULLIF(e.party_composition, ''), 'No roles'), " +
        "e.completion_percent, e.bosses_killed, e.bosses_required, e.stars, COALESCE(e.affixes, ''), e.run_id " +
        "FROM dl_leaderboard_entries e JOIN dl_run_members m ON m.run_id = e.run_id " +
        "WHERE e.season_id = " + summary.seasonId + " AND m.account_id = " + accountId + " AND e.archived = 0 " +
        "ORDER BY e.completed_at DESC LIMIT 12"
    );

    let index = 0;
    while (rows.GetRow()) {
        if (index === offset) {
            player.SendBroadcastMessage(
                "Run " + rows.GetUInt64(16) + ": " + rows.GetString(3) + ", " +
                getDungeonName(summary.seasonId, rows.GetUInt32(4)) + ", " +
                getLeagueName(summary.seasonId, rows.GetUInt32(5)) + ", +" + rows.GetUInt32(6) +
                ", state " + rows.GetString(7) + ", valid " + rows.GetUInt32(8) +
                ", score " + rows.GetUInt32(0) + ", time " + formatDuration(rows.GetUInt32(1)) +
                ", deaths " + rows.GetUInt32(2) + ", composition " + rows.GetString(10) +
                ", " + rows.GetUInt32(11) + "%, bosses " + rows.GetUInt32(12) + "/" + rows.GetUInt32(13) +
                ", stars " + rows.GetUInt32(14) + ", affixes " + rows.GetString(15) +
                (rows.GetString(9) !== "" ? ", invalid reason " + rows.GetString(9) : "") + "."
            );
            return;
        }

        ++index;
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
