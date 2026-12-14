# External desktop items

Load once at startup from `catalog/items/*.json`. Missing directory means no items.
Invalid definitions are skipped with a log message. Assets are relative to
`catalog/items/` and must be within that directory.

```json
{
  "id": "red-square",
  "name": "Red Square",
  "visual": {"type": "square", "color": "#ff0000", "sizePx": 28},
  "effect": {"trigger": "contact", "resource": "hp", "percent": 20}
}
```

Visual types: square, image (path to a Qt-supported image), model (path to
a static GLB, GLTF, OBJ or DAE). For example `"visual":{"type":"model","path":"assets/crystal.glb","sizePx":40}`.
Keep external textures alongside the model. Images preserve aspect ratio.
Effects use a signed percentage of maximum HP or SP, clamped to the valid
range. Triggers: contact, nextBattle. The latter is consumed only when its
collector joins a successfully started encounter, including bosses.
Pending effects and falling items are session-local in this first version.
New kinds of effects beyond HP/SP require an engine implementation.

Random interval: 20–45 simulation seconds (first drop after 20 seconds);
at most three concurrent drops, with a 12-second lifetime after landing.
Drops are suspended during battle, hidden mode and pause. Controlled
benchmarks suppress random drops. Set DSP_ITEMS_DISABLED=1 to suppress random
drops manually. CLI: item list, item drop ID [screen-x], item pending.

Additional effects: `kind: scale` with `scale` (0.5–2) and `durationSeconds`; `kind: stage` with `stat` (attack, defense, accuracy, magic, evasion) and signed `stages` (-4..4); `kind: encounter` with contact trigger requests an immediate eligible random encounter, bypassing chance and resetting the timer. Stages use existing team stages except personal evasion, and are queued outside battle. Repeated pickups are accepted; scale refreshes duration, stage changes stack within limits.
