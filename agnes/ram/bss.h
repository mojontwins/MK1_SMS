// NES MK1 v1.0
// Copyleft Mojon Twins 2013, 2015, 2017, 2018

// bss

// NTSC system

unsigned char ntsc, ntsc_frame;

// Update list (neslib)

#define UPDATE_LIST_SIZE 32
unsigned char update_index;
unsigned char update_list [UPDATE_LIST_SIZE * 4];	// SMS: 4-byte records

// Attribute table
unsigned char attr_table [64];

// Fader (neslib)

signed char fader;                      // Brightness level
unsigned char fade_delay;               // # of frames per brightness level in fades

// Current screen

#ifdef MAP_SCROLL_VERTICAL
	// Scroller: a window of the two rooms on screen (top = cam_room, bottom =
	// cam_room + 1), back to back, with walls around it. map_attr / map_buff
	// point at the player's room in the window (or at the room being decoded),
	// so map_attr [COORDS (x, 12)] is row 0 of the room below, and so on.
	unsigned char win_attr [16 + 384 + 64];	// 1 row of walls above, 4 below
	unsigned char win_map [384];
	unsigned char *map_attr;                // Player's room in the window: tile behaviours
	unsigned char *map_buff;                // Player's room in the window: tile numbers
#else
unsigned char map_attr [192];           // Current screen (room) tile behaviours
unsigned char map_buff [192];           // Current screen (room) tile numbers
#endif

// Game flow

unsigned char first_game;               // True if it's the first time the game runs

unsigned char level;                    // Current level number

unsigned char c_max_enems;              // Number of killable enems. in current level.

unsigned char n_pant;                   // Current screen (room) number.
unsigned char on_pant;                  // Current screen (room) numberm last frame value (used to detect changes)

unsigned char half_life;                // 1-0 flip flop (each game frame)
unsigned char frame_counter;            // Game grame counter, wraps 255->0
unsigned char real_frame_counter;       // Real HW frame counter, same as frame_counter in PAL

unsigned char paused;                   // True if the game is paused.
unsigned char win_level;                // If WIN_LEVEL_CUSTOM is defined, set to true to win the level.
unsigned char game_over;                // True if the player lost the game.
unsigned char warp_to_level;            // True if the player is jumping to a different level 
unsigned char level_reset;              // True if the level should be reset.
unsigned char flick_override;           // If set, code to flick screen is overriden for current frame

// General player values, last frame copies

unsigned char olife;                    // Player life, last frame value (used to detect changes)
unsigned char okeys;                    // Player keys, last frame value (used to detect changes)
unsigned char oobjs;                    // Player items, last frame value (used to detect changes) 
unsigned char oammo;                    // Player ammo, last frame value (used to detect changes)
unsigned char okilled;                  // Player # of killed enems., last frame value (used to detect changes)

unsigned char oam_index_player;         // Index copy

// Custom hotspot type star (used as an extra collectible).

#ifdef HOTSPOT_TYPE_STAR
    unsigned char pstars;               // Player # of collected stars
    unsigned char opstars;              // Player # of collected stars, last frame value (used to detect changes) 
#endif
    
// Player "use" animation values.

#ifdef ENABLE_USE_ANIM
    unsigned char use_ct;               // General counter, serves as a state indicator.
    unsigned char use_sub_ct;           // Subcounter.
    #ifdef ACTIVATE_SCRIPTING
        unsigned char run_fire_script_do;   
                                        // If true, the PRESS_FIRE scripts should be run.
    #endif
    unsigned char use_type;             // Action type. May be USE_TYPE_HOTSPOT, USE_TYPE_INTERACTIVE or USE_TYPE_SCRIPTING
#endif

// A small sprite showing a text balloon with the NO! word,
// Of course, may be repurposed for other uses.

#ifdef ENABLE_NO
    unsigned char no_ct;                // General counter. When != 0, display sprite & decrement.
#endif

// Bullets (projectiles shot by the player)

#ifdef PLAYER_CAN_FIRE
    unsigned char b_slots [MAX_BULLETS];
    unsigned char b_slots_i;            // Array of free slots for active bullets & index.

    unsigned char bst [MAX_BULLETS];    // Bullets states
    
    unsigned char bx [MAX_BULLETS];     // Bullets, X coordinates.
    unsigned char by [MAX_BULLETS];     // Bullets, Y coordinates.
    signed char bmx [MAX_BULLETS];      // Bullets, direction + speed in the X axis.
    signed char bmy [MAX_BULLETS];      // Bullets, direction + speed in the Y axis.
    #ifdef MAP_SCROLL_VERTICAL
        unsigned char broom [MAX_BULLETS];  // SMS scroller: the room each bullet is in (by is local to it)
    #endif

    #ifdef PLAYER_CHARGE_AND_FIRE
        unsigned char pfiregauge;       // Fire gauge 
        unsigned char opfiregauge;      // Fire gauge, last frame value (used to detect changes)
    #endif

    #ifdef PLAYER_FIRE_RELOAD
        unsigned char pfirereload;      // Reload time. When != 0, block B_BUTTON & decrement.
    #endif
#endif

// Cocos (projectiles shot by enemies)

#ifdef ENABLE_COCOS
    unsigned char coco_slots [COCOS_MAX];
    unsigned char coco_slots_i;         // Array of free slots for active cocos & index.

    unsigned char coco_on [COCOS_MAX];  // Cocos states
    
    signed int coco_x [COCOS_MAX];      // Cocos, X coordinates (fixed point 10.6)
    signed int coco_y [COCOS_MAX];      // Cocos, Y coordinates (fixed point 10.6)
    signed int coco_vx [COCOS_MAX];     // Cocos, direction + speed in the X axis.
    signed int coco_vy [COCOS_MAX];     // Cocos, direction + speed in the Y axis.
#endif  

// Breakable walls

#ifdef ENABLE_BREAKABLE
    #ifndef BREAKABLES_SOFT
        #ifdef MAP_SCROLL_VERTICAL
            unsigned char win_brk [384];
            unsigned char *brk_buff;    // Player's room in the window
        #else
        unsigned char brk_buff [192];   // A "life gauge" for each tile on screen, used when BREAKABLES_SOFT is unset.
        #endif
    #endif
    #ifdef BREAKABLE_ANIM
        unsigned char brkf [BREAKABLE_MAX];
        unsigned char brkx [BREAKABLE_MAX];
        unsigned char brky [BREAKABLE_MAX];
        #ifdef MAP_SCROLL_VERTICAL
            unsigned char brkr [BREAKABLE_MAX];    // SMS scroller: room of each breaking tile
        #endif
                                        // List of tiles to update when BREAKABLE_ANIM is set
    #endif
    unsigned char pmayneedrelocation;   // If 1, check if the coordinates to respawn the player are safe, relocate if not.
#endif

// Hotspots

#if defined (HOTSPOTS_DYNAMIC) || defined (ENEMS_IN_CHRROM)       
                                        // If HOTSPOTS_DYNAMIC is defined, hotspots are copied to RAM and may be modified
                                        // Otherwise they are read from ROM when entering each screen.
    unsigned char hyx [MAP_SIZE];       // Hotspot position per screen (room), packed 0xYX
    unsigned char ht [MAP_SIZE];        // Hotspot type per screen (room)
#endif

unsigned char hact [MAP_SIZE];          // Hotspots active per screen (room)

// Bolts (locks, unlockable with keys)

#ifndef DEACTIVATE_KEYS
    unsigned char lkact [MAX_BOLTS];    // If lkact [N], lock #N is "locked"
#endif

// Scripting system

#ifdef ACTIVATE_SCRIPTING
    void msc_clear_flags (void);
    void run_script (unsigned char whichs);

    #if defined (ENABLE_FIRE_ZONE) || defined (ENABLE_FAST_FIRE_ZONE)
        unsigned char f_zone_ac;        // "Fire zone" is active in current screen (room)
        unsigned char fzx1;
        unsigned char fzx2;
        unsigned char fzy1;
        unsigned char fzy2;             // Coordinates of the "fire zone" rectangle's opposite corners.
    #endif

    #if defined (ENABLE_PUSHED_SCRIPT)
        unsigned char just_pushed;      // True if a pushable has just been pushed. Used by the interpreter.
    #endif

    unsigned char fire_script_success;  // True if the command section of a clausule in a PRESS_FIRE script was run.

    #if defined (ENABLE_INTERACTIVES)
        unsigned char just_interacted;  // True if the player just interacted. Used by the interpreter.
        unsigned char script_arg;       // Identifier of the interactive the used interacted with. Used by the interpreter.
    #endif
#endif

// Flags

unsigned char flags [MAX_FLAGS];        // Array of flags used by interactives, the scripting system, etc.

// Interactives

#ifdef ENABLE_INTERACTIVES
    unsigned char interactives_interact_with;
                                        // The player pressed B on which interactive?
    unsigned char interactives_index;
                                        // Index of active interactives on current screen (room) (when creating),
                                        // Number of active interactives (in the game loop)
    unsigned char interactives_f [INTERACTIVES_MAX];
                                        // Flag bound to the interactive | 0x80 (if container) or sprite number (if sprite).
                                        // If this value & 0x80 => container. Sprite otherwise.
    unsigned char interactives_yx [INTERACTIVES_MAX];
    #ifdef INTERACTIVES_FROM_CODE
        const unsigned char *c_interactives;
                                        // Pointer to current level's interactive definitions array
    #endif
#endif

// More globals for baddies (for current screen)

// SMS: the per-enemy fields that enems_move works on are kept as one record
// per slot, en_rec, in the same order as the _en_* working variables (ram/zp.h).
// So enems_load_vars () and enems_update_unsigned_char_arrays () copy a whole
// enemy with one LDIR. From C, use the macros: EN_X (gpit) is the old
// en_x [gpit]; ENF_X (gpit) the old enf_x [gpit].

#define EN_O_T          0               // type
#define EN_O_S          1               // base sprite index in spr_enems
#define EN_O_X          2
#define EN_O_Y          3               // coordinates
#define EN_O_X1         4
#define EN_O_Y1         5               // starting point (patrollers; repurposed by other types)
#define EN_O_X2         6
#define EN_O_Y2         7               // ending point (patrollers; repurposed by other types)
#define EN_O_MX         8
#define EN_O_MY         9               // direction + speed (signed)
#define EN_O_CT         10              // general purpose counter
#define EN_O_FACING     11              // generally 0 = right, 4 = left
#define EN_O_STATE      12
#define EN_O_FX         13              // fixed point (ENEMS_NEED_FP): x, y, vx, vy, ints
#define EN_O_FY         15
#define EN_O_FVX        17
#define EN_O_FVY        19
#ifdef ENEMS_NEED_FP
    #define EN_REC      21
#else
    #define EN_REC      13
#endif

unsigned char en_rec [EN_SLOTS * EN_REC];

#define EN_T(n)         en_rec [(n) * EN_REC + EN_O_T]
#define EN_S(n)         en_rec [(n) * EN_REC + EN_O_S]
#define EN_X(n)         en_rec [(n) * EN_REC + EN_O_X]
#define EN_Y(n)         en_rec [(n) * EN_REC + EN_O_Y]
#define EN_X1(n)        en_rec [(n) * EN_REC + EN_O_X1]
#define EN_Y1(n)        en_rec [(n) * EN_REC + EN_O_Y1]
#define EN_X2(n)        en_rec [(n) * EN_REC + EN_O_X2]
#define EN_Y2(n)        en_rec [(n) * EN_REC + EN_O_Y2]
#define EN_MX(n)        (*((signed char *) (en_rec + (n) * EN_REC + EN_O_MX)))
#define EN_MY(n)        (*((signed char *) (en_rec + (n) * EN_REC + EN_O_MY)))
#define EN_CT(n)        en_rec [(n) * EN_REC + EN_O_CT]
#define EN_FACING(n)    en_rec [(n) * EN_REC + EN_O_FACING]
#define EN_STATE(n)     en_rec [(n) * EN_REC + EN_O_STATE]
#define ENF_X(n)        (*((signed int *) (en_rec + (n) * EN_REC + EN_O_FX)))
#define ENF_Y(n)        (*((signed int *) (en_rec + (n) * EN_REC + EN_O_FY)))
#define ENF_VX(n)       (*((signed int *) (en_rec + (n) * EN_REC + EN_O_FVX)))
#define ENF_VY(n)       (*((signed int *) (en_rec + (n) * EN_REC + EN_O_FVY)))

unsigned char en_spr_x_mod;             // Modifier to X position of sprite (for effects)

#ifdef ENEMS_CAN_RESPAWN
    unsigned char en_respawn [EN_SLOTS];       // If true, enems can respawn.
    unsigned char en_resx [EN_SLOTS];
    unsigned char en_resy [EN_SLOTS];          // Respawn coordinates.
    signed char en_resmx [EN_SLOTS];
    signed char en_resmy [EN_SLOTS];           // Respawn mx, my.
#endif

// Fixed point variables (coordiantes, velocity) for some kinds of enemies.

// (SMS: enf_x, enf_y, enf_vx, enf_vy are in en_rec, see above.)

// Generator for PURSUER type enemies.

#ifdef ENABLE_GENERATORS
    unsigned char en_generator_life [EN_SLOTS];
                                        // Generators life gauge.
    unsigned char gen_was_hit [EN_SLOTS];      // True if generator was hit.
#endif

unsigned char en_spr_id [EN_SLOTS];

// Temporal invincibility

#ifdef ENEMS_INVINCIBILITY
    unsigned char en_invincible [EN_SLOTS];
#endif

// Persistent enemies (position / movement is remembered)

#ifdef PERSISTENT_ENEMIES
    unsigned char ep_x [3 * MAP_SIZE];  // Buffer for X coordinates.
    unsigned char ep_y [3 * MAP_SIZE];  // Buffer for Y coordinates.
    signed char ep_mx [3 * MAP_SIZE];   // Buffer for direction + speed in the X axis.
    signed char ep_my [3 * MAP_SIZE];   // Buffer for direction + speed in the Y axis.
#endif

// Persistent deaths (death enemies stay dead in current level)

#ifdef PERSISTENT_DEATHS
    unsigned char ep_dead [3 * MAP_SIZE];
                                        // Buffer for dead enemies (true if dead).
#endif

// Propellers

#ifdef ENABLE_PROPELLERS
    unsigned char prp_idx;              // Index of active propellers on current screen (room) (when creating)
                                        // Number of active propellers on current screen (room) (in the game loop)
    unsigned char prp_yx [PROPELLERS_MAX];
                                        // Coordinates of active propellers, packed 0xYX
    unsigned char propellers_on;        // Propellers are on (animate & affect player)
#endif

// Shines

#ifdef ENABLE_SHINES
    unsigned char max_shines;           // Index of active shines on current screen (room) (when creating)
                                        // Number of active shines on current screen (room) (in the game loop)

    unsigned char shines [SHINES_MAX];  // Coordinates of active shines, packed 0xYX

    unsigned char shine_active_x;
    unsigned char shine_active_y;       // Animating shine X and Y coordinates.
    unsigned char shine_active_ct;      // Animation frame counter. 
#endif

// Tile Chac Chacs

#ifdef ENABLE_TILE_CHAC_CHAC
    unsigned char max_chac_chacs;       // Index of active chac-chac blades on current screen (room) (when creating)
                                        // Number of active chac-chac blades on current screen (room) (in the game loop)
    unsigned char chac_chacs_yx [MAX_CHAC_CHACS];
                                        // Coordinates of active chac-chac blades, packed 0xYX
    unsigned char chac_chacs_state [MAX_CHAC_CHACS];
                                        // States of active chac-chac blades
    unsigned char chac_chacs_idlewait [MAX_CHAC_CHACS];
                                        // # of frames to wait in state 0 (idle)
    unsigned char chac_chacs_ct [MAX_CHAC_CHACS];
                                        // Frame counters
    
    // Those are used to implement a "update queue" to send changes to VRAM.
    // Changes are sent "one entity per frame", therefore this queue is needed.
    unsigned char chac_chacs_queue [MAX_CHAC_CHACKS_QUEUED];
    unsigned char chac_chacs_queue_read, chac_chacs_queue_write;
#endif

// Resonators

#ifdef ENABLE_RESONATORS
    unsigned char res_disable;          // If true, resonators don't work (but show!)
    unsigned char res_on;               // Resonators are "on" (player pressed one)
    unsigned char res_ct;               // This holds resonators' count down
    unsigned char res_subct;            // Frame counter for each "tick"
#endif

// More conveyors

#ifdef ENABLE_CONVEYORS
    signed char cfx;                    // Auxiliary variable, copy of the added speed when the player is on a conveyor,
                                        // used to detect if the player is pushed out of the screen while on a conveyor belt.
#endif

// Timer

#ifdef ENABLE_TIMER
    unsigned char timer;                // Timer, current value.
    unsigned char otimer;               // Timer, current value, last frame (to detect changes).
    unsigned char timer_frames;         // Timer, frame counter for each "ticke"
    unsigned char timer_zero;           // Set to true when timer == 0; must be reset manually!
    unsigned char timer_on;             // If true, timer is running.
#endif

// Springs

#ifdef ENABLE_SPRINGS
    unsigned char springs_on;           // Springs are ON, level-wide setting.
#endif

// Shaker

#ifdef ENABLE_SHAKER
    unsigned char shaker_ct;            // If != 0, shake the screen & decrement.
#endif

// Collectible map tiles

#ifdef ENABLE_TILE_GET
    #ifdef PERSISTENT_TILE_GET
        #ifdef MAP_SCROLL_VERTICAL
            // Scroller: every room's bits in RAM (the window decodes rooms
            // while the player is in another one). tile_got = the room n_pant.
            unsigned char tg_all [MAP_SIZE * 24];
            #define tile_got (tg_all + (n_pant << 4) + (n_pant << 3))
        #else
        unsigned char tile_got [24];        // Buffer for current screen
        #endif
    #endif
#endif

unsigned char frame_skipped;	// SMS: the last frame was skipped (NTSC speed fix)

#ifdef LEVEL_TMAPS_RAM
	unsigned char tmaps_ram [LEVEL_TMAPS_RAM];	// SMS: this level's metatiles
#endif

#include "my/extra_vars.h"              // Custom extra variables
