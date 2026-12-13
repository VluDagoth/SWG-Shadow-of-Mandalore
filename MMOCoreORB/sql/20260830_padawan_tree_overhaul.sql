-- Active legacy/pre-9 Padawan tree overhaul.
-- Idempotent data update; Core remains authoritative for the exceptional
-- Padawan Master eligibility and post-Master profession-lock rules.

UPDATE skills SET
  skill_points_required = 0,
  skill_commands = 'saberSlash1,healBattleFatigueSelf1,cert_onehandlightsaber,sample,survey,animalScare,animalCalm,animalAttack,jediMindTrick',
  skill_mods = 'jedi_force_power_max=450,jedi_force_power_regen=10,jedi_saber_assembly=38,onehandlightsaber_accuracy=45,onehandlightsaber_speed=45,saber_block=8,onehandlightsaber_toughness=8,surveying=75,private_jedi_difficulty=1500',
  skill_schematics_granted = 'craftJediTool'
WHERE skill_name = 'jedi_padawan_novice';

UPDATE skills SET
  skill_points_required = 250,
  skill_commands = 'saberSlash2,saber1hComboHit2,saber1hHeadHit2,healBattleFatigueSelf2,saber1hFlurry,cert_onehandlightsaber_gen2',
  skill_mods = 'jedi_force_power_max=250,jedi_force_power_regen=2,onehandlightsaber_accuracy=30,onehandlightsaber_speed=15,forcethrow_accuracy=45,saber_block=9,onehandlightsaber_toughness=15,private_jedi_difficulty=750,forceknockdown_accuracy=30,knockdown_defense=75,posture_change_down_defense=75',
  skill_schematics_granted = 'craftSaberOneHand2'
WHERE skill_name = 'jedi_padawan_master';

UPDATE skills SET skill_mods = 'onehandlightsaber_accuracy=40,onehandlightsaber_speed=20,onehandlightsaber_toughness=4,private_jedi_difficulty=200', skill_schematics_granted = ' ' WHERE skill_name = 'jedi_padawan_saber_01';
UPDATE skills SET skill_mods = 'onehandlightsaber_accuracy=40,onehandlightsaber_speed=20,onehandlightsaber_toughness=4,private_jedi_difficulty=200', skill_schematics_granted = ' ' WHERE skill_name = 'jedi_padawan_saber_02';
UPDATE skills SET skill_mods = 'onehandlightsaber_accuracy=40,onehandlightsaber_speed=20,saber_block=4,onehandlightsaber_toughness=4,private_jedi_difficulty=200', skill_schematics_granted = ' ' WHERE skill_name = 'jedi_padawan_saber_03';
UPDATE skills SET
  skill_commands = 'saber1hHit2,cert_onehandlightsaber_gen1',
  skill_mods = 'onehandlightsaber_accuracy=40,onehandlightsaber_speed=20,saber_block=4,onehandlightsaber_toughness=4,private_jedi_difficulty=200',
  skill_schematics_granted = 'craftSaberOneHand1'
WHERE skill_name = 'jedi_padawan_saber_04';

UPDATE skills SET skill_commands = 'forceSpeed1', skill_mods = 'jedi_force_power_max=125,jedi_force_power_regen=2,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_power_01';
UPDATE skills SET skill_commands = 'forceResistDisease', skill_mods = 'jedi_force_power_max=125,jedi_force_power_regen=2,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_power_02';
UPDATE skills SET skill_commands = ' ', skill_mods = 'jedi_force_power_max=125,jedi_force_power_regen=2,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_power_03';
UPDATE skills SET skill_commands = 'forceResistPoison', skill_mods = 'jedi_force_power_max=125,jedi_force_power_regen=2,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_power_04';

UPDATE skills SET skill_mods = 'forceknockdown_accuracy=60,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_manipulation_02';
UPDATE skills SET skill_mods = 'mindblast_accuracy=60' WHERE skill_name = 'jedi_padawan_force_manipulation_03';
UPDATE skills SET skill_mods = 'forcethrow_accuracy=60,private_jedi_difficulty=200' WHERE skill_name = 'jedi_padawan_force_manipulation_04';

-- These abilities now enter progression in Padawan Force Power and must not be
-- granted again by the later force_discipline tree.
UPDATE skills SET skill_commands = ' ' WHERE skill_name = 'force_discipline_enhancements_movement_01';
UPDATE skills SET skill_commands = ' ' WHERE skill_name = 'force_discipline_enhancements_resistance_02';
UPDATE skills SET skill_commands = ' ' WHERE skill_name = 'force_discipline_enhancements_resistance_03';

-- Remove the four utility commands from their old legacy pre-9 Force Power
-- boxes. The separate force_discipline system is intentionally left alone.
UPDATE skills SET skill_commands = ' ' WHERE skill_name IN (
  'jedi_light_side_journeyman_force_power_01',
  'jedi_light_side_journeyman_force_power_02',
  'jedi_light_side_journeyman_force_power_03',
  'jedi_light_side_journeyman_force_power_04',
  'jedi_dark_side_master_force_power_01',
  'jedi_dark_side_master_force_power_02',
  'jedi_dark_side_master_force_power_03',
  'jedi_dark_side_master_force_power_04'
);

DELETE FROM crafting_schematic_group WHERE GroupId = 'craftSaberOneHand1';
INSERT INTO crafting_schematic_group (GroupId, SchematicName)
VALUES ('craftSaberOneHand1', 'object/draft_schematic/weapon/lightsaber/lightsaber_one_hand_gen1.iff');
