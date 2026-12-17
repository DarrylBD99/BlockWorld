# BlockWorld
##### Totally not a Minecraft Clone :)
[![Demo Video](https://img.youtube.com/vi/780EJ09n_FY/0.jpg)](https://youtu.be/780EJ09n_FY)
## Controls

|     Key      |        Action         |
| :----------: | :-------------------: |
|   W A S D    |       Movement        |
|    Space     |         Jump          |
|  Left Click  | Break Block / Hit Pig |
| Right Click  |      Place Block      |
| Scroll Wheel | Select Different Item |
|      Q       |      Debug Text       |
## Todo
- [x] Chunk System
	- [x] Generate 32x256x32 Chunk
	- [x] Generate Terrain Based on Perlin Noise
	- [x] Remove Faces not visible
	- [x] Multithreading
	- [x] Chunk Unloading to Cache
	- [x] Chunk Unloading to Disk
- [ ] Blocks
	- [x] Solid Blocks
	- [x] Transparent Blocks (Glass)
	- [ ] Slabs
	- [ ] Stairs
- [x] Collision System
	- [x] Create Physics Body
	- [x] Only detect world collision based on chunk position
	- [x] Add Gravity
	- [ ] Entity to Entity Collision (Wanted to make pushing behavior)
- [x] Player
	- [x] Movement
	- [x] Break Block
	- [x] Place Block
- [x] Pigs
	- [x] Spawning
	- [x] Animation
	- [x] Simple Wander AI
	- [x] Hit
- [ ] UI (One look at Direct2D and I already wanna give up)
	- [ ] Main Menu
	- [ ] Hotbar
	- [ ] Inventory
	- [x] Crosshair
- [x] Graphics Stuff
	- [x] Simple Skybox
	- [x] Instanced Clouds
	- [x] Normal Maps
	- [x] Drop Shadow
- [ ] Misc
	- [x] Block Indicator
	- [x] Hit Flast
	- [x] FPS Counter
	- [x] Memory Counter
	- [x] Demo Video
	- [ ] Frustrum Culling
	- [ ] Save and Load System
	- [ ] Surface Feature Generation
	- [ ] Seeded World Generation
## Benchmark
Tested on Dell XPS 14 9440
Memory Usage (MB):
- Average: 907
- Min: 461
- Max: 1126

FPS:
- Average: 112
- Min: 68
- Max: 134
