-- Adapted from the preserved Exar Kun encounters by Levarris (original source retained).

-- Vlu lifecycle, ownership and entry are supplied by vlu_exar_instance.lua.



function VluExarInstance:spawnTrashMobs()  -- Each instance script needs assigned cells.
  -- Trash pack 1: Hallway 1
   local mob1 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 43.3, 0, -48.1, 116, 480000295)
   local mob2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 51.5, 0, -53.8, -37, 480000295)
   local mob3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 50.7, 0, -46.1, -140, 480000295)
  -- Trash pack 2: Hallway 1
   local mob4 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 59.1, 0, -20.4, -174, 480000295)
   local mob5 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 56.7, 0, -20.2, -171, 480000295)
   local mob6 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 52.2, 0, -21.0, 176, 480000295)
  -- Trash pack 3: hallway 1
   local mob7 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 38.6, -0.1, -1.4, 101, 480000295)
   local mob8 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 41.1, -0.2, 1.9, 117, 480000295)
   local mob9 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 44.6, -0.4, 4.5, 150, 480000295)
   -- Trash pack 4: hallway 2
   local mob10 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -38.1, 0, 11.1, -172, 480000297)
   local mob11 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -31.9, 0, 11.8, -174, 480000297)
   local mob12 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -34.7, 0, 12.5, -179, 480000297)
   -- Trash pack 5: hallway 2
   local mob13 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -22.4, -0.2, 40.9, 144, 480000297)
   local mob14 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -16.3, 0, 39.7, -125, 480000297)
   local mob15 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -15.5, 0, 35.3, -51, 480000297)
   -- Trash pack 6: hallway 2 cell 2
   local mob16 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 7.7, 0.3, 50, 141, 480000298)
   local mob17 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 23.3, 0.3, 49.7, -113, 480000298)
   local mob18 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 16.7, 0.3, 39.9, -4, 480000298)
   
   print("VluExarInstance:spawnTrashMobs: Trash Mobs Spawned Successfully.")
end

function VluExarInstance:spawnBossRoomOne()
  local boss1 = self:spawnOwnedMobile("yavin4", "exar_kun_open_hand", 0, -12.2, -0.1, -47.9, 171, 480000294)
    print("VluExarInstance:spawnBossRoomOne: Spawning Boss 1")
    createObserver(OBJECTDESTRUCTION, "VluExarInstance", "bossOneKilled", boss1)
    print("VluExarInstance:spawnBossRoomOne: Boss 1 Death Observer Started")
    createObserver(DAMAGERECEIVED,"VluExarInstance","boss1_damage", boss1)
    print("VluExarInstance:spawnBossRoomOne: Boss 1 Damage Observer Started")
    print("VluExarInstance:spawnBossRoomOne: Boss 1 Fight State set to 0")
    writeData("VluExarInstance:bossOneFightState", 0) 
end

function VluExarInstance:boss1_damage(boss1, pPlayer, barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
    if not self:isOwned(boss1) then return 0 end
 
    local player = LuaCreatureObject(pPlayer)
    local boss = LuaCreatureObject(boss1)
    if ( boss ~= nil ) then
      local bossHealth = boss:getHAM(0)
      local bossAction = boss:getHAM(3)
      local bossMind = boss:getHAM(6)
      local bossMaxHealth = boss:getMaxHAM(0)
      local bossMaxAction = boss:getMaxHAM(3)
      local bossMaxMind = boss:getMaxHAM(6)
   
  
  
      if (((bossHealth <= (bossMaxHealth *0.999))) and readData("VluExarInstance:bossOneFightState") == 0 and readData("VluExarInstance:barricadeSpawnState") == 0) then
        print("VluExarInstance:boss1_damage: Boss 1 engaged spawning barricades")
        self:spawnBarricades(barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)  
      end 
  
      if (((bossHealth <= (bossMaxHealth *0.99))) and readData("VluExarInstance:bossOneFightState") == 0) then
      spatialChat(boss1, "You come seeking the wisdom of the master?  Very well. There is much to learn.  I will show you!")
      CreatureObject(boss1):playEffect("clienteffect/space_command/shp_shocked_01.cef", "")
        writeData("VluExarInstance:bossOneFightState", 1)        
        print("VluExarInstance:boss1_damage: Boss 1 at 99% health")      
      end 
      
      if (((bossAction <= (bossMaxAction *0.3)))) then
           CreatureObject(boss1):setHAM(3, bossMaxAction)
           CreatureObject(boss1):playEffect("clienteffect/pl_force_channel_self.cef", "")
           spatialChat(boss1, "My strength is renewed.  Thank you master!")   
           print("VluExarInstance:boss1_damage: Boss 1 reached 30% action. Fully healing boss 1 action pool.")
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.75))) and readData("VluExarInstance:bossOneFightState") == 1) then
      spatialChat(boss1, "We have barely begun to probe the depths of the knowledge in this place.")
      CreatureObject(boss1):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        writeData("VluExarInstance:bossOneFightState", 2)   
        print("VluExarInstance:boss1_damage: Boss 1 reached 75% health")            
      end
      
      if (((bossHealth <= (bossMaxHealth *0.50))) and readData("VluExarInstance:bossOneFightState") == 2) then
      print("VluExarInstance:boss1_damage: Boss 1 reached 50% health.  Spawning Adds")
      spatialChat(boss1, "Before the master, I was a simple scientist.  Do you not appreciate the gifts he bestows?")
        CreatureObject(boss1):playEffect("clienteffect/pl_force_resist_states_self.cef", "")
        writeData("VluExarInstance:bossOneFightState", 3)
        local add1a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 5.3, -0.1, -46.5, -147, 480000294)
          CreatureObject(add1a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add1a, "My life for the master!")
        local add2a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -28.4, -0.1, -46.4, 130, 480000294)
          CreatureObject(add2a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add2a, "My life for the master!")
        local add3a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -32.2, -0.1, -51.9, 109, 480000294)
          CreatureObject(add3a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add3a, "My life for the master!")
        local add4a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 9.2, -0.1, -51.8, -121, 480000294)
          CreatureObject(add4a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add4a, "My life for the master!")
        local add5a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 9.1, -0.1, -77.7, -55, 480000294)
          CreatureObject(add5a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add5a, "My life for the master!")
        local add6a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 5.3, -0.1, -82.3, -37, 480000294)
          CreatureObject(add6a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add6a, "My life for the master!")
        local add7a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -28.4, -0.1, -82.7, 40, 480000294)
          CreatureObject(add7a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add7a, "My life for the master!")
        local add8a = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -32.3, -0.1, -77.2, 59, 480000294)
          CreatureObject(add8a):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
          spatialChat(add8a, "My life for the master!")          
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.25))) and readData("VluExarInstance:bossOneFightState") == 3) then
      print("VluExarInstance:boss1_damage: Boss 1 reached 25% health.")
      spatialChat(boss1, "You do not understand, all this can be yours too if you just devote yourselves to him!")
      CreatureObject(boss1):playEffect("clienteffect/pl_force_resist_bleeding_self.cef", "")
        writeData("VluExarInstance:bossOneFightState", 4)        
      end
      
      if (((bossHealth <= (bossMaxHealth *0.1))) and readData("VluExarInstance:bossOneFightState") == 4) then
      print("VluExarInstance:boss1_damage: Boss 1 reached 10% health.")
      spatialChat(boss1, "You had the chance to learn, now your only choice is death at the hand of the master.")
      CreatureObject(boss1):playEffect("clienteffect/pl_storm_lord_special.cef", "")
      CreatureObject(boss1):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        writeData("VluExarInstance:bossOneFightState", 5)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.01))) and readData("VluExarInstance:bossOneFightState") == 5) then   
         print("VluExarInstance:bossOneKilled: Boss 1 at 1%. Sending to destroyBarricades.")
         self:destroyBarricades()--barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
          writeData("VluExarInstance:bossOneFightState", 6)        
      end
    end
    return 0
end

function VluExarInstance:spawnBossRoomOneTrash()
  if (readData("VluExarInstance:bossOneTrashState") == 1) then
    print("VluExarInstance:spawnBossRoomOneTrash: Boss 1 Trash already spawned.  Ignoring.")
    return
  else
    local add1 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 5.3, -0.1, -46.5, -147, 480000294)
      spatialChat(add1, "My life for the master!")
    local add2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -28.4, -0.1, -46.4, 130, 480000294)
      spatialChat(add2, "My life for the master!")
    local add3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -32.2, -0.1, -51.9, 109, 480000294)
      spatialChat(add3, "My life for the master!")
    local add4 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 9.2, -0.1, -51.8, -121, 480000294)
      spatialChat(add4, "My life for the master!")
    local add5 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 9.1, -0.1, -77.7, -55, 480000294)
      spatialChat(add5, "My life for the master!")
    local add6 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 5.3, -0.1, -82.3, -37, 480000294)
      spatialChat(add6, "My life for the master!")
    local add7 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -28.4, -0.1, -82.7, 40, 480000294)
      spatialChat(add7, "My life for the master!")
    local add8 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -32.3, -0.1, -77.2, 59, 480000294)
      spatialChat(add8, "My life for the master!")    
    print("VluExarInstance:spawnBossRoomOneTrash: Spawned Boss 1 Trash.  Setting bossOneTrashState to 1")  
  end 
  writeData("VluExarInstance:bossOneTrashState", 1) 
end

function VluExarInstance:spawnBossRoomTwo()
  local boss2 = self:spawnOwnedMobile("yavin4", "exar_kun_minder", 0, -1.9, 0.1, -2.7, 85, 480000296)
    createObserver(OBJECTDESTRUCTION, "VluExarInstance", "bossTwoKilled", boss2) 
    createObserver(DAMAGERECEIVED,"VluExarInstance","boss2_damage", boss2)
    writeData("VluExarInstance:bossTwoFightState", 0) 
    print("VluExarInstance:spawnBossRoomTwo: Boss 2 spawned.  Destruction and damage observers started.")
end

function VluExarInstance:boss2_damage(boss2, pPlayer, barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
    if not self:isOwned(boss2) then return 0 end
 
    local player = LuaCreatureObject(pPlayer)
    local boss = LuaCreatureObject(boss2)
    if ( boss ~= nil ) then
      local bossHealth = boss:getHAM(0)
      local bossAction = boss:getHAM(3)
      local bossMind = boss:getHAM(6)
      local bossMaxHealth = boss:getMaxHAM(0)
      local bossMaxAction = boss:getMaxHAM(3)
      local bossMaxMind = boss:getMaxHAM(6)
   
      if (((bossHealth <= (bossMaxHealth *0.999))) and readData("VluExarInstance:bossTwoFightState") == 0 and readData("VluExarInstance:barricadeSpawnState") == 0) then
        print("VluExarInstance:boss2_damage: Boss 2 engaged spawning barricades")
        self:spawnBarricades(barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)  
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.99))) and readData("VluExarInstance:bossTwoFightState") == 0) then
      spatialChat(boss2, "I will test the mettle of your will against the metal of my blade, for the glory of the master!")
        CreatureObject(boss2):playEffect("clienteffect/space_command/shp_shocked_01.cef", "")
        writeData("VluExarInstance:bossTwoFightState", 1)   
        print("VluExarInstance:boss2_damage: Boss 2 at 99% health")     
      end 
      
      if (((bossAction <= (bossMaxAction *0.3)))) then
           CreatureObject(boss2):setHAM(3, bossMaxAction)
           CreatureObject(boss2):playEffect("clienteffect/pl_force_channel_self.cef", "")
           spatialChat(boss2, "My strength is renewed.  Thank you master!")   
           print("VluExarInstance:boss2_damage: Boss 2 at 30% action.  Healing boss 2 action.")  
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.75))) and readData("VluExarInstance:bossTwoFightState") == 1) then
      print("VluExarInstance:boss2_damage: Boss 2 at 75% health")  
      spatialChat(boss2, "You are all weak, and as the master says... The weak deserve their fate!")
        writeData("VluExarInstance:bossTwoFightState", 2)
        local add1 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 8.3, 0.1, -13.2, 0, 480000296)
          spatialChat(add1, "The weak deserve their fate!")
          CreatureObject(add1):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        local add2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 8.3, 0.1, 8.2, 180, 480000296)
          spatialChat(add2, "The weak deserve their fate!")
          CreatureObject(add2):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")        
      end
      
      if (((bossHealth <= (bossMaxHealth *0.50))) and readData("VluExarInstance:bossTwoFightState") == 2) then
      print("VluExarInstance:boss2_damage: Boss 2 at 50% health")  
      spatialChat(boss2, "Why do you persist?  You can't possibly believe you will win?")
        CreatureObject(boss2):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss2):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        writeData("VluExarInstance:bossTwoFightState", 3)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.25))) and readData("VluExarInstance:bossTwoFightState") == 3) then
      print("VluExarInstance:boss2_damage: Boss 2 at 25% health")  
      spatialChat(boss2, "This is impossible, I serve the master in all things.")
        CreatureObject(boss2):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss2):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        writeData("VluExarInstance:bossTwoFightState", 4)
        local add3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 8.3, 0.1, -13.2, 0, 480000296)
          spatialChat(add3, "The weak deserve their fate!")
          CreatureObject(add3):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        local add4 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 8.3, 0.1, 8.2, 180, 480000296)
          spatialChat(add4, "The weak deserve their fate!")
          CreatureObject(add4):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")         
      end
      
      if (((bossHealth <= (bossMaxHealth *0.1))) and readData("VluExarInstance:bossTwoFightState") == 4) then
      print("VluExarInstance:boss2_damage: Boss 2 at 10% health")  
      spatialChat(boss2, "Perhaps you were not as weak as I thought. I deserve to die for failing the master.")
        writeData("VluExarInstance:bossTwoFightState", 5)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.01))) and readData("VluExarInstance:bossTwoFightState") == 5) then  
        print("VluExarInstance:bossTwoKilled: Boss 2 at 1%. Sending to destroyBarricades.")
        self:destroyBarricades()    
        writeData("VluExarInstance:bossTwoFightState", 6)        
      end
    end
    return 0
end

function VluExarInstance:spawnBossRoomThree()  -- Adds for this phase:   exar_kun_warrior (A Caretaker Protector) , exar_kun_warrior_f (The Executioner)
  local boss3 = self:spawnOwnedMobile("yavin4", "exar_kun_caretaker", 0, 18.1, 0.1, -2.0, -90, 480000296)
    CreatureObject(boss3):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
    spatialChat(boss3, "The secrets of the master's sanctum are not for you.  This is as far as you come.")
    createObserver(OBJECTDESTRUCTION, "VluExarInstance", "bossThreeKilled", boss3) 
    createObserver(DAMAGERECEIVED,"VluExarInstance","boss3_damage", boss3)
    writeData("VluExarInstance:bossThreeFightState", 0)
    print("VluExarInstance:spawnBossRoomThree: Boss 3 spawned, damage and destruction observers activated.")  
end

function VluExarInstance:boss3_damage(boss3, pPlayer, barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
    if not self:isOwned(boss3) then return 0 end
 
    local player = LuaCreatureObject(pPlayer)
    local boss = LuaCreatureObject(boss3)
    if ( boss ~= nil ) then
      local bossHealth = boss:getHAM(0)
      local bossAction = boss:getHAM(3)
      local bossMind = boss:getHAM(6)
      local bossMaxHealth = boss:getMaxHAM(0)
      local bossMaxAction = boss:getMaxHAM(3)
      local bossMaxMind = boss:getMaxHAM(6)
      
      if (((bossHealth <= (bossMaxHealth *0.999))) and readData("VluExarInstance:bossThreeFightState") == 0 and readData("VluExarInstance:barricadeSpawnState") == 0) then
        print("VluExarInstance:boss3_damage: Boss 3 engaged spawning barricades")
        self:spawnBarricades(barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)  
      end 
  
      if (((bossHealth <= (bossMaxHealth *0.99))) and readData("VluExarInstance:bossThreeFightState") == 0) then
      print("VluExarInstance:boss3_damage: Boss 3 at 99% health.") 
      spatialChat(boss3, "Execute them!")
        writeData("VluExarInstance:bossThreeFightState", 1)
        local pAdd1 = self:spawnOwnedMobile("yavin4", "exar_kun_warrior_f", 0, -1.7, 0.1, 10.1, 128, 480000296)
        CreatureObject(pAdd1, function(firstAdd)
        firstAdd:engageCombat(pPlayer)
        end)
        CreatureObject(pAdd1):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        spatialChat(pAdd1, "Death!")         
      end 
      
      if (((bossAction <= (bossMaxAction *0.3)))) then
          print("VluExarInstance:boss3_damage: Boss 3 at 30% action. Healing boss 3 action")
           CreatureObject(boss3):setHAM(3, bossMaxAction)
           CreatureObject(boss3):playEffect("clienteffect/pl_force_channel_self.cef", "")
           spatialChat(boss3, "My strength is renewed.  Thank you master!")   
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.75))) and readData("VluExarInstance:bossThreeFightState") == 1) then
      print("VluExarInstance:boss3_damage: Boss 3 at 75% health.")
      spatialChat(boss3, "You are unworthy of the gifts of the master.")
        writeData("VluExarInstance:bossThreeFightState", 2)
        local pAdd2 = self:spawnOwnedMobile("yavin4", "exar_kun_warrior", 0, -2.0, 0.1, -16.0, 43, 480000296)
        CreatureObject(pAdd2, function(secondAdd)
        secondAdd:engageCombat(pPlayer)
        end)
        CreatureObject(pAdd2):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        spatialChat(pAdd2, "Unworthy!")         
      end
      
      if (((bossHealth <= (bossMaxHealth *0.50))) and readData("VluExarInstance:bossThreeFightState") == 2) then
      print("VluExarInstance:boss3_damage: Boss 3 at 50% health.")
      spatialChat(boss3, "Execute them!")
        writeData("VluExarInstance:bossThreeFightState", 3)
        local pAdd3 = self:spawnOwnedMobile("yavin4", "exar_kun_warrior_f", 0, -1.7, 0.1, 10.1, 128, 480000296)
        CreatureObject(pAdd3, function(thirdAdd)
        thirdAdd:engageCombat(pPlayer)
        end)
        CreatureObject(pAdd3):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        spatialChat(pAdd3, "Death!")         
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.25))) and readData("VluExarInstance:bossThreeFightState") == 3) then
      print("VluExarInstance:boss3_damage: Boss 3 at 25% health.")
      spatialChat(boss3, "I will not fail the Master. His power is undeniable!")
        writeData("VluExarInstance:bossThreeFightState", 4)
        CreatureObject(boss3):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss3):playEffect("clienteffect/combat_pt_electricalfield.cef", "")        
      end
      
      if (((bossHealth <= (bossMaxHealth *0.1))) and readData("VluExarInstance:bossThreeFightState") == 4) then
      print("VluExarInstance:boss3_damage: Boss 3 at 10% health.")
      spatialChat(boss3, "Master, I could not stop them...")
        writeData("VluExarInstance:bossThreeFightState", 5)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.01))) and readData("VluExarInstance:bossThreeFightState") == 5) then  
        print("VluExarInstance:bossThreeKilled: Boss 3 at 1%. Sending to destroyBarricades.")
        self:destroyBarricades()    
        writeData("VluExarInstance:bossThreeFightState", 6)        
      end
    end
    return 0
end

function VluExarInstance:spawnBossRoomFour()
  local boss4 = self:spawnOwnedMobile("yavin4", "exar_kun_fist_of_hate", 0, 15.6, 0.0, 92.8, 178, 480000299)
    
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 71.4, -90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 75.4, -90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 79.4, -90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 83.4, -90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 87.4, -90, 480000299)
    
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 71.4, 90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 75.4, 90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 79.4, 90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 83.4, 90, 480000299)
    self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 87.4, 90, 480000299)
    
    createObserver(OBJECTDESTRUCTION, "VluExarInstance", "bossFourKilled", boss4) 
    createObserver(DAMAGERECEIVED,"VluExarInstance","boss4_damage", boss4)
    writeData("VluExarInstance:bossFourFightState", 0)
    
    print("VluExarInstance:spawnBossRoomFour: Boss 4 spawned, damage and destruction observers activated.  Boss 4 trash mobs spawned.")
end

function VluExarInstance:boss4_damage(boss4, pPlayer, barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
    if not self:isOwned(boss4) then return 0 end
 
    local player = LuaCreatureObject(pPlayer)
    local boss = LuaCreatureObject(boss4)
    if ( boss ~= nil ) then
      local bossHealth = boss:getHAM(0)
      local bossAction = boss:getHAM(3)
      local bossMind = boss:getHAM(6)
      local bossMaxHealth = boss:getMaxHAM(0)
      local bossMaxAction = boss:getMaxHAM(3)
      local bossMaxMind = boss:getMaxHAM(6)
   
      if (((bossHealth <= (bossMaxHealth *0.999))) and readData("VluExarInstance:bossFourFightState") == 0 and readData("VluExarInstance:barricadeSpawnState") == 0) then
        print("VluExarInstance:boss4_damage: Boss 4 engaged spawning barricades")
        self:spawnBarricades(barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)  
      end
      
      if (((bossHealth <= (bossMaxHealth *0.995))) and readData("VluExarInstance:bossFourFightState") == 0) then
      print("VluExarInstance:boss4_damage: Boss 4 at 99% health.")
      spatialChat(boss4, "You stand before the Master, defiantly.  Pity for you to come so far only to die.")
        writeData("VluExarInstance:bossFourFightState", 1)
        CreatureObject(boss4):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss4):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        local pAdd1 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 15.5, -0.0, 59, 0, 480000299)
        CreatureObject(pAdd1, function(firstAdd)
        firstAdd:engageCombat(pPlayer)
        end)
        spatialChat(pAdd1, "No escape!")         
      end 
      
      if (((bossAction <= (bossMaxAction *0.3)))) then
           CreatureObject(boss4):setHAM(3, bossMaxAction)
           CreatureObject(boss4):playEffect("clienteffect/pl_force_channel_self.cef", "")
           spatialChat(boss4, "My strength is renewed.  Thank you master!")   
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.75))) and readData("VluExarInstance:bossFourFightState") == 1) then
      print("VluExarInstance:boss4_damage: Boss 4 at 75% health.")
      spatialChat(boss4, "There is no way out for you but to embrace death.")
        writeData("VluExarInstance:bossFourFightState", 2)
        local pAdd2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 15.5, -0.0, 59, 0, 480000299)
        CreatureObject(pAdd2, function(secondAdd)
        secondAdd:engageCombat(pPlayer)
        end)
        spatialChat(pAdd2, "No escape!")         
      end
      
      if (((bossHealth <= (bossMaxHealth *0.50))) and readData("VluExarInstance:bossFourFightState") == 2) then
      print("VluExarInstance:boss4_damage: Boss 4 at 50% health.")
      spatialChat(boss4, "It will be over soon, give in to the inevitable!")
        writeData("VluExarInstance:bossFourFightState", 3)
        local pAdd3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 15.5, -0.0, 59, 0, 480000299)
        CreatureObject(pAdd3, function(thirdAdd)
        thirdAdd:engageCombat(pPlayer)
        end)
        spatialChat(pAdd3, "There is no Escape!")         
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.25))) and readData("VluExarInstance:bossFourFightState") == 3) then
      print("VluExarInstance:boss4_damage: Boss 4 at 25% health.")
      spatialChat(boss4, "Don't you see? He can not be destroyed.  He will purge you from this life like insects!")
        CreatureObject(boss4):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss4):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        writeData("VluExarInstance:bossFourFightState", 4)        
      end
      
      if (((bossHealth <= (bossMaxHealth *0.1))) and readData("VluExarInstance:bossFourFightState") == 4) then
      print("VluExarInstance:boss4_damage: Boss 4 at 10% health.")
      spatialChat(boss4, "Exar Kun...  lives....  he will destroy you all!")
        writeData("VluExarInstance:bossFourFightState", 5)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.01))) and readData("VluExarInstance:bossFourFightState") == 5) then  
        print("VluExarInstance:bossFourKilled: Boss 4 at 1%. Sending to destroyBarricades.")
        self:destroyBarricades()    
        writeData("VluExarInstance:bossFourFightState", 6)        
      end
    end
    return 0
end

function VluExarInstance:spawnBossRoomFive()
  local boss5 = self:spawnOwnedMobile("yavin4", "exar_kun", 0, 15.8, 4.7, 106.9, 179, 480000299)
    CreatureObject(boss5):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
    spatialChat(boss5, "You tread into the abyss, unknowingly you have stepped into my domain.   I was the greatest Dark Lord of the Sith.  I am Exar Kun.")
    createObserver(OBJECTDESTRUCTION, "VluExarInstance", "bossFiveKilled", boss5) 
    createObserver(DAMAGERECEIVED,"VluExarInstance","boss5_damage", boss5)
    writeData("VluExarInstance:bossFiveFightState", 0)
    print("VluExarInstance:spawnBossRoomFive: Boss 5 spawned. Damage and Destruction observers started.")
end

function VluExarInstance:boss5_damage(boss5, pPlayer, barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)
    if not self:isOwned(boss5) then return 0 end
 
    local player = LuaCreatureObject(pPlayer)
    local boss = LuaCreatureObject(boss5)
    if ( boss ~= nil ) then
      local bossHealth = boss:getHAM(0)
      local bossAction = boss:getHAM(3)
      local bossMind = boss:getHAM(6)
      local bossMaxHealth = boss:getMaxHAM(0)
      local bossMaxAction = boss:getMaxHAM(3)
      local bossMaxMind = boss:getMaxHAM(6)
   
   
      if (((bossHealth <= (bossMaxHealth *0.999))) and readData("VluExarInstance:bossFiveFightState") == 0 and readData("VluExarInstance:barricadeSpawnState") == 0) then              
          print("VluExarInstance:boss5_damage: Boss 5 engaged spawning barricades")
          self:spawnBarricades(barricade1, barricade2, barricade3, barricade4, barricade5, barricade6)          
      end
  
      if (((bossHealth <= (bossMaxHealth *0.99))) and readData("VluExarInstance:bossFiveFightState") == 0) then
      print("VluExarInstance:boss5_damage: Boss 5 at 99% health.")
      spatialChat(boss5, "If you kneel before me now, I will end your life painlessly.  Refuse and there will be no end to your torment.")
      CreatureObject(boss5):playEffect("clienteffect/pl_storm_lord_special.cef", "")
      CreatureObject(boss5):playEffect("clienteffect/mustafar/som_dark_jedi_laugh.cef", "")
        writeData("VluExarInstance:bossFiveFightState", 1)        
      end 
      
      if (((bossAction <= (bossMaxAction *0.3)))) then
           CreatureObject(boss5):setHAM(3, bossMaxAction)
           CreatureObject(boss5):playEffect("clienteffect/pl_force_meditate_self.cef", "")
           spatialChat(boss5, "Behold my endless power!")   
      end 
      
      if (((bossHealth <= (bossMaxHealth *0.75))) and readData("VluExarInstance:bossFiveFightState") == 1) then
      print("VluExarInstance:boss5_damage: Boss 5 at 75% health.  Spawning Trash Mobs")
      spatialChat(boss5, "Time to make this more interesting...")
        CreatureObject(boss5):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/mustafar/som_dark_jedi_laugh.cef", "")
        writeData("VluExarInstance:bossFiveFightState", 2)      
                               
        
        local pCult1 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 71.4, -90, 480000299)
          CreatureObject(pCult1):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 75.4, -90, 480000299)
          CreatureObject(pCult2):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 79.4, -90, 480000299)
          CreatureObject(pCult3):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult4 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 83.4, -90, 480000299)
          CreatureObject(pCult4):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult5 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 87.4, -90, 480000299)
          CreatureObject(pCult5):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        
        local pCult6 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 71.4, 90, 480000299)
          CreatureObject(pCult6):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult7 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 75.4, 90, 480000299)
          CreatureObject(pCult7):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult8 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 79.4, 90, 480000299)
          CreatureObject(pCult8):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult9 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 83.4, 90, 480000299)
          CreatureObject(pCult9):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult10 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 87.4, 90, 480000299)
          CreatureObject(pCult10):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")       
      end
      
      if (((bossHealth <= (bossMaxHealth *0.50))) and readData("VluExarInstance:bossFiveFightState") == 2) then
      print("VluExarInstance:boss5_damage: Boss 5 at 50% health.  Spawning second wave of trash")
        CreatureObject(boss5):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/mustafar/som_dark_jedi_laugh.cef", "")
        writeData("VluExarInstance:bossFiveFightState", 3)
        local pCult11 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 71.4, -90, 480000299)
          CreatureObject(pCult11):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult12 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 75.4, -90, 480000299)
          CreatureObject(pCult12):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult13 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 79.4, -90, 480000299)
          CreatureObject(pCult13):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult14 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 83.4, -90, 480000299)
          CreatureObject(pCult14):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult15 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 87.4, -90, 480000299)
          CreatureObject(pCult15):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        
        local pCult16 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 71.4, 90, 480000299)
          CreatureObject(pCult16):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult17 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 75.4, 90, 480000299)
          CreatureObject(pCult17):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult18 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 79.4, 90, 480000299)
          CreatureObject(pCult18):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult19 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 83.4, 90, 480000299)
          CreatureObject(pCult19):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult20 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 87.4, 90, 480000299)
          CreatureObject(pCult20):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")  
        local pAdd2 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 15.5, -0.0, 59, 0, 480000299)
        spatialChat(pAdd2, "You will die for the master's glory!")
        CreatureObject(pAdd2):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.25))) and readData("VluExarInstance:bossFiveFightState") == 3) then
        print("VluExarInstance:boss5_damage: Boss 5 at 25% health.  Spwaning third wave of trash")
        CreatureObject(boss5):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/mustafar/som_dark_jedi_laugh.cef", "")
        spatialChat(boss5, "How you must hate me.  I can feel your anger.")
        writeData("VluExarInstance:bossFiveFightState", 4)
        local pCult21 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 71.4, -90, 480000299)
          CreatureObject(pCult21):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult22 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 75.4, -90, 480000299)
          CreatureObject(pCult22):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult23 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 79.4, -90, 480000299)
          CreatureObject(pCult23):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult24 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 83.4, -90, 480000299)
          CreatureObject(pCult24):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult25 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 33.2, -0.1, 87.4, -90, 480000299)
          CreatureObject(pCult25):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        
        local pCult26 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 71.4, 90, 480000299)
          CreatureObject(pCult26):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult27 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 75.4, 90, 480000299)
          CreatureObject(pCult27):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult28 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 79.4, 90, 480000299)
          CreatureObject(pCult28):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult29 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 83.4, 90, 480000299)
          CreatureObject(pCult29):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "") 
        local pCult30 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, -3.0, -0.1, 87.4, 90, 480000299)
          CreatureObject(pCult30):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")
        local pAdd3 = self:spawnOwnedMobile("yavin4", "exar_kun_cultist", 0, 15.5, -0.0, 59, 0, 480000299)
        CreatureObject(pAdd3, function(thirdAdd)
        thirdAdd:engageCombat(pPlayer)
        end)
        spatialChat(pAdd3, "You will die for the master's glory!") 
        CreatureObject(pAdd3):playEffect("clienteffect/pl_force_regain_consciousness_self.cef", "")        
      end
      
      if (((bossHealth <= (bossMaxHealth *0.1))) and readData("VluExarInstance:bossFiveFightState") == 4) then
      print("VluExarInstance:boss5_damage: Boss 5 at 10% health.")
      spatialChat(boss5, "My spirit will live forever!  Forever!")
        CreatureObject(boss5):playEffect("clienteffect/pl_storm_lord_special.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
        CreatureObject(boss5):playEffect("clienteffect/mustafar/som_dark_jedi_laugh.cef", "")
        writeData("VluExarInstance:bossFiveFightState", 5)        
      end  
      
      if (((bossHealth <= (bossMaxHealth *0.01))) and readData("VluExarInstance:bossFiveFightState") == 5) then  
        print("VluExarInstance:bossFiveKilled: Boss 5 at 1%. Sending to destroyBarricades.")
        self:destroyBarricades()    
        writeData("VluExarInstance:bossFiveFightState", 6)        
      end
    end
    return 0
end

function VluExarInstance:spawnBarricades(pExarKun)
  
    local barricade1 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", -11.7, 0.2, -95.0, 480000293, math.rad(90) )
      local bar1ID = SceneObject(barricade1):getObjectID()
        writeData("VluExarInstance:barricade1ID", bar1ID) 
    local barricade2 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", 28.0, 0.0, -62.7, 480000295, math.rad(134) )
      local bar2ID = SceneObject(barricade2):getObjectID()
        writeData("VluExarInstance:barricade2ID", bar2ID) 
    local barricade3 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", 38.2, 0.0, -1.3, 480000295, math.rad(0) )
      local bar3ID = SceneObject(barricade3):getObjectID()
        writeData("VluExarInstance:barricade3ID", bar3ID) 
    local barricade4 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", -24.1, -0.3, -20.1, 480000297, math.rad(-175) )
      local bar4ID = SceneObject(barricade4):getObjectID()
        writeData("VluExarInstance:barricade4ID", bar4ID) 
    local barricade5 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", 2.5, -0.2, 45.1, 480000298, math.rad(-1) )
      local bar5ID = SceneObject(barricade5):getObjectID()
        writeData("VluExarInstance:barricade5ID", bar5ID) 
    local barricade6 = self:spawnOwnedSceneObject("yavin4", "object/tangible/door/exar_kun_door_s1.iff", 15.5, -0.0, 55.5, 480000299, math.rad(90) )  
      local bar6ID = SceneObject(barricade6):getObjectID()
        writeData("VluExarInstance:barricade6ID", bar6ID) 
    print("VluExarInstance:spawnBarricades: Barricades Spawned") 
    writeData("VluExarInstance:barricadeSpawnState", 1)
  
end

function VluExarInstance:bossOneKilled(boss)
    return self:bossKilled(1, boss)
end

function VluExarInstance:bossTwoKilled(boss)
    return self:bossKilled(2, boss)
end

function VluExarInstance:bossThreeKilled(boss)
    return self:bossKilled(3, boss)
end

function VluExarInstance:bossFourKilled(boss)
    return self:bossKilled(4, boss)
end

function VluExarInstance:bossFiveKilled(boss)
    return self:bossKilled(5, boss)
end
