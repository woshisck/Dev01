--
-- Example building script. Set a building Blueprint's LuaModule to "Buildings.Example_Pulse" to try it:
-- once placed it reports its grid position, then pulses every game hour (12.5 s at 1x) until it is removed.
-- If the Blueprint also has a UYogProductionComponent, each finished cycle is logged too.
-- Copy this file as the starting point for a new building.
--

local M = UnLua.Class("Buildings.BuildingBase")

local PULSE_INTERVAL_MINUTES = 60

function M:OnBuildingPlaced()
    self.PulseCount = 0

    local Anchor = self:GetAnchorCell()
    local Size = self:GetRotatedFootprint()
    self:Log(string.format("placed at (%d, %d), %dx%d cells", Anchor.X, Anchor.Y, Size.X, Size.Y))

    self:StartBuildingTimer(PULSE_INTERVAL_MINUTES, self.Pulse)

    local Production = self:GetProduction()
    if Production then
        Production.OnProductionCompleted:Add(self, self.HandleProductionCompleted)
    end
end

function M:HandleProductionCompleted(RecipeId)
    self:Log("finished " .. tostring(RecipeId))
end

function M:Pulse()
    self.PulseCount = self.PulseCount + 1
    self:Log("pulse " .. self.PulseCount)
end

function M:OnBuildingRemoved(Reason)
    self:Log(string.format("removed after %d pulse(s)", self.PulseCount))
end

return M
