# Europa: Entrenched · Prototype 02

**The First Hour** is approved. Step 02 is approved. Step 03 is in progress. The 12:13 package includes [Revision 3](Art/Cabin/Revision3/README.md): the shutdown clock with its warning and flash, inspectable filter and fabricator, passive cell display, locker door, the approved wrist and visor instruments, the personal log on the wrist monitor and the visor lens that bends the view in a thin band at the rim. The starting values are subject to playtesting. The baseline package runs on its own and plays like the approved P01.

Can a player manage five vitals, inventory and crafting while exploring the Barrens, restoring filtration and replacing the power cells before shutdown? Saving and loading are scheduled for P03.

| Start here | Purpose |
| --- | --- |
| [Prototype plan](PROTOTYPE_02.md) | Player experience, proposed limits, eleven steps and acceptance criteria |
| [Handoff](HANDOFF.md) | Active assignment and dependencies |
| [Step 03 creative review](Reports/Step-03/index.html) | [Launch with comments](Reports/Step-03/Open%20Report.cmd) · [Equipment package evidence](Verification/Step-03/Equipment-report.md) |
| [Step 02 report](Reports/Step-02/index.html) | [Launch with comments](Reports/Step-02/Open%20Report.cmd) · [Live page](http://127.0.0.1:49202/Reports/Step-02/index.html) |
| [Step 01 reference board](Art/Baseline/Review.html) | Cabin, hatch, wrist and return comparisons |
| [Step register](STATUS.md) | Progress and evidence by owner |
| [First haul](FIRST_HAUL.md) | Locker contents, item sizes, recipes, oxygen and failure cases |
| [First-hour survival](FIRST_HOUR.md) | Vitals, air cave, cell production, deadline and outcomes |
| [Art and sound](Art/README.md) | Models, displays, clips, sounds and review requirements |
| [Player test](Playtests/README.md) | Short numeric rubric and results sheet |
| [Verification](Verification/README.md) | Required evidence, test limits and closeout |

## Play

Open `Builds/Prototype02-Step03/Windows/Play Prototype 02.cmd` for a 1280 × 720 window. Opening `EuropaP02.exe` beside it starts the same prototype. The frame rate is capped at 120. The package stays local and out of Git. Controls are shown on screen at the start, and F1 shows the live readout. `Builds/Prototype02-Baseline` holds the Step 01 package.

**Equipment** · Tab or View opens equipment. E opens the locker with its contents. Drag with the mouse or use A to pick up and place. Right-click or Y for actions, Ctrl-click or controller X for quick transfer, Esc or B to cancel. Q or left shoulder toggles the wrist monitor. Step 04 targets LMB to toggle the held flashlight or hold to scan. Earlier packages use F for the light. The scanner light is automatic.

**Gathering** · Aim at a loose mineral within reach and tap **E**. If you have enough cargo space and spare carrying capacity, the mineral goes straight into suit cargo. You can keep swimming or turn away while the hand animation finishes. If the mineral is out of reach or won’t fit, it stays in place.

**Belt** · Hold keyboard X or the right stick button, select a position and release to draw or swap. The Step 03 revision adds holstering into an empty position. Check the package report for availability. Stow in the action menu sends the tool to suit cargo.

New in Step 02: E inspects a station and opens the locker, with the wrist raised (Q or the left shoulder) the mouse buttons or the triggers turn between the vitals and the personal log, and K is a test control that jumps the clock to just before its next threshold.

## Build on Windows

Install Unreal Engine 5.9, Visual Studio with the MSVC C++ tools, the Windows SDK and the .NET Framework 4.8 SDK. Then run this in PowerShell from the `P02` folder, with your own engine path:

```powershell
./Build-Unreal.ps1 -Engine "C:\Program Files\Epic Games\UE_5.9" -Archive Prototype02-Step02
```

It compiles, imports the sounds and art from `Art/Carryover` and `Art/Cabin`, and packages into `Builds/<Archive>`. Use `-Step Editor`, `Sound`, `Art` or `Package` for one part. Every path starts at the P02 folder, so the folder can be moved or copied anywhere. **Packaging into an existing archive name replaces that build. Name a new one to keep the old.**

Add `-ReturnTest` to the executable for the scripted trial, `-ReturnTest -ReturnFrom=baseline` for the four reference views, or `-ReturnTest -ReturnFrom=step2` for the Step 02 checks. Results go to the log as `P02 PASS` and `P02 FAIL`, and pictures to `EuropaP02/Saved/Screenshots`.

## Working here

Keep all runtime and production inputs inside this folder. The shared [master design](../EUROPA_ENTRENCHED.md) and [P01 closeout](../P01/HANDOFF.md#prototype-01-closeout) supply context. Neither is a runtime dependency. Leave the approved P01 folder untouched.

Fable owns the local Unreal project, build script, imports, launcher and tests. GPT owns creative sources, exports, documentation and review. Keep packages, generated data and ZIPs local. Keep a single current approval record under `Verification/`.
