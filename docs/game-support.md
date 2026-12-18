# Game support and research

Reviewed 2026-12-18 · 9XD development tracker

This register covers local study samples, including unidentified containers. Each row describes a specific test scope. Check the release notes before relying on a feature in a downloaded build.

**Tested** means the named sample was reviewed in the viewer. **Partial** means a reader handles part of the format. **Development** marks local work awaiting release. **Research** means evidence or a separate experiment exists. **Blocked** means the available input needs another step first. **Unknown** means no verified finding yet. File counts include variants and duplicates.

| Game or sample | Status | Input | Geometry and materials | Motion and routes | Next check |
|---|---|---|---|---|---|
| Assetto Corsa EVO | Development | BMW M4 CSL actor and meshes | Full car, glass and advanced engine maps tested in GLB and FBX | Car timeline tested, 84 route files and 18 track clips found | Bind the Nürburgring gate, then the wind turbine |
| Assetto Corsa | Research | Track AI v7 | 201 point lists read offline, 8 other files unresolved | SRP train KSANIM | Compare Monza lanes with the road and resolve train nodes |
| Auto Modellista | Partial | Stage and car samples | Stage placement and vehicle topology need checks | Unknown | Compare placed sections against a complete lap |
| Blur | Partial | Levelstream and Levelrender, vehicles | Haruna geometry and material links, some mirrored UVs reported | Cycle files and route tags found | Check signs and trees, then bind a digger cycle |
| D1 Grand Prix | Partial | PS2 BIN and D1 | RenderWare geometry with primary TXD | Unknown | Check secondary layers on a second vehicle |
| Dacia AR | Blocked | Container sample | Compression unresolved | Unknown | Identify the archive header |
| Digimon World | Research | PS1 sample | Sample is a bitmap, no mesh demonstrated | Unknown | Obtain a model sample |
| Driveclub | Research | Study sample | No verified mesh path recorded | Unknown | Identify container and platform revision |
| Fast and the Furious, The (PS2) | Partial | Track packets | Stage geometry and shared texture lookup | Unknown | Validate missing surfaces across sections |
| Fast and the Furious, The (Xbox) | Partial | Unreleased build | Vehicle and static stage geometry, selected textures | Unknown | Compare another build and shared banks |
| Forza Motorsport | Tested | Xbox cars and tracks | Autocross and Tokyo, check Vancouver warnings | AudioSpline and model splines found | Separate sound curves from driving paths |
| GOTHPOK sample | Research | Container only | No separate game attribution | Unknown | Match to a known PGR edition |
| Gran Tour PS4 sample | Research | CrCh chunks | Title and chunk layout unconfirmed | Unknown | Check chunk offsets and vertex declarations |
| Gran Turismo 4 | Blocked | PS2 volume | Packed data unresolved | Unknown | Locate a readable model block |
| Gran Turismo 6 | Partial | PACB and MDL3 course data | Course geometry path, material coverage unverified | 175 GCam files found | Test camera coordinates against one course |
| Group S Challenge | Development | Xbox Shibuya and Aristo | Paint, optics and secondary shading tested locally | 21 course MOT files found | Compare Shibuya forward and reverse variants |
| Import Tuner Challenge | Partial | Xbox 360 SDB and XMD | Geometry reader, external texture coverage varies | Unknown | Verify XPR2 bank links |
| Initial D Special Stage | Tested | PS2 Akagi AFS | Stage geometry and texture layout checked | Unknown | Repeat on a different stage |
| Initial D Street Stage | Partial | PSP GMO | Geometry reader, image binding incomplete | Unknown | Validate GIM textures |
| Initial D Zero | Research | Arcade resources | No validated course reader recorded | UI animation names found | Separate UI and world assets |
| Kaido Racer | Research | Unpacked Genki samples | Folder offsets need provenance | Unknown | Identify edition and match its topology profile |
| Metropolis Street Racer Alpha | Tested | Dreamcast vehicles and tracks | Both checked on alpha samples | ROUTES.INI and PTS found | Distinguish minimap coordinates from world space |
| Metropolis Street Racer retail | Partial | Dreamcast tracks | Selected tracks, vehicle path incomplete | Unknown | Validate retail car layout separately |
| Microsoft Flight Simulator 2020 | Research | Package sample | No dedicated import recorded | Unknown | Identify accessible glTF assets |
| Midnight Club Los Angeles | Blocked | RAGE resources | Packed sample unresolved | Unknown | Identify resource boundaries |
| Natsuiro sample | Research | Study folder | No verified model path recorded | Unknown | Confirm title and platform |
| Need for Speed Most Wanted | Partial | PC GEOMETRY.BIN | Solid geometry, texture links incomplete | Unknown | Verify TPK mapping |
| Need for Speed Underground 2 | Partial | PC cars and track BIN | Placed geometry, partial texture linkage | 226 Routes files found, 222 over 8 bytes | Compare RoutesAll with one event |
| Need for Speed Underground | Research | PC sample | No independent validation recorded | Unknown | Compare chunk structure with Underground 2 |
| Need for Speed, Chinese sample | Research | Study folder | Edition unconfirmed | Unknown | Identify package signatures |
| Need for Speed, PSP sample | Research | 240SX GEOMETRY.BIN | Different layout from PC | Unknown | Check vertex and index offsets |
| Overdrive City sample | Research | BDAE candidate | Game identity needs confirmation | Unknown | Check quantized geometry |
| Project CARS 2 | Blocked | BFF packages | No verified unpacked sample | Unknown | Find a readable model |
| Project CARS 3 | Blocked | BFF packages | No verified unpacked sample | Unknown | Check revision against Project CARS 2 |
| Project Gotham Racing 2 | Tested | Xbox vehicles and Barcelona | Track UVs confirmed, apparent bridge was a wire | Routes.ini lists events | Locate the underlying spatial paths |
| Project Gotham Racing 3 | Partial | Xbox 360 cars and Tokyo | Large scene loads, texture coverage varies | Unknown | Check mirrored signage and remaining texture links |
| Project Gotham Racing 4 | Partial | Xbox 360 cars and tracks | Shared reader, separate coverage unverified | Unknown | Validate an independent course and vehicle |
| Project Gotham Racing | Tested | Xbox vehicles and tracks | Both confirmed with correct source files | GOTHPOK Routes.Pts and Ini found | Compare route dimensions with MSR |
| R-Racing sample | Research | R-Racing folder | Game identity and format need confirmation | Unknown | Identify the sample before assigning a reader |
| R-Tuned | Partial | FARC and course resources | Stage geometry and material work | STGHKN A3DA cameras and effects found | Resolve external object references |
| Racing Battle C1 Grand Prix | Partial | PS2 Genki | Separate C1 face rules, texture gaps | Unknown | Compare Nikko against captured frames |
| RayCity | Partial | SCE vehicles and F1 cells | Map textures and vehicle parts, completeness varies | Unknown | Recheck Rockstar and Zencoupe II |
| Ridge Racer | Research | PSP vhcl and modl | Chunks identified | Unknown | Validate GPU vertex layout |
| Street Supremacy | Partial | PSP GMO | Geometry path, incomplete image links | Unknown | Check material ordering and GIM |
| Super Trucks Racing | Partial | PS2 MIX and SLI | Track geometry and TXD, alpha varies | Unknown | Check Barcelona building transparency |
| The Crew 2 | Research | HSEM | No validated scene path | Unknown | Identify a small independent model |
| Tokyo Xtreme Racer 2 | Research | Dreamcast | No validated native path recorded | Unknown | Compare samples with reference scripts |
| Tokyo Xtreme Racer 3 | Partial | PS2 NFC | Vehicle and track geometry, bank matching issues | Unknown | Recheck wheel and weather bank selection |
| Tokyo Xtreme Racer Drift 2 | Partial | PS2 Genki v1 | Dedicated face skip rules | Unknown | Compare March and Hakone against captures |
| Tokyo Xtreme Racer Drift | Partial | PS2 Genki | Strip profile and Alto Works reference | Unknown | Validate Hakone texture provenance |
| Tokyo Xtreme Racer Zero | Partial | PS2 Genki | Strip geometry, texture coverage varies | Unknown | Compare captured car materials |
| Unidentified sample | Research | Unknown folder | No title assigned | Unknown | Identify headers and compare with existing profiles |
| Wangan Midnight Maximum Tune | Blocked | Arcade sample | Packed data unresolved | Unknown | Identify readable resources |
| Wangan Midnight PS2 | Partial | 0IV | Track sample and material research | Unknown | Verify height and global versus local textures |
| Wangan Midnight PS3 | Partial | XMD, XTD and X3D | Geometry path, external textures incomplete | Unknown | Resolve texture dictionaries |

## How to update this register

Update the matching row and review date alongside each reader change. Record the sample, observed result and remaining check in the coordination plan. Keep one row per platform or incompatible edition. Count a route as playable only after checking world alignment and timing. A file name alone does not establish playback.

The desktop build embeds this table in Help → Game Support. GitHub displays the current branch copy. Rebuild the app to refresh its offline copy.
