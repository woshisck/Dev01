--
-- Loot for AYogFishableWater. Bound through the water's LuaModule property ("Fishing.Default").
--
-- The pool is read from the item table (Project Settings > Yog > Economy), so the usual way to add a
-- catch is to add an item row with Category = Fish in DT_Items.csv. Nothing here has to change for that.
-- Use Items below only to tune an item, or to put an item from another category in the pool.
--
-- To give one lake its own loot, copy this file (e.g. Fishing/Swamp.lua) and set that water's
-- LuaModule to "Fishing.Swamp".
--

local M = UnLua.Class()

-- Every item in the item table with one of these Category values can be caught.
M.Categories = { "Fish" }

-- Used by pool items that have no entry in Items.
M.DefaultWeight = 10
M.DefaultCount = { 1, 1 }          -- { min, max }

-- Per-item tuning. Every field is optional.
--   Weight        relative chance in the pool; 0 removes the item
--   Count         { min, max } amount per catch
--   MinRoughness  only catchable when the water's Roughness (0 calm .. 1 storm) is at least this
--   MaxRoughness  ... and at most this
-- An id listed here joins the pool even when its Category is not in Categories.
M.Items = {
    Minnow = { Weight = 50, Count = { 1, 3 } },
    Carp   = { Weight = 30 },
    Tuna   = { Weight = 8 },
    Salmon = { Weight = 4 },               -- e.g. add MinRoughness = 0.5 to make it a storm-only catch
}

local function Warn(Water, Message)
    UE.UKismetSystemLibrary.PrintString(Water, "[Fishing] " .. Message, true, true,
        UE.FLinearColor(1, 0.6, 0.2, 1), 8)
end

-- Item ids to consider: every item of M.Categories plus every id named in M.Items.
local function CollectCandidates(Water, Recipes)
    local Seen, List = {}, {}
    local function Add(Id)
        if not Seen[Id] then
            Seen[Id] = true
            List[#List + 1] = Id
        end
    end

    for _, Category in ipairs(Water.Categories) do
        local Ids = Recipes:GetItemIdsByCategory(Category)
        for i = 1, Ids:Length() do
            Add(Ids:Get(i))
        end
    end

    for Id in pairs(Water.Items) do
        if Recipes:IsKnownItem(Id) then
            Add(Id)
        else
            Warn(Water, "'" .. Id .. "' is in Items but not in the item table; ignored.")
        end
    end
    return List
end

-- The items catchable right now (water Roughness included) and the sum of their weights.
local function BuildPool(Water, Recipes)
    local Roughness = Water.Roughness
    local Pool, TotalWeight = {}, 0
    for _, Id in ipairs(CollectCandidates(Water, Recipes)) do
        local Tuning = Water.Items[Id] or {}
        local Weight = Tuning.Weight or Water.DefaultWeight
        local bInRange = Roughness >= (Tuning.MinRoughness or 0) and Roughness <= (Tuning.MaxRoughness or 1)
        if Weight > 0 and bInRange then
            Pool[#Pool + 1] = { Id = Id, Weight = Weight, Count = Tuning.Count or Water.DefaultCount }
            TotalWeight = TotalWeight + Weight
        end
    end
    table.sort(Pool, function(A, B) return A.Weight > B.Weight end)
    return Pool, TotalWeight
end

-- Prints the loot range once when the level starts, e.g.
--   [Fishing] YogFishableWater_0 (Fishing.Default, roughness 0.35)
--     Minnow  x1-3  54.3%
function M:ReceiveBeginPlay()
    local Recipes = UE.UYogRecipeSubsystem.GetRecipeSubsystem(self)
    if not Recipes then
        return
    end

    local Pool, TotalWeight = BuildPool(self, Recipes)
    local Lines = { string.format("%s (%s, roughness %.2f)", self:GetName(), self.LuaModule, self.Roughness) }
    for _, Entry in ipairs(Pool) do
        Lines[#Lines + 1] = string.format("  %s  x%d-%d  %.1f%%", Entry.Id, Entry.Count[1],
            math.max(Entry.Count[1], Entry.Count[2]), Entry.Weight / TotalWeight * 100)
    end
    if #Pool == 0 then
        Lines[#Lines + 1] = "  (empty pool)"
    end
    Warn(self, table.concat(Lines, "\n"))
end

-- Overrides AYogFishableWater::RollCatchLua. Returning an empty FYogItemAmount means nothing was caught.
function M:RollCatchLua()
    local Result = UE.FYogItemAmount()

    local Recipes = UE.UYogRecipeSubsystem.GetRecipeSubsystem(self)
    if not Recipes then
        return Result
    end

    local Pool, TotalWeight = BuildPool(self, Recipes)
    local Roughness = self.Roughness

    if #Pool == 0 then
        Warn(self, string.format("Nothing can be caught here (roughness %.2f). Check Categories / Items.", Roughness))
        return Result
    end

    local Roll = math.random() * TotalWeight
    local Picked = Pool[#Pool]
    for _, Entry in ipairs(Pool) do
        Roll = Roll - Entry.Weight
        if Roll <= 0 then
            Picked = Entry
            break
        end
    end

    Result.Item = Picked.Id
    Result.Count = math.random(Picked.Count[1], math.max(Picked.Count[1], Picked.Count[2]))
    return Result
end

return M
