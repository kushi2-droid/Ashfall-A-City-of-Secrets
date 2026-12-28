# Ashfall project rules

- Engine: Unity (C#, Universal Render Pipeline). First target: web build. Art: Blender.
- The old GBA / C99 / devkitARM plan is retired. Never generate code for it.
- The developer is solo. Keep every task small enough to test in one sitting.
- Story canon is in `.agents/skills/ashfall-studio/references/canon.md`. Never change or add canon without asking.
- Inspector Dev does not exist.
- Do not copy names, assets, code, maps or UI from existing games. Borrow only general design ideas.
- Web limits: no C# threads; watch download size, memory and draw calls.
- Never say something works unless it was run. If you cannot run it, give the developer exact steps to check it.
- Code goes in `Assets/_Ashfall/`. One responsibility per script. Tunable values go in ScriptableObjects or serialized fields.
- Do not hand-edit `.unity`, `.prefab` or `.meta` files. Build scenes with Unity Editor scripts.
