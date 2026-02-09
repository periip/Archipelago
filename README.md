# Team07
## Proposal
[Link to proposal](doc/proposal.pdf)

## Game

Team Name: High Seas

Game Name: Archipelago

| Team Members  |  
| ------------- | 
| Perry Huang (`puree32`)   |
| Gurmandeep Bal (`gurman04`) |
| Yik Fung Cheung (`yfcheung`) |
| Blake Tian (`person20`) |
| Peyton Belchetz (`belchetz`) |
| Jeanette Hu (`hu0622`) |

### Concept and setting

Archipelago is a Survival/Exploration game which takes place in an archipelago of islands, each with a different biome. The player sets out to find out what’s contained within a chest on the island they shipwrecked on. The keys are scattered across the islands: the snow island, the jungle island, and the desert island.

### Controls

| Key  | Control |  
| ------------- | ------------- |    
| W  | Move up | 
| A  | Move Left | 
| S  | Move Down | 
| D  | Move Right | 
| E  | Interact | 
| I  | Open/Close Inventory menu| 
| C  | Open/Close Crafting menu |

| Mouse  | Control |  
| ------------- | ------------- |  
| Left click  | Attack | 

## Milestone 1

### Milestone Goals
#### Exploration on Main Island
- Players can explore on the island and collect resources.
#### Crafting
- The resources players collected can be turned into tools, which help them explore the island further.
#### Fighting Against Mobs
- Players will be attacked by mobs, which they have to attack back to prevent death.

### Milestone Required Elements
#### Textured Geometry
- Rendered twigs, rocks and trees (our own assets).
#### 2D Transformation
- The player position, rotation and scale is passed to the render system and the system will craft a model matrix based on these information.
- A tween animation which moves upwards and scales up, which uses 2D transformation as well.
#### Key-frame/state interpolation
- Upon collected a resource, a tween animation of the resource will move upward, scales up, and reduce opacity, which indicates that the player has picked up that resource

#### Milestone Screenshots
![in-game](/assets/screenshots/ScreenshotM1.png)
The player moves around with WASD, collecting resources including twigs, pebbles, scattered around the map.


![Crafting Menu](/assets/screenshots/ScreenshotM1Craft.png)
The player can open the Crafting Menu window by pressing the key C, and click the "Craft" button under the to-be-crafted item if there is enough resources collected.
