# Original-first gate: live Sprite animation pose at frame 7300

Reference behavior: `pret/pokeemerald/src/sprite.c` (`AnimateSprite`, `BeginAnim`, `ContinueAnim`, `AnimCmd_frame`, `SetSpriteOamFlipBits`) and `include/sprite.h` (Sprite offsets, animation command encoding). `include/global.fieldmap.h` defines ObjectEvent to Sprite via `spriteId`. These are implementation references; the test below confirms the actual Italian BPEI ROM using mGBA stock 0.10.5.

Read-only original mGBA probe: `gObjectEvents` base `0x02037350`; unique `gSprites` base `0x02020630` correlated by Event slot, sprite ID and two BPEI ROM pointers. On Albanova frame 7300, the original player OAM and live Sprite positions yielded common pixel offsets **(-16,-40)**, and original animation `(animNum,animCmdIndex)` selected specific ROM frame/flip/palette. No change was made to the emulator core or save.

Independent stock framebuffer from `mgba_local_scout.exe` replayed `_migration/intro_italian_replay.txt`. `_migration/calibrate_sprite_pixels.py` compared original stock visible RGB pixels to transparent-mask pixels decoded directly from BPEI ROM at exactly the original Sprite positions. Protagonist `189/189`, graphic 94 `1811/1811`, graphic 215 `169/169` pixels match; **2169/2169 exact RGB**. The fourth active graphic 9 was outside original screen, so it cannot be directly proven in this screenshot. Local proof `local-output/npc-animation-calibration-7300.json`. Never commit screenshot/ROM/save bytes.

## Change gate

The current `hd_npc.h` draws the idle-frame ROM command, not the live animNum/animCmdIndex; it also quantizes position to the object-event tile instead of honoring Sprite.x/y/x2/y2 and the original renderer's camera offset. Proposed minimal change: read the authenticated live Sprite entry and current ROM animation command, derive original pixel alignment from the player Sprite/OAM anchor, then composite only outside the native 240x160 center. Reject pointer/flag/command inconsistencies; do not change game logic, core, scripts, SRAM or original framebuffer. Verify original visible sprite pixels and independent native-center RGB after implementation.

Risks still unresolved: NPCs already despawned from native RAM, moving actor/script visibility, weather, runtime palette alterations, BG layer occlusion and reflections. Unsupported cases must remain black or unchanged rather than synthesized.

## Avanzamento verificato: BG1 e tavolozze dinamiche originali

- research/native/emerald_map.c estrae BG1 trasparente dalla ROM con gli attributi dei metatile originali: NORMAL/SPLIT hanno il secondo gruppo di tiles su BG1, COVERED no. emerald_world_draw_hd_bg1_mask segue layout attivo, bordo vanilla 7/8 e connessioni dirette senza ricorsione.
- research/native/hd_npc.h legge Sprite.animNum, animCmdIndex, x/y/x2/y2, flip e camera originali. Distingue il flag ObjectEvent.invisible da offScreen e rispetta le priorita OAM/BG1.
- Per ogni Sprite vengono letti i 16 colori attuali dalla vera OBJ palette RAM del GBA, in base al banco OAM attr2. La verifica stock Albanova 7000/7140/7250/7300 mostra 16/16 colori coerenti con la ROM per tutti gli Sprite correlati (non ancora un test della dissolvenza).
- Test sintetici su palette runtime, flip, clip GBA, maschera BG1 NORMAL/SPLIT/COVERED e connessioni dirette. 152/152 unittest superati su Windows con GCC.
- Confronti original-first: 5/5 scenari superati. Albanova frame 7000: 1 NPC, 218 pixel. Cuordilava frame 1700: 2 NPC, 350 pixel. In entrambi 0 differenze tra i 38400 pixel del centro GBA. Dialoghi ricollocati identici nei test.

Limiti non certificati: NPC gia rimossi dal motore originale, riflessi, effetti ambientali, BG2/BG3 completo, ordinamento NPC sovrapposti, sprite con immagini aggiornate dinamicamente, tutte le mappe/perimetri di Hoenn. Questa fase NON dimostra fedelta HD totale.
