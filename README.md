# Tower Defense — OOP C++ / SFML Project

## How to Compile and Run

### Requirements
- Visual Studio 2019 or 2022 (any edition)
- SFML 2.5 or 2.6 for Windows (MSVC 64-bit)
  - Download from: https://www.sfml-dev.org/download/sfml/2.6.1/

### Step-by-Step Setup

1. **Download SFML 2.6.1** (MSVC 64-bit build) and extract it, e.g. to `C:\SFML-2.6.1`.

2. **Open the project** in Visual Studio:
   - Open `TowerDefense.vcxproj`
   - OR: File → New → "From Existing Code" pointing at this folder.

3. **Set SFML path** in the `.vcxproj` file:
   - Open `TowerDefense.vcxproj` in a text editor.
   - Find the line: `<SFML_DIR>C:\SFML-2.6.1</SFML_DIR>`
   - Change the path to wherever you extracted SFML.

4. **Copy SFML DLLs** to the output folder (where your `.exe` will be):
   - From `C:\SFML-2.6.1\bin` copy the following to the folder containing your `.exe`:
     - **Debug build:** `sfml-graphics-d-2.dll`, `sfml-window-d-2.dll`, `sfml-system-d-2.dll`
     - **Release build:** `sfml-graphics-2.dll`, `sfml-window-2.dll`, `sfml-system-2.dll`

5. **Build** with `Ctrl+Shift+B` and **Run** with `F5`.

### Font Note
The game loads `C:\Windows\Fonts\arial.ttf` by default (standard on all Windows systems).
If it fails, place `arial.ttf` (or any TTF font renamed to `arial.ttf`) next to the `.exe`.

---

## How to Play

| Action | Control |
|---|---|
| Select a tower type | Click a button in the right sidebar |
| Place a tower | Click a green grass cell on the map |
| Start the next wave | Press **SPACE** |
| Deselect tower | Press **ESC** |

### Tower Types
| Tower | Cost | Behaviour |
|---|---|---|
| Cannon | $50 | High damage, slow rate |
| Sniper | $75 | Very long range, precise |
| MachineGun | $60 | Rapid fire, low damage per bullet |
| Slow | $65 | Slows all enemies in AoE radius |
| Poison | $80 | Applies damage-over-time on hit |

### Enemy Types
| Enemy | Description |
|---|---|
| Basic (brown square) | Average speed & HP |
| Fast (yellow diamond) | High speed, low HP |
| Tank (dark square) | Slow, very high HP |
| Flying (blue triangle) | Ignores path, flies straight entry→exit |
| Regenerating (purple circle) | Slowly heals HP over time |

### Economy
- Start with **200 Gold** and **10 Lives**.
- Earn gold by killing enemies (10–25 per kill depending on type).
- Lose a life each time an enemy reaches the exit.
- **Game Over** when lives = 0. **You Win** after clearing Wave 5.

---

## OOP Features Implemented
- Abstract base classes: `Entity`, `Enemy`, `Tower`
- Full inheritance hierarchy for all 5 enemy and 5 tower types
- Runtime polymorphism via base-class pointers (`Enemy*`, `Tower*`)
- Pure virtual functions: `update()`, `render()`, `attack()`, `move()`, `takeDamage()`
- Encapsulation: private/protected members with getters/setters
- Operator overloading: `operator<` in `Entity` (distance comparison)
- Proper constructors/destructors, manual memory management (no STL containers)

## Known Limitations
- No sound (bonus feature, not required)
- No tower upgrades (bonus feature, not required)
- Font must exist at `C:\Windows\Fonts\arial.ttf` or alongside the executable
