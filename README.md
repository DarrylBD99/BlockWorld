# BlockMine
##### Totally not a Minecraft Clone :)
## Controls

|     Key      |        Action         |
| :----------: | :-------------------: |
|   W A S D    |       Movement        |
|    Space     |         Jump          |
|  Left Click  |      Break Block      |
| Right Click  |      Place Block      |
| Scroll Wheel | Select Different Item |
## Todo
- [x] Chunk System
	- [x] Generate 32x256x32 Chunk
	- [x] Generate Terrain Based on Perlin Noise
	- [x] Remove Faces not visible
	- [x] Multithreading
	- [ ] Chunk Unloading
- [ ] Blocks
	- [x] Solid Blocks
	- [ ] Transparent Blocks (Glass)
	- [ ] Slabs
	- [ ] Stairs
- [ ] Collision System
	- [x] Create Physics Body
	- [x] Only detect world collision based on chunk position
	- [x] Add Gravity
	- [ ] ~~Entity to Entity Collision~~ (It will lag a lot if using brute force, which is the only method I know)
- [ ] Player
	- [x] Movement
	- [x] Break Block
	- [ ] Place Block
	- [ ] Inventory
- [ ] Pigs
	- [ ] Spawning
	- [ ] Animation
- [ ] UI
	- [ ] Main Menu
	- [ ] Hotbar
	- [ ] Inventory
	- [ ] Crosshair