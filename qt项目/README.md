# DungeonGame

Current version: v1.1 Combat & Visual Polish

DungeonGame is an original 2D side-scrolling action ARPG prototype built with Qt Widgets, QWidget, and QPainter. It keeps the project lightweight and uses embedded PNG effects plus QPainter fallback drawing.

## v1.1 Combat & Visual Polish

This version focuses on animation, combat readability, hit feedback, and presentation polish while preserving the existing gameplay systems.

New polish includes:

- Player state animation for idle, run, jump, fall, attack, dash, hurt, and dead states
- Distinct three-hit combo slash visuals
- Reworked large Arc Slash skill effect
- New U Star Rift skill
- Dash trail and speed-line effects
- Perfect Dodge flash and feedback
- Boss skill effects and clearer Phase 2 presentation
- Pulsing warning areas for enemy and Boss attacks
- Hit sparks, Break feedback, and improved floating text colors
- Lightweight screen shake and screen flash
- Parallax-style stage backgrounds
- Animated portal glow
- Pickup glow and Level Up burst effects

## Controls

- A / D: Move
- W / Space: Jump / Double Jump
- J: Combo attack
- K: Arc Slash
- L: Dash Break / Dodge
- U: Star Rift
- P: Pause
- R: Retry or restart on result screens
- M: Return to main menu on result screens

## Current Gameplay

- Three continuous stages
- Distinct stage themes: Forgotten Forest, Crystal Cave, Dark Fortress
- Smooth side-scrolling movement with jump, double jump, coyote time, and jump buffer
- Three-hit melee combo
- Skill attacks and dash dodge
- Perfect Dodge MP reward
- Enemy skills with startup, active, and recovery windows
- Probabilistic stun and Break combat windows
- Boss fights with Phase 2 behavior
- HP / MP / EXP / skill cooldown UI
- Pickups, level growth, gold, score, Game Over, Stage Clear, and Victory

## Technical Highlights

- Qt Widgets + QWidget + QPainter only
- Embedded PNG effects with QPainter fallback drawing
- Lightweight Effect system using life / maxLife progress
- State-machine-driven player and enemy animation
- Hitbox and visual effect separation
- Layered drawing with camera coordinate conversion
- Smooth camera follow and parallax background drawing
- Layered UI, combat logs, center prompts, and result screens

## Build

Open the project with Qt Creator or build the CMake project from the configured Qt environment.

The current project has been verified with the existing Desktop Qt 6.7.0 MinGW Debug build directory.
