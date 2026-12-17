#!/bin/sh
# Every Double Rainbow sprite from its Gemini source (art/gemini/), the same way each time:
#   sh tools/art/make_sprites.sh       -> art/sprites/*.png (packed into the firmware by tools/art/gen_dr_art.py)
set -e
cd "$(dirname "$0")/../.."
python3 tools/art/procchar.py art/gemini/vesper_b.jpg vesper 112 100 70 4
python3 tools/art/procchar.py art/gemini/shard_d.jpg shard 108 110 90 4    # the faint light in his glass (dr.c sweeps it)
python3 tools/art/fix_squall.py                                                      # glowing eyes, a yellow bolt
python3 tools/art/procchar.py art/gemini/squall_c_fix.png squall 96 116 90 0 \
    --keep=255,236,150 --keep=250,204,56 --keep=206,140,26                         # the glow and the bolt's yellows
python3 tools/art/procchar.py art/gemini/wick_a.jpg wick 104 90 90 4
python3 tools/art/procchar.py art/gemini/tock_a.jpg tock 100 110 90 4
python3 tools/art/fix_mote.py                                                        # the marble a jar stopper
python3 tools/art/procchar.py art/gemini/mote_a_fix.png mote 100 110 90 4
python3 tools/art/procchar.py art/gemini/murk_a.jpg murk 104 96 90 4
python3 tools/art/procchar.py art/gemini/bog_a.jpg bog 92 110 90 4
python3 tools/art/procchar.py art/gemini/hush_e.jpg hush 104 96 90 4      # the Listener: a scope locket (dr.c draws the Line in it)
python3 tools/art/procchar.py art/gemini/tumbler_a.jpg tumbler 104 80 90 4
python3 tools/art/procchar.py art/gemini/glint_a.jpg glint 104 100 90 4
python3 tools/art/procchar.py art/gemini/hermit_a.jpg hermit 100 110 90 4
python3 tools/art/procchar.py art/gemini/burrow_a.jpg burrow 104 100 90 4 \
    --keep=248,176,72 --keep=255,226,150                                          # his lantern's flame
python3 tools/art/procchar.py art/gemini/pip_a.jpg pip 100 100 90 4
python3 tools/art/procchar.py art/gemini/echo_a.jpg echo 104 96 90 4
python3 tools/art/procchar.py art/gemini/fork_a.jpg fork 104 90 90 4
python3 tools/art/procchar.py art/gemini/ants_b.jpg ants 96 110 90 4            # three ants (ants_a had seven: too small)
python3 tools/art/procchar.py art/gemini/rabbit_a.jpg rabbit 104 90 90 4
python3 tools/art/procchar.py art/gemini/top_a.jpg top 104 80 90 4
python3 tools/art/procchar.py art/gemini/cairn_a.jpg cairn 100 90 90 4
python3 tools/art/procchar.py art/gemini/stray_a.jpg stray 104 70 90 4
python3 tools/art/procchar.py art/gemini/tuppence_a.jpg tuppence 100 100 90 4
python3 tools/art/procchar.py art/gemini/gloam_i.jpg gloam 92 116 90 4 --keep=250,206,112 --keep=176,124,240   # the Keeper's logbook
python3 tools/art/clear_fringe.py gloam
python3 tools/art/procchar.py art/gemini/tinker_a.jpg tinker 104 90 90 4
python3 tools/art/clear_fringe.py stray tuppence                              # the last of the magenta, in the gaps
python3 tools/art/procchar.py art/gemini/doze_a.jpg doze 80 96 90 4             # the six for thirty
python3 tools/art/procchar.py art/gemini/kite_a.jpg kite 100 84 90 4
python3 tools/art/procchar.py art/gemini/bramble_a.jpg bramble 84 92 90 4
python3 tools/art/procchar.py art/gemini/hollow_a.jpg hollow 92 76 90 4
python3 tools/art/fix_hollow.py
python3 tools/art/procchar.py art/gemini/flitter_a.jpg flitter 84 92 90 4
python3 tools/art/procchar.py art/gemini/mossback_a.jpg mossback 72 100 90 4
for n in doze kite bramble hollow flitter mossback; do python3 tools/art/clear_fringe.py $n; done
python3 tools/art/procchar.py art/gemini/spindle_b.jpg spindle 92 100 90 4      # seven more, for thirty-seven
python3 tools/art/procchar.py art/gemini/ember_a.jpg ember 88 96 90 4
python3 tools/art/procchar.py art/gemini/latch_a.jpg latch 80 96 90 4
python3 tools/art/procchar.py art/gemini/thistle_a.jpg thistle 100 84 90 4
python3 tools/art/procchar.py art/gemini/lumen_b.jpg lumen 80 100 90 4
python3 tools/art/procchar.py art/gemini/copper_a.jpg copper 88 96 90 4
python3 tools/art/procchar.py art/gemini/bellows_a.jpg bellows 88 100 90 4
for n in spindle ember latch thistle lumen copper bellows; do python3 tools/art/clear_fringe.py $n; done
