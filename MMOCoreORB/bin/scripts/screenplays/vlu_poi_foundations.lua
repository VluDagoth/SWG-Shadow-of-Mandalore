-- A snapshot root may already have been loaded from the object database on startup.
-- Match the original landmark and move it in place so its cells keep their IDs.
local sites={
    lok={id=7475354,path="object/building/tatooine/cave_tatooine_style_01.iff",
        x=4772.20068,y=946.56897,oldZ=19.24374771118164,z=20.992375},
    lothal={id=58000668,path="object/building/general/rebel_fuel_depot.iff",
        x=6401,y=-5560,oldZ=329,z=331.689715},
}
local function align(zone)
    local s=sites[zone]
    local root=getSceneObject(s.id)
    if not root then return end
    local obj=SceneObject(root)
    if obj:getParentID()==0 and obj:getZoneName()==zone and obj:getTemplateObjectPath()==s.path
        and math.abs(obj:getPositionX()-s.x)<.01 and math.abs(obj:getPositionY()-s.y)<.01
        and math.abs(obj:getPositionZ()-s.oldZ)<.01 then
        obj:teleport(obj:getPositionX(),s.z,obj:getPositionY(),0)
    end
end
return align, sites
