# From the observation window to the ice

Past Perihelion development conversations · ZKD-YXQG and OpenAI GPT (Codex) · [CC BY 4.0](../../LICENSES/)

[中文原文](README.md) · [Chinese source records](conversation.jsonl) · [Current controls and missions](../../unreal/Controls.en.txt)

This is an English rendering of the public, redacted selection in development order. Related requests have been combined for privacy. Replies are excerpted by topic. From 0.0.5 onward, some exchanges summarize actual development results. Account and device details, private paths, unrelated work, tool logs, repeated prompts and attachments are omitted. The original session backups are private.

Earlier ideas remain where they first appeared. The first meeting moved from Chapter 3 to Chapter 2, and radio contact was later delayed until power returned. The Chinese JSONL has one topic per line. `version` identifies the development stage and `author` and `codex` contain each side's contributions.

| Stage | Topics |
| --- | --- |
| 0.0.1 | 01–05 · Crash, EVA and ice |
| 0.0.2 | 06–10 · Music and the gas giant |
| 0.0.3 | 11–14 · Roles, accident and fracture |
| 0.0.4 | 15–19 · Companions, film and platforms |
| 0.0.5 | 20–23 · Corridor, repairs, opening and port |
| 0.0.6 | 24 · Bound for Eos |
| 0.0.7 | 25–33 · AI perspective, prism, ice, spare rack, picture and sound revisions, tablet testing and playtest feedback |
| 0.0.8 | 34–40 · Service rover, watch authority, orbital assembly and model inspection |
| 0.0.9 | 41–44 · Local preview, assembly, perception, signal loss and surveys |
| 0.1.0 | 45–47 · Assembly, checks and the wake pulse |

## 01 · Waking from stasis

**Creator**

I've taken the project a little further and open-sourced it on GitHub. Take a look, fix what needs attention and prepare the 0.0.1 test build. Rebuild the game in Unreal and use Blender for the models. I imagine someone waking from stasis in a crashed starship. Something like a supernova caused severe system failures. Almost everyone died in the crash. The two male leads and the female lead survived. Let the player choose whether the first man or the woman wakes first.

I'd like the first face-to-face meeting in Chapter 3. The other lead can encourage the player over the radio or another link. They're trapped in separate spaces in Chapters 1 and 2. Repairs finally let them reach one another. Half the ship is buried on a moon of a gas giant. Most of the structure is gone, but local resources should support repairs. Leave the web version for another time. Missing textures can come from a local model.

**Codex**

The Blender cryopod is ready for integration into Unreal. The prologue will have two people helping each other through a sealed partition. In this iteration you must answer the radio before the door interlock releases.

The wall and deck textures are in. Yellow corner markings help with orientation. The pod, walls and floor display properly, but the gas giant's bands looked like floating strips of light. I rebuilt them as a continuous spherical mesh and archived the code and art projects separately.

Only the start of Chapter 1 is playable. Both routes share a room layout. Radio dialogue is subtitled. Character models, voice-over and mining are unfinished.

## 02 · Ice beyond the observation window

**Creator**

Look at the terrain in [Deep Space](https://github.com/Eray114514/Deep-Space). This world happens to resemble Earth, but it's farther from its star, with much more extreme cold. Only the equator is reasonably habitable. I want precise models, convincing metal, reflected light and a realistic finish. Consider AI textures, better image models and open art from the web or the Unreal community. The ship needs more detail. Use Blender where it helps.

**Codex**

I'll prioritize the pod, nearby metal surfaces and the ice beyond the glass. I can compare changes from the same in-game camera. I'll build the terrain and ridges procedurally and use CC0 material from Poly Haven in the foreground. Reflections were disabled and the walls only had base color.

The continuous mesh now carries snowdrifts and exposed rock with ridges in the distance. In the first captures, seams and scratches came through in the metal but the ridge blocked the planet and the unlit side was too dark. Snow and rock still met along triangle edges, so I blended them by slope and added distant haze.

This pass rebuilt the interior, equipment, metals and surface. I revised warm and cool lighting, wall supports and floor guide lights. Deep Space informed the procedural approach. The local ice, ridges and snow-to-rock transition were implemented for this project.

The provisional crash site is 48° N. Local water ice and minerals can support repairs. At this point the terrain is confined to the view through the window. You can't go outside yet, and the detailed hull remains unfinished.

## 03 · The first outer hatch

**Creator**

Model the exterior in Blender and let us explore nearby terrain. The ship crashed. Half its hull should be buried with impact scars and wreckage around it. The skybox gives itself away too easily. The male lead is a programmer and mechanic who can send robots ahead. The other man is a pilot and astronaut who can fly drones manually and later take the repaired ark's controls. The woman is a geologist with some biology training, able to grow crops and prospect for minerals. Let's start there.

**Codex**

I'll check the sky and terrain coverage, wrap the sky around the scene and connect the observation bay to solid ground so you can go outside and return through the same hatch.

The first Blender hull includes engines, nozzle vanes, segmented armor, a broken wing and a bay aligned with the interior. I buried the bow and raised the stern, then added a furrow, snowbanks and a trail of wreckage in the direction of travel.

The first EVA became a short search for the flight recorder. The mechanic can read the maintenance bus. The geologist can infer the direction of impact from mineral traces and ice. Both find a clue from the pilot. The first meeting of the three is still planned for Chapter 3.

The first in-game test covered opening the door, leaving, recovering the recorder and returning. Each lead then gained a field ability. The mechanic's rover moves independently. Q switches back to the operator. The probe reports water ice or iron anomalies according to the local terrain. The mechanic route also passed the rover movement, recall, recovery and return checks.

The main Blender mesh has about 95,000 triangles, triple engines, segmented armor, broken structures, exposed pipes and the torn wing. After repairs, go to the blue-lit outer door to the right of the observation window and press F. The test radius is about 88 m. The robot has a remote view only. Farming and piloting are unavailable and the art still needs polish. The two leads communicate from separate spaces for the first two chapters.

## 04 · Who wakes first?

**Creator**

The ice feels empty. Add rocks and fissures, refine the rover in Blender, expand the playable radius and add particles for blowing snow. The exit makes very little sense. Increase the ship's size if necessary. Make the HUD slightly transparent and show F inside a ring that fills as I hold it. Animate the ship AI waking me. In this plan, let me choose the next survivor in Chapter 2 after basic power is restored. There should be no radio at the start.

Skip tests for this revision, update main on GitHub and release 0.0.1 in several runnable formats such as APK and EXE. Prioritize GitHub.

**Codex**

I'll separate Chapter 1's emergency circuit from Chapter 2's main power. Fixing the first door should never wake a crewmate early.

## 05 · The six-wheel rover

**Creator**

Keep working on the terrain, snow and rover.

**Codex**

Blender produced a six-wheel maintenance robot and reinforced exit. Snow-covered outcrops, ice fissures and windblown particles now fill the terrain. Exploration expands from 88 to 150 m.

The HUD is translucent with a hold-F ring and mobile touch input. The AI wakes you in an animation. You explore alone in Chapter 1 and choose the next person after power returns in Chapter 2. The mechanic drives the robot and the geologist scans minerals.

## 06 · A soundstage that opens with the hatch

**Creator**

Add music and effects. I want a huge sense of space. Straight MIDI playback feels too thin.

**Codex**

I'll shape the music around the cryopod, the first EVA and the return of power. The ice should suddenly feel vast. I'll keep the natural rise and fall of bowed strings and the decay of the piano, with different reverberation indoors and outside.

I wrote three synchronized tracks for a 96-second piece. Inside, you hear low frequencies and piano. Strings and low brass open up on EVA. Choir joins after power returns. Going through the hatch can preserve the musical phrase without restarting.

All three tracks are rendered. Metal footsteps have heel strikes and resonant deck plates. Outside you crush the surface crust. I'll connect these sounds to movement, doors, repairs and revival. Wind follows particle gusts and the robot motor rises in pitch with speed. The 23 audio assets also cover cracking ice, pressure release and mineral scans.

## 07 · Should every cue have a project file?

**Creator**

Should every piece get an FLP? It would simplify editing and more complex arrangements, though it might be unnecessary.

**Codex**

The realism, isolation and cosmic scale of Past Perihelion will call for orchestration, variations and interactive transitions. FL Studio should make those easier. Low strings and brass can convey the weight of the ship. A long reverb and spatial automation can open the soundstage as you step outside.

One melody could run through the game. A few isolated piano notes at awakening, strings at first radio contact and the full orchestra only when the ship flies again. That would give the game a musical memory of its own.

Keep scripts for special effects, batch rendering and dynamic playback. Start with Blue Terminator as an editable FLP master and gradually build the game's production workflow around it.

## 08 · Blue Terminator

**Creator**

Make Blue Terminator our first editable FLP master. Separate the instruments as much as possible and refine the arrangement, especially that expansive first step outside.

**Codex**

I'll narrow the mix before the door opens, then layer low brass, strings and choir. The piano, string desks, brass, choir and percussion will have separate piano rolls and mixer inserts.

The test export confirmed two differently pitched notes and another track entering at three seconds. The full arrangement places the EVA downbeat near the twenty-first second after a brief near-silence.

There are now 21 independent parts. The strings include two violin sections, violas, short bows, cellos and double basses. After comparing levels, I pulled back the right-heavy parts, added a rising harp run and staggered choir entrances, then brought back the opening piano motif at the end. I'll prepare a portable backup with sounds so a move won't break the project.

At 16 seconds the space contracts. At 20 seconds the bass drum lands, the harp rises and lower brass and strings open out, followed by choir. The current instruments combine processed FL samples with synthesis. There's room for more natural orchestral performances. The project can serve as a master for future game music.

## 09 · Giving the player the downbeat

**Creator**

Put the new Blue Terminator into the game. Trigger the climax when the player actually leaves the ship, because everyone spends a different amount of time exploring indoors. Make the transition natural. We can also work on the gas giant's atmosphere.

**Codex**

I'll check the exact airlock crossing and how the planet renders. The cabin cue should loop as long as needed, with reverb carrying across the transition. The original three tracks started together on entering the game, so the player could miss the downbeat. I'll bring the cabin mix down near the door and start the climax only at the ramp exit.

The planet had four colored stripes. I'll add layered bands, vortices, a day-night boundary and atmospheric scattering at the limb. The new score has four sections, a cabin loop, transition ambience, the EVA theme and a power reprise. The EVA cue includes 180 milliseconds of reverse cymbal before the hit.

Cloud data and the dynamic material are in Unreal. In the cabin and on the ramp the climax stayed silent. It started across the threshold. Returning fades the cue and a quick second exit continues the phrase. Storms and atmosphere were visible but nearby clouds looked soft. I'll refine them, test longer indoor stays and check materials and music in the package.

The new score is integrated. This first atmosphere revision uses 4K cloud data, circulation, vortices, a terminator and limb scattering. A real-time shader models the atmosphere. Full planetary fluid dynamics remain outside this implementation.

## 10 · The first dynamic music release

**Creator**

Release 0.0.2 and its accompanying downloads.

**Codex**

All 539 Android asset packages were processed. The gas giant material compiled for Vulkan and OpenGL ES.

## 11 · People on opposite sides of the corridor

**Creator**

For 0.0.3, expand Chapter 1. Waking a different crew member should change the story and what we do. The pilot might fly a drone. Keep the face-to-face meeting behind the corridor repairs in Chapter 2. Improve the interface and add graphics, saves and quit to the menu.

**Codex**

The first meeting moves to Chapter 2. The pilot guides aerial reconnaissance, the mechanic handles remote repairs and the geologist reads mineral layers. Blender produced a four-duct drone and the suit for the meeting. A two-step corridor repair starts at the end of observation. The companion stays out of sight until the last door lifts.

The pilot must survey the broken keel from two altitudes. The geologist must rule out weak salt ice and find a rock core. The mechanic must power the hydraulic circuit with the rover. Loading restores the doors, crew and objectives, recalling remote gear to the player. The main menu, pause menu and mission panel are in the project.

An automated check tried to cross before the door finished opening. I made it wait. That test skipped part of the ice field by teleporting and walked the corridor normally. I'll enable direct switching between Q and E tools, with live signal strength and bearing capacity for the probe.

On the drone route, the second EVA still asked for the recorder you'd already recovered. I'll replace that with the active assignment and keep random rocks and debris clear of the six task sites.

The story now reaches the first meeting in Chapter 2. Radio only becomes available once a companion wakes. There's a live title scene, a translucent pause menu and navigation showing distance, direction and equipment status. The drone and suit retain their editable Blender projects. The companion still has a fixed pose and subtitled dialogue.

## 12 · The accident sequence

**Creator**

The ship still feels small. The exit is too tidy and regular for a crash and things go too smoothly. Start with faults in avoidance radar, automatic navigation and shields. Then show the impact and crash. Give the interface a simpler science fiction look with smaller interaction prompts that scale with the screen. The walking sounds need work.

**Codex**

I'll put impact damage in the way of the first EVA and shrink the UI to leave the scene visible. Footsteps cycled through three samples in a fixed order. They switched to snow as soon as you crossed the door, even on the metal ramp.

I expanded the hull independently, preserving human, doorway and corridor dimensions. Blender produced flight and crashed versions. The ship grew from roughly 89 m to about 230 m. The wall beside the airlock tore away, the canopy folded down and the rails and pipes bent.

The opening now shows missing radar returns, guidance loss, shield power failure, impact and a crash landing before the existing awakening. The interaction ring is smaller but the touch target remains large. The first continuous walk passed through the lock and over the ramp.

A shot review exposed a terrain edge in the dive and a piece of cabin already sitting on the ground before impact. I extended the distant terrain, delayed the wreckage reveal and replaced the overly round rock. The next review confirmed the square edge and premature cabin were gone.

The real-time sequence lasts about 17 seconds and includes the uncontrolled dive onto the ice. The new hull measures 231 m. The outer wall and gangway rail are broken. The smaller ring and task panel have ticks, indicators and dynamic resolution scaling. Eighteen new footsteps cover metal deck, damaged gangway and snow, with varied cadence and pitch. The three routes and hatch traversal passed. At this stage the crash uses authored movement and damaged models, with full fracture simulation still to come.

## 13 · Tilting the whole deck

**Creator**

Introduce physical fracture and build a larger, more convincing ship. A crashed airlock shouldn't be level and intact. Improve the world, wind, particles, lighting and spatial audio. Chapter 1 is too short. Improve the opening as well.

**Codex**

I'll review the tilted escape route, destruction, snow, lighting and spatial audio together in the game, then expand the exploration and repair tasks. Only the shell was tilted. The room, door and ramp still used level coordinates, making the exit look bolted on afterward. I'll tilt the cabin, corridor and interaction points together and remove the intact gangway.

The new ship has habitation, propulsion, radiators and structural rings. The Blender export is about 503 m long. Flight and crash models use one reference frame. The cabin shares the ship's 7.5° pitch and 10.5° roll.

I'm tying the light to the weather. The high shot will move from stars to clouds. Low sunlight will bring out snow ridges and the ship's shadow. Nearby flakes and blowing ground snow will respond to gusts, as will visibility and wind noise. Collision, power panels, valves and navigation now use the tilted coordinates.

The recorder search in Chapter 1 becomes a recovery mission. Find the lost beacon and deal with its power fault. After revival you can still only cooperate by radio until the corridor is repaired in Chapter 2. I added scrapes along the crash path, snow piles and fissures, clearing task sites and key paths for visibility and walking tests.

The opening is now 34 seconds, with engine shutdown, a pilot takeover, bow impact, slide and a close view of the breach. A timeline controls hull attitude. Armor and ice fracture according to contact position, impact speed and piece strength.

A test stalled at the panel after revival. I checked sight lines and collision on the sloping deck. An exterior brace intruded into the cryo bay and blocked the player. I moved it and added a clearance check to the exporter for future armor changes. Blender now holds 11 editable groups including a damaged antenna, converter, shelter, pumps, broken beams and an indoor gear rack.

The player walked up from the ice, through the warped frame and into observation, where the game correctly switched to indoor state. The previous pilot, geologist and mechanic routes passed regression checks. Each companion gets a different approach to the mast for the next test.

In the new captures the panel and door were visible and the field equipment had distinct outlines. A repeating gray-brown texture was still obvious from above. I'll adjust snow cover and relief and check objectives in stronger winds. The pilot passed the additional tasks. I captured the map, tuner and cell controls.

The orbital shot also exposed a mesh boundary. I'll show curved atmosphere and clouds from high up, revealing the actual ice during the low tracking shot. All three expanded routes passed checks for wrong inputs, recovering the cell, allocating power, saving, loading and the Chapter 2 meeting.

I made separate sounds for an air leak, shelter fan, converter and wind across the mast. Placing them on their sources should let you hear the difference as you turn, move away or stand behind a wall. Removing bass briefly after the first impact leaves room for the pilot takeover, but the puncture and ground impact still have similar attacks.

The surface check passed with colder, paler snow and clearer fissure edges and impact marks. Nine positional loops are in the game. Wind moves past the listener. Footsteps alternate left and right. The orbital terrain edge is gone. Clouds now extend under the ship as the rock approaches and the armor fractures.

Continuous walking exposed a dead end behind the shelter console. The return guide pointed straight at the wall. The pilot and geologist routes are now walkable throughout but still short once familiar. I'll add emergency repairs in the drive bay. All three runs covered 689 to 994 m on foot, excluding remote gear. Inside the bay the player will clear a coolant circuit, then send a small rover under a warped partition a person can't pass.

## 14 · Getting home from the drive bay

**Creator**

Release the new version and downloads when it's ready. Use only local models for image generation.

**Codex**

The Blender drive bay is exported. I'll connect its pumps, service path and frozen partition to Chapter 1. In bay 05, open the bypass, break the ice, reset the coupling and start the flywheel in person. The others stay asleep until main power unlocks revival and radio.

The pilot completed the revised continuous route. The rover squeezed under the partition, all 18 ice pieces entered physics simulation and the player could walk through once the panel rose. The geologist also passed. Outside I added segmented thermal tiles, bridge windows, peeling armor and exposed wiring. All three routes passed the sectional tests.

I'm adding snow, scratches and scorch marks to distinguish the impact zone, buried hull and exposed plating. Two independent sources now track the coolant pump and flywheel speed. I'll use the game's own mix to check stereo direction and hatch occlusion.

The exported opening has 34 seconds of picture and stereo sound, aligned across 816 frames. At the same distance of 2.79 m, a cue behind the closed steel hatch measured about 13 dB lower than in the open. All routes ran from waking to meeting in Chapter 2, covering about 792 m, 918 m and 1,096 m on foot, excluding remote travel.

The 503 m Blender ship includes tilted rooms, a broken lock and wreckage. Chaos handles armor, solar wing and ice fracture in real time. The overall trajectory is authored. The 34-second sequence has a revised accident and score. Chapter 1 adds the drive bay, repair puzzles, thermal management, four hidden messages and three companion assignments. All three story routes passed automated playthroughs.

## 15 · After the reunion

**Creator**

Expand Chapter 2 for 0.0.4. Give the companion movement and follow behavior after the meeting. Refine the character in Blender. I'd like more realism in the opening and on the ground, with the atmosphere of a three-minute space film.

**Codex**

Chapter 2 will continue after the meeting. The companion can follow, operate equipment and help at key moments. The film clip is a visual reference only. It won't be included. The previous companion was a single mesh with a fixed invisible collider at its feet.

The reference showed mostly stars for the first half minute, then the ship. It entered an empty corridor at about 1:09 and showed rows of pods around 1:26. I'll design new shots for Ark 07 with the same progression from distance to detail and then crisis.

I'll render the opening offline in Blender to refine metal reflections, glass and interior light. The surface and companion will keep running in real time in Unreal. I'll check lighting and scale on key frames before rendering long takes.

The plan has 16 shots over three minutes. Start with the curve of the moon, pass the engines and plating, then enter the empty cockpit and cryo bay. A sudden lighting change starts the accident, followed by system failures, impact and a forced landing. Close up you can see the nozzle interiors. The silhouette still reads from a distance.

## 16 · Orbit, ice valley and crash landing

**Creator**

Continue and release 0.0.4 with the corresponding downloads when complete.

**Codex**

The first three exterior shots have all 1,008 frames, exactly 42 seconds. The corridor render has begun. The cockpit instruments and cryopod life lights will change in the scene to show the sequence of failures.

Three instruments now go from normal readings to lost echoes, runaway attitude and a dead shield. Emergency lights take over in cryostasis. The camera moves from rows of pods to a frosted lid and cardiac display.

Blender quit while computing multiple hot gas clouds and debris during the impact. I'm isolating that shot while the others render. Shared ridges and ice valleys should match the landing to the landscape outside. Nineteen test times for the repaired shot now show the rock approaching, armor peeling and a solar wing separating.

The quoted terrain measurement refers to total coverage. The walkable area will follow Chapter 2's objectives and return route. The landing and post-crash cameras now share the same valley. One started three meters below the new terrain. I raised it and am addressing noise at the snow plume edges. Next I'll bring the terrain into Unreal and check the companion's footing on the tilted deck and breach.

## 17 · Two people on watch

**Creator**

Continue and release 0.0.4 with the corresponding downloads when complete.

**Codex**

I'll verify the background render and link the life support bay, companion actions and ice field objectives. All 16 shots and 4,320 frames are complete. The three-minute movie is encoding.

I'll focus on Chapter 2 and actual following behavior. Separate glove and boot joints will let the companion bend down, take over equipment, operate valves and step onto slopes. The exported suit has 15 moving joints and about 120,000 triangles.

You need to save the third cryopod from dangerous cooling. The two of you will work on equipment separated by enough distance to give the wait and follow commands a purpose. The missions and two outcomes are in. Stabilize the pod, split up between the upstream and downstream valves, then retrieve a heat exchanger core from the ice.

## 18 · Public release and licenses

**Creator**

Release 0.0.4, try a HarmonyOS build and prepare for store submission. Credit GPT in the README and publish the redacted project conversations. Use MIT for our own code and CC BY 4.0 for original art, music and redacted conversations. Prepare for mainland China, starting with submission materials and local testing.

**Codex**

The follow test showed the companion standing still after the reunion. I fixed the trigger and am rerunning it. The game movie is about 99 MB and the standalone HD version about 448 MB. Both have original stereo music and accident effects.

In-game captures confirmed display, pause, resume and skip in Unreal. Skipping leads to revival. The full three-minute check captured all 16 shots inside the game and continued into awakening at the end.

## 19 · Engine version and HarmonyOS

**Creator**

Should we upgrade to UE 5.9? Do we need to? We could investigate a HarmonyOS port of Unreal.

**Codex**

Keep 5.8 for this iteration. The port is based on 5.8.4. I'll check whether the same project builds directly.

## 20 · The ring in the corridor

**Creator**

Why is there a ring in the corridor? Could that space follow the story more closely?

**Codex**

I replaced it with the pressure door to cryo bay 07. The opening shows it working. Once awake you have to restore the latch's power and equalize pressure yourself.

## 21 · Isolate the fault first

**Creator**

Chapter 1 feels short. I'd like to see the hands move a switch and wire up reserve power. A small puzzle could help.

**Codex**

The panel has just three amps. Isolate the burnt circuit, then find jumpers. The two leads also use different skills in the broken corridor. The mechanic operates a winch and the geologist measures ice wedges.

## 22 · Watching the failure happen

**Creator**

Show radar working first, then developing interference and gradually failing. Use the fast render for now. Tell viewers about the low-resolution render and frame interpolation when it plays.

**Codex**

First the echoes overlap. Guidance then loses lock and the deflector coils drop out one group at a time. The film is rendered shot by shot, keeping optical flow within each cut. The game and standalone opening share the disclosure.

## 23 · Publishing the porting workflow

**Creator**

Include a HarmonyOS HAP with 0.0.5. Share the Unreal porting method and credit the author of the tool we referenced.

**Codex**

We used [panedioic's OHUnrealEngine](https://github.com/panedioic/OHUnrealEngine) as a reference. This project provides its own scripts, resource installer, audio and video integration. Only the unsigned HAP goes on the release page. Debug signatures and device information remain local.

## 24 · Bound for Eos

**Creator**

Asteria is already bound for the gas giant’s moon. Show the debris ring and the active shield before the supernova knocks out the systems. Give both languages the same detail.

**Codex**

The approach establishes the habitable strip and the ring. A target on the scope becomes noise as guidance degrades. Both guides carry the same controls and version notes.

## 25 · I am the ship

**Creator**

Make the player the primary AI. Watch the ship take shape in geostationary orbit, fly the trial and hand over to basic control after the crew enter stasis.

**Codex**

The opening has six reels. Between them the player inspects the ship, aligns a course and handles the shield. After the radiation front arrives, the player completes the last burn and shuts down the mainframe.

## 26 · A room goes dark

**Creator**

Could we enter the computer itself? The core is seated at the centre, processing impacts, when the doors between rooms go dark.

**Codex**

Prism bridges lead to Guidance, Power, Shield, Compute, Life and Memory. Repair hardware on the ice before reconnecting a path inside the computer. Completed links persist in saves.

## 27 · First light on the ice

**Creator**

Call this overhaul 0.0.7. After impact, focus on survival and command over several people and repair machines.

**Codex**

Three survivors are sealed in separate compartments. The player can restore power and dispatch a rig to salvage alloy. Crew opinions affect watch assignments. The first meeting waits for the corridor to reopen.

## 28 · Who gets the rack?

**Creator**

Servers and compute are scarce. Keep Lina out at first and let the player decide.

**Codex**

The rack stays free by default. The player can inspect activation costs or dismiss the panel and keep the heavy rig. Waking Lina, granting or revoking authority and returning her to sleep are distinct actions. Both endings support a solo watch.

## 29 · Replacing the soundtrack

**Creator**

I like the general musical direction, but I want new music and effects throughout. Please avoid that MIDI-like chiming sound.

**Codex**

OpenAI Sound generated new instrumental and effects recordings. Machinery, footsteps in snow and engines have separate sources. Moving over a button is silent. Pressing it gives feedback.

## 30 · What the primary looks like

**Creator**

The berths at 0:41 and 0:59 do not match. Introduce the primary at departure as a spherical data display. Show the console checking itself, then the bridge gradually waking the primary after the impacts.

**Codex**

Both views share the Deck 07 cradles. Startup and wake begin at the same console. A second shock triggers memory recovery. The player can steer that same sphere inside the prism.

## 31 · Debris and entry

**Creator**

The debris moves strangely around 2:40. Let smaller fragments hit first. Give the later drive breach more detail and look at real spacecraft for the plasma on entry.

**Codex**

Seven glances use contact points on the hull before a larger rock breaks the casing. The fragments and the pressure release travel separately. The shock stands ahead of the nose, the wake streams back and the light recedes near the ground.

## 32 · A run on the tablet

**Creator**

I connected a Huawei tablet again so you can test on real hardware.

**Codex**

The snow field was almost black when I loaded the dawn save. Changing the ice material and separating the aerial and close views brought a short sample from about 12 to about 30 frames per second. Using the touch controls also revealed unreadable gauges and stationary rotor blades. After the fixes I followed the drone to the bus coupler, then watched it turn and fly back to the ship.

## 33 · From playtest feedback to code

**Creator**

The project is growing. Could we organize releases and builds, and see which existing art assets would fit the ship and the icefield?

**Codex**

I grouped public tags, files and checks by edition and marked local playtests separately. A touch issue at a worksite can now be traced to the map code and its regression test. We also review model licenses so that other people can build the public project.

## 34 · Why did the door open?

**Creator**

The ship’s parts should feel connected. The cabin looks too metallic, and the berths need another pass. The passage flickers and the door opens on its own. Could a cleaning robot come through?

**Codex**

I aligned the ship’s structure and fittings. The cleaner stops on Deck Seven. Both gauges must agree before the bolts withdraw. Follow the wheels into the row of berths. After the crash, open the camera for 065 and you can still see K-04 beside it.

## 35 · Who can change course?

**Creator**

Why would a few strikes wake the main AI? Revisit the motion and particles during entry and landing, and keep text clear at different resolutions. Let’s call this 0.0.8.

**Codex**

The watch checks two limits. The next wave will arrive before the shield recharges. Dodging requires a 1.8-degree turn, beyond its 0.6-degree authority. It asks for help when both risks hold. The entry camera moves on a straight track while the ship slows on its own curve. The interface resolves text size for the screen before drawing glyphs.

## 36 · The last echo

**Creator**

Parts pass through one another in the yard. One panel even seems to float beside the ship. Could the screen come alive first, then let us see the core start up from inside? The music should follow what happens.

**Codex**

The exporter had lost the positions of the hidden flight parts. The three radiator banks now travel with the drive section. Three sections meet on the slipway. The clock starts, then the memory banks and buses report in. A single path lights up in the prism. The music opens up with the sixth reply.

## 37 · Look along the wing root

**Creator**

I saw someone use Blender tools and skills to make models they could keep editing. Could we use any of them?

**GPT (Codex)**

I tried the hard-surface and material workflows on the drive's return pump. I checked the seams in grey and the highlights after coating. Then I tried a small experiment with the radiators. When I pulled each pair of leaves 72 centimetres apart along the span, their bounding boxes still overlapped. Testing the triangles detected all 42 gaps. You can now scrub through assembly and the primary's first boot in separate Blender files.

## 38 · From berths to the core

**Creator**

Three blocks bolted together do not explain the ship. Give hatches, passages, engines, fuel and power real connections that can support future repairs.

**GPT (Codex)**

Nine pressure sections span six decks. In the inspector, follow the bypass from 07-07-P to 07-08-P and trace power and airflow to the computer room. The construction file exposes the pipework.

## 39 · When to release the controls

**Creator**

Turns need to reflect where the jets are mounted. A ship this large cannot stop instantly. Remove the number game in the debris ring.

**GPT (Codex)**

The forward port and aft starboard jets start a turn to starboard. Releasing the controls engages the opposite pair. The gold diamond predicts the final heading. Guidance handles debris, leaving the last course change and shutdown to the player.

## 40 · Loss of braking

**Creator**

A crash site cannot be selected in advance. The equator on Eos is mild and ice free. Start the film with captions off.

**GPT (Codex)**

The planned destination is temperate. After the failure, the impact site is drawn in the northern ice field and persists on load. Captions start off in both languages and C toggles them.

## 41 · Building in orbit

**Creator**

The drives and hull sections intersect during assembly. Pick up the pace a little. Show how the machinery builds a ship, and give the score more layers.

**GPT (Codex)**

The assembly went from 68 seconds to 36. The welder travels the keel, tooling holds the drives and the hoists lower the pressure sections before eight seams draw tight. The score makes room for those changes in load. A clearance check caught a door face striking a sleeve, so the two leaves now slide into wall pockets.

## 42 · First sight

**Creator**

You are the ship’s AI. After the cutscene, let an English boot message lead into a sonar-like sweep of the ship. Colour and stars should come later.

**GPT (Codex)**

The game starts with ranging data. Returns draw the hull, the plating develops texture and Earth comes into view. During the trial you can use the dorsal lens or inspect the ship and jets in a range reconstruction.

## 43 · The last burn

**Creator**

Where did the rocks go just before shutdown? As systems fail one after another, it should get harder to make out the picture and the sound.

**GPT (Codex)**

Debris keeps hitting during the last correction. All six drives contribute thrust separately. Scan lines slip and groups of pixels fall away until little remains but blurred light. A separate circuit carries the timer and switches.

## 44 · Eyes on the ice

**Creator**

After the crash, the AI depends on rover cameras and helmet feeds. Use diagnostics to introduce the watch indicators. Someone needs to restart a generator before the view stabilises.

**GPT (Codex)**

Send a crew member to close the breaker, then reconnect Power in the Prism. Rovers transmit as they travel. Snow and power affect their survey radius. Unvisited sites have only outlines and echo IDs. Lost feeds show the age of the last observation.

## 45 · Seeing the joint

**Creator**

The connector and the radiators still overlap during assembly. Show how the joint locks.

**GPT (Codex)**

The joint slides home before the collar turns. Each radiator bank follows its shaft. Tests cover the moving lugs, casing, wing roots and neighbouring panels.

## 46 · Lighting the engines

**Creator**

Can the three checks show their actual equipment? Look through the hull, light the drives and deflectors, isolate the life-support machinery. Give the interface room.

**GPT (Codex)**

Each check runs through an animated sequence. The cutaway and the nozzles belong to the same ship. The watch desk groups supply, logs and related commands.

## 47 · A single ray

**Creator**

Installation gathers light into a sphere. One ray should wake the existing core. Give the computer thirty seconds after overload. Bridge the gap between losing power and hitting the air.

**GPT (Codex)**

A bridge request sends a beam into the dormant sphere and the pulse lights the paths from within. The emergency circuit can finish shutdown on its own. The following reel starts above the limb.
