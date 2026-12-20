# ASHFALL — City Geography, Map & Interior Classifications (V2.2)

> **Source Document:** `docs/ASHFALLFinalMasterProductionBible (1).pdf` (Part II — Official City Map, Geography & Interior Classifications, pages 8–12; plus Part VIII Open-World Designer specifications, page 52).

---

## Part II — Official City Map, Geography & Interior Classifications

`[CONFIRMED CANON]` The approved Ashfall city map (`assets/maps/official_ashfall_city_map.jpg`, Figure 1 in the Master Production Bible) is a fixed canon reference. **Eastern coastline, no river, no circular ring highway**, and all nine districts remain permanently locked in their established positions.

### ASHFALL — City Geography Specification (V2.2)

- **Fixed Map:** `assets/maps/official_ashfall_city_map.jpg` (eastern coastline, **no river**, **no circular ring highway**).
- **9 Districts:**
  - **Downtown** (central)
  - **Old Ashfall** (west-central)
  - **Residential District** (west)
  - **Krish's Estate** (northwest inland forest)
  - **Industrial District** (north)
  - **Commercial Port** (northeast coast)
  - **Beach** (east/southeast)
  - **Hospital** (south)
  - **Airport** (southwest)
- **Interior Accessibility Tags:**
  - `ACCESSIBLE`: Downtown Café (Ch. 1), Arjun's Home (Ch. 14/19), Ashfall Hospital lobby.
  - `MISSION_ONLY`: Sio's Manor (Ch. 2), Bill's Flat (Ch. 6), Old Ashfall Orphanage (Ch. 8), Hospital ER/Surgical Wing (Ch. 7/15–17), Airport Hangar (Ch. 18), Krish's Estate Parlor (Ch. 20).
  - `LOCKED_UNTIL_CHAPTER`: Commercial Port Holding Facility (Ch. 18–20), Downtown Courthouse Archive (Ch. 10).
  - `SCENERY`: Background residential/commercial exteriors rendered via parallax BG1/BG2.

### Gameplay-Geography District Directory

| District | Position | Visual Identity | Key Buildings & Interiors | Chapters | Conspiracy Role |
|---|---|---|---|---|---|
| **Downtown** | Central | Modern mid-rise civic & commercial core, Central Plaza | Modern Café (outside plaza), Civic Hall, Police Precinct `[PROPOSED]` | Ch. 1, 5, 7, 10, 12, 15 | Public facade of Krish's `"rebuilt justice."` |
| **Old Ashfall** | West-central | Aging brick tenements, narrow alleys, historic institutions | Bill's Residence, Coastal Orphanage `[CONFIRMED]` | Ch. 6, 8, 12, 13 | Source of stolen dockets and orphanage disappearances. |
| **Residential District** | West | Quiet tree-lined homes, neighborhood streets | Arjun's Home (Investigation Board), Sio's Manor `[PROPOSED]`, Meera's Flat | Ch. 2, 9, 11, 14, 19 | Personal anchors and Arjun's evidence hub. |
| **Krish's Estate** | Northwest inland | Elevated forest-ringed mansion overlooking city | Krish's Mansion (study, parlor, driveway) | Ch. 20 | Seat of Krish's private control; final confrontation. |
| **Industrial District** | North | Warehouses, fabrication yards, freight lots | Industrial Alley, Union Hall `[PROPOSED]` | Ch. 4 | Site of Ch. 4 dockworker murder & misdirection. |
| **Commercial Port** | Northeast coast | Container yards, cranes, customs docks | Commercial Port Chase Corridor (Ch. 7), Hidden Holding Facility (Ch. 18–20) | Ch. 4, 7, 18, 20 | Regional narcotics & trafficking transit corridor. |
| **Beach** | East / southeast | Sandy shore, coastal boardwalk, promenade | Beach Crash Site (Ch. 3), Coastal Promenade (Ch. 11) | Ch. 3, 11 | Plane crash site (John's ex-wife) & Ch. 11 date. |
| **Hospital** | South | Modern medical complex with helipad & ER wing | Ashfall General Hospital (ER, Surgical Wing, Records) | Ch. 9, 15, 16, 17 | Rani's workplace; Kiran's surgery; Ch. 16 siege. |
| **Airport** | Southwest | Regional runway, charter hangars, perimeter fence | Charter Hangars & Perimeter Road (Leona's base) | Ch. 18 | Leona's secret Messenger confession. |

---

### 3. Road-Connection Matrix

`[CONFIRMED CANON]` Road hierarchy uses major avenues, secondary streets, neighborhood lanes, and an eastern coastal road. **No circular ring highway exists.**

| Route ID | Origin District | Destination District | Road Class | Gameplay & Story Usage |
|---|---|---|---|---|
| `RD-01` | Commercial Port | Downtown | Major Avenue | Smuggling transit; Ch. 7 CCTV pursuit route. |
| `RD-02` | Industrial District | Downtown | Major Avenue | Ch. 4 dockworker case commute. |
| `RD-03` | Downtown | Beach | Major Avenue | Ch. 3 trip with Kiran/Varun; Ch. 11 evening promenade. |
| `RD-04` | Beach | Commercial Port | Coastal Road | Scenic shoreline link connecting east coast zones. |
| `RD-05` | Airport | Hospital | Major Avenue | Southern corridor; Ch. 18 approach from south. |
| `RD-06` | Residential District | Old Ashfall | Secondary Street | Everyday transit between Arjun's home and Old Ashfall cases. |
| `RD-07` | Old Ashfall | Downtown | Major Avenue | Precinct commute; Ch. 6–8 investigation loop. |
| `RD-08` | Downtown | Krish's Estate | Forested Main Road | Single elevated approach for Ch. 20 finale. |
| `RD-09` | Downtown | Hospital | Major Avenue | Ch. 15 high-stakes motorcycle escape after road ambush. |

---

### 4. Landmark & Interior Directory

| Landmark | District | Interior Playable? | Canon Status | Primary Chapters |
|---|---|---|---|---|
| **Single-Floor Modern Café** | Downtown (pedestrian street near Central Plaza) | Yes (7 areas) | `[CONFIRMED CANON]` | Ch. 1 |
| **Central Plaza** | Downtown | Exterior only | `[CONFIRMED CANON]` | Ch. 1, 5 |
| **Downtown Civic Hall** | Downtown | Yes | `[PROPOSED LOCATION]` | Ch. 5 |
| **Downtown Police Precinct** | Downtown | Yes | `[PROPOSED LOCATION]` | Ch. 10, 12 |
| **Sio's Family Manor** | Residential District | Yes (2 floors) | `[PROPOSED LOCATION]` | Ch. 2 |
| **Arjun's Home & Investigation Board** | Residential District | Yes | `[CONFIRMED CANON]` | Ch. 14, 19 |
| **Industrial Alley & Union Yard** | Industrial District | Exterior + shed | `[PROPOSED LOCATION]` | Ch. 4 |
| **Bill's Apartment** | Old Ashfall | Yes | `[PROPOSED LOCATION]` | Ch. 6 |
| **Old Ashfall Coastal Orphanage** | Old Ashfall | Yes | `[CONFIRMED CANON]` | Ch. 8 |
| **Commercial Port Chase Corridor** | Commercial Port | Yes | `[CONFIRMED CANON — LOCKED]` | Ch. 7 |
| **Port Holding Facility** | Commercial Port | Narrative/Cutscene | `[PROPOSED LOCATION]` | Ch. 18, 20 |
| **Ashfall General Hospital** | Hospital | Yes (ER & Wing) | `[CONFIRMED CANON]` | Ch. 9, 15, 16, 17 |
| **Airport Charter Hangars** | Airport | Exterior + Hangar | `[PROPOSED LOCATION]` | Ch. 18 |
| **Krish's Estate Mansion** | Krish's Estate | Yes (Parlor/Study) | `[CONFIRMED CANON]` | Ch. 20 |

---

### 5. World Atmosphere & Navigation Overlay Specification

`[NEW PRODUCTION DETAIL]`

- **Weather & Lighting Palette:** Overcast coastal mist and rain for key investigations (Ch. 1 rain clue, Ch. 15 ambush), warm golden-hour lighting for character breathers (Ch. 3 Beach, Ch. 11 Promenade), and stark sodium-lit night scenes for Act III tension (Ch. 16 Hospital, Ch. 18 Airport, Ch. 20 Estate).
- **Audio Identity:** Gull and surf ambience at Beach/Port; low diesel hum and cranes in Industrial/Port; distant traffic and café murmur in Downtown; wind through pines and eerie silence at Krish's Estate.
- **Navigation Overlay Proposal:** In-game map mirrors Figure 1 directly using clickable district pins, active case markers (amber), optional witness markers (blue), and fast-travel unlocked after visiting each district along its canonical road links.

---

### Open-World Designer Implementation Rules (from Part VIII)

- **Locked Map Rule:** Strictly preserve `assets/maps/official_ashfall_city_map.jpg` — eastern coastline, no river, no circular ring highway, and all 9 district positions unchanged.
- **Seamless Streaming:** Partition the city into compact 16x16-tile (128x128 px) streaming chunks loaded dynamically into a 32x32 VRAM screenblock ring buffer so district transitions have zero loading screens.
- **Interior Classification:** Every building is tagged `ACCESSIBLE`, `MISSION_ONLY`, `SCENERY`, or `LOCKED_UNTIL_CHAPTER`.
- **Constraints:** Never relocate a district for technical convenience; never place Kiran and Varun in two locations simultaneously during Chapter 20.
