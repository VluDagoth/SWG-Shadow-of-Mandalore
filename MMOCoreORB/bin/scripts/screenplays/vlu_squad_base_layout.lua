-- Metres east/north and facing in degrees. Each tier keeps the previous
-- tier's equipment. The southern approach and module positions stay clear.
local rally={
    {"shelter1","shelter",-10,8,135},
    {"manifest","manifest",-8,2,90},
    {"lamp1","lamp",4,-9,0},
    {"seat1","seat",-3,3,135},
}
local field={
    {"shelter2","shelter",10,8,-135},
    {"stores1","stores",9,2,-90},
    {"lamp2","lamp",-4,-9,0},
}
local fortified={
    {"dish","dish",-14,2,90},
    {"cipher","cipher",14,2,-90},
    {"scanner","scanner",-10,13,135},
    {"regulator","regulator",10,13,-135},
    {"override","override",0,-7,0},
    {"standard","faction",-7,-10,135},
    {"watch","watch",7,-10,-45},
    {"arms","arms",10,-10,-45},
    {"lamp3","lamp",-13,-6,0},
    {"lamp4","lamp",13,-6,0},
}
local command={
    {"shelter3","pavilion",0,14,180},
    {"seat2","seat",3,3,-135},
    {"stores3","stores",-5,13,90},
}

return {
    fixtures={rally={rally}, field={rally,field}, fortified={rally,field,fortified},
        command={rally,field,fortified,command}},
    modules={
        medical={{-4,0,90}}, resupply={{4,0,-90}}, repair={{-8,-5,90}},
        recon={{8,-5,-90}}, uplink={{0,7,180}}, turret={{0,-14,180}},
        barricades={{-12,-12,45},{12,-12,-45},{-13,12,135},{13,12,-135}},
    },
}
