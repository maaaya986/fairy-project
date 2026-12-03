Fairy Pet Game - Full Specification (GAME_SPEC)
Living technical and functional specification for the Fairy Pet ESP32-S3 embedded virtual pet system.
1. Hardware & Technical Architecture
1.1 Target Hardware Specification
The project is built specifically for the Guition HMI W5 hardware platform running on an ESP32-S3 microcontroller.

Parameter
Hardware Specification
Notes
Development Board
Guition HMI W5 (JC3248W535C)
Form factor optimized for handheld touch applications.
SoC / MCU
ESP32-S3-N16R8
16MB Quad SPI Flash, 8MB Octal SPI PSRAM.
Display Panel
3.5-inch IPS LCD
Resolution: 320x480 pixels.
Touch Controller
AXS15231B
Capacitive touch interface via I2C.
Orientation
Portrait Mode
Native dimensions 320 (W) x 480 (H) mm/px layout.

1.2 Display & Touch Drivers
Graphics Stack: Uses Arduino_GFX framework utilizing Arduino_ESP32QSPI coupled with Arduino_AXS15231B.
Framebuffer Management: Entire rendering pipeline is wrapped inside an Arduino_Canvas(320, 480, panel) allocated directly in PSRAM to prevent screen tearing and preserve internal SRAM.
Forbidden Driver Libraries: Strictly avoid TFT_eSPI due to pinout incompatibility and double-buffering limitations with Octal PSRAM.
Touch Configuration: Interfaced over I2C on designated pins (SDA = 4, SCL = 8, Bus Address 0x3B).
1.3 Core Coding Rules & Engine Architecture
Strict Non-Blocking Rule: Zero delay() calls are allowed in the main loop(). All tick handlers, game clock steps, animations, stat decay rates, pet growth, and passive market sales must run via non-blocking millis() checks combined with persistent timestamp tracking via Non-Volatile Storage (NVS Preferences).
Modular Scene Architecture: The system employs a state-machine scene director (SceneManager). All screens (Main Room, Forest, Catch Minigame, Market) inherit from a base Scene class. This ensures dynamic memory management and enables future additions (e.g., Cooking/Cauldron, Caves) without refactoring core game loops.
Timekeeping & Persistence: Because the device stays stationary at home, it connects to home Wi-Fi on boot (and periodically while on) to sync real-world time via NTP and configures the local timezone (POSIX TZ string via configTzTime) so local clock checks—specifically the 21:00 Sleep button unlock—match the user's real local time. It does not need Wi-Fi or power while turned off; on next boot it compares the synced time against saved NVS timestamps to calculate elapsed tree growth, market sales, and 24-hour food spoilage. If Wi-Fi is temporarily unavailable, it falls back gracefully to tracking elapsed on-time via millis().
1.4 Save System & Flash Persistence Rules
Non-Volatile Storage (NVS): All game progress (coins, inventory, pets, wardrobe, fairy stats, tree/market timestamps) is stored in ESP32-S3 internal Flash via Preferences (NVS) so unexpected power loss does not wipe progress.
Hybrid Save Strategy:
Instant Save on Milestone Actions: Trigger an immediate save whenever the player catches a pet, buys or equips clothes, lists/collects/clears a Market crate, feeds the fairy, or exits the Harvesting Zone / Fishing Pond.
Periodic Autosave (Every 3-5 Minutes): Quietly save gradual stat decay (hunger, happiness), sleep/sickness timers, and the latest timestamp in the background.
Flash Longevity & Anti-Stutter Rules:
Single Packed Struct (putBytes): Pack all persistent state into one compact SaveData struct (~200-300 bytes) written via putBytes() rather than dozens of separate NVS keys, maximizing NVS wear leveling and minimizing Flash writes. SaveData must include a schema version field (uint8_t version) and reserve placeholder wardrobe bytes from Day 1 (equippedTop, equippedBottom, equippedDress, equippedHorns, and an ownedClothes uint32_t bitmask) so adding the Phase 2 Shop later does not wipe existing player saves. SaveData persists: fairy hunger, happiness, well-fed buffer end timestamp, sick state & sick start/care timestamps, sleep state & wake timestamp, poop state, coins, inventory, pets, wardrobe, and tree/market timestamps.
Dirty Flag: Periodic autosaves only write to Flash when a stat, inventory item, or timer has actually changed.
No Mid-Minigame Autosaves: Defer periodic autosaves while the player is inside active timing minigames (Fishing Pond or Pet Catch timing bar) so occasional Flash erase pauses (~30-50 ms) never cause a tap stutter; flush the deferred save once returning to the Main Room or a menu.


2. Main Room & HUD Layout (320x480 Portrait)
The screen is logically segmented into top status overlays, vertical side navigation/metrics columns, and an interactive central stage.


+------------------------------------+
| [  Coins: 1200  ]       [🌙 Sleep] |  <- Top HUD Bar
+-----+------------------------+-----+
| (S) |                        | [:-]|
| (F) |      Center Stage      | |   | <- Hunger
| (P) |   (Fairy & Active Pet) | |   |    Bar
| (G) |                        | +---+
|     |                        |     |
+-----+------------------------+-----+
2.1 Top HUD Bar
Coins Counter: Positioned top-center. Displays current balance with a custom coin sprite indicator.
Sleep Button: Positioned top-right (moon/bed icon). Activates bedtime mode. Only pressable starting at 21:00 local time (appears dimmed/locked prior to 21:00).
2.2 Left Navigation Column
Houses 4 circular touch buttons for primary navigation:

Shop (S): Phase 1 (MVP): Opens a cute "Opening Soon!" popup modal. Phase 2: Opens the full Wardrobe & Clothes Shop.
Forest (F): Opens the Forest Map navigation screen.
Pets (P): Opens the pet collection grid modal.
Play / Game (G): Launches the "Speed of Light" minigame.
2.3 Right Status Column
Contains real-time status indicators for the active Fairy:

Happiness Icon: Dynamic face icon indicating current mood based on overall care (changes expression and color tint: Happy, Neutral, Sad).
Hunger Bar (Tappable): Vertical green status bar displaying current fullness percentage. Decreases periodically based on real-time timer logic. Tapping the bar opens the Food Inventory modal to feed the fairy.
2.4 Center Stage
Environment: Rendered background featuring a cozy room aesthetic (bookshelves, arched window, decorative rug).
Entity Behavior: The main Fairy sprite and her active equipped pet roam autonomously, trigger idle animations, and interact with each other within this bounding box.
Touch Interactions: Receives direct touch input for petting gestures (increases happiness) and cleaning up dropped poop items to maintain hygiene.


3. Feature 1 - Pets & Catching System
3.1 Random Spawn Notification
Trigger Mechanics: While the system is powered and running, a background tick continuously checks for wild pet spawn events.
Global Overlay Alert: Upon spawning, a pulsing red exclamation mark badge (!) appears over the top-right of the current viewport regardless of which scene is currently active.
Duration: The notification remains active for 1 to 2 minutes (dynamically scaled based on pet rarity). Tapping the exclamation badge instantly routes the user to the Map Screen.
3.2 Map Screen ("Animal Found!")
Visuals: A 320x480 illustrated world map containing 5 to 6 predefined coordinate locations (x, y).
Behavior: The newly spawned wild pet displays a bouncing animation over one of the preset coordinate locations.
Action: Tapping the bouncing pet sprite transitions directly to the Catch Minigame Screen.
3.3 Catch Minigame Screen
Modeled after timing-based catching mechanics (similar to mobile creature-catching games):

+------------------------------------+
| [< Run]                            |
|                                    |
|             [ Pet Sprite ]         |
|            "Sparkle Fox"           |
|                                    |
| [Fruit Boost]                      |
| +--------------------------------+ |
| |   [  |  | Target Zone |  ]     | | <- Timing Bar
| +--------------------------------+ |
+------------------------------------+

UI Components:
Top-Left: "Run" button to abort the capture attempt.
Center: Scaled pet sprite and title banner displaying the pet's species name.
Bottom: Horizontal timing bar with a continuously moving indicator cursor and an highlighted target "sweet-spot" zone.
Fruit Boost System: Players can tap an inventory icon prior to or between timing taps to select a fruit:
Normal Fruit: Adds +10% to the overall capture compatibility score.
Golden Fruit: Adds +30% to the overall capture compatibility score.
Gameplay Mechanics:
The player must tap the screen when the moving cursor aligns within the sweet-spot zone.
Requires 3 successful hits (tracked via 3 progress indicators/stars).
Target zone width and cursor oscillation speed scale based on the pet's rarity.
Tolerance: Maximum of 1 missed tap allowed per attempt. A second miss causes the pet to flee immediately.
Precision Tracking: Each hit measures the exact pixel distance from the absolute center of the target zone to calculate a tap precision modifier.
3.4 Compatibility Calculation Engine
Upon completing 3 successful timing taps, a pink loading transition screen displays "Calculating compatibility..." with an animated 3-dot pulse (~2 seconds, running on non-blocking frame ticks).
Calculation Formula
The total compatibility percentage ($C_{total}$) is calculated as follows (capped at 100%):

$$C_{total} = \min(100%, ; P_{tap} + B_{care} + R_{wild} + B_{fruit})$$

Factor
Parameter Range
Description
Tap Precision ($P_{tap}$)
0% – 40%
Average accuracy across all 3 successful taps based on center offset.
Fairy Care Bonus ($B_{care}$)
0% – 30%
Calculated combining current Fairy Happiness and Hunger stats (Energy stat removed).
Wildcard Roll ($R_{wild}$)
10% – 30%
Pseudo-random roll generated at encounter instantiation.
Fruit Boost ($B_{fruit}$)
0%, 10%, 30%
Flat bonus applied if normal (+10%) or golden (+30%) fruit was fed.


Success Condition: $C_{total} > 55%$ results in a successful capture.
Failure Condition: $C_{total} \le 55%$ causes the capture attempt to fail, and the pet flees.
3.5 Color Variants & Duplicates
Variant Identifiers: Each pet species contains multiple color variants represented by unique composite keys: (speciesId, colorVariantId).
Duplicate Handler: Catching a pet variant already stored in NVS memory does not add a duplicate entry to the collection. Instead, the player is rewarded with +10 Coins directly.
3.6 Pets Collection Screen
Grid Layout: Displays unlocked pets in a 3-column scrollable grid using rounded card frames (~90x105 px). Each card displays the pet icon sprite and species name.
Silhouette State: Unlocked slots show the pet's real sprite; unowned variants render as dark silhouettes labeled with "???".
Detail Modal: Tapping an unlocked pet opens a popup modal with:
High-resolution preview sprite.
Best historical Compatibility % recorded at capture.
Action Controls: Equip / Unequip toggle and an Exit button.
Constraint: Only 1 active pet can be equipped to roam the Main Room stage at any time.


4. Feature 2 - Forest, Harvesting, Fishing & Market
4.1 Forest Map Navigation
Pressing the Forest button on the main HUD loads an interactive map containing 3 core landmarks. Landmarks are structured via a data-driven array (LandmarkRegistry) for seamless expansion.

+------------------------------------+
| [ Forest Map ]             [Exit]  |
|                                    |
|   (1) Harvesting Zone              |
|       [ Tree Groves ]              |
|                                    |
|   (2) Fishing Pond                 |
|       [ Blue Waters ]              |
|                                    |
|   (3) Roadside Market              |
|       [ Market Stall ]             |
+------------------------------------+
4.2 Landmark 1: Harvesting Zone (Fruit Trees)
Three Distinct Fruit Trees: Tree 1 = Berries, Tree 2 = Apples, Tree 3 = Peaches (adds variety for Market crates and future cooking recipes).
Interface: Shows one tree at a time. Top-right "Exit" button; bottom-left "< Previous Tree" and bottom-right "Next Tree >" buttons (swapped for natural thumb muscle memory).
Capacity & Regrowth: Each tree holds up to 6-8 fruits at preset (x, y) foliage coordinates. 1 new fruit grows every 15-20 minutes per tree (full refill in ~2 hours).
Harvesting & Shared Inventory: Tapping a fruit harvests it directly into the shared Food/Fruit Inventory (used for feeding, Market selling, and pet catching).
Golden Fruit Mechanic: 8%-10% chance per spawned fruit to be Golden, which equals 3x a normal fruit in every aspect (3x hunger restored, 3x coin sell value, and +30% vs +10% pet catch compatibility bonus).
4.3 Landmark 2: Fishing Pond
Visuals: Blue water with forest background, top "Exit" button, and a Speed Selector toggle cycling x1, x1.5, and x2.
Pre-Jump Cue: A ~0.4-second water ripple appears right before a fish leaps out to give a fair visual cue.
Catching Mechanic: Tap the jumping fish mid-air before it falls back into the water. Faster speeds increase jump frequency and Big Fish odds (worth more coins and hunger/health) while shortening the air-time tap window.
Speed & Spawn Table:

Speed Setting
Jump Frequency
Air Time Window
Fish Rarity Breakdown
x1
4.0–6.0 sec between jumps
1.6 sec
65% Small, 30% Medium, 5% Big
x1.5
2.5–4.0 sec between jumps
1.1 sec
45% Small, 40% Medium, 15% Big
x2
1.5–2.5 sec between jumps
0.75 sec
25% Small, 45% Medium, 30% Big

4.4 Landmark 3: Market (Roadside Shop)
Portrait Layout: Hay Day-style red-and-white awning over a 2 columns x 3 rows (6 crates) wooden shelf. Top buttons for "Buy from Farmer" and "Exit".
Permanent Pricing & Farmer Markup: Every food item has a fixed permanent sell price. The "Buy from Farmer" NPC shop sells food at 1.5x the player's sell price (prevents infinite-money exploits while staying useful in a pinch).
Passive Selling Chances: Every 15 minutes, each active crate runs a market check with a 30% chance that a customer visits and buys a random quantity of 1-3 items (up to remaining stock). Earned coins sit on the crate until tapped to collect.
Spoilage, 20-Hour Warning & Throw Away: Each listed crate stores a listedTimestamp. At 20 hours (4 hours remaining before spoiling), display a small warning icon on the crate. At 24 hours, any unsold food turns rotten/stinky and stops selling. Tapping a crate reveals a "Throw Away" button to clear rotten or unwanted items and free the slot.


5. Feature 3 - Fairy Stats, Care, Sleep, Minigame & Idle AI
5.1 Core Stats (Hunger & Happiness)
Hunger (0-100%): Decays at ~4% per hour (~24 hours from 100% to 0%). Tapping the vertical Hunger bar on the right HUD opens the shared Food Inventory popup; tapping a food item feeds the fairy and triggers an eating animation.
"Well-Fed" Buffer System: Higher-tier foods both restore more hunger immediately AND grant a "Well-Fed" slow/paused decay buffer so rare food keeps her full longer.

Food Tier / Item
Instant Fill
Well-Fed Buffer Duration
Normal Fruit (Berry, Apple, Peach)
+15% instant fill
30 min Well-Fed buffer
Small / Medium Fish
+25%–40% instant fill
1–2 hr Well-Fed buffer
Golden Fruit / Big Fish
+60%–80% instant fill
4 hr Well-Fed buffer
Future Cooked Dishes
+80%–100% instant fill
6 hr Well-Fed buffer

Happiness (0-100%): Decays gently (~2-3% per hour; decays faster if Hunger is very low or uncleaned poop is on the floor). Increases when petting the fairy (rub/drag gesture over her bounding box spawning floating hearts), playing the Speed of Light minigame, catching a new pet, buying clothes, or completing a sleep cycle.
5.2 Sickness System (2-Day Illness & Forest Healer Bill)
Trigger Mechanics: If Happiness drops below 20%, the fairy becomes Sick for 48 hours (2 days), displaying a bundled-up blanket + thermometer/tissue visual state.
Recovery Care: While sick, she needs extra attention (petting and keeping Hunger above 50% each day) to recover cleanly.
Neglect Consequence (Forest Healer Bill): If the player ignores her throughout the 2-day sickness, a Forest Healer automatically visits at the end of 2 days to cure her and charges a fine of 50-100 coins (capped at current coin balance if lower; never goes negative and never kills pets).
5.3 Sleep Button (21:00 Bedtime Feature)
Availability: Top-right Sleep button (moon/bed icon) is only pressable starting at 21:00 local time (21:00 to 05:00 via NTP local clock). Before 21:00, the button appears dimmed/locked and tapping it shows a brief non-blocking tooltip ("Bedtime starts at 21:00!").
Behavior: Pressing Sleep puts the fairy into the Sleeping state on her rug for 6 hours (tracked via persisted wakeTimestamp so power-off doesn't break it).
Benefits: During the 6-hour sleep, Hunger drains slower (50% slower, ~2%/hr) and she gains a small Happiness boost (+10% to +15%).
5.4 "Speed of Light" Minigame (Left HUD "Play" Button)
Visuals: A 3x3 grid of 9 large, easy-to-tap glowing circles/lights, each drawn with a cute expressive face (smiling/blinking when lit, sleepy/dim when off). Top bar shows Score, Streak, and Countdown Timer + Exit button.
Gameplay: Round lasts 25-30 seconds. Random cute-faced lights illuminate in bright pink/gold; player taps them before they fade out to score points and build a streak. Spawn rate and fade speed gradually accelerate over the round. Zero energy cost.
Rewards: Grants +10% to +25% Happiness (scaled by score) and a small coin bonus (+5 to +15 coins), then triggers an instant NVS save on exit.
5.5 Autonomous Desk Pet Idle AI (Weighted Non-Blocking State Machine)
Tick Rule: When untouched in the Main Room, a non-blocking millis() timer selects a new autonomous activity every 20-45 seconds based on current state/stats.
Priority Overrides:
SLEEPING: Active for the full 6-hour sleep window (curled up with floating Zzzs).
SICK: Bundled-up idle animation while sick.
Mood & Everyday Random States:
ROAMING: Wandering/floating around the rug area.
DANCING: Weighted higher when Happiness > 70%.
TALKING_ON_PHONE: Cute random idle animation with phone/speech bubble.
PLAYING_WITH_PET: Only selectable if a pet is currently equipped; fairy and pet interact/chase/orbit each other.
POUTING: Weighted higher when Happiness is between 20% and 45%.
Hygiene Loop (Pooping & Cleaning): Every few hours, the fairy plays a brief POOPING animation and spawns a poop object on the rug. Tapping the poop cleans it immediately for a small Happiness boost (+3-5%). If left uncleaned for too long, she sighs and performs a self-CLEANING animation with a small Happiness dip.
6. Planned Future Features & Extensibility
6.1 Wardrobe & Clothes Shop (Phase 2 — Post-MVP)
Build Timing: Deferred until Phase 1 (Core Game MVP: Main Room, Idle AI, Pets, Forest/Harvest/Fishing/Market, Speed of Light) is complete and playable.
Aesthetic & Layout: Subtle pastel 2-column scrollable portrait grid under a soft wooden/linen awning (muted cream cards with dusty-rose/sage/lavender accents). Combined Shop & Closet: unowned items show price + BUY; owned items toggle to EQUIP / EQUIPPED. Category filter pills at top: All | Shirts | Pants | Dresses | Horns | Owned.
Starter Catalog (20 Cute Chibi Items, 5 per category) & Pricing Guide:
Shirts (30-60 coins): pastel oversized tee, strawberry cardigan, puffy blouse, cozy sweater, star hoodie.
Pants (35-65 coins): denim overalls, pleated skirt/shorts, cozy leggings, cargo mini, ruffle bloomers.
Dresses (80-140 coins): cottagecore sundress, mushroom fairy dress, pastel lolita dress, starry night gown, ribbon pinafore.
Horns (60-200 coins): little pink imp horns (60), baby ram curls (90), flower-sprout antlers (120), crystal/glowing starlight horns (200).
Happiness Bonus: Buying any new clothing item grants +15% Happiness immediately.
Strict Slot & Layering Rules:
3 active wardrobe slots (Horns, Top, Bottom) plus a Dress override.
Equipping a Dress automatically unequips Top + Bottom.
Equipping a Top or Bottom automatically unequips a Dress (falling back to a default basic Top/Bottom on the other slot so the fairy is never half-dressed).
Horns are independent and can be worn with any outfit or unequipped.
Try-On Preview: Tapping an item's icon before buying pops up a quick preview of the fairy wearing it.
Art Pipeline Note: Generate icons as a unified chibi sprite sheet on flat magenta (#FF00FF) for consistent line weight, and lock wearable layers to a fixed 64x64 transparent paper-doll body template so clothing aligns cleanly across animations.
6.2 Unified Item Registry Architecture
All harvestable fruits, caught fish, crafted dishes, and market goods share a single declarative identification structure:
struct ItemDefinition {
    uint16_t itemId;
    char name[32];
    ItemCategory category; // FOOD_FRUIT, FOOD_FISH, CRAFTED_RECIPE, COSMETIC
    uint16_t basePrice;
    uint16_t hungerRestore;
    uint16_t happinessRestore;
    const uint16_t* iconSpriteMap;
};
This unified registry allows future modules (such as Cooking Pot, Cauldron Crafting, and additional Forest Map regions) to integrate into the inventory, market, and feeding systems without modifying existing hardware or rendering logic.
