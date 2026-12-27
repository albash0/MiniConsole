# Redline Relay design

Redline Relay is a solo horizontal platformer about crossing a collapsing rail network. Success comes from maintaining speed through jumps, slides, and grapple pulls. A surge closes in from the left, and alternate elevated routes reward accurate jumps. Quick checkpoint retries make routes learnable.

Left and Right set direction, A jumps, Down slides beneath low overhead barriers, and B pulls toward a marked anchor above and ahead. Holding jump allows a higher arc. The grapple helps cross long gaps and feeds speed into the landing. Checkpoints have a clear marker and reset the surge to a fair distance behind the player. Falling, hitting an obstacle, or being caught costs a retry. Up opens the pause screen.

The campaign starts with three distinct districts. Six stages in each district introduce and then combine mechanics. Stage selection unlocks a stage after clearing its predecessor. Completion and personal best times persist, and optional bronze, silver, and gold targets make earlier stages worth revisiting. The final district combines the tightest speed checks with multiple routes. Level data and district palettes are separate so new stages can be added without touching physics or flash save layout.

The 240 × 135 playfield uses a side camera with look-ahead and a fixed HUD for distance to the surge, time, and current stage. Obstacles and anchor markers have high-contrast silhouettes. Artwork is drawn using native canvas primitives. A 60 Hz fixed-point simulation, 24-section stage descriptors, and a 38-byte save record keep the game small enough for the TFT Arcade and Standard builds.

A playable release must permit a complete campaign from a fresh save, with no forced damage at checkpoints, valid grapples across long gaps, slide openings that can be read at speed, fast restart, persistent stage times, and multiple route techniques. Automated replays verify physics and completion and a simulated TFT test verifies the menus and each game state. Any physical playtest limitations go in the release notes.
