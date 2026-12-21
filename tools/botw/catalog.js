/* Catálogo de items de BOTW: id interno -> nombre (ES / EN), categoría y reglas de edición.
 * UMD: funciona con require() en Node y como <script> en el renderer (window.CATALOG).
 * Fuente de los IDs: listas de la comunidad (GBAtemp "BotW Item Names", BotW-Memory-Notes).
 * Los nombres en español son traducción propia: si alguno no coincide con tu localización,
 * puedes corregirlo sin tocar el código creando names.json (ver README). */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else root.CATALOG = factory();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';

  // Formato de cada línea: sufijo|Español|English   (los '*' finales = nivel de mejora de armadura)
  const FAMILIES = {
    'Weapon_Sword_': `001|Espada del viajero|Traveler's Sword
002|Espada ancha del soldado|Soldier's Broadsword
003|Espada ancha del caballero|Knight's Broadsword
004|Garrote bokoblin|Boko Club
005|Garrote bokoblin de pinchos|Spiked Boko Club
006|Garrote bokoblin de hueso de dragón|Dragonbone Boko Club
007|Bumerán lizalfos|Lizal Boomerang
008|Bumerán lizalfos bifurcado|Lizal Forked Boomerang
009|Bumerán lizalfos triple|Lizal Tri-Boomerang
013|Espada de guardián|Guardian Sword
014|Espada de guardián+|Guardian Sword+
015|Espada de guardián++|Guardian Sword++
016|Espada de lynel|Lynel Sword
017|Espada de lynel poderosa|Mighty Lynel Sword
018|Espada de lynel salvaje|Savage Lynel Sword
019|Brazo de bokoblin|Bokoblin Arm
020|Brazo de lizalfos|Lizalfos Arm
021|Espada ancha oxidada|Rusty Broadsword
022|Cucharón|Soup Ladle
023|Espada corta ancestral|Ancient Short Sword
024|Espada ancha real|Royal Broadsword
025|Espada del habitante del bosque|Forest Dweller's Sword
027|Espada zora|Zora Sword
029|Cimitarra gerudo|Gerudo Scimitar
030|Cimitarra lunar|Moonlight Scimitar
031|Filo emplumado|Feathered Edge
033|Filo ígneo|Flameblade
034|Filo gélido|Frostblade
035|Filo eléctrico|Thunderblade
040|Martillo de resorte|Spring-Loaded Hammer
041|Espada óctuple|Eightfold Blade
043|Antorcha|Torch
044|Rama de árbol|Tree Branch
047|Espada de la guardia real|Royal Guard's Sword
048|Vara meteoro|Meteor Rod
049|Vara de ventisca|Blizzard Rod
050|Vara de tormenta|Thunderstorm Rod
051|Bumerán|Boomerang
052|Cimitarra de los Siete|Scimitar of the Seven
053|Hoz cruel|Vicious Sickle
056|Espada Maestra (inutilizable)|Master Sword (unequippable)
057|Espada de la diosa|Goddess Sword
058|Espada (Link 8 bits)|Sword (8-bit Link)
059|Bumerán de la brisa marina|Sea-Breeze Boomerang
060|Vara de fuego|Fire Rod
061|Vara de hielo|Ice Rod
062|Vara de rayos|Lightning Rod
070|Espada Maestra|Master Sword
071|Espada Maestra (sin carga)|Master Sword (no charge)
072|Espada Maestra (malicia, sin carga)|Master Sword (near malice, no charge)
073|Tajademonios|Demon Carver
500|Linterna|Lantern
502|Aniquilador de un golpe|One-Hit Obliterator`,
    'Weapon_Lsword_': `001|Mandoble del viajero|Traveler's Claymore
002|Mandoble del soldado|Soldier's Claymore
003|Mandoble del caballero|Knight's Claymore
004|Bate bokoblin|Boko Bat
005|Bate bokoblin de pinchos|Spiked Boko Bat
006|Bate bokoblin de hueso de dragón|Dragonbone Boko Bat
010|Garrote moblin|Moblin Club
011|Garrote moblin de pinchos|Spiked Moblin Club
012|Garrote moblin de hueso de dragón|Dragonbone Moblin Club
013|Hacha de combate ancestral|Ancient Battle Axe
014|Hacha de combate ancestral+|Ancient Battle Axe+
015|Hacha de combate ancestral++|Ancient Battle Axe++
016|Machacador de lynel|Lynel Crusher
017|Machacador de lynel poderoso|Mighty Lynel Crusher
018|Machacador de lynel salvaje|Savage Lynel Crusher
019|Brazo de moblin|Moblin Arm
020|Mandoble oxidado|Rusty Claymore
023|Sierra ancestral|Ancient Bladesaw
024|Mandoble real|Royal Claymore
027|Espadón de plata|Silver Longsword
029|Mandoble dorado|Golden Claymore
030|Hacha doble|Double Axe
031|Mazo de hierro|Iron Sledgehammer
032|Hacha de leñador|Woodcutter's Axe
033|Gran filo ígneo|Great Flameblade
034|Gran filo gélido|Great Frostblade
035|Gran filo eléctrico|Great Thunderblade
036|Quebrapiedras|Cobble Crusher
037|Machaca-rocas|Stone Smasher
038|Remo de barca|Boat Oar
041|Espadón óctuple|Eightfold Longblade
045|Azada de labranza|Farming Hoe
047|Mandoble de la guardia real|Royal Guard's Claymore
051|Bumerán gigante|Giant Boomerang
054|Rompepeñascos|Boulder Breaker
055|Filo de la dualidad|Edge of Duality
056|Hoja kolog|Korok Leaf
057|Espada de los Seis Sabios|Sword of the Six Sages
059|Espada de Biggoron|Biggoron's Sword
060|Espada del Dios Feroz|Fierce Deity Sword
074|Tajavientos|Windcleaver`,
    'Weapon_Spear_': `001|Lanza del viajero|Traveler's Spear
002|Lanza del soldado|Soldier's Spear
003|Alabarda del caballero|Knight's Halberd
004|Lanza bokoblin|Boko Spear
005|Lanza bokoblin de pinchos|Spiked Boko Spear
006|Lanza bokoblin de hueso de dragón|Dragonbone Boko Spear
007|Lanza lizalfos|Lizal Spear
008|Lanza lizalfos mejorada|Enhanced Lizal Spear
009|Lanza lizalfos bifurcada|Forked Lizal Spear
010|Lanza moblin|Moblin Spear
011|Lanza moblin de pinchos|Spiked Moblin Spear
012|Lanza moblin de hueso de dragón|Dragonbone Moblin Spear
013|Lanza de guardián|Guardian Spear
014|Lanza de guardián+|Guardian Spear+
015|Lanza de guardián++|Guardian Spear++
016|Lanza de lynel|Lynel Spear
017|Lanza de lynel poderosa|Mighty Lynel Spear
018|Lanza de lynel salvaje|Savage Lynel Spear
021|Alabarda oxidada|Rusty Halberd
022|Horca de granjero|Farmer's Pitchfork
023|Lanza ancestral|Ancient Spear
024|Alabarda real|Royal Halberd
025|Lanza del habitante del bosque|Forest Dweller's Spear
027|Lanza zora|Zora Spear
028|Lanza escamaplata|Silverscale Spear
029|Lanza gerudo|Gerudo Spear
030|Lanza arrojadiza|Throwing Spear
031|Taladro|Drillshaft
032|Lanza emplumada|Feathered Spear
033|Lanza ígnea|Flamespear
034|Lanza gélida|Frostspear
035|Lanza eléctrica|Thunderspear
036|Fregona de madera|Wooden Mop
037|Lanza serpentina|Serpentine Spear
038|Arpón de pesca|Fishing Harpoon
047|Lanza de la guardia real|Royal Guard's Spear
049|Tridente ceremonial|Ceremonial Trident
050|Tridente escamaluz|Lightscale Trident`,
    'Weapon_Bow_': `001|Arco del viajero|Traveler's Bow
002|Arco del soldado|Soldier's Bow
003|Arco bokoblin de pinchos|Spiked Boko Bow
004|Arco bokoblin|Boko Bow
006|Arco lizalfos|Lizal Bow
009|Arco de lynel|Lynel Bow
011|Arco lizalfos reforzado|Strengthened Lizal Bow
013|Arco del habitante del bosque|Forest Dweller's Bow
014|Arco de plata|Silver Bow
015|Arco dorado|Golden Bow
016|Arco golondrina|Swallow Bow
017|Arco halcón|Falcon Bow
023|Arco ancestral|Ancient Bow
026|Arco de lynel poderoso|Mighty Lynel Bow
027|Arco bokoblin de hueso de dragón|Dragon Bone Boko Bow
028|Gran arco águila|Great Eagle Bow
029|Arco frénico|Phrenic Bow
030|Arco lizalfos de acero|Steel Lizal Bow
032|Arco de lynel salvaje|Savage Lynel Bow
033|Arco de la guardia real|Royal Guard's Bow
035|Arco del caballero|Knight's Bow
036|Arco real|Royal Bow
038|Arco de madera|Wooden Bow
040|Arco doble|Duplex Bow
071|Arco de luz|Bow of Light
072|Arco crepuscular|Twilight Bow`,
    'Weapon_Shield_': `001|Escudo de madera|Wooden Shield
002|Escudo del soldado|Soldier's Shield
003|Escudo del caballero|Knight's Shield
004|Escudo bokoblin|Boko Shield
005|Escudo bokoblin de pinchos|Spiked Boko Shield
006|Escudo bokoblin de hueso de dragón|Dragonbone Boko Shield
007|Escudo lizalfos|Lizal Shield
008|Escudo lizalfos reforzado|Reinforced Lizal Shield
009|Escudo lizalfos de acero|Steel Lizal Shield
013|Escudo de guardián|Guardian Shield
014|Escudo de guardián+|Guardian Shield+
015|Escudo de guardián++|Guardian Shield++
016|Escudo de lynel|Lynel Shield
017|Escudo de lynel poderoso|Mighty Lynel Shield
018|Escudo de lynel salvaje|Savage Lynel Shield
021|Escudo oxidado|Rusty Shield
022|Escudo real|Royal Shield
023|Escudo del habitante del bosque|Forest Dweller's Shield
025|Escudo de plata|Silver Shield
026|Escudo gerudo|Gerudo Shield
030|Escudo hyliano|Hylian Shield
031|Escudo de cazador|Hunter's Shield
032|Escudo de pescador|Fisherman's Shield
033|Escudo de la guardia real|Royal Guard's Shield
034|Escudo blasonado|Emblazoned Shield
035|Escudo del viajero|Traveler's Shield
036|Escudo radiante|Radiant Shield
037|Amanecer|Daybreaker
038|Escudo ancestral|Ancient Shield
040|Tapa de olla|Pot Lid
041|Escudo del ojo de la mente|Shield of the Mind's Eye
042|Escudo cometa|Kite Shield
057|Escudo del héroe|Hero's Shield`,
    'Armor_': `001_Head|Capucha hyliana|Hylian Hood
002_Head|Capucha hyliana*|Hylian Hood*
003_Head|Capucha hyliana**|Hylian Hood**
004_Head|Capucha hyliana***|Hylian Hood***
015_Head|Capucha hyliana****|Hylian Hood****
005_Head|Gorro de lo salvaje|Cap of the Wild
035_Head|Gorro de lo salvaje*|Cap of the Wild*
039_Head|Gorro de lo salvaje**|Cap of the Wild**
060_Head|Gorro de lo salvaje***|Cap of the Wild***
061_Head|Gorro de lo salvaje****|Cap of the Wild****
006_Head|Casco zora|Zora Helm
007_Head|Casco zora*|Zora Helm*
062_Head|Casco zora**|Zora Helm**
063_Head|Casco zora***|Zora Helm***
064_Head|Casco zora****|Zora Helm****
008_Head|Diadema del desierto|Desert Voe Headband
040_Head|Diadema del desierto*|Desert Voe Headband*
065_Head|Diadema del desierto**|Desert Voe Headband**
066_Head|Diadema del desierto***|Desert Voe Headband***
067_Head|Diadema del desierto****|Desert Voe Headband****
009_Head|Tocado de pluma nívea|Snowquill Headdress
036_Head|Tocado de pluma nívea*|Snowquill Headdress*
071_Head|Tocado de pluma nívea**|Snowquill Headdress**
072_Head|Tocado de pluma nívea***|Snowquill Headdress***
073_Head|Tocado de pluma nívea****|Snowquill Headdress****
011_Head|Casco ignífugo|Flamebreaker Helm
037_Head|Casco ignífugo*|Flamebreaker Helm*
074_Head|Casco ignífugo**|Flamebreaker Helm**
075_Head|Casco ignífugo***|Flamebreaker Helm***
076_Head|Casco ignífugo****|Flamebreaker Helm****
012_Head|Máscara sigilosa|Stealth Mask
042_Head|Máscara sigilosa*|Stealth Mask*
077_Head|Máscara sigilosa**|Stealth Mask**
078_Head|Máscara sigilosa***|Stealth Mask***
079_Head|Máscara sigilosa****|Stealth Mask****
014_Head|Bandana de escalador|Climber's Bandanna
083_Head|Bandana de escalador*|Climber's Bandanna*
084_Head|Bandana de escalador**|Climber's Bandanna**
085_Head|Bandana de escalador***|Climber's Bandanna***
086_Head|Bandana de escalador****|Climber's Bandanna****
017_Head|Máscara radiante|Radiant Mask
087_Head|Máscara radiante*|Radiant Mask*
088_Head|Máscara radiante**|Radiant Mask**
089_Head|Máscara radiante***|Radiant Mask***
090_Head|Máscara radiante****|Radiant Mask****
020_Head|Casco del soldado|Soldier's Helm
095_Head|Casco del soldado*|Soldier's Helm*
096_Head|Casco del soldado**|Soldier's Helm**
097_Head|Casco del soldado***|Soldier's Helm***
098_Head|Casco del soldado****|Soldier's Helm****
021_Head|Casco ancestral|Ancestral Helm
099_Head|Casco ancestral*|Ancestral Helm*
100_Head|Casco ancestral**|Ancestral Helm**
101_Head|Casco ancestral***|Ancestral Helm***
102_Head|Casco ancestral****|Ancestral Helm****
022_Head|Máscara de bokoblin|Bokoblin Mask
024_Head|Diadema de diamante|Diamond Circlet
117_Head|Diadema de diamante*|Diamond Circlet*
118_Head|Diadema de diamante**|Diamond Circlet**
119_Head|Diadema de diamante***|Diamond Circlet***
120_Head|Diadema de diamante****|Diamond Circlet****
025_Head|Diadema de rubí|Ruby Circlet
121_Head|Diadema de rubí*|Ruby Circlet*
122_Head|Diadema de rubí**|Ruby Circlet**
123_Head|Diadema de rubí***|Ruby Circlet***
124_Head|Diadema de rubí****|Ruby Circlet****
026_Head|Diadema de zafiro|Sapphire Circlet
125_Head|Diadema de zafiro*|Sapphire Circlet*
126_Head|Diadema de zafiro**|Sapphire Circlet**
127_Head|Diadema de zafiro***|Sapphire Circlet***
128_Head|Diadema de zafiro****|Sapphire Circlet****
027_Head|Pendientes de topacio|Topaz Earrings
129_Head|Pendientes de topacio*|Topaz Earrings*
130_Head|Pendientes de topacio**|Topaz Earrings**
131_Head|Pendientes de topacio***|Topaz Earrings***
132_Head|Pendientes de topacio****|Topaz Earrings****
028_Head|Pendientes de ópalo|Opal Earrings
133_Head|Pendientes de ópalo*|Opal Earrings*
134_Head|Pendientes de ópalo**|Opal Earrings**
135_Head|Pendientes de ópalo***|Opal Earrings***
136_Head|Pendientes de ópalo****|Opal Earrings****
029_Head|Pendientes de ámbar|Amber Earrings
137_Head|Pendientes de ámbar*|Amber Earrings*
138_Head|Pendientes de ámbar**|Amber Earrings**
139_Head|Pendientes de ámbar***|Amber Earrings***
140_Head|Pendientes de ámbar****|Amber Earrings****
043_Upper|Camisa vieja|Old Shirt
043_Lower|Pantalón raído|Well-Worn Trousers
044_Upper|Jubón abrigado|Warm Doublet
045_Head|Máscara de moblin|Moblin Mask
046_Head|Casco de goma|Rubber Helm
103_Head|Casco de goma*|Rubber Helm*
104_Head|Casco de goma**|Rubber Helm**
105_Head|Casco de goma***|Rubber Helm***
106_Head|Casco de goma****|Rubber Helm****
048_Head|Casco bárbaro|Barbarian Helm
111_Head|Casco bárbaro*|Barbarian Helm*
112_Head|Casco bárbaro**|Barbarian Helm**
113_Head|Casco bárbaro***|Barbarian Helm***
114_Head|Casco bárbaro****|Barbarian Helm****
049_Lower|Botas de arena|Sand Boots
152_Lower|Botas de arena*|Sand Boots*
153_Lower|Botas de arena**|Sand Boots**
154_Lower|Botas de arena***|Sand Boots***
155_Lower|Botas de arena****|Sand Boots****
141_Lower|Botas de nieve|Snow Boots
156_Lower|Botas de nieve*|Snow Boots*
157_Lower|Botas de nieve**|Snow Boots**
158_Lower|Botas de nieve***|Snow Boots***
159_Lower|Botas de nieve****|Snow Boots****
053_Head|Velo gerudo (azul)|Gerudo Veil (blue)
055_Head|Máscara de lizalfos|Lizalfos Mask
056_Head|Máscara de lynel|Lynel Mask
115_Head|Casco del trueno|Thunder Helm
116_Upper|Túnica del campeón|Champion's Tunic
148_Upper|Túnica del campeón*|Champion's Tunic*
149_Upper|Túnica del campeón**|Champion's Tunic**
150_Upper|Túnica del campeón***|Champion's Tunic***
151_Upper|Túnica del campeón****|Champion's Tunic****
160_Head|Capucha oscura|Dark Hood
170_Upper|Camiseta Nintendo Switch|Nintendo Switch Shirt
200_Head|Gorro del tiempo|Cap of Time
201_Head|Gorro del tiempo*|Cap of Time*
202_Head|Gorro del tiempo**|Cap of Time**
203_Head|Gorro del tiempo***|Cap of Time***
204_Head|Gorro del tiempo****|Cap of Time****
205_Head|Gorro del viento|Cap of Wind
206_Head|Gorro del viento*|Cap of Wind*
207_Head|Gorro del viento**|Cap of Wind**
208_Head|Gorro del viento***|Cap of Wind***
209_Head|Gorro del viento****|Cap of Wind****
210_Head|Gorro del crepúsculo|Cap of Twilight
211_Head|Gorro del crepúsculo*|Cap of Twilight*
212_Head|Gorro del crepúsculo**|Cap of Twilight**
213_Head|Gorro del crepúsculo***|Cap of Twilight***
214_Head|Gorro del crepúsculo****|Cap of Twilight****
215_Head|Gorro de los cielos|Cap of Skies
216_Head|Gorro de los cielos*|Cap of Skies*
217_Head|Gorro de los cielos**|Cap of Skies**
218_Head|Gorro de los cielos***|Cap of Skies***
219_Head|Gorro de los cielos****|Cap of Skies****
220_Head|Máscara de Sheik|Sheik's Mask
221_Head|Máscara de Sheik*|Sheik's Mask*
222_Head|Máscara de Sheik**|Sheik's Mask**
223_Head|Máscara de Sheik***|Sheik's Mask***
224_Head|Máscara de Sheik****|Sheik's Mask****
225_Head|Máscara del Dios Feroz|Fierce Deity's Mask
226_Head|Máscara del Dios Feroz*|Fierce Deity's Mask*
227_Head|Máscara del Dios Feroz**|Fierce Deity's Mask**
228_Head|Máscara del Dios Feroz***|Fierce Deity's Mask***
229_Head|Máscara del Dios Feroz****|Fierce Deity's Mask****
230_Head|Gorro del héroe|Cap of the Hero
231_Head|Gorro del héroe*|Cap of the Hero*
232_Head|Gorro del héroe**|Cap of the Hero**
233_Head|Gorro del héroe***|Cap of the Hero***
234_Head|Gorro del héroe****|Cap of the Hero****
001_Upper|Túnica hyliana|Hylian Tunic
002_Upper|Túnica hyliana*|Hylian Tunic*
003_Upper|Túnica hyliana**|Hylian Tunic**
004_Upper|Túnica hyliana***|Hylian Tunic***
015_Upper|Túnica hyliana****|Hylian Tunic****
001_Lower|Pantalones hylianos|Hylian Trousers
002_Lower|Pantalones hylianos*|Hylian Trousers*
003_Lower|Pantalones hylianos**|Hylian Trousers**
004_Lower|Pantalones hylianos***|Hylian Trousers***
015_Lower|Pantalones hylianos****|Hylian Trousers****
005_Upper|Túnica de lo salvaje|Tunic of the Wild
035_Upper|Túnica de lo salvaje*|Tunic of the Wild*
039_Upper|Túnica de lo salvaje**|Tunic of the Wild**
060_Upper|Túnica de lo salvaje***|Tunic of the Wild***
061_Upper|Túnica de lo salvaje****|Tunic of the Wild****
005_Lower|Pantalones de lo salvaje|Trousers of the Wild
035_Lower|Pantalones de lo salvaje*|Trousers of the Wild*
039_Lower|Pantalones de lo salvaje**|Trousers of the Wild**
060_Lower|Pantalones de lo salvaje***|Trousers of the Wild***
061_Lower|Pantalones de lo salvaje****|Trousers of the Wild****
006_Upper|Armadura zora|Zora Armor
007_Upper|Armadura zora*|Zora Armor*
062_Upper|Armadura zora**|Zora Armor**
063_Upper|Armadura zora***|Zora Armor***
064_Upper|Armadura zora****|Zora Armor****
006_Lower|Grebas zora|Zora Greaves
007_Lower|Grebas zora*|Zora Greaves*
062_Lower|Grebas zora**|Zora Greaves**
063_Lower|Grebas zora***|Zora Greaves***
064_Lower|Grebas zora****|Zora Greaves****
008_Upper|Hombrera del desierto|Desert Voe Spaulder
040_Upper|Hombrera del desierto*|Desert Voe Spaulder*
065_Upper|Hombrera del desierto**|Desert Voe Spaulder**
066_Upper|Hombrera del desierto***|Desert Voe Spaulder***
067_Upper|Hombrera del desierto****|Desert Voe Spaulder****
008_Lower|Pantalones del desierto|Desert Voe Trousers
040_Lower|Pantalones del desierto*|Desert Voe Trousers*
065_Lower|Pantalones del desierto**|Desert Voe Trousers**
066_Lower|Pantalones del desierto***|Desert Voe Trousers***
067_Lower|Pantalones del desierto****|Desert Voe Trousers****
009_Upper|Túnica de pluma nívea|Snowquill Tunic
036_Upper|Túnica de pluma nívea*|Snowquill Tunic*
071_Upper|Túnica de pluma nívea**|Snowquill Tunic**
072_Upper|Túnica de pluma nívea***|Snowquill Tunic***
073_Upper|Túnica de pluma nívea****|Snowquill Tunic****
009_Lower|Pantalones de pluma nívea|Snowquill Trousers
036_Lower|Pantalones de pluma nívea*|Snowquill Trousers*
071_Lower|Pantalones de pluma nívea**|Snowquill Trousers**
072_Lower|Pantalones de pluma nívea***|Snowquill Trousers***
073_Lower|Pantalones de pluma nívea****|Snowquill Trousers****
011_Upper|Armadura ignífuga|Flamebreaker Armor
037_Upper|Armadura ignífuga*|Flamebreaker Armor*
074_Upper|Armadura ignífuga**|Flamebreaker Armor**
075_Upper|Armadura ignífuga***|Flamebreaker Armor***
076_Upper|Armadura ignífuga****|Flamebreaker Armor****
011_Lower|Botas ignífugas|Flamebreaker Boots
037_Lower|Botas ignífugas*|Flamebreaker Boots*
074_Lower|Botas ignífugas**|Flamebreaker Boots**
075_Lower|Botas ignífugas***|Flamebreaker Boots***
076_Lower|Botas ignífugas****|Flamebreaker Boots****
012_Upper|Peto sigiloso|Stealth Chest Guard
042_Upper|Peto sigiloso*|Stealth Chest Guard*
077_Upper|Peto sigiloso**|Stealth Chest Guard**
078_Upper|Peto sigiloso***|Stealth Chest Guard***
079_Upper|Peto sigiloso****|Stealth Chest Guard****
012_Lower|Mallas sigilosas|Stealth Tights
042_Lower|Mallas sigilosas*|Stealth Tights*
077_Lower|Mallas sigilosas**|Stealth Tights**
078_Lower|Mallas sigilosas***|Stealth Tights***
079_Lower|Mallas sigilosas****|Stealth Tights****
014_Upper|Equipo de escalador|Climbing Gear
083_Upper|Equipo de escalador*|Climbing Gear*
084_Upper|Equipo de escalador**|Climbing Gear**
085_Upper|Equipo de escalador***|Climbing Gear***
086_Upper|Equipo de escalador****|Climbing Gear****
014_Lower|Botas de escalador|Climbing Boots
083_Lower|Botas de escalador*|Climbing Boots*
084_Lower|Botas de escalador**|Climbing Boots**
085_Lower|Botas de escalador***|Climbing Boots***
086_Lower|Botas de escalador****|Climbing Boots****
017_Upper|Camisa radiante|Radiant Shirt
087_Upper|Camisa radiante*|Radiant Shirt*
088_Upper|Camisa radiante**|Radiant Shirt**
089_Upper|Camisa radiante***|Radiant Shirt***
090_Upper|Camisa radiante****|Radiant Shirt****
017_Lower|Mallas radiantes|Radiant Tights
087_Lower|Mallas radiantes*|Radiant Tights*
088_Lower|Mallas radiantes**|Radiant Tights**
089_Lower|Mallas radiantes***|Radiant Tights***
090_Lower|Mallas radiantes****|Radiant Tights****
020_Upper|Armadura del soldado|Soldier's Armor
095_Upper|Armadura del soldado*|Soldier's Armor*
096_Upper|Armadura del soldado**|Soldier's Armor**
097_Upper|Armadura del soldado***|Soldier's Armor***
098_Upper|Armadura del soldado****|Soldier's Armor****
020_Lower|Grebas del soldado|Soldier's Greaves
095_Lower|Grebas del soldado*|Soldier's Greaves*
096_Lower|Grebas del soldado**|Soldier's Greaves**
097_Lower|Grebas del soldado***|Soldier's Greaves***
098_Lower|Grebas del soldado****|Soldier's Greaves****
021_Upper|Coraza ancestral|Ancient Cuirass
099_Upper|Coraza ancestral*|Ancient Cuirass*
100_Upper|Coraza ancestral**|Ancient Cuirass**
101_Upper|Coraza ancestral***|Ancient Cuirass***
102_Upper|Coraza ancestral****|Ancient Cuirass****
021_Lower|Grebas ancestrales|Ancient Greaves
099_Lower|Grebas ancestrales*|Ancient Greaves*
100_Lower|Grebas ancestrales**|Ancient Greaves**
101_Lower|Grebas ancestrales***|Ancient Greaves***
102_Lower|Grebas ancestrales****|Ancient Greaves****
046_Upper|Armadura de goma|Rubber Armor
103_Upper|Armadura de goma*|Rubber Armor*
104_Upper|Armadura de goma**|Rubber Armor**
105_Upper|Armadura de goma***|Rubber Armor***
106_Upper|Armadura de goma****|Rubber Armor****
046_Lower|Mallas de goma|Rubber Tights
103_Lower|Mallas de goma*|Rubber Tights*
104_Lower|Mallas de goma**|Rubber Tights**
105_Lower|Mallas de goma***|Rubber Tights***
106_Lower|Mallas de goma****|Rubber Tights****
048_Upper|Armadura bárbara|Barbarian Armor
111_Upper|Armadura bárbara*|Barbarian Armor*
112_Upper|Armadura bárbara**|Barbarian Armor**
113_Upper|Armadura bárbara***|Barbarian Armor***
114_Upper|Armadura bárbara****|Barbarian Armor****
048_Lower|Vendas bárbaras|Barbarian Wraps
111_Lower|Vendas bárbaras*|Barbarian Wraps*
112_Lower|Vendas bárbaras**|Barbarian Wraps**
113_Lower|Vendas bárbaras***|Barbarian Wraps***
114_Lower|Vendas bárbaras****|Barbarian Wraps****
053_Upper|Top gerudo|Gerudo Top
053_Lower|Sirwal gerudo|Gerudo Sirwal
160_Upper|Túnica oscura|Dark Tunic
160_Lower|Pantalones oscuros|Dark Trousers
200_Upper|Túnica del tiempo|Tunic of Time
201_Upper|Túnica del tiempo*|Tunic of Time*
202_Upper|Túnica del tiempo**|Tunic of Time**
203_Upper|Túnica del tiempo***|Tunic of Time***
204_Upper|Túnica del tiempo****|Tunic of Time****
200_Lower|Pantalones del tiempo|Trousers of Time
201_Lower|Pantalones del tiempo*|Trousers of Time*
202_Lower|Pantalones del tiempo**|Trousers of Time**
203_Lower|Pantalones del tiempo***|Trousers of Time***
204_Lower|Pantalones del tiempo****|Trousers of Time****
205_Upper|Túnica del viento|Tunic of Wind
206_Upper|Túnica del viento*|Tunic of Wind*
207_Upper|Túnica del viento**|Tunic of Wind**
208_Upper|Túnica del viento***|Tunic of Wind***
209_Upper|Túnica del viento****|Tunic of Wind****
205_Lower|Pantalones del viento|Trousers of Wind
206_Lower|Pantalones del viento*|Trousers of Wind*
207_Lower|Pantalones del viento**|Trousers of Wind**
208_Lower|Pantalones del viento***|Trousers of Wind***
209_Lower|Pantalones del viento****|Trousers of Wind****
210_Upper|Túnica del crepúsculo|Tunic of Twilight
211_Upper|Túnica del crepúsculo*|Tunic of Twilight*
212_Upper|Túnica del crepúsculo**|Tunic of Twilight**
213_Upper|Túnica del crepúsculo***|Tunic of Twilight***
214_Upper|Túnica del crepúsculo****|Tunic of Twilight****
210_Lower|Pantalones del crepúsculo|Trousers of Twilight
211_Lower|Pantalones del crepúsculo*|Trousers of Twilight*
212_Lower|Pantalones del crepúsculo**|Trousers of Twilight**
213_Lower|Pantalones del crepúsculo***|Trousers of Twilight***
214_Lower|Pantalones del crepúsculo****|Trousers of Twilight****
215_Upper|Túnica de los cielos|Tunic of the Sky
216_Upper|Túnica de los cielos*|Tunic of the Sky*
217_Upper|Túnica de los cielos**|Tunic of the Sky**
218_Upper|Túnica de los cielos***|Tunic of the Sky***
219_Upper|Túnica de los cielos****|Tunic of the Sky****
215_Lower|Pantalones de los cielos|Trousers of the Sky
216_Lower|Pantalones de los cielos*|Trousers of the Sky*
217_Lower|Pantalones de los cielos**|Trousers of the Sky**
218_Lower|Pantalones de los cielos***|Trousers of the Sky***
219_Lower|Pantalones de los cielos****|Trousers of the Sky****
225_Upper|Armadura del Dios Feroz|Fierce Deity's Armor
226_Upper|Armadura del Dios Feroz*|Fierce Deity's Armor*
227_Upper|Armadura del Dios Feroz**|Fierce Deity's Armor**
228_Upper|Armadura del Dios Feroz***|Fierce Deity's Armor***
229_Upper|Armadura del Dios Feroz****|Fierce Deity's Armor****
225_Lower|Botas del Dios Feroz|Fierce Deity's Boots
226_Lower|Botas del Dios Feroz*|Fierce Deity's Boots*
227_Lower|Botas del Dios Feroz**|Fierce Deity's Boots**
228_Lower|Botas del Dios Feroz***|Fierce Deity's Boots***
229_Lower|Botas del Dios Feroz****|Fierce Deity's Boots****
230_Upper|Túnica del héroe|Tunic of the Hero
231_Upper|Túnica del héroe*|Tunic of the Hero*
232_Upper|Túnica del héroe**|Tunic of the Hero**
233_Upper|Túnica del héroe***|Tunic of the Hero***
234_Upper|Túnica del héroe****|Tunic of the Hero****
230_Lower|Pantalones del héroe|Trousers of the Hero
231_Lower|Pantalones del héroe*|Trousers of the Hero*
232_Lower|Pantalones del héroe**|Trousers of the Hero**
233_Lower|Pantalones del héroe***|Trousers of the Hero***
234_Lower|Pantalones del héroe****|Trousers of the Hero****
171_Head|Casco fantasma|Phantom Helmet
171_Upper|Armadura fantasma|Phantom Armor
171_Lower|Grebas fantasma|Phantom Greaves
172_Head|Máscara de Majora|Majora's Mask
173_Head|Casco de Midna|Midna's Helmet
174_Head|Capucha de Tingle|Tingle's Hood
174_Upper|Camisa de Tingle|Tingle's Shirt
174_Lower|Mallas de Tingle|Tingle's Tights
176_Head|Máscara kolog|Korok Mask
185_Head|Gorro de buscatesoros|Salvager Headwear
185_Upper|Chaleco de buscatesoros|Salvager Vest
185_Lower|Pantalones de buscatesoros|Salvager Trousers
181_Head|Casco divino de Vah Ruta|Vah Ruta Divine Helm
182_Head|Casco divino de Vah Medoh|Vah Medoh Divine Helm
183_Head|Casco divino de Vah Rudania|Vah Rudania Divine Helm
184_Head|Casco divino de Vah Naboris|Vah Naboris Divine Helm
186_Head|Casco divino de Vah Ruta*|Vah Ruta Divine Helm*
187_Head|Casco divino de Vah Ruta**|Vah Ruta Divine Helm**
188_Head|Casco divino de Vah Ruta***|Vah Ruta Divine Helm***
189_Head|Casco divino de Vah Ruta****|Vah Ruta Divine Helm****
190_Head|Casco divino de Vah Medoh*|Vah Medoh Divine Helm*
191_Head|Casco divino de Vah Medoh**|Vah Medoh Divine Helm**
192_Head|Casco divino de Vah Medoh***|Vah Medoh Divine Helm***
193_Head|Casco divino de Vah Medoh****|Vah Medoh Divine Helm****
194_Head|Casco divino de Vah Rudania*|Vah Rudania Divine Helm*
195_Head|Casco divino de Vah Rudania**|Vah Rudania Divine Helm**
196_Head|Casco divino de Vah Rudania***|Vah Rudania Divine Helm***
197_Head|Casco divino de Vah Rudania****|Vah Rudania Divine Helm****
198_Head|Casco divino de Vah Naboris*|Vah Naboris Divine Helm*
199_Head|Casco divino de Vah Naboris**|Vah Naboris Divine Helm**
168_Head|Casco divino de Vah Naboris***|Vah Naboris Divine Helm***
169_Head|Casco divino de Vah Naboris****|Vah Naboris Divine Helm****
175_Upper|Camiseta de langosta de isla|Island Lobster Shirt
177_Head|Capucha de Ravio|Ravio's Hood
178_Head|Casco de Zant|Zant's Helmet
179_Head|Gorra de la guardia real|Royal Guard Cap
179_Upper|Uniforme de la guardia real|Royal Guard Uniform
179_Lower|Botas de la guardia real|Royal Guard Boots
180_Head|Cráneo de Ganon fantasma|Phantom Ganon Skull
180_Upper|Armadura de Ganon fantasma|Phantom Ganon Armor
180_Lower|Grebas de Ganon fantasma|Phantom Ganon Greaves`,
  };

  // Lista completa: id completo|Español|English
  const FULL = `NormalArrow|Flecha|Arrow
FireArrow|Flecha de fuego|Fire Arrow
IceArrow|Flecha de hielo|Ice Arrow
ElectricArrow|Flecha eléctrica|Shock Arrow
AncientArrow|Flecha ancestral|Ancient Arrow
BombArrow_A|Flecha bomba|Bomb Arrow
BrightArrow|Flecha de luz|Light Arrow
BrightArrowTP|Flecha de luz (Twilight Princess)|Light Arrow (Twilight Princess)
Item_Fruit_A|Manzana|Apple
Item_Fruit_B|Baya silvestre|Wildberry
Item_Fruit_C|Fruta voltio|Voltfruit
Item_Fruit_D|Durián vigorizante|Hearty Durian
Item_Fruit_E|Semillas de loto veloz|Fleet-Lotus Seeds
Item_Fruit_F|Hidromelón|Hydromelon
Item_Fruit_G|Fruto de palmera|Palm Fruit
Item_Fruit_H|Plátanos poderosos|Mighty Bananas
Item_Fruit_I|Pimiento picante|Spicy Pepper
Item_Fruit_J|Calabaza fortificada|Fortified Pumpkin
Item_Fruit_K|Bellota|Acorn
Item_Fruit_L|Nuez de árbol|Chickaloo Tree Nut
Item_Mushroom_A|Seta estamina|Stamella Shroom
Item_Mushroom_B|Seta gélida|Chillshroom
Item_Mushroom_C|Seta solar|Sunshroom
Item_Mushroom_D|Seta veloz|Rushroom
Item_MushroomGet_D|Seta veloz|Rushroom
Item_Mushroom_E|Seta hyliana|Hylian Shroom
Item_Mushroom_F|Trufa vigorizante|Hearty Truffle
Item_Mushroom_H|Seta eléctrica|Zapshroom
Item_Mushroom_J|Seta silenciosa|Silent Shroom
Item_Mushroom_L|Seta filo|Razorshroom
Item_Mushroom_M|Seta férrea|Ironshroom
Item_Mushroom_N|Trufa vigorizante grande|Big Hearty Truffle
Item_Mushroom_O|Seta de aguante|Endura Shroom
Item_Plant_A|Hierba de Hyrule|Hyrule Herb
Item_PlantGet_A|Hierba de Hyrule|Hyrule Herb
Item_PlantGet_B|Rábano vigorizante|Hearty Radish
Item_PlantGet_C|Rábano vigorizante grande|Big Hearty Radish
Item_PlantGet_E|Cártamo gélido|Cool Safflina
Item_PlantGet_F|Cártamo cálido|Warm Safflina
Item_PlantGet_G|Cardo poderoso|Mighty Thistle
Item_PlantGet_H|Armoranto|Armoranth
Item_PlantGet_I|Belladona azul|Blue Nightshade
Item_PlantGet_J|Princesa silenciosa|Silent Princess
Item_PlantGet_L|Cártamo eléctrico|Electric Safflina
Item_PlantGet_M|Zanahoria veloz|Swift Carrot
Item_PlantGet_O|Violeta veloz|Swift Violet
Item_PlantGet_Q|Zanahoria de aguante|Endura Carrot
Item_Meat_01|Carne cruda|Raw Meat
Item_Meat_02|Carne cruda selecta|Raw Prime Meat
Item_Meat_06|Muslo de ave crudo|Raw Bird Drumstick
Item_Meat_07|Contramuslo de ave crudo|Raw Bird Thigh
Item_Meat_11|Carne cruda gourmet|Raw Gourmet Meat
Item_Meat_12|Ave entera cruda|Raw Whole Bird
Item_FishGet_A|Lubina hyliana|Hylian Bass
Item_FishGet_B|Lubina vigorizante|Hearty Bass
Item_FishGet_C|Trucha gélida|Chillfin Trout
Item_FishGet_D|Trucha voltio|Voltfin Trout
Item_FishGet_E|Carpa poderosa|Mighty Carp
Item_FishGet_F|Sargo poderoso|Mighty Porgy
Item_FishGet_G|Sargo blindado|Armored Porgy
Item_FishGet_H|Carpa blindada|Armored Carp
Item_FishGet_I|Salmón vigorizante|Hearty Salmon
Item_FishGet_J|Trucha ardiente|Sizzlefin Trout
Item_FishGet_K|Caracol azul vigorizante|Hearty Blueshell Snail
Item_FishGet_L|Lubina estaminoka|Staminoka Bass
Item_FishGet_M|Caracol de río sigiloso|Sneaky River Snail
Item_FishGet_X|Trucha sigilosa|Stealthfin Trout
Item_FishGet_Z|Carpa sanke|Sanke Carp
Animal_Insect_A|Rana de pies ardientes|Hot-Footed Frog
Animal_Insect_B|Rana incansable|Tireless Frog
Animal_Insect_C|Libélula fría|Cold Darner
Animal_Insect_E|Luciérnaga del ocaso|Sunset Firefly
Animal_Insect_F|Hada|Fairy
Animal_Insect_G|Escarabajo rinoceronte afilado|Bladed Rhino Beetle
Animal_Insect_H|Grillo inquieto|Restless Cricket
Animal_Insect_I|Libélula eléctrica|Electric Darner
Animal_Insect_M|Lagarto vigorizante|Hearty Lizard
Animal_Insect_N|Mariposa invernal|Winterwing Butterfly
Animal_Insect_P|Escarabajo rinoceronte robusto|Rugged Rhino Beetle
Animal_Insect_Q|Mariposa estival|Summerwing Butterfly
Animal_Insect_R|Mariposa trueno|Thunderwing Butterfly
Animal_Insect_S|Lagarto colaveloz|Hightail Lizard
Animal_Insect_T|Libélula cálida|Warm Darner
Animal_Insect_X|Lagarto ignífugo|Fireproof Lizard
Animal_Insect_AA|Escarabajo rinoceronte enérgico|Energetic Rhino Beetle
Animal_Insect_AB|Mariposa sofocante|Smotherwing Butterfly
Item_InsectGet_K|Cangrejo garrafilada|Razorclaw Crab
Item_InsectGet_O|Cangrejo caparazón férreo|Ironshell Crab
Item_InsectGet_Z|Cangrejo ojos brillantes|Bright-Eyed Crab
BeeHome|Miel de abeja corredora|Courser Bee Honey
Obj_FireWoodBundle|Leña|Wood
Item_Enemy_00|Cuerno de bokoblin|Bokoblin Horn
Item_Enemy_01|Colmillo de bokoblin|Bokoblin Fang
Item_Enemy_02|Entrañas de bokoblin|Bokoblin Guts
Item_Enemy_03|Cuerno de lizalfos|Lizalfos Horn
Item_Enemy_04|Garra de lizalfos|Lizalfos Talon
Item_Enemy_05|Cola de lizalfos|Lizalfos Tail
Item_Enemy_06|Cuerno de moblin|Moblin Horn
Item_Enemy_07|Colmillo de moblin|Moblin Fang
Item_Enemy_08|Entrañas de moblin|Moblin Guts
Item_Enemy_12|Cuerno de lynel|Lynel Horn
Item_Enemy_13|Pezuña de lynel|Lynel Hoof
Item_Enemy_14|Entrañas de lynel|Lynel Guts
Item_Enemy_15|Gelatina chuchu roja|Red Chuchu Jelly
Item_Enemy_16|Gelatina chuchu amarilla|Yellow Chuchu Jelly
Item_Enemy_17|Gelatina chuchu blanca|White Chuchu Jelly
Item_Enemy_18|Ala de keese|Keese Wing
Item_Enemy_19|Globo ocular de keese|Keese Eyeball
Item_Enemy_20|Tentáculo de octorok|Octorok Tentacle
Item_Enemy_21|Globo ocular de octorok|Octorok Eyeball
Item_Enemy_24|Aleta de molduga|Molduga Fin
Item_Enemy_25|Entrañas de molduga|Molduga Guts
Item_Enemy_26|Engranaje ancestral|Ancient Gear
Item_Enemy_27|Tornillo ancestral|Ancient Screw
Item_Enemy_28|Resorte ancestral|Ancient Spring
Item_Enemy_29|Eje ancestral|Ancient Shaft
Item_Enemy_30|Núcleo ancestral|Ancient Core
Item_Enemy_31|Núcleo ancestral gigante|Giant Ancient Core
Item_Enemy_32|Uña de hinox|Hinox Toenail
Item_Enemy_33|Diente de hinox|Hinox Tooth
Item_Enemy_34|Entrañas de hinox|Hinox Guts
Item_Enemy_38|Escama de Dinraal|Dinraal's Scale
Item_Enemy_39|Garra de Dinraal|Dinraal's Claw
Item_Enemy_40|Gelatina chuchu|Chuchu Jelly
Item_Enemy_41|Cola de lizalfos roja|Red Lizalfos Tail
Item_Enemy_42|Cola de lizalfos gélida|Icy Lizalfos Tail
Item_Enemy_43|Cola de lizalfos amarilla|Yellow Lizalfos Tail
Item_Enemy_44|Ala de keese ígnea|Fire Keese Wing
Item_Enemy_45|Ala de keese eléctrica|Electric Keese Wing
Item_Enemy_46|Ala de keese gélida|Ice Keese Wing
Item_Enemy_47|Fragmento del colmillo de Dinraal|Shard of Dinraal's Fang
Item_Enemy_48|Fragmento del cuerno de Dinraal|Shard of Dinraal's Horn
Item_Enemy_49|Escama de Naydra|Naydra's Scale
Item_Enemy_50|Garra de Naydra|Naydra's Claw
Item_Enemy_51|Fragmento del colmillo de Naydra|Shard of Naydra's Fang
Item_Enemy_52|Fragmento del cuerno de Naydra|Shard of Naydra's Horn
Item_Enemy_53|Escama de Farosh|Farosh's Scale
Item_Enemy_54|Garra de Farosh|Farosh's Claw
Item_Enemy_55|Fragmento del colmillo de Farosh|Shard of Farosh's Fang
Item_Enemy_56|Fragmento del cuerno de Farosh|Shard of Farosh's Horn
Item_Enemy_57|Globo de octorok|Oct Balloon
Item_Material_01|Azúcar de caña|Cane Sugar
Item_Material_02|Especia goron|Goron Spice
Item_Material_03|Arroz hyliano|Hylian Rice
Item_Material_04|Huevo de ave|Bird Egg
Item_Material_05|Leche fresca|Fresh Milk
Item_Material_06|Mantequilla de cabra|Goat Butter
Item_Material_07|Trigo de Tabanta|Tabantha Wheat
Item_Material_08|Extracto de monstruo|Monster Extract
Item_Ore_A|Diamante|Diamond
Item_Ore_B|Rubí|Ruby
Item_Ore_C|Zafiro|Sapphire
Item_Ore_D|Topacio|Topaz
Item_Ore_E|Ópalo|Opal
Item_Ore_F|Ámbar|Amber
Item_Ore_G|Piedra luminosa|Luminous Stone
Item_Ore_H|Sal gema|Rock Salt
Item_Ore_I|Pedernal|Flint
Item_Ore_J|Fragmento estelar|Star Fragment
Item_Boiled_01|Huevo duro|Hard-Boiled Egg
Item_ChilledFish_01|Lubina congelada|Frozen Bass
Item_ChilledFish_02|Salmón vigorizante congelado|Frozen Hearty Salmon
Item_ChilledFish_03|Trucha congelada|Frozen Trout
Item_ChilledFish_04|Carpa congelada|Frozen Carp
Item_ChilledFish_05|Sargo congelado|Frozen Porgy
Item_ChilledFish_06|Lubina vigorizante congelada|Frozen Hearty Bass
Item_ChilledFish_07|Cangrejo congelado|Frozen Crab
Item_ChilledFish_08|Caracol de río congelado|Frozen River Snail
Item_ChilledFish_09|Caracol azul vigorizante helado|Icy Hearty Blueshell Snail
Item_RoastFish_01|Lubina asada|Roasted Bass
Item_RoastFish_02|Lubina vigorizante asada|Roasted Hearty Bass
Item_RoastFish_03|Trucha asada|Roasted Trout
Item_RoastFish_04|Salmón vigorizante asado|Roasted Hearty Salmon
Item_RoastFish_07|Carpa asada|Roasted Carp
Item_RoastFish_09|Sargo asado|Roasted Porgy
Item_RoastFish_11|Escargot azul|Blueshell Escargot
Item_RoastFish_13|Escargot de río sigiloso|Sneaky River Escargot
Item_RoastFish_15|Cangrejo ennegrecido|Blackened Crab
Item_Roast_01|Filete sellado|Seared Steak
Item_Roast_02|Muslo de ave asado|Roasted Bird Drumstick
Item_Roast_03|Manzana asada|Baked Apple
Item_Roast_04|Seta estamina tostada|Toasty Stamella Shroom
Item_Roast_05|Trufa vigorizante tostada|Toasted Hearty Truffle
Item_Roast_06|Seta hyliana tostada|Toasty Hylian Shroom
Item_Roast_07|Baya silvestre asada|Roasted Wildberry
Item_Roast_08|Fruta voltio asada|Roasted Voltfruit
Item_Roast_09|Durián vigorizante asado|Roasted Hearty Durian
Item_Roast_10|Fruto de palmera asado|Baked Palm Fruit
Item_Roast_11|Plátanos poderosos asados|Roasted Mighty Bananas
Item_Roast_12|Hidromelón asado|Roasted Hydromelon
Item_Roast_13|Pimiento carbonizado|Charred Pepper
Item_Roast_15|Calabaza fortificada asada|Baked Fortified Pumpkin
Item_Roast_16|Semilla de loto asada|Roasted Lotus Seed
Item_Roast_18|Rábano asado|Roasted Radish
Item_Roast_19|Rábano grande asado|Roasted Big Radish
Item_Roast_24|Zanahoria veloz asada|Roasted Swift Carrot
Item_Roast_27|Cardo poderoso asado|Roasted Mighty Thistle
Item_Roast_28|Armoranto asado|Roasted Armoranth
Item_Roast_31|Seta gélida tostada|Toasty Chillshroom
Item_Roast_32|Seta solar tostada|Toasty Sunshroom
Item_Roast_33|Seta eléctrica tostada|Toasty Zapshroom
Item_Roast_36|Seta veloz tostada|Toasty Rushroom
Item_Roast_37|Seta filo tostada|Toasty Razorshroom
Item_Roast_38|Seta férrea tostada|Toasty Ironshroom
Item_Roast_39|Seta silenciosa tostada|Toasty Silent Shroom
Item_Roast_40|Filete selecto sellado|Seared Prime Steak
Item_Roast_41|Contramuslo de ave asado|Roasted Bird Thigh
Item_Roast_45|Filete gourmet sellado|Seared Gourmet Steak
Item_Roast_46|Ave entera asada|Roasted Whole Bird
Item_Roast_48|Bellota asada|Roasted Acorn
Item_Roast_49|Trufa vigorizante grande tostada|Toasted Big Hearty Truffle
Item_Roast_50|Zanahoria de aguante asada|Roasted Endura Carrot
Item_Roast_51|Huevo a la fogata|Campfire Egg
Item_Roast_52|Nuez de árbol asada|Roasted Tree Nut
Item_Roast_53|Seta de aguante tostada|Toasty Endura Shroom
Item_Chilled_01|Carne helada|Icy Meat
Item_Chilled_02|Carne selecta helada|Icy Prime Meat
Item_Chilled_03|Carne gourmet helada|Icy Gourmet Meat
Item_Chilled_04|Muslo de ave congelado|Frozen Bird Drumstick
Item_Chilled_05|Contramuslo de ave congelado|Frozen Bird Thigh
Item_Chilled_06|Ave entera congelada|Frozen Whole Bird
Item_Cook_A_01|Brocheta de setas|Mushroom Skewer
Item_Cook_A_02|Setas al vapor|Steamed Mushrooms
Item_Cook_A_03|Fruta al vapor|Steamed Fruit
Item_Cook_A_04|Pescado al vapor|Steamed Fish
Item_Cook_A_05|Carne al vapor|Steamed Meat
Item_Cook_A_07|Mezcla de frutas y setas|Fruit and Mushroom Mix
Item_Cook_A_08|Brocheta de pescado y setas|Fish and Mushroom Skewer
Item_Cook_A_09|Brocheta de carne y setas|Meat and Mushroom Skewer
Item_Cook_A_10|Tortilla|Omelet
Item_Cook_A_11|Setas glaseadas|Glazed Mushrooms
Item_Cook_A_12|Carne glaseada|Glazed Meat
Item_Cook_A_13|Marisco glaseado|Glazed Seafood
Item_Cook_A_14|Verduras glaseadas|Glazed Veggies
Item_Cook_B_01|Hierbas silvestres fritas|Fried Wild Greens
Item_Cook_B_02|Frutas estofadas|Simmered Fruits
Item_Cook_B_05|Brocheta de pescado|Fish Skewer
Item_Cook_B_06|Brocheta de carne|Meat Skewer
Item_Cook_B_11|Hierbas silvestres fritas (abundante)|Copious Fried Wild Greens
Item_Cook_B_12|Frutas estofadas (abundante)|Copious Simmered Fruits
Item_Cook_B_13|Brochetas de setas (abundante)|Copious Mushroom Skewers
Item_Cook_B_15|Brochetas de marisco (abundante)|Copious Seafood Skewers
Item_Cook_B_16|Brochetas de carne (abundante)|Copious Meat Skewers
Item_Cook_B_17|Fritura de carne y marisco|Meat and Seafood Fry
Item_Cook_B_18|Fritura selecta de carne y marisco|Prime Meat and Seafood Fry
Item_Cook_B_19|Fritura gourmet de carne y marisco|Gourmet Meat and Seafood Fry
Item_Cook_B_20|Calabaza rellena de carne|Meat-Stuffed Pumpkin
Item_Cook_B_21|Pimientos salteados|Sautéed Peppers
Item_Cook_B_22|Nueces salteadas|Sautéed Nuts
Item_Cook_B_23|Brochetas de marisco|Seafood Skewers
Item_Cook_C_16|Tónico de hada|Fairy Tonic
Item_Cook_C_17|Elixir|Elixir
Item_Cook_D_01|Setas a la sal|Salt-Grilled Mushrooms
Item_Cook_D_02|Hierbas a la sal|Salt-Grilled Greens
Item_Cook_D_03|Pescado a la sal|Salt-Grilled Fish
Item_Cook_D_04|Carne a la sal|Salt-Grilled Meat
Item_Cook_D_05|Carne selecta a la sal|Salt-Grilled Prime Meat
Item_Cook_D_06|Carne gourmet a la sal|Salt-Grilled Gourmet Meat
Item_Cook_D_07|Filete a la pimienta|Pepper Steak
Item_Cook_D_08|Marisco a la pimienta|Pepper Seafood
Item_Cook_D_09|Cangrejo a la sal|Salt-Grilled Crab
Item_Cook_D_10|Cangrejo salteado|Crab Stir-Fry
Item_Cook_E_01|Pilaf de ave|Poultry Pilaf
Item_Cook_E_02|Pilaf de ave selecta|Prime Poultry Pilaf
Item_Cook_E_03|Pilaf de ave gourmet|Gourmet Poultry Pilaf
Item_Cook_E_04|Arroz con huevo frito|Fried Egg and Rice
Item_Cook_F_01|Sopa cremosa de carne|Creamy Meat Soup
Item_Cook_F_02|Sopa cremosa de marisco|Creamy Seafood Soup
Item_Cook_F_03|Crema de verduras|Veggie Cream Soup
Item_Cook_F_04|Sopa cremosa de corazón|Creamy Heart Soup
Item_Cook_G_02|Bolas de arroz con marisco|Seafood Rice Balls
Item_Cook_G_03|Bolas de arroz con verduras|Veggie Rice Balls
Item_Cook_G_04|Bolas de arroz con setas|Mushroom Rice Balls
Item_Cook_G_05|Arroz con carne|Meat and Rice Bowl
Item_Cook_G_06|Arroz con carne selecta|Prime Meat and Rice Bowl
Item_Cook_G_09|Arroz con carne gourmet|Gourmet Meat and Rice Bowl
Item_Cook_G_10|Arroz frito con marisco|Seafood Fried Rice
Item_Cook_G_11|Pilaf al curry|Curry Pilaf
Item_Cook_G_12|Risotto de setas|Mushroom Risotto
Item_Cook_G_13|Risotto de verduras|Vegetable Risotto
Item_Cook_G_14|Risotto de salmón|Salmon Risotto
Item_Cook_G_15|Bolas de arroz con carne|Meaty Rice Balls
Item_Cook_G_16|Tortilla de cangrejo con arroz|Crab Omelet with Rice
Item_Cook_G_17|Risotto de cangrejo|Crab Risotto
Item_Cook_H_01|Marisco a la meunière|Seafood Meunière
Item_Cook_H_02|Sargo a la meunière|Porgy Meunière
Item_Cook_H_03|Salmón a la meunière|Salmon Meunière
Item_Cook_I_01|Tarta de frutas|Fruit Pie
Item_Cook_I_02|Tarta de manzana|Apple Pie
Item_Cook_I_03|Tartaleta de huevo|Egg Tart
Item_Cook_I_04|Pastel de carne|Meat Pie
Item_Cook_I_05|Pastel de zanahoria|Carrot Cake
Item_Cook_I_06|Tarta de calabaza|Pumpkin Pie
Item_Cook_I_07|Manzana con mantequilla caliente|Hot Buttered Apple
Item_Cook_I_08|Manzana con miel|Honeyed Apple
Item_Cook_I_09|Frutas con miel|Honeyed Fruits
Item_Cook_I_10|Crepe sencillo|Plain Crepe
Item_Cook_I_11|Crepe de baya silvestre|Wildberry Crepe
Item_Cook_I_12|Pastel de nueces|Nutcake
Item_Cook_I_13|Plátanos fritos|Fried Bananas
Item_Cook_I_14|Flan de huevo|Egg Pudding
Item_Cook_I_15|Pastel de pescado|Fish Pie
Item_Cook_I_16|Caramelo de miel|Honey Candy
Item_Cook_I_17|Crepe de miel|Honey Crepe
Item_Cook_J_01|Arroz al curry|Curry Rice
Item_Cook_J_02|Curry de verduras|Vegetable Curry
Item_Cook_J_03|Curry de marisco|Seafood Curry
Item_Cook_J_04|Curry de ave|Poultry Curry
Item_Cook_J_05|Curry de ave selecta|Prime Poultry Curry
Item_Cook_J_06|Curry de carne|Meat Curry
Item_Cook_J_07|Curry de carne selecta|Prime Meat Curry
Item_Cook_J_08|Curry de ave gourmet|Gourmet Poultry Curry
Item_Cook_J_09|Curry de carne gourmet|Gourmet Meat Curry
Item_Cook_K_01|Estofado de carne|Meat Stew
Item_Cook_K_02|Estofado de carne selecta|Prime Meat Stew
Item_Cook_K_03|Estofado de calabaza|Pumpkin Stew
Item_Cook_K_04|Sopa de almejas|Clam Chowder
Item_Cook_K_05|Estofado de carne gourmet|Gourmet Meat Stew
Item_Cook_K_06|Crema de setas|Cream of Mushroom Soup
Item_Cook_K_07|Crema de verduras (suave)|Cream of Vegetable Soup
Item_Cook_K_08|Estofado de zanahoria|Carrot Stew
Item_Cook_K_09|Leche|Milk
Item_Cook_L_01|Estofado de monstruo|Monster Stew
Item_Cook_L_02|Sopa de monstruo|Monster Soup
Item_Cook_L_03|Pastel de monstruo|Monster Cake
Item_Cook_L_04|Bolas de arroz de monstruo|Monster Rice Balls
Item_Cook_L_05|Curry de monstruo|Monster Curry
Item_Cook_M_01|Pan de trigo|Wheat Bread
Item_Cook_N_01|Paella de marisco|Seafood Paella
Item_Cook_N_02|Bizcocho de frutas|Fruitcake
Item_Cook_N_03|Tortilla de verduras|Vegetable Omelet
Item_Cook_N_04|Tortilla de setas|Mushroom Omelet
Item_Cook_O_01|Comida dudosa|Dubious Food
Item_Cook_O_02|Comida dura como una roca|Rock-Hard Food
Item_Cook_P_01|Salteado de setas aromáticas|Fragrant Mushroom Sauté
Item_Cook_P_02|Salteado de hierbas|Herb Sauté
Item_Cook_P_03|Brocheta de carne especiada|Spiced Meat Skewer
Item_Cook_P_04|Brocheta de carne selecta especiada|Prime Spiced Meat Skewer
Item_Cook_P_05|Brocheta de carne gourmet especiada|Gourmet Spiced Meat Skewer
Obj_DungeonClearSeal|Orbe espiritual|Spirit Orb
Obj_KorokNuts|Semilla kolog|Korok Seed
PlayerStole2|Paravela|Paraglider
Obj_ProofBook|Sobre clasificado|Classified Envelope
Obj_DRStone_Get|Piedra Sheikah|Sheikah Slate
Obj_HeroSoul_Zora|Gracia de Mipha|Mipha's Grace
Obj_HeroSoul_Gerudo|Furia de Urbosa|Urbosa's Fury
Obj_HeroSoul_Goron|Protección de Daruk|Daruk's Protection
Obj_HeroSoul_Rito|Vendaval de Revali|Revali's Gale
Obj_DLC_HeroSoul_Zora|Gracia de Mipha|Mipha's Grace
Obj_DLC_HeroSoul_Gerudo|Furia de Urbosa|Urbosa's Fury
Obj_DLC_HeroSoul_Goron|Protección de Daruk|Daruk's Protection
Obj_DLC_HeroSoul_Rito|Vendaval de Revali|Revali's Gale
Obj_Maracas|Maracas de Hestu|Hestu's Maracas
Obj_ProofSandwormKiller|Medalla de honor: Molduga|Medal of Honor: Molduga
Obj_ProofGiantKiller|Medalla de honor: Hinox|Medal of Honor: Hinox
Obj_ProofGolemKiller|Medalla de honor: Talus|Medal of Honor: Talus
Obj_ProofKorok|Regalo de Hestu|Hestu's Gift
Obj_WarpDLC|Medallón de viaje|Travel Medallion
KeySmall|Llave pequeña|Small Key
GameRomHorseReins_00|Brida del establo|Stable Bridle
GameRomHorseSaddle_00|Silla del establo|Stable Saddle
GameRomHorseReins_01|Brida del viajero|Traveler's Bridle
GameRomHorseSaddle_01|Silla del viajero|Traveler's Saddle
GameRomHorseReins_02|Brida real|Royal Bridle
GameRomHorseSaddle_02|Silla real|Royal Saddle
GameRomHorseReins_03|Brida del caballero|Knight's Bridle
GameRomHorseSaddle_03|Silla del caballero|Knight's Saddle
GameRomHorseReins_04|Brida monstruosa|Monster Bridle
GameRomHorseSaddle_04|Silla monstruosa|Monster Saddle
GameRomHorseReins_05|Brida extravagante|Extravagant Bridle
GameRomHorseSaddle_05|Silla extravagante|Extravagant Saddle
GameRomHorseReins_10|Brida (especial)|Special Bridle
GameRomHorseSaddle_10|Silla (especial)|Special Saddle`;

  // IDs alternativos que usa el juego para objetos que ya existen con otro ID (variantes "Get"/"_00" y
  // los que no se pueden agregar: caballos, fotos). Solo sirven para mostrar su nombre; NO son agregables.
  const ALIASES_TXT = `Item_Fruit_E_00|Semillas de loto veloz (x0)|Fleet-Lotus Seeds (x0)
Item_MushroomGet_A|Seta estamina|Stamella Shroom
Item_MushroomGet_B|Seta gélida|Chillshroom
Item_MushroomGet_C|Seta solar|Sunshroom
Item_MushroomGet_E|Seta hyliana|Hylian Shroom
Item_Mushroom_F_00|Trufa vigorizante (x0)|Hearty Truffle (x0)
Item_MushroomGet_F|Trufa vigorizante|Hearty Truffle
Item_MushroomGet_H|Seta eléctrica|Zapshroom
Item_MushroomGet_J|Seta silenciosa|Silent Shroom
Item_MushroomGet_L|Seta filo|Razorshroom
Item_MushroomGet_M|Seta férrea|Ironshroom
Item_MushroomGet_N|Trufa vigorizante grande|Big Hearty Truffle
Item_Mushroom_N_00|Trufa vigorizante grande (x0)|Big Hearty Truffle (x0)
Item_MushroomGet_O|Seta de aguante|Endura Shroom
Item_Plant_B|Rábano vigorizante|Hearty Radish
Item_Plant_C|Rábano vigorizante grande|Big Hearty Radish
Item_Plant_E|Cártamo gélido|Cool Safflina
Item_Plant_F|Cártamo cálido|Warm Safflina
Item_Plant_G|Cardo poderoso|Mighty Thistle
Item_Plant_H|Armoranto|Armoranth
Item_Plant_I|Belladona azul|Blue Nightshade
Item_Plant_J|Princesa silenciosa|Silent Princess
Item_Plant_L|Cártamo eléctrico|Electric Safflina
Item_Plant_M|Zanahoria veloz|Swift Carrot
Item_Plant_O|Violeta veloz|Swift Violet
Item_Plant_Q|Zanahoria de aguante|Endura Carrot
Item_InsectGet_A|Rana de pies ardientes|Hot-Footed Frog
Item_InsectGet_B|Rana incansable|Tireless Frog
Item_InsectGet_C|Libélula fría|Cold Darner
Item_InsectGet_E|Luciérnaga del ocaso|Sunset Firefly
Item_InsectGet_F|Hada|Fairy
Item_InsectGet_G|Escarabajo rinoceronte afilado|Bladed Rhino Beetle
Item_InsectGet_H|Grillo inquieto|Restless Cricket
Item_InsectGet_I|Libélula eléctrica|Electric Darner
Animal_Insect_K|Cangrejo garrafilada|Razorclaw Crab
Item_InsectGet_M|Lagarto vigorizante|Hearty Lizard
Item_InsectGet_N|Mariposa invernal|Winterwing Butterfly
Animal_Insect_O|Cangrejo caparazón férreo|Ironshell Crab
Item_InsectGet_P|Escarabajo rinoceronte robusto|Rugged Rhino Beetle
Item_InsectGet_Q|Mariposa estival|Summerwing Butterfly
Item_InsectGet_R|Mariposa trueno|Thunderwing Butterfly
Item_InsectGet_S|Lagarto colaveloz|Hightail Lizard
Item_InsectGet_T|Libélula cálida|Warm Darner
Item_InsectGet_X|Lagarto ignífugo|Fireproof Lizard
Animal_Insect_Z|Cangrejo ojos brillantes|Bright-Eyed Crab
Item_InsectGet_AA|Escarabajo rinoceronte enérgico|Energetic Rhino Beetle
Item_InsectGet_AB|Mariposa sofocante|Smotherwing Butterfly
Item_Enemy_Put_57|Globo de octorok|Oct Balloon
Item_Ore_A_00|Diamante (x0)|Diamond (x0)
Item_Material_05_00|Leche fresca (x0)|Fresh Milk (x0)
Obj_Armor_115_Head|Casco del trueno|Thunder Helm
GameRomHorse00S|Burro|Donkey
GameRomHorseNushi|Señor de la montaña|Lord of the Mountain
GameRomHorseEpona|Epona|Epona
GameRomHorseBone|Caballo esquelético|Stalhorse
GameRomHorse00L|Caballo gigante|Giant Horse
GameRomHorseZelda|Corcel blanco real|Royal White Stallion
Get_TwnObj_DLC_MemorialPicture_A_01|Retrato de los Campeones|Picture of the Champions`;

  // ---------- Tablas internas ----------
  const NAMES = new Map(); // id -> {es, en}
  const ALIASES = new Map(); // id alternativo -> {es, en} (solo nombre, no agregable)
  function stars(s) { const m = /\*+$/.exec(s); return m ? s.replace(/\*+$/, '') + ' ' + '★'.repeat(m[0].length) : s; }
  for (const line of FULL.split('\n')) {
    const [id, es, en] = line.split('|');
    NAMES.set(id, { es, en });
  }
  for (const prefix of Object.keys(FAMILIES)) {
    for (const line of FAMILIES[prefix].split('\n')) {
      const [suf, es, en] = line.split('|');
      NAMES.set(prefix + suf, { es: stars(es), en: stars(en) });
    }
  }

  for (const line of ALIASES_TXT.split('\n')) {
    const [id, es, en] = line.split('|');
    if (id && !NAMES.has(id)) ALIASES.set(id, { es, en });
  }

  const CATEGORIES = {
    sword:    { label: 'Espadas y armas de 1 mano', group: 'weapons' },
    lsword:   { label: 'Armas de 2 manos',          group: 'weapons' },
    spear:    { label: 'Lanzas',                    group: 'weapons' },
    bow:      { label: 'Arcos',                     group: 'bows' },
    shield:   { label: 'Escudos',                   group: 'shields' },
    arrow:    { label: 'Flechas',                   group: 'arrows' },
    armor:    { label: 'Armaduras',                 group: 'armor' },
    dish:     { label: 'Comida preparada',          group: 'food' },
    elixir:   { label: 'Elixires',                  group: 'food' },
    fruit:    { label: 'Frutas',                    group: 'materials' },
    mushroom: { label: 'Setas',                     group: 'materials' },
    plant:    { label: 'Plantas',                   group: 'materials' },
    meat:     { label: 'Carnes',                    group: 'materials' },
    fish:     { label: 'Pescados',                  group: 'materials' },
    insect:   { label: 'Insectos y bichos',         group: 'materials' },
    ore:      { label: 'Minerales',                 group: 'materials' },
    monster:  { label: 'Partes de monstruo',        group: 'materials' },
    material: { label: 'Otros ingredientes',        group: 'materials' },
    wood:     { label: 'Leña',                      group: 'materials' },
    seed:     { label: 'Semillas kolog',            group: 'key' },
    orb:      { label: 'Orbes espirituales',        group: 'key' },
    key:      { label: 'Objetos clave',             group: 'key' },
  };

  const GROUPS = [
    { id: 'weapons',   label: 'Armas',          kind: 'dur' },
    { id: 'bows',      label: 'Arcos',          kind: 'dur' },
    { id: 'shields',   label: 'Escudos',        kind: 'dur' },
    { id: 'arrows',    label: 'Flechas',        kind: 'qty' },
    { id: 'materials', label: 'Materiales',     kind: 'qty' },
    { id: 'food',      label: 'Comida',         kind: 'qty' },
    { id: 'armor',     label: 'Armaduras',      kind: 'none' },
    { id: 'key',       label: 'Objetos clave',  kind: 'qty' },
  ];

  function classify(id) {
    if (/^Weapon_Sword_/.test(id)) return 'sword';
    if (/^Weapon_Lsword_/.test(id)) return 'lsword';
    if (/^Weapon_Spear_/.test(id)) return 'spear';
    if (/^Weapon_Bow_/.test(id)) return 'bow';
    if (/^Weapon_Shield_/.test(id)) return 'shield';
    if (/^(NormalArrow|FireArrow|IceArrow|ElectricArrow|AncientArrow|BombArrow_A|BrightArrow|BrightArrowTP)$/.test(id)) return 'arrow';
    if (/^Armor_\d+_(Head|Upper|Lower)$/.test(id)) return 'armor';
    if (/^Item_Fruit_/.test(id)) return 'fruit';
    if (/^Item_Mushroom/.test(id)) return 'mushroom';
    if (/^Item_Plant/.test(id)) return 'plant';
    if (/^Item_Meat_/.test(id)) return 'meat';
    if (/^Item_Fish/.test(id)) return 'fish';
    if (/^(Item_InsectGet_|Animal_Insect_)/.test(id)) return 'insect';
    if (/^Item_Ore_/.test(id)) return 'ore';
    if (/^Item_Enemy_/.test(id)) return 'monster';
    if (/^(Item_Material_|BeeHome)/.test(id)) return 'material';
    if (id === 'Obj_FireWoodBundle') return 'wood';
    if (/^Item_Cook_C_/.test(id)) return 'elixir';
    if (/^Item_(Cook_|Roast|Chilled|Boiled)/.test(id)) return 'dish';
    if (id === 'Obj_KorokNuts') return 'seed';
    if (id === 'Obj_DungeonClearSeal') return 'orb';
    return 'key';
  }

  const SPANISH_FALLBACK = {
    sword: 'Arma de 1 mano', lsword: 'Arma de 2 manos', spear: 'Lanza', bow: 'Arco', shield: 'Escudo',
    armor: 'Armadura', fruit: 'Fruta', mushroom: 'Seta', plant: 'Planta', meat: 'Carne', fish: 'Pescado',
    insect: 'Bicho', ore: 'Mineral', monster: 'Parte de monstruo', material: 'Ingrediente', dish: 'Platillo',
    elixir: 'Elixir', wood: 'Leña', seed: 'Semilla', orb: 'Orbe', key: 'Objeto', arrow: 'Flecha',
  };

  const overrides = new Map();
  function setOverrides(obj) {
    overrides.clear();
    for (const [id, v] of Object.entries(obj || {})) {
      if (Array.isArray(v)) overrides.set(id, { es: String(v[0]), en: String(v[1] || v[0]) });
      else if (typeof v === 'string') overrides.set(id, { es: v, en: v });
    }
  }

  const DUR_MAX = 99999999;   // tope que permite la app para durabilidad
  const DUR_INFINITE = 9999999; // valor "infinito" (≈ imposible de gastar)
  const QTY_MAX = 999;

  function describe(id) {
    const cat = classify(id);
    const meta = CATEGORIES[cat];
    const group = meta.group;
    const n = overrides.get(id) || NAMES.get(id) || ALIASES.get(id);
    let es, en, known = !!n;
    if (n) { es = n.es; en = n.en; }
    else {
      const m = /^(?:Weapon_[A-Za-z]+_|Armor_|Item_[A-Za-z]+_|Animal_[A-Za-z]+_)(.+)$/.exec(id);
      const code = m ? m[1].replace(/_/g, ' ') : id;
      let label = SPANISH_FALLBACK[cat] || 'Objeto';
      const am = /^Armor_\d+_(Head|Upper|Lower)$/.exec(id);
      if (am) label = { Head: 'Armadura (cabeza)', Upper: 'Armadura (torso)', Lower: 'Armadura (piernas)' }[am[1]];
      es = `${label} ${code}`;
      en = id;
      if (am && am[1] !== 'Head') {
        const h = NAMES.get(id.replace(/_(Upper|Lower)$/, '_Head'));
        if (h) { const part = am[1] === 'Upper' ? 'torso' : 'piernas'; es = `${h.es} · ${part}`; en = `${h.en} · ${am[1] === 'Upper' ? 'chest' : 'legs'}`; known = true; }
      }
    }
    let edit = 'none', max = 0;
    if (group === 'weapons' || group === 'bows' || group === 'shields') { edit = 'dur'; max = DUR_MAX; }
    else if (group === 'arrows' || group === 'materials' || group === 'food') { edit = 'qty'; max = QTY_MAX; }
    else if (cat === 'seed') { edit = 'qty'; max = 900; }
    else if (cat === 'orb') { edit = 'qty'; max = QTY_MAX; }
    let armorPart = null;
    const am2 = /^Armor_\d+_(Head|Upper|Lower)$/.exec(id);
    if (am2) armorPart = am2[1];
    return { id, cat, group, es, en, known, edit, max, armorPart, catLabel: meta.label };
  }

  // Máximo de armas / arcos / escudos que admite el inventario del juego con todas las mejoras de kolog.
  // Si tu partida aún no las tiene todas, el juego puede fallar con más items de los que tu capacidad actual permite.
  const GROUP_LIMITS = { weapons: 20, bows: 14, shields: 20 };

  /** Solo se pueden agregar IDs del catálogo: un ID inexistente podría impedir que la partida cargue. */
  const has = (id) => NAMES.has(id);

  /** Todos los items del catálogo (ya descritos), ordenados por grupo y nombre. */
  function all() {
    const order = new Map(GROUPS.map((g, i) => [g.id, i]));
    return [...NAMES.keys()].map(describe).sort((a, b) =>
      (order.get(a.group) - order.get(b.group)) || a.es.localeCompare(b.es, 'es', { numeric: true }));
  }

  /** Los objetos clave (paravela, habilidades de campeones, aperos...) dependen de banderas de misión: no se agregan. */
  const canAdd = (d) => !(d.group === 'key' && d.edit === 'none');

  /** Cómo se comporta un item al agregarlo: 'dur' (una ranura por copia), 'qty' (apilable) o 'unique' (solo uno). */
  function addMode(d) { return d.edit === 'dur' ? 'dur' : d.edit === 'qty' ? 'qty' : 'unique'; }

  return { describe, classify, setOverrides, has, all, canAdd, addMode, CATEGORIES, GROUPS, GROUP_LIMITS, QTY_MAX, DUR_MAX, DUR_INFINITE, count: () => NAMES.size };
});
