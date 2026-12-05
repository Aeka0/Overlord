local STYLE_DISABLED = 0
local STYLE_BOCW = 1
local STYLE_MW_CLASSIC = 2
local STYLE_MW2019 = 3
local STYLE_MW2022 = 4
local STYLE_MW2023 = 5
local STYLE_MW4 = 6

local pending_damage = {}
local hit_variant_indices = {}
local duck_error_reported = false
local duck_submission_reported = false

local DUCK_SCRIPT = "scripts/killfeed_ducking"
local DUCK_GROUP_COUNT = 50

local function report_duck_error(action, err)
    if duck_error_reported then
        return
    end

    duck_error_reported = true
    print("[H2 Killfeed] Failed to " .. action .. " ducking submix: " .. tostring(err))
end

-- The shared native/launcher setting owns registration, persistence and default.
local styles = {
    off = STYLE_DISABLED,
    bocw = STYLE_BOCW,
    mw_classic = STYLE_MW_CLASSIC,
    mw2019 = STYLE_MW2019,
    mw2022 = STYLE_MW2022,
    mw2023 = STYLE_MW2023,
    mw4 = STYLE_MW4
}

-- Modern Warfare presets replace hits with kills on lethal damage. MWII shares
-- MW2019's hit recording; only MWIII has a separate nonlethal headshot sound.
local modern_sounds = {
    [STYLE_MW2019] = {
        hit = "kf_mw2019_hit",
        kill = "kf_mw2019_kill",
        kill_headshot = "kf_mw2019_kill_headshot"
    },
    [STYLE_MW2022] = {
        hit = "kf_mw2019_hit",
        kill = "kf_mw2022_kill",
        kill_headshot = "kf_mw2022_kill_headshot"
    },
    [STYLE_MW2023] = {
        hit = "kf_mw2023_hit",
        hit_headshot = "kf_mw2023_hit_headshot",
        kill = "kf_mw2023_kill",
        kill_headshot = "kf_mw2023_kill_headshot"
    },
    [STYLE_MW4] = {
        hit_variants = "kf_mw4_hit_",
        kill = "kf_mw4_kill",
        kill_headshot = "kf_mw4_kill_headshot"
    }
}

local function get_entref(entity)
    if entity == nil then
        return nil, nil
    end

    local ok, entnum, classnum = pcall(function()
        return entity:getentref()
    end)
    if not ok then
        return nil, nil
    end

    return entnum, classnum
end

local function is_local_player(entity)
    local entnum, classnum = get_entref(entity)
    return entnum == 0 and classnum == 0
end

local function feedback_style()
    return styles[game:getdvar("vr_killfeedStyle")] or STYLE_DISABLED
end

local function is_head_hit(hitloc)
    return hitloc == "head" or hitloc == "helmet"
end

local function next_hit_variant(prefix)
    local index = (hit_variant_indices[prefix] or 0) % 3 + 1
    hit_variant_indices[prefix] = index
    return prefix .. index
end

local function trigger_duck()
    -- GSC owns the deadline and recovery thread, including cleanup if the Lua
    -- context is reloaded. Stop attempting ducking after an adapter failure;
    -- feedback audio remains independent of optional mix adjustment.
    if duck_error_reported then return end
    local ok, submitted_groups = pcall(function()
        return game:scriptcall(DUCK_SCRIPT, "trigger")
    end)
    if not ok or submitted_groups ~= DUCK_GROUP_COUNT then
        report_duck_error("submit", ok
            and ("expected " .. DUCK_GROUP_COUNT .. " volume groups, got " .. tostring(submitted_groups))
            or submitted_groups)
        return
    end
    if not duck_submission_reported then
        duck_submission_reported = true
        print("[H2 Killfeed] Feedback ducking submitted " .. submitted_groups .. " volume groups")
    end
end

local function play_feedback(style, killed, headshot)
    trigger_duck()

    if style == STYLE_BOCW then
        player:playlocalsound(next_hit_variant(headshot and "kf_bocw_headshot_" or "kf_bocw_hit_"))
        if killed then
            player:playlocalsound("kf_bocw_kill")
        end
    elseif style == STYLE_MW_CLASSIC then
        player:playlocalsound("kf_mw_classic_hit")
    elseif modern_sounds[style] ~= nil then
        local sounds = modern_sounds[style]
        if killed then
            player:playlocalsound(headshot and sounds.kill_headshot or sounds.kill)
        else
            local hit = headshot and sounds.hit_headshot or sounds.hit
            player:playlocalsound(hit or next_hit_variant(sounds.hit_variants))
        end
    end
end

local function resolve_damage(key, killed)
    local pending = pending_damage[key]
    if pending == nil then
        return
    end

    pending_damage[key] = nil
    if pending.death_listener ~= nil then
        pending.death_listener:clear()
    end
    if pending.timeout ~= nil then
        pending.timeout:clear()
    end

    if killed ~= nil then
        play_feedback(pending.style, killed, pending.headshot)
    end
end

local function queue_feedback(victim, style, headshot)
    local entnum, classnum = get_entref(victim)
    if entnum == nil then
        return
    end

    local key = entnum .. ":" .. classnum
    local existing = pending_damage[key]

    if existing ~= nil then
        existing.style = style
        existing.headshot = headshot
        return
    end

    local pending = {
        style = style,
        headshot = headshot
    }
    pending_damage[key] = pending

    pending.death_listener = victim:onnotifyonce("death", function()
        resolve_damage(key, true)
    end)
    pending.timeout = game:ontimeout(function()
        -- A target can be removed before the next frame; its absence alone
        -- cannot establish a kill. Always retire its listener and timeout.
        local ok, alive = pcall(function() return game:isalive(victim) end)
        if ok then
            resolve_damage(key, alive == 0)
        else
            resolve_damage(key, nil)
        end
    end, 0)
end

game:onentitydamage(function(victim, inflictor, attacker, damage, mod, weapon, direction, hitloc)
    local style = feedback_style()
    local victim_entnum, victim_classnum = get_entref(victim)
    if style == STYLE_DISABLED
        or damage <= 0
        or victim_entnum == nil
        or not is_local_player(attacker)
        or (victim_entnum == 0 and victim_classnum == 0) then
        return nil
    end

    if game:isalive(victim) == 0 then
        return nil
    end

    queue_feedback(victim, style, is_head_hit(hitloc))
    return nil
end)

print("[H2 Killfeed] Hit and kill feedback initialized")
