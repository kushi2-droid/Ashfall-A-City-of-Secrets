# Roadmap

| # | Milestone | Done when |
|---|---|---|
| 1 | City layout: coloured district blocks and coast, from `docs/ashfall_map.png` | All nine districts are placed and match the map |
| 2 | Capsule Arjun and high angled follow camera | You can walk the layout and the scale feels right |
| 3 | Downtown roads | The plaza and its streets are walkable |
| 4 | Downtown buildings and the cafe (grey boxes) | The cafe can be entered |
| 5 | A few NPCs | They walk set routes without getting stuck |
| 6 | One car and one motorcycle | Both drive and collide reliably |
| 7 | Real character models and animation | Capsules are replaced |
| 8 | Chapter 1 playable | Start to "Gotcha." in a web build |
| 9 | Other districts and chapters, as the story needs | One chapter at a time |

Make a test web build at milestones 2, 4 and 6, not only at the end.

## Scale
The map's scale bar implies a city about 7.8 km by 5.2 km. That is too big for one developer.
Start at one third (about 2.6 km by 1.7 km) and adjust after milestone 2.

## District centres at one-third scale (Unity units = metres, x east, z north, origin at map centre)
These are approximate, read from the map labels.

| District | x | z |
|---|---|---|
| Downtown (plaza) | 155 | 60 |
| Old Ashfall | -355 | 165 |
| Residential | -745 | -5 |
| Krish's Estate | -495 | 500 |
| Industrial | 125 | 660 |
| Commercial Port | 780 | 540 |
| Beach | 790 | -65 |
| Airport | -710 | -435 |
| Hospital | 205 | -550 |
