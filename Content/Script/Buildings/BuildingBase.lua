--
-- Shared base for every AYogBuildingBase Lua module.
--
-- A building Blueprint picks its script through the LuaModule class default (e.g. "Buildings.Generator").
-- Each script derives from this one:
--
--     local M = UnLua.Class("Buildings.BuildingBase")
--     function M:OnBuildingPlaced() ... end
--     function M:OnBuildingRemoved(Reason) ... end
--     return M
--
-- The mouse-following placement preview is the same class and gets bound too. This base keeps the
-- preview inert: subclasses only see OnBuildingPlaced / OnBuildingRemoved, which never fire on it.
-- Do not put gameplay in ReceiveBeginPlay.
--

local M = UnLua.Class()

-- Overrides AYogBuildingBase::OnPlaced. C++ only raises it on a committed building, once.
function M:OnPlaced()
    self.Timers = {}
    self:OnBuildingPlaced()
end

-- Overrides AYogBuildingBase::OnRemoved. Grid cells are still held at this point.
function M:OnRemoved(Reason)
    self:OnBuildingRemoved(Reason)
    self:ClearBuildingTimers()
end

--- Override in subclasses.
function M:OnBuildingPlaced()
end

--- Override in subclasses.
function M:OnBuildingRemoved(Reason)
end

--- Calls Callback(self) after Minutes of GAME time (repeating unless bLoop is false) until the building
--- is removed. Game time follows the player's 1x-5x fast-forward; 1 game day = 1440 game minutes.
function M:StartBuildingTimer(Minutes, Callback, bLoop)
    if bLoop == nil then
        bLoop = true
    end
    local Clock = UE.UYogGameClockSubsystem.GetGameClock(self)
    if not Clock then
        return 0
    end
    local Handle = Clock:SetGameTimer({ self, Callback }, Minutes, bLoop)
    self.Timers[#self.Timers + 1] = Handle
    return Handle
end

function M:ClearBuildingTimers()
    if not self.Timers then
        return
    end
    local Clock = UE.UYogGameClockSubsystem.GetGameClock(self)
    if Clock then
        for _, Handle in ipairs(self.Timers) do
            Clock:ClearGameTimer(Handle)
        end
    end
    self.Timers = {}
end

--- The building's UYogProductionComponent, or nil when it has none.
function M:GetProduction()
    return self:GetComponentByClass(UE.UYogProductionComponent)
end

--- The player's item backpack, which is also where production takes inputs and puts outputs.
function M:GetBackpack()
    return UE.UYogItemBackpackComponent.GetPlayerBackpack(self)
end

function M:Log(Message)
    UE.UKismetSystemLibrary.PrintString(self, "[" .. self:GetName() .. "] " .. Message,
        true, true, UE.FLinearColor(0.2, 0.8, 1, 1), 3)
end

return M
