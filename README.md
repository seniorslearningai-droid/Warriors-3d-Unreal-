# Goldpelt of the Wildwood, in Unreal Engine

A rebuild of the browser game [Goldpelt of the Wildwood](https://github.com/seniorslearningai-droid/Warriors-3d) in Unreal Engine 5. The browser game can't run inside Unreal, so it is being rebuilt piece by piece.

**So far:** Goldpelt and level one, Fernlight Crossing: the same layout, jumps, creatures, fireflies, feathers, paw coins and boss as the browser game. The models are simple shapes for now.

**Not here yet:** levels two to six, sound and music, the other cats, the Trading Stump, playing with friends, fancy graphics.

> This project was written without Unreal at hand. The rules and the level layout have been tested; the first build in Unreal has not been tried yet and may need fixes.

## What you need

- A Windows PC with a real graphics card. Unreal is very heavy, and small laptops struggle with it.
- [Unreal Engine 5.7](https://www.unrealengine.com/download), from the Epic Games Launcher.
- [Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/) with **Game development with C++** ticked, including the Unreal Engine installer option. Epic's [setup page](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine) has the details.

## How to play it

1. On this page, click the green **Code** button, then **Download ZIP**, and unzip it.
2. Double-click `GoldpeltUnreal.uproject`.
3. If Unreal says parts are missing and asks to rebuild them, click **Yes** and wait.
4. When the editor opens, click the green **Play** button, then click inside the picture.

| Move | Jump | Pounce | Climb |
| --- | --- | --- | --- |
| WASD or arrow keys | Space, Z or left click | Shift, J or right click | Run into ivy |

## How it is put together

- `GoldpeltRules.h`: the rules of the game. It doesn't use Unreal at all.
- `GoldpeltLevelOne.h`: the layout of level one, exported from the browser game by `Tests/make_level.py`.
- `GoldpeltPawn`: runs the rules and draws them. `GoldpeltHUD` shows hearts, scores and messages.
- `Tests/play_rules.js`: a scripted player that finishes level one using the rules file. Run it with `node Tests/play_rules.js`.
