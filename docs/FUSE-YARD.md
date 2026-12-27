# Fuse Yard design

Fuse Yard is a fast tile-based arena game for the 240 × 135 TFT. A match has five rounds and one score per seat. A survivor wins a round. The highest match score wins, with a shared win on a tie. Solo matches use two CPU opponents. Wireless matches support two to five people. The host starts after the lobby is ready and can start a rematch from the results screen.

Use the D-pad to move, A to drop a charge, and B to send a charge rolling along a track after collecting a rail token. Hold B to leave a game. Crates conceal range upgrades, capacity upgrades, and rail tokens. A charge flashes close to detonation. The blast propagates along tile rows and columns, stops at walls or after breaking a crate, and can trigger other charges. Freight runs through a marked row, with a visible warning and a brief period when it blocks tiles. The last part of an unfinished round brings in the yard perimeter to prevent stalemates.

An arena fills the left 180 × 108 pixels. A sidebar shows the round and the roster by number and color. CPU opponents weigh escape space before dropping charges and steer away from imminent blasts. Match results are separate from the saved solo high score. A power cycle returns to the arcade.

The design uses fixed-tick rules, procedural tile graphics in RGB565, and bounded arrays for players, charges, and fire. Wireless sends the host's arena state in one existing room packet. Guests resend input counters so a lost packet does not lose a placement. Regular snapshots recover state after a short disconnect. Compile the game into TFT Arcade and Standard while preserving the full emulator edition's flash space.

A playable first release must clear these checks: escapeable starts for five seats, CPU choices under pressure, freight warnings and collisions, placement and chain reactions, deterministic solo rounds, valid round scoring and rematches, and two- to five-seat wireless sessions with duplicate packets, stalls, and recovery. Verify the display path and record whether handheld and radio testing were possible.
