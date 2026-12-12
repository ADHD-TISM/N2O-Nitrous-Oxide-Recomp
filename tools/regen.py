#!/usr/bin/env python3
"""Translate a game's code to C from its extracted disc, using a game profile.

usage: python tools/regen.py [--game ID] <extracted disc dir> [out dir]

The profile (games/<id>.json) names the executable, the overlays and data files
that go with it, the overlay load address and the entry-point lists. Without
--game, the game is the one whose executable is on the disc. Iterates so that
main-EXE functions only reachable from overlays become entries too. Also writes
<out>/game.h, which the runtime includes to learn which game it was built for.
"""
import filecmp, glob, json, os, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load_profiles():
    out = {}
    for p in sorted(glob.glob(os.path.join(ROOT, 'games', '*.json'))):
        with open(p, encoding='utf-8') as f:
            g = json.load(f)
        out[g['id']] = g
    return out


def identify(disc_dir, profiles):
    for g in profiles.values():
        if os.path.isfile(os.path.join(disc_dir, g['exe'])):
            return g
    return None


def lines(path):
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            return [l.rstrip('\r\n') for l in f]
    except OSError:
        return []


def sync(new, out):
    """Make the files of `out` those of `new`, without touching the ones that are the same, and drop `new`."""
    os.makedirs(out, exist_ok=True)
    names = os.listdir(new)
    for n in os.listdir(out):
        if n not in names and os.path.isfile(os.path.join(out, n)):
            os.remove(os.path.join(out, n))
    changed = 0
    for n in names:
        src, dst = os.path.join(new, n), os.path.join(out, n)
        if not (os.path.isfile(dst) and filecmp.cmp(src, dst, shallow=False)):
            os.replace(src, dst)
            os.utime(dst)   # newer than any object already built from the old text
            changed += 1
    shutil.rmtree(new, ignore_errors=True)
    return changed, len(names)


def main(argv):
    game_id = None
    args = []
    it = iter(argv)
    for a in it:
        if a == '--game':
            game_id = next(it, None)
        else:
            args.append(a)
    if not args:
        print(__doc__)
        return 2
    disc = os.path.abspath(args[0])
    gen = os.path.abspath(args[1]) if len(args) > 1 else os.path.join(ROOT, 'gen')
    profiles = load_profiles()
    g = profiles.get(game_id) if game_id else identify(disc, profiles)
    if not g:
        print('no game profile matches %s (games: %s)' % (game_id or disc, ', '.join(profiles) or 'none'))
        return 1
    d = lambda n: os.path.join(disc, n)
    exe = d(g['exe'])
    if not os.path.isfile(exe):
        print('not found: %s' % exe)
        return 1
    ex = lambda m: os.path.join(ROOT, g['extras'], 'extra_%s.txt' % m)
    py = [sys.executable, '-I', os.path.join(ROOT, 'tools', 'recomp.py')]
    final, gen = gen, gen + '.new'   # translated here first: only files that changed go to <out>, so only they are compiled again
    shutil.rmtree(gen, ignore_errors=True)
    os.makedirs(gen)
    progs = g.get('programs', {})   # whole programs the boot executable Execs (N2O: N2O.EXE and NEW.EXE, both at 80021500)
    fullcost = g.get('fullcost', {})   # module -> entries whose instructions always cost console time (VSync wait loops)

    def run(cmd):
        subprocess.run(cmd, check=True, cwd=ROOT)

    mods = [('main', exe)] + [(m, d(f)) for m, f in progs.items()]
    for m, path in mods:
        if not os.path.isfile(path):
            print('not found: %s' % path)
            return 1
        opts = []
        for a in fullcost.get(m, []):
            opts += ['--fullcost', a]
        # every program's own files are scanned for code pointers (function tables in its data)
        run(py + [path, m, gen, '--scan', path, '--extra', ex(m)] + opts)
    with open(os.path.join(gen, 'game.h'), 'w') as f:
        f.write('/* written by tools/regen.py */\n#define GAME_ID "%s"\n#define GAME_NAME "%s"\n'
                '#define GAME_SERIAL "%s"\n#define GAME_EXE "%s"\n'
                '#define GAME_FILE "%s"   /* the name as it can appear in a Windows file name */\n'
                % (g['id'], g['name'], g['serial'], g['exe'], g['name'].replace(':', ' -')))
        if g.get('view_cone'):   # where the game keeps its view cone: widescreen widens it (ws_view_cone in host_common.c)
            f.write('#define GAME_VIEW_CONE 0x%su\n' % g['view_cone'])
        if g.get('hud_slot'):    # the drawing-list slot from which everything is flat: widescreen keeps its shape (mem.c, gpu.c)
            f.write('#define GAME_HUD_SLOT %d\n' % int(g['hud_slot']))
        if g.get('sky_slot'):    # the drawing-list slot of the sky backdrop: widescreen squeezes it like the 3D picture
            f.write('#define GAME_SKY_SLOT %d\n' % int(g['sky_slot']))
        if g.get('menu_backdrop'):   # [slot, sprites]: that many sprites before that slot of a 3D list make it a menu, kept 4:3 (mem.c)
            f.write('#define GAME_MENU_SLOT %d\n#define GAME_MENU_SPRITES %d\n' % (int(g['menu_backdrop'][0]), int(g['menu_backdrop'][1])))
        if g.get('split_4x3'):   # a split screen (the drawing area moves between frames) stays 4:3 with widescreen on
            f.write('#define GAME_SPLIT_4X3 1\n')
        if g.get('near_clip'):   # widescreen cuts polygons at the camera's near plane (near_clip.h); only for a game checked with it
            f.write('#define GAME_NEAR_CLIP 1\n')
        if g.get('vertex_y'):    # [add, shift]: the game writes a corner's y as (y + add) >> shift before the GPU gets it (near clipping)
            f.write('#define GAME_VERTEX_Y_ADD %d\n#define GAME_VERTEX_Y_SHIFT %d\n' % (int(g['vertex_y'][0]), int(g['vertex_y'][1])))
    changed, total = sync(gen, final)
    print('translated %s (%s): %d of %d files changed' % (g['name'], g['serial'], changed, total))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
