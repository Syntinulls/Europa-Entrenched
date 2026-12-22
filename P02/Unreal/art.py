"""Run by the UE Python commandlet before cooking. Imports GPT's approved art, carried over from Prototype 01 into Art/Carryover, and the cabin
of Step 02 from Art/Cabin and its Revision3, the equipment of Step 03 from Art/Equipment and the expedition of Step 04 from Art/Expedition.
Nothing is read from outside this prototype's folder.

The delivered GLB and PNG files stay the source of truth and are never written to. Every file listed in
Import.csv is checked against its SHA-256 first. Output under Content/P02/Art and Content/P02Motion is generated.

What happens on the way in:
  - Hundreds of small parts of the pod and its bays are merged by material, leaving whatever moves, the screens, lights, glass and water apart.
  - Vertices are turned so Unreal's X points outbound, the same frame the gameplay code uses.
  - Solid copies keep only the large pieces, so bolts and fine debris stay visual.
  - The diver's parts are each bound to a single joint. They are imported as rigid parts, with every clip baked to
    one full matrix per joint and frame. The delivered poses contain shear, which Unreal's bone transforms would drop.
"""
import array
import csv
import hashlib
import json
import math
import os
import random
import shutil
import struct
import zlib
import unreal as u

project = os.path.normpath(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
delivered = os.path.normpath(os.path.join(project, '..', 'Art', 'Carryover', 'P01-Final'))
source = delivered
work = os.path.join(project, 'Intermediate', 'P02')
motion = os.path.join(project, 'Content', 'P02Motion')
folder = '/Game/P02/Art'
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
for path in (work, motion):
    os.makedirs(path, exist_ok=True)

# Work from a private copy of the checked files: the art is still being revised, and an import must not mix two versions.
kept = os.path.join(work, 'Source')
for row in csv.DictReader(open(os.path.join(source, 'Import.csv'))):
    data = open(os.path.join(source, row['Asset']), 'rb').read()
    if hashlib.sha256(data).hexdigest().upper() != row['SHA256']:
        raise RuntimeError('Manifest mismatch ' + row['Asset'])
    path = os.path.join(kept, row['Asset'])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)
    u.log('P02 art source {} {}'.format(row['SHA256'][:8], row['Asset']))
source = kept
u.log('P02 art manifest matches ' + delivered)

# Two approved revisions from Step 3 stand in for their originals: one clip of the diver and the paint of the pod's plate.
# Only these are taken from that delivery, and only as its list gives them.
revisions = os.path.join(project, '..', 'Art', 'Carryover', 'P01-Step3')
hashes = {row['Asset']: row['SHA256'].lower() for row in csv.DictReader(open(os.path.join(revisions, 'Candidates.csv')))}
for name in ('Wrist/Diver.glb', 'Pod/Plate.png'):
    data = open(os.path.join(revisions, name), 'rb').read()
    if hashlib.sha256(data).hexdigest() != hashes.get(name):
        raise RuntimeError('Art/Carryover/P01-Step3/{} does not match Candidates.csv: the file is {}, the list says {}'.format(name, hashlib.sha256(data).hexdigest()[:8], hashes.get(name, 'nothing')[:8]))
    path = os.path.join(kept, 'Step3', name)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)
    u.log('P02 art revision {} {}'.format(hashes[name][:8], name))

# The cabin of Step 02, from three deliveries, each with an Import.csv of its own. Revision 3 gives the pod, now without the forward sign,
# and the seven screens the director's feedback changed. The bays that stand in the pod are still R2, one of the first two rows of the
# cabin's own list. Pod-R2 beside them, and the unsuffixed pair before it, are earlier revisions and are never read.
# The screens: fixed faces, the layers live readings go on, and the letters. Each is white, with its ink in the alpha. The three that
# Revision 3 left alone still come from the terminal delivery, with the three layers of the thermometer, and only these thirteen come in: the rest of that delivery is for a later step,
# and the previews beside the Revision 3 masks are for looking at only. The cells have one face now. Its second is retired at the end.
cabin = os.path.join(project, '..', 'Art', 'Cabin')
REVISION = 'Revision3'
TERMINAL = 'TerminalStudies/Delivery'
MODELS = ((REVISION, 'Pod/Pod-R3.glb'), ('.', 'Models/Bays-R2.glb'))
SHARP = 'Displays/Sharp/{}.png'
masks = {'Face_' + n.replace('-', '_'): (REVISION, SHARP.format(n), 'Stencil') for n in ('Cells', 'Filter', 'Filter-Inspect')}
masks.update(('Layer_' + n.replace('-', '_'), (REVISION, SHARP.format(n), 'Stencil')) for n in ('Clock-Header', 'Reserve-Header', 'Trip-Header', 'Log'))
masks.update({'Face_Hatch': (TERMINAL, 'Faces/Hatch.png', 'Stencil'), 'Layer_Fabricator': (TERMINAL, 'Layers/Fabricator.png', 'Stencil'), 'Type_PanelMeter': (TERMINAL, 'Type/PanelMeter.png', 'Glyphs')})
# The wrist and the visor (director's desk task, 18 December): the thermometer's fixed body and one arrow of its trend, either way up.
masks.update(('Layer_' + n, (TERMINAL, 'Layers/{}.png'.format(n), 'Stencil')) for n in ('Tube', 'TrendUp', 'TrendDown'))
shutil.rmtree(os.path.join(kept, 'Cabin'), ignore_errors=True)       # no copy of an earlier revision stays where this import could find it
checked = {}
for part in (REVISION, '.', TERMINAL):
    names = [name for where, name in MODELS if where == part] + [path for where, path, _ in masks.values() if where == part]
    rows = list(csv.DictReader(open(os.path.join(cabin, part, 'Import.csv'))))
    listed = {row['Asset']: (int(row['Bytes']), row['SHA256'].upper()) for row in rows}
    if part == '.' and [row['Asset'] for row in rows[:2]] != ['Pod/Pod-R2.glb', 'Models/Bays-R2.glb']:
        raise RuntimeError('Art/Cabin/Import.csv starts with {}. Its first two rows are the R2 geometry, and this import expects the bays among them'.format([row['Asset'] for row in rows[:2]]))
    if part == REVISION:
        # The whole of the newest list is checked, also what another script brings in or nothing does, so a half-delivered revision stops here.
        if sorted(set(listed) - set(names)) != ['Audio/Shutdown-Warning.wav', 'Displays/Fields.csv']:
            raise RuntimeError('Art/Cabin/{}/Import.csv lists other files than expected: {}'.format(part, sorted(set(listed) ^ set(names))))
        names = list(listed)
    for name in names:
        where = os.path.normpath(os.path.join('Art', 'Cabin', part, name)).replace(os.sep, '/')
        data = open(os.path.join(cabin, part, name), 'rb').read()
        found = hashlib.sha256(data).hexdigest().upper()
        size, said = listed.get(name, ('no', 'nothing'))
        if (len(data), found) != (size, said):
            raise RuntimeError('{} is not the version listed in the Import.csv of its delivery: the file is {} bytes {}, the list says {} bytes {}. Nothing was imported'.format(
                where, len(data), found[:8], size, said[:8]))
        if name.endswith('.png') and data[24:29] != bytes((8, 6, 0, 0, 0)):
            raise RuntimeError('{} is not an 8-bit RGBA picture, so its alpha would not come in as delivered'.format(where))
        checked[part, name] = data
        u.log('P02 art cabin {} {}'.format(found, where))
for (part, name), data in checked.items():                           # every list before the first copy, so no import mixes two revisions
    if name.endswith(('.glb', '.png')):
        path = os.path.join(kept, 'Cabin', part, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(data)
del checked

# The equipment of Step 03, from one delivery with one list: the locker's insert with its stock, the scanner as the hand holds it, three
# clips of the right arm and the pictures of the inventory. The whole list is checked, also the five sounds sound.py brings in, so a
# half-delivered revision stops here. The clips have a second list beside them, and the file has to match both. The pictures of the keys
# are whatever the list names under Inventory/Keys, and the folder may hold no other. The studies, icons and Review.wav are not listed.
equipment = os.path.join(project, '..', 'Art', 'Equipment')
STORES = ('Cradle', 'Lamp', 'Scanner', 'Tank', 'Meal_1', 'Meal_2', 'Meal_3', 'Water', 'Kit')
MODELS_3 = ('Stores/Locker.glb', 'Stores/Scanner.glb', 'Handling/Handling.glb', 'Handling/Free.glb')
listed = {row['Asset']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(equipment, 'Import.csv')))}
sizes = {row['ID']: (row['Texture'], int(row['Width']), int(row['Height'])) for row in csv.DictReader(open(os.path.join(equipment, 'Inventory', 'Textures.csv')))}
keys = sorted(name[15:-4] for name in listed if name.startswith('Inventory/Keys/') and name.endswith('.png'))
plates = {'Inv_' + n: 'Inventory/' + sizes[n][0] for n in sizes}
plates.update(('Inv_Cell_' + n, 'Inventory/Textures/Cell-{}.png'.format(n)) for n in ('Blocked', 'Empty', 'Focus', 'Place', 'Reserved'))
plates.update(('Inv_Key_' + n.replace('-', '_'), 'Inventory/Keys/{}.png'.format(n)) for n in keys)
expected = set(MODELS_3) | set(plates.values()) | {'Audio/{}.wav'.format(n) for n in ('Blocked', 'Draw', 'Place', 'Stow', 'Swap')}
if set(listed) != expected or sorted(sizes) != ['food', 'helmet', 'kit', 'lamp', 'scanner', 'suit', 'tank', 'water'] or not keys or len(plates) != 13 + len(keys):
    raise RuntimeError('Art/Equipment/Import.csv lists other files than expected: {}'.format(sorted(set(listed) ^ expected)))
if sorted(n[:-4] for n in os.listdir(os.path.join(equipment, 'Inventory', 'Keys')) if n.endswith('.png')) != keys:
    raise RuntimeError('Art/Equipment/Inventory/Keys holds other pictures than Import.csv lists')
second = {row['Asset']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(equipment, 'Handling', 'Import.csv')))}
if second != {'Handling.glb': listed['Handling/Handling.glb']}:
    raise RuntimeError('Art/Equipment/Handling/Import.csv and Art/Equipment/Import.csv do not name the same Handling.glb')
checked = {}
for name, (size, said) in listed.items():
    data = open(os.path.join(equipment, *name.split('/')), 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Equipment/{} is not the version listed in the Import.csv of its delivery: the file is {} bytes {}, the list says {} bytes {}. Nothing was imported'.format(
            name, len(data), found[:8], size, said[:8]))
    if name.endswith('.png') and data[24:29] != bytes((8, 6, 0, 0, 0)):
        raise RuntimeError('Art/Equipment/{} is not an 8-bit RGBA picture, so its alpha would not come in as delivered'.format(name))
    checked[name] = data
    u.log('P02 art equipment {} {}'.format(found, name))
for n, (path, wide, high) in sizes.items():
    if struct.unpack('>II', checked['Inventory/' + path][16:24]) != (wide, high):
        raise RuntimeError('Art/Equipment/Inventory/{} is not the {} x {} that Textures.csv gives, so its content bounds would not hold'.format(path, wide, high))
shutil.rmtree(os.path.join(kept, 'Equipment'), ignore_errors=True)
for name, data in checked.items():                                   # the whole list before the first copy
    if name.endswith(('.glb', '.png')):
        path = os.path.join(kept, 'Equipment', *name.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(data)
del checked

# The expedition of Step 04, from one delivery with one list, whose first column is File: three ores loose and as the bed they leave,
# a loose piece of ice, four seams of the ceiling route, the plates of the pod's screens and of the wrist, the damage around the
# fabricator and four pictures for the inventory. The whole list is checked, also the three sounds sound.py brings in and the three
# Source models, which hold a bed and its piece together and are not imported: the game sets the two separate meshes on each other.
trip = os.path.join(project, '..', 'Art', 'Expedition')
ORES = ('Copper', 'Iron', 'Carbon')
ROCK = ('Gneiss', 'Mica', 'Dike')                                      # the country rock of every bed, by the names of its materials
SEAMS = {'Practice': .48, 'Ridge': 1.51, 'Band': 1.06, 'Spur': .74}    # half of the gap a swimmer passes through, in metres (its README, Ceiling route)
SCREENS = ('Clock', 'Reserve', 'Trip', 'Zero', 'Stable', 'Cells', 'Cells-A', 'Cells-B', 'Cells-Stable', 'Filter', 'Filter-Inspect', 'Filter-Online',
           'Fabricator', 'Fabricator-Ready', 'Fabricator-Online', 'Vitals', 'Log')
stencils = {'Plate_' + n.replace('-', '_'): 'Displays/Sharp/{}.png'.format(n) for n in SCREENS}
cutouts = {'Plate_Damage': 'Displays/Damage.png', 'Icon_Ice': 'Ice/ice.png'}
cutouts.update(('Icon_' + n, 'Geology/Icons/{}.png'.format(n.lower())) for n in ORES)
MODELS_4 = ['Geology/{}{}.glb'.format(n, state) for n in ORES for state in ('Loose', 'Depleted', 'Source')] + ['Ice/IceLoose.glb'] + ['Route/{}.glb'.format(n) for n in SEAMS]
found_4 = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(trip, 'Import.csv')))}
expected = set(MODELS_4) | set(stencils.values()) | set(cutouts.values()) | {'Audio/{}.wav'.format(n) for n in ('ScanLoop', 'ScanComplete', 'Pickup')}
if set(found_4) != expected:
    raise RuntimeError('Art/Expedition/Import.csv lists other files than expected: {}'.format(sorted(set(found_4) ^ expected)))
checked = {}
for name, (size, said) in found_4.items():
    data = open(os.path.join(trip, *name.split('/')), 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Expedition/{} is not the version listed in the Import.csv of its delivery: the file is {} bytes {}, the list says {} bytes {}. Nothing was imported'.format(
            name, len(data), found[:8], size, said[:8]))
    if name.endswith('.png') and data[24:29] != bytes((8, 6, 0, 0, 0)):
        raise RuntimeError('Art/Expedition/{} is not an 8-bit RGBA picture, so its alpha would not come in as delivered'.format(name))
    checked[name] = data
    u.log('P02 art expedition {} {}'.format(found, name))
shutil.rmtree(os.path.join(kept, 'Expedition'), ignore_errors=True)
for name, data in checked.items():                                   # the whole list before the first copy
    if name.endswith(('.glb', '.png')):
        path = os.path.join(kept, 'Expedition', *name.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(data)
del checked
# The raised pickup clip came after the list and is not in it (Art/Expedition/Gather, 18 December). It is copied as it is.
os.makedirs(os.path.join(kept, 'Expedition', 'Gather'), exist_ok=True)
shutil.copyfile(os.path.join(trip, 'Gather', 'Gather.glb'), os.path.join(kept, 'Expedition', 'Gather', 'Gather.glb'))

# The fabrication of Step 05 (Art/Fabrication, Fabrication 01), one delivery with one list of eleven: the service tray and its lever, the
# two parts the machine makes and the filter's empty socket, colour pictures with their own alpha, and six cues sound.py brings in.
# The whole list is checked before the first copy.
bench = os.path.join(project, '..', 'Art', 'Fabrication')
MADE = {'Fab_' + n: n + '.png' for n in ('Tray', 'Lever', 'Medium', 'Cassette', 'Socket')}
found_5 = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(bench, 'Import.csv')))}
expected = set(MADE.values()) | {n + '.wav' for n in ('Engage', 'Lock', 'Cycle', 'Ready', 'Select', 'Press')}
if set(found_5) != expected:
    raise RuntimeError('Art/Fabrication/Import.csv lists other files than expected: {}'.format(sorted(set(found_5) ^ expected)))
checked = {}
for name, (size, said) in found_5.items():
    data = open(os.path.join(bench, name), 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Fabrication/{} is not the version listed in the Import.csv of its delivery: the file is {} bytes {}, the list says {} bytes {}. Nothing was imported'.format(
            name, len(data), found[:8], size, said[:8]))
    if name.endswith('.png') and data[24:29] != bytes((8, 6, 0, 0, 0)):
        raise RuntimeError('Art/Fabrication/{} is not an 8-bit RGBA picture, so its alpha would not come in as delivered'.format(name))
    checked[name] = data
    u.log('P02 art fabrication {} {}'.format(found, name))
shutil.rmtree(os.path.join(kept, 'Fabrication'), ignore_errors=True)
os.makedirs(os.path.join(kept, 'Fabrication'), exist_ok=True)
for name, data in checked.items():
    if name.endswith('.png'):
        with open(os.path.join(kept, 'Fabrication', name), 'wb') as f:
            f.write(data)
del checked

# The deposits of Step 05 (Art/Deposits, Deposits 10, approved by the director on 19 December at 19:55): three rock beds and three
# variants each of copper, iron, carbon and loose ice. They replace the Step 04 ores, beds and loose ice in the game. The delivery
# has no list of sums: its Dimensions.csv names the fifteen files and their sizes, and each model is held to that further down.
beds = os.path.join(project, '..', 'Art', 'Deposits')
VARIANTS = 'ABC'
DEPOSITS = {'{}{}.glb'.format(kind, v): ('Bed_' + v if kind == 'Bed' else 'Ore_{}_{}'.format(kind, v)) for kind in ('Bed',) + ORES + ('Ice',) for v in VARIANTS}
sizes = {row['File']: row for row in csv.DictReader(open(os.path.join(beds, 'Dimensions.csv')))}
if set(sizes) != set(DEPOSITS):
    raise RuntimeError('Art/Deposits/Dimensions.csv lists other files than expected: {}'.format(sorted(set(sizes) ^ set(DEPOSITS))))
shutil.rmtree(os.path.join(kept, 'Deposits'), ignore_errors=True)
os.makedirs(os.path.join(kept, 'Deposits'))
for name in DEPOSITS:
    data = open(os.path.join(beds, name), 'rb').read()
    with open(os.path.join(kept, 'Deposits', name), 'wb') as f:
        f.write(data)
    u.log('P02 art deposits {} {}'.format(hashlib.sha256(data).hexdigest().upper(), name))

# The vitals of Step 07 (Art/Vitals, approved by the director on 22 December as Vitals 01, and as Vitals 02 with the palm turned up in
# the two clips): nine symbols for the new dials, new pictures of the meal, the water ration and the ice in place of the earlier three,
# and the left hand's clips. The list is held to its own sum and every file to the list. sound.py brings in its two breaths.
VITALS = '3E9238E0E27B568313C957344259D99AEF3BE3B6AEB55CD1DCBC9F8E2B555542'
needs = os.path.join(project, '..', 'Art', 'Vitals')
data = open(os.path.join(needs, 'Review02.csv'), 'rb').read()
if hashlib.sha256(data).hexdigest().upper() != VITALS:
    raise RuntimeError('Art/Vitals/Review02.csv is not the list the director approved')
symbols = {'Vital_{}_{}'.format(n, state): 'Dials/Masks/{}-{}.png'.format(n, state) for n in ('Health', 'Food', 'Water') for state in ('Normal', 'Low', 'Critical')}
supplies = {'Inv_food': 'Ration.png', 'Inv_water': 'Water.png', 'Icon_Ice': 'Ice.png'}
found_7 = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(data.decode('utf-8-sig').splitlines())}
expected = set(symbols.values()) | set(supplies.values()) | {'Consume.glb', 'Exert.wav', 'Recover.wav'}
if set(found_7) != expected:
    raise RuntimeError('Art/Vitals/Review02.csv lists other files than expected: {}'.format(sorted(set(found_7) ^ expected)))
checked = {}
for name, (size, said) in found_7.items():
    data = open(os.path.join(needs, *name.split('/')), 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Vitals/{} is not the approved file: it is {} bytes {}, the list says {} bytes {}. Nothing was imported'.format(name, len(data), found[:8], size, said[:8]))
    if name.endswith('.png') and data[24:29] != bytes((8, 6, 0, 0, 0)):
        raise RuntimeError('Art/Vitals/{} is not an 8-bit RGBA picture, so its alpha would not come in as delivered'.format(name))
    checked[name] = data
    u.log('P02 art vitals {} {}'.format(found, name))
shutil.rmtree(os.path.join(kept, 'Vitals'), ignore_errors=True)
for name, data in checked.items():
    if not name.endswith('.wav'):
        path = os.path.join(kept, 'Vitals', *name.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(data)
del checked
for name in supplies:                                                  # the earlier pictures of the same three things are not imported
    if plates.pop(name, None) is None and cutouts.pop(name, None) is None:
        raise RuntimeError('{} replaces nothing'.format(name))


# ------------------------------------------------------------------------------------------------ reading

def spin(flat, q):
    """Turns each x, y, z of a flat list by a quaternion."""
    x, y, z, w = q
    out = array.array('f')
    for i in range(0, len(flat), 3):
        a, b, c = flat[i:i + 3]
        e, f, g = 2 * (y * c - z * b), 2 * (z * a - x * c), 2 * (x * b - y * a)
        out.extend((a + w * e + y * g - z * f, b + w * f + z * e - x * g, c + w * g + x * f - y * e))
    return out

class Glb:
    """Positions and directions come out with X outbound, Y right and Z up, in the delivered metres."""
    def __init__(self, name):
        raw = open(os.path.join(source, name), 'rb').read()
        size = struct.unpack_from('<I', raw, 12)[0]
        self.doc = json.loads(raw[20:20 + size])
        self.bin = raw[28 + size:]
        self.nodes = self.doc['nodes']

    def flat(self, index):
        a = self.doc['accessors'][index]
        v = self.doc['bufferViews'][a['bufferView']]
        assert 'byteStride' not in v and 'sparse' not in a
        kind = {5126: 'f', 5125: 'I', 5123: 'H', 5121: 'B'}[a['componentType']]
        count = a['count'] * {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        out = array.array(kind)
        start = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        out.frombytes(self.bin[start:start + count * out.itemsize])
        return out

    def image(self, texture):
        i = self.doc['images'][self.doc['textures'][texture]['source']]
        v = self.doc['bufferViews'][i['bufferView']]
        start = v.get('byteOffset', 0)
        return self.bin[start:start + v['byteLength']]

    def meshes(self):
        for n in self.nodes:
            if 'mesh' in n:
                assert 'children' not in n and min(n.get('scale', (1,))) > 0, n['name']
                yield n['name'], n

    def pieces(self, node):
        t = node.get('translation', (0, 0, 0))
        for p in self.doc['meshes'][node['mesh']]['primitives']:
            at = p['attributes']
            pos, nor = self.flat(at['POSITION']), self.flat(at['NORMAL'])
            if 'scale' in node:
                # A part stretched along its own axes, before it is turned. Its surface directions tip the other way.
                s = node['scale']
                pos = array.array('f', [c * s[i % 3] for i, c in enumerate(pos)])
                tipped = array.array('f')
                for i in range(0, len(nor), 3):
                    d = [nor[i + k] / s[k] for k in range(3)]
                    long = math.sqrt(sum(c * c for c in d)) or 1
                    tipped.extend(c / long for c in d)
                nor = tipped
            if 'rotation' in node:
                pos, nor = spin(pos, node['rotation']), spin(nor, node['rotation'])
            v = [(-pos[i + 2] - t[2], pos[i] + t[0], pos[i + 1] + t[1]) for i in range(0, len(pos), 3)]
            n = [(-nor[i + 2], nor[i], nor[i + 1]) for i in range(0, len(nor), 3)]
            uv = self.flat(at['TEXCOORD_0']) if 'TEXCOORD_0' in at else array.array('f', bytes(8 * len(v)))
            yield paint(self, p['material']), v, n, uv, self.flat(p['indices'])


# ------------------------------------------------------------------------------------------------ materials

textures = {}    # content hash -> (asset name, png bytes, kind)
paints = {}      # look -> material name
looks = {}       # material name -> look

def texture(glb, index, kind, name):
    data = glb.image(index)
    key = hashlib.sha256(data).hexdigest() + kind
    if key not in textures:
        taken = {t[0].lower() for t in textures.values()}             # Unreal tells no capitals apart in the name of an asset
        base, n = 'T_{}_{}'.format(name, kind), 2
        label = base
        while label.lower() in taken:
            label, n = '{}_{}'.format(base, n), n + 1
        textures[key] = (label, data, kind)
    return textures[key][0]

def paint(glb, index):
    """Blender repeats a material under numbered names. The same look becomes one material here."""
    m = glb.doc['materials'][index]
    name = m['name']
    if '.' in name and name.rsplit('.', 1)[1].isdigit():
        name = name.rsplit('.', 1)[0]
    p = m['pbrMetallicRoughness']
    ext = m.get('extensions', {})
    strength = ext.get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1)
    look = {
        'tint': p.get('baseColorFactor', [1, 1, 1, 1])[:3], 'rough': p.get('roughnessFactor', 1), 'metal': p.get('metallicFactor', 1),
        'glow': [c * strength for c in m.get('emissiveFactor', [0, 0, 0])], 'clear': ext.get('KHR_materials_transmission', {}).get('transmissionFactor', 0),
        'relief': m.get('normalTexture', {}).get('scale', 1),
        'Color': texture(glb, p['baseColorTexture']['index'], 'Color', name) if 'baseColorTexture' in p else None,
        'Orm': texture(glb, p['metallicRoughnessTexture']['index'], 'Orm', name) if 'metallicRoughnessTexture' in p else None,
        'Normal': texture(glb, m['normalTexture']['index'], 'Normal', name) if 'normalTexture' in m else None,
        'Glow': texture(glb, m['emissiveTexture']['index'], 'Color', name) if 'emissiveTexture' in m else None,
    }
    # Separate states stay separate even when they look alike today.
    key = (name if name.startswith(('Charge_', 'Wrist_Status', 'Recovery_pulse')) else name.split('-')[0], json.dumps(look, sort_keys=True))
    if key not in paints:
        # Unreal tells no capitals apart in the name of an asset: the iron's Ochre would replace the pod's ochre (Step 04).
        label, n, taken = name, 2, {known.lower() for known in looks}
        while label.lower() in taken:
            label, n = '{}_v{}'.format(name, n), n + 1
        paints[key] = label
        looks[label] = look
    return paints[key]


# ------------------------------------------------------------------------------------------------ shapes

class Shape:
    """Triangles gathered by material."""
    def __init__(self):
        self.parts = {}

    def add(self, name, v, n, uv, index, pivot=(0, 0, 0)):
        pos, nor, tex, tri = self.parts.setdefault(name, (array.array('f'), array.array('f'), array.array('f'), array.array('I')))
        base = len(pos) // 3
        for p in v:
            # Back to glTF axes, turned so that Unreal's importer lands on X outbound.
            pos.extend((p[0] - pivot[0], p[2] - pivot[2], p[1] - pivot[1]))
        for d in n:
            nor.extend((d[0], d[2], d[1]))
        tex.extend(uv)
        tri.extend(i + base for i in index)

def write(path, shapes):
    doc = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': []}], 'nodes': [], 'meshes': [], 'materials': [], 'accessors': [], 'bufferViews': []}
    blob, names = bytearray(), []
    def store(data, kind, code, wide, bounds=False):
        doc['bufferViews'].append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(data) * 4})
        a = {'bufferView': len(doc['bufferViews']) - 1, 'componentType': code, 'count': len(data) // wide, 'type': kind}
        if bounds:
            a['min'] = [min(data[i::3]) for i in range(3)]
            a['max'] = [max(data[i::3]) for i in range(3)]
        blob.extend(data.tobytes())
        doc['accessors'].append(a)
        return len(doc['accessors']) - 1
    for label, shape in shapes.items():
        prims = []
        for name, (pos, nor, tex, tri) in shape.parts.items():
            if name not in names:
                names.append(name)
                doc['materials'].append({'name': name})
            prims.append({'attributes': {'POSITION': store(pos, 'VEC3', 5126, 3, True), 'NORMAL': store(nor, 'VEC3', 5126, 3), 'TEXCOORD_0': store(tex, 'VEC2', 5126, 2)},
                          'indices': store(tri, 'SCALAR', 5125, 1), 'material': names.index(name)})
        doc['meshes'].append({'name': label, 'primitives': prims})
        doc['nodes'].append({'name': label, 'mesh': len(doc['meshes']) - 1})
        doc['scenes'][0]['nodes'].append(len(doc['nodes']) - 1)
    doc['buffers'] = [{'byteLength': len(blob)}]
    head = json.dumps(doc).encode()
    head += b' ' * (-len(head) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sIIII', b'glTF', 2, 28 + len(head) + len(blob), len(head), 0x4E4F534A) + head + struct.pack('<II', len(blob), 0x004E4942) + blob)

def islands(v, index):
    """Connected pieces as lists of triangle corners. Corners meet where their positions match."""
    ids, where = {}, []
    for p in v:
        where.append(ids.setdefault((round(p[0], 4), round(p[1], 4), round(p[2], 4)), len(ids)))
    up = list(range(len(ids)))
    def root(i):
        while up[i] != i:
            up[i] = up[up[i]]
            i = up[i]
        return i
    for t in range(0, len(index), 3):
        a = root(where[index[t]])
        for k in (1, 2):
            b = root(where[index[t + k]])
            if a != b:
                up[b] = a
    groups = {}
    for t in range(0, len(index), 3):
        groups.setdefault(root(where[index[t]]), []).append(t)
    return groups.values()

def solid(shape, v, index, least, keep=None):
    """Adds only the pieces whose longest side reaches least metres."""
    kept = total = 0
    for group in islands(v, index):
        used = {}
        for t in group:
            for k in range(3):
                used.setdefault(index[t + k], len(used))
        pts = [v[i] for i in used]
        lo = [min(p[a] for p in pts) for a in range(3)]
        hi = [max(p[a] for p in pts) for a in range(3)]
        total += 1
        if max(h - l for h, l in zip(hi, lo)) < least or (keep and not keep(lo, hi)):
            continue
        kept += 1
        shape.add('Solid', pts, [(0, 0, 1)] * len(pts), array.array('f', bytes(8 * len(pts))), [used[index[t + k]] for t in group for k in range(3)])
    return kept, total

def only_used(v, n, uv, index):
    used = {}
    for i in index:
        used.setdefault(i, len(used))
    return [v[i] for i in used], [n[i] for i in used], array.array('f', [c for i in used for c in uv[2 * i:2 * i + 2]]), [used[i] for i in index]

files = {}

pod, bays = (Glb(os.path.join('Cabin', part, name)) for part, name in MODELS)     # both measured from the deck origin
alone = {'Hatch_Port': 'Hatch_Port', 'Hatch_Starboard': 'Hatch_Starboard', 'Display_Filter': 'Display_Filter', 'Display_Exit': 'Display_Exit',
         'Recovery_beacons': 'Recovery_Beacons', 'TrunkSurface': 'Trunk_Water'}
alone.update((name, name) for name in ('Display_Clock', 'Display_Fabricator', 'Display_Cells', 'Locker_Door', 'Fabricator_Tray', 'Cell_A', 'Cell_B'))
shapes = {}
def above_floor(lo, hi):
    # The deck is walked as one flat plane, laid by the game. Anything that barely rises from it would only jolt the eye.
    # The raised deck station has its own simple blocker there too.
    station = lo[1] > .6 and hi[1] < 1.05 and lo[0] > -.85 and hi[0] < -.5 and hi[2] < .3
    return not station and not (lo[2] > -.14 and hi[2] < .08)

boxes = {}
for name, node in pod.meshes():
    pts = [p for _, v, _, _, _ in pod.pieces(node) for p in v]
    boxes[name] = [min(p[a] for p in pts) for a in range(3)], [max(p[a] for p in pts) for a in range(3)]

def open_pane(name, through, inside):
    """The part of a window left open by what stands against its cabin face, in metres: near corner, far corner.
    Through is the axis one looks along, and inside says which way along it the cabin lies."""
    lo, hi = boxes[name]
    glass, open_ = (list(lo), list(hi)), (list(lo), list(hi))
    face = glass[1 if inside > 0 else 0][through]
    across = [a for a in range(3) if a != through]
    for other, (low, high) in boxes.items():
        if other == name or high[through] < face - .002 or low[through] > face + .002:
            continue                                                  # it neither lies on the pane nor stands beside it
        for a, b in (across, across[::-1]):
            thin = high[a] - low[a] < .15 and high[b] - low[b] > .8 * (glass[1][b] - glass[0][b])
            if not thin or low[b] > glass[0][b] + .15 or high[b] < glass[1][b] - .15:
                continue                                              # only what runs along a whole side can close it
            if low[a] < glass[0][a] + .1 and high[a] > glass[0][a]:
                open_[0][a] = max(open_[0][a], high[a])
            elif high[a] > glass[1][a] - .12 and low[a] < glass[1][a]:
                open_[1][a] = min(open_[1][a], low[a])
    return open_[0], open_[1]

# Every window the diver can look through: the material of its glass, the axes across it, where it opens and the way into the cabin.
panes = {}
for name in boxes:
    if name.startswith(('Port', 'Floor port')):
        axes, into = ((0, 1), (0, 0, 1)) if name == 'Floor port' else ((0, 2), (0, -1 if boxes[name][0][1] > 0 else 1, 0))
        near, far = open_pane(name, 3 - sum(axes), sum(into))
        panes[name] = {'look': 'floor_glass' if name == 'Floor port' else 'window_glass_{}'.format(len(panes)), 'near': [near[a] for a in axes],
                       'span': [100 * (far[a] - near[a]) for a in axes], 'axes': axes, 'into': into}
        u.log('P02 art window {}: {:.1f} x {:.1f} cm open'.format(name, *panes[name]['span']))
counts = [0, 0]
for model in (pod, bays):
    for name, node in model.meshes():
        label = alone.get(name) or ('Pod_Glass' if name in panes else 'Pod_Shell')
        for look, v, n, uv, index in model.pieces(node):
            if name in panes:
                # The delivered glass would be invisible, so each pane has a look of its own, laid out from its open corner.
                pane = panes[name]
                looks[pane['look']] = dict(looks[look])
                look = pane['look']
                uv = array.array('f', [100 * (p[a] - near) / span for p in v for a, near, span in zip(pane['axes'], pane['near'], pane['span'])])
            shapes.setdefault(label, Shape()).add(look, v, n, uv, index)
            if label in ('Pod_Shell', 'Pod_Glass', 'Recovery_Beacons'):
                got = solid(shapes.setdefault('Pod_Solid', Shape()), v, index, .12, above_floor)
                counts[0] += got[0]
                counts[1] += got[1]
missing = set(alone.values()) - set(shapes)
if missing:
    raise RuntimeError('The cabin models lack {}'.format(sorted(missing)))
u.log('P02 art pod: {} of {} pieces are solid'.format(*counts))
files['Pod'] = shapes
# The screens of the bays come unlit and bare. They get the clock's glass and light, and stay dark until the game draws on them.
for name in ('Panel_Fabricator', 'Panel_Cells'):
    looks[name] = dict(looks['Panel_Clock'], Color='T_Unlit', Glow='T_Unlit')

# The delivered travel of the port leaf, for each frame at 60 a second: cm to the side, then cm down. Its twin mirrors it.
for clip in pod.doc['animations']:
    for c in clip['channels']:
        if pod.nodes[c['target']['node']]['name'] == 'Hatch_Port':
            s = clip['samplers'][c['sampler']]
            times, values = pod.flat(s['input']), pod.flat(s['output'])
            track = []
            for f in range(round(times[-1] * 60) + 1):
                k = min(max(sum(1 for t in times if t <= f / 60 + 1e-5) - 1, 0), len(times) - 2)
                w = min(max((f / 60 - times[k]) / (times[k + 1] - times[k]), 0), 1)
                x, y = [values[k * 3 + a] * (1 - w) + values[k * 3 + 3 + a] * w for a in (0, 1)]
                track.append((abs(x) * 100, max(-y * 100, 0)))
            wide = max(x for x, _ in track)
            full = next(i for i, (x, _) in enumerate(track) if x >= wide - .01)
            if max(track[0]) > .001:
                raise RuntimeError('The hatch leaf does not start at home')
            with open(os.path.join(motion, 'Hatch.track'), 'wb') as f:
                f.write(b''.join(struct.pack('<ff', *step) for step in track[:full + 1]))
            u.log('P02 art hatch leaves drop {:.1f} cm and travel {:.1f} cm in {:.2f} s'.format(max(y for _, y in track), wide, full / 60))

ice = Glb('Ice/Barrens.glb')
shapes = {}
counts = [0, 0]
for name, node in ice.meshes():
    label = name.replace('_skin', '').replace('_laminae', '')
    for look, v, n, uv, index in ice.pieces(node):
        shapes.setdefault(label, Shape()).add(look, v, n, uv, index)
        # Skins and the shelf collide whole. Broken slabs only when they are big enough to stop a swimmer.
        got = solid(shapes.setdefault(label + '_Solid', Shape()), v, index, 0 if name.endswith('_skin') or name == 'BasaltLip' else .5)
        counts[0] += got[0]
        counts[1] += got[1]
u.log('P02 art ice: {} of {} pieces are solid'.format(*counts))
files['Ice'] = shapes

sample = Glb('Ice/Inclusion.glb')
shapes = {}
for name, node in sample.meshes():
    at = node['translation']
    for look, v, n, uv, index in sample.pieces(node):
        shapes.setdefault('Loose_Silicate', Shape()).add(look, v, n, uv, index, (-at[2], at[0], at[1]))
files['Sample'] = shapes

# One square metre, image right along X and image down along Y, for everything the water shows out in the world.
card = Shape()
card.add('Solid', [(-.5, -.5, 0), (.5, -.5, 0), (.5, .5, 0), (-.5, .5, 0)], [(0, 0, 1)] * 4, array.array('f', (0, 0, 1, 0, 1, 1, 0, 1)), (0, 2, 1, 0, 3, 2))
files['Water'] = {'Water_Card': card}


# ------------------------------------------------------------------------------------------------ diver

def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]

def local(t, q, s):
    d = math.sqrt(sum(c * c for c in q))
    x, y, z, w = (c / d for c in q)
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return [[r[i][j] * s[j] for j in range(3)] + [t[i]] for i in range(3)] + [[0, 0, 0, 1]]

def inverse(m):
    a, b, c, d, e, f, g, h, i = (m[r][k] for r in range(3) for k in range(3))
    det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    return [[(e * i - f * h) / det, (c * h - b * i) / det, (b * f - c * e) / det],
            [(f * g - d * i) / det, (a * i - c * g) / det, (c * d - a * f) / det],
            [(d * h - e * g) / det, (b * g - a * h) / det, (a * e - b * d) / det]]

def polar(a):
    """Splits a 3x3 into a rotation and the stretch that comes before it."""
    size = max(math.sqrt(sum(a[r][k] ** 2 for r in range(3))) for k in range(3))
    r = [[c / size for c in row] for row in a]
    for _ in range(40):
        i = inverse(r)
        n = [[(r[y][x] + i[x][y]) / 2 for x in range(3)] for y in range(3)]
        gap = max(abs(n[y][x] - r[y][x]) for x in range(3) for y in range(3))
        r = n
        if gap < 1e-9:
            break
    return r, [[sum(r[k][y] * a[k][x] for k in range(3)) for x in range(3)] for y in range(3)]

def quaternion(m):
    w = math.sqrt(max(0, 1 + m[0][0] + m[1][1] + m[2][2])) / 2
    x = math.copysign(math.sqrt(max(0, 1 + m[0][0] - m[1][1] - m[2][2])) / 2, m[2][1] - m[1][2])
    y = math.copysign(math.sqrt(max(0, 1 - m[0][0] + m[1][1] - m[2][2])) / 2, m[0][2] - m[2][0])
    z = math.copysign(math.sqrt(max(0, 1 - m[0][0] - m[1][1] + m[2][2])) / 2, m[1][0] - m[0][1])
    d = math.sqrt(w * w + x * x + y * y + z * z)
    return [x / d, y / d, z / d, w / d]

turn = [[0, 0, -1], [1, 0, 0], [0, 1, 0]]    # glTF eye space to Unreal's

def rig(glb):
    joints = glb.doc['skins'][0]['joints']
    names = [glb.nodes[j]['name'] for j in joints]
    flat = glb.flat(glb.doc['skins'][0]['inverseBindMatrices'])
    bind = [[[flat[k * 16 + c * 4 + r] for c in range(4)] for r in range(4)] for k in range(len(joints))]
    rest = []
    for m in bind:
        i = inverse(m)
        rest.append([-sum(i[r][k] * m[k][3] for k in range(3)) for r in range(3)])
    return joints, names, bind, rest

def first(glb, clip):
    """What a clip gives each joint on its first frame, by the joint's name and the kind of value."""
    out, clip = {}, next(a for a in glb.doc['animations'] if a['name'] == clip)
    for c in clip['channels']:
        s = clip['samplers'][c['sampler']]
        values = glb.flat(s['output'])
        out[glb.nodes[c['target']['node']]['name'], c['target']['path']] = values[:len(values) // len(glb.flat(s['input']))]
    return out

mended = []    # clip, joint and frames of every rotation put right by mend, for the log

def mend(values, count):
    """Puts right the frames a baked rotation track spends between a key and the next key of the opposite sign.
    Both keys mean nearly the same rotation, but the exporter blended their numbers one by one, so the frames between pass through
    rotations that belong to neither: the arm turns right round and snaps back (director, 18 December, the left arm on the walk).
    Those frames are laid on the short way between the two keys. Returns the track and the frames changed."""
    q = [list(values[i * 4:i * 4 + 4]) for i in range(count)]
    dot = lambda a, b: sum(x * y for x, y in zip(a, b))
    def unit(a):
        d = math.sqrt(dot(a, a)) or 1
        return [x / d for x in a]
    fixed, a = [], 0
    while a < count - 2:
        for b in range(a + 2, min(a + 9, count)):
            if dot(unit(q[a]), unit(q[b])) < -.92:    # the far key is the near one negated, within 45 degrees of turn
                while b - a > 2 and dot(q[a + 1], q[b]) < 0:
                    a += 1                            # no more frames than lie between the two
                way = [unit([x - (y + x) * (i - a) / (b - a) for x, y in zip(q[a], q[b])]) for i in range(a + 1, b)]
                if max(1 - abs(dot(unit(q[i]), w)) for i, w in zip(range(a + 1, b), way)) > .015:    # some frame is 20 degrees or more astray
                    for i, w in zip(range(a + 1, b), way):
                        q[i] = w
                        fixed.append(i)
                    a = b - 1
                break
        a += 1
    return [x for one in q for x in one], fixed

def clips(glb, under=None):
    """Every clip as frames of joints: place, rotation and stretch in Unreal's eye space, cm.
    A clip that moves only some joints leaves the others where under holds them, or else where the file rests them."""
    joints, names, bind, rest = rig(glb)
    parent = {c: i for i, n in enumerate(glb.nodes) for c in n.get('children', [])}
    out = []
    for clip in glb.doc['animations']:
        tracks, frames = {}, 0
        for c in clip['channels']:
            s = clip['samplers'][c['sampler']]
            times, values = glb.flat(s['input']), glb.flat(s['output'])
            for i, t in enumerate(times):
                assert len(times) < 3 or abs(t * 60 - i) < .01, clip['name']
            if c['target']['path'] == 'rotation':
                values, fixed = mend(values, len(times))
                if fixed:
                    mended.append('{} {} {}'.format(clip['name'], glb.nodes[c['target']['node']].get('name'), fixed))
            tracks[c['target']['node'], c['target']['path']] = (len(times), values)
            frames = max(frames, round(times[-1] * 60) + 1)
        def value(i, path, f, start):
            if (i, path) not in tracks:
                held = under.get((glb.nodes[i].get('name'), path)) if under else None
                return glb.nodes[i].get(path, start) if held is None else held
            count, values = tracks[i, path]
            wide = len(values) // count
            k = min(f, count - 1)
            return values[k * wide:k * wide + wide]
        data = array.array('f')
        for f in range(frames):
            done = {}
            def world(i):
                if i not in done:
                    m = local(value(i, 'translation', f, (0, 0, 0)), value(i, 'rotation', f, (0, 0, 0, 1)), value(i, 'scale', f, (1, 1, 1)))
                    done[i] = mul(world(parent[i]), m) if i in parent else m
                return done[i]
            for k, j in enumerate(joints):
                m = mul(world(j), bind[k])
                at = [sum(m[r][c] * rest[k][c] for c in range(3)) + m[r][3] for r in range(3)]
                a = [[sum(turn[y][r] * m[r][c] * turn[x][c] for r in range(3) for c in range(3)) for x in range(3)] for y in range(3)]
                rot, stretch = polar(a)
                data.extend(100 * sum(turn[y][r] * at[r] for r in range(3)) for y in range(3))
                data.extend(quaternion(rot))
                data.extend(stretch[y][x] for y in range(3) for x in range(3))
        out.append((clip['name'], frames, data))
    return names, rest, out

diver, empty = Glb('Diver/Diver.glb'), Glb('Diver/CabinEmpty.glb')
names, rest, full = clips(diver)
other = clips(empty)
assert other[0] == names
# Step 3 revised the wrist check and nothing else. The other clips must come out the same, or the delivery is not what was approved.
CHECK = 'Wrist_Check'
again, rest_again, new = clips(Glb('Step3/Wrist/Diver.glb'))
if again != names or list(rest_again) != list(rest) or [c for c in new if c[0] != CHECK] != [c for c in full if c[0] != CHECK] or CHECK not in [c[0] for c in new]:
    raise RuntimeError('Art/Carryover/P01-Step3/Wrist/Diver.glb changes more than ' + CHECK)
full = [next(c for c in new if c[0] == CHECK) if old[0] == CHECK else old for old in full]
u.log('P02 art revision: {} taken from Step 3, {} other clips unchanged'.format(CHECK, len(full) - 1))
shapes, screen = {}, None
owner = {'P01_Screen': 'Forearm_L', 'P01_Wrist': 'Forearm_L', 'P01_Lamp_Grip': 'Lamp'}
for glb, only in ((diver, None), (empty, 'Hand_R')):     # the empty-handed study differs in this one part
    joints = rig(glb)[0]
    for name, node in glb.meshes():
        if only and name != only:
            continue
        joint = owner.get(name, name)
        k = names.index(joint)
        pivot = [sum(turn[y][r] * rest[k][r] for r in range(3)) for y in range(3)]
        label = 'Diver_' + ('Hand_R_Empty' if only else name.replace('P01_', ''))
        for p in glb.doc['meshes'][node['mesh']]['primitives']:
            which, weight = glb.flat(p['attributes']['JOINTS_0']), glb.flat(p['attributes']['WEIGHTS_0'])
            heavy = max(weight)
            assert all(which[i] == k and weight[i] >= heavy * .999 for i in range(0, len(which), 4)), name
        for look, v, n, uv, index in glb.pieces(node):
            if name == 'Harness':
                # The round seat of the helmet goes with the helmet: from inside it nobody sees it, and the eye camera hides both.
                seat, rest_of = [], []
                for group in islands(v, index):
                    pts = [v[index[t + k]] for t in group for k in range(3)]
                    size = [max(p[a] for p in pts) - min(p[a] for p in pts) for a in range(3)]
                    (seat if all(.25 < d < .285 for d in size[:2]) and size[2] < .07 else rest_of).extend(index[t + k] for t in group for k in range(3))
                if seat:
                    shapes.setdefault('Diver_Collar', Shape()).add(look, *only_used(v, n, uv, seat), pivot)
                    u.log('P02 art collar: {} triangles'.format(len(seat) // 3))
                v, n, uv, index = only_used(v, n, uv, rest_of)
            shapes.setdefault(label, Shape()).add(look, v, n, uv, index, pivot)
            if name == 'P01_Screen':
                corner = {(round(uv[2 * i]), round(uv[2 * i + 1])): [100 * (c - d) for c, d in zip(v[i], pivot)] for i in range(4)}
                screen = corner[0, 0] + corner[1, 0] + corner[1, 1] + corner[0, 1]
files['Diver'] = shapes

# ------------------------------------------------------------------------------------------------ equipment

# The locker's insert and its stock (Step 03): one mesh for each part, left where the cabin has it, like the locker's door. So each
# lies in its cradle when it is placed at the pod's origin. The three meals are one shape in three places.
stores, held = Glb('Equipment/Stores/Locker.glb'), Glb('Equipment/Stores/Scanner.glb')
for glb in (stores, held):
    for m in glb.doc['materials']:
        m['name'] = m['name'].replace(' ', '_')                       # a material becomes an asset, whose name has no spaces
shapes = {}
for name, node in stores.meshes():
    for look, v, n, uv, index in stores.pieces(node):
        shapes.setdefault('Stores_' + name, Shape()).add(look, v, n, uv, index)
if sorted(shapes) != sorted('Stores_' + name for name in STORES):
    raise RuntimeError('Art/Equipment/Stores/Locker.glb holds {} and not the nine parts of the stores'.format(sorted(shapes)))
files['Stores'] = shapes

# The scanner in the hand. It is delivered in the space of the grip: Blender's +Y along the tool toward its probes, +Z up toward its
# small display, the grip at the origin. The Lamp joint holds exactly that space, measured on the lamp it already carries, whose marks
# lie at the same places in the joint as in the lamp of the stores. So the scanner goes through the joint as the diver's file binds it
# and becomes one more part of the diver, on the joint and with the materials of the lamp's grip.
k = names.index('Lamp')
seat = inverse(rig(diver)[2][k])
if max(abs(sum(seat[r][a] * seat[r][b] for r in range(3)) - (a == b)) for a in range(3) for b in range(3)) > 1e-4:
    raise RuntimeError('The Lamp joint is bound stretched, so a tool cannot simply be set on it')
pivot = [sum(turn[y][r] * rest[k][r] for r in range(3)) for y in range(3)]
def seated(p, place, joint=rest[k]):
    tool = (p[1], p[0], p[2])                                         # from the axes pieces() gives back to Blender's
    w = [sum(seat[r][c] * tool[c] for c in range(3)) + place * joint[r] for r in range(3)]
    return (-w[2], w[0], w[1])
(name, node), = held.meshes()
if any(key in node for key in ('translation', 'rotation', 'scale')):
    raise RuntimeError('Art/Equipment/Stores/Scanner.glb is not at the origin of its grip')
shape = files['Diver']['Diver_Scanner_Grip'] = Shape()
for look, v, n, uv, index in held.pieces(node):
    shape.add(look, [seated(p, 1) for p in v], [seated(d, 0) for d in n], uv, index, pivot)
reach = [f(p[0][i::3]) * 100 for p in shape.parts.values() for f in (min, max) for i in (0, 2, 1)]
u.log('P02 art scanner grip: from {:.1f} cm behind the joint to {:.1f} cm ahead, {:.1f} cm to either side, {:.1f} cm below and {:.1f} cm above'.format(
    -min(reach[0::6]), max(reach[3::6]), max(reach[4::6]), -min(reach[2::6]), max(reach[5::6])))

# Three clips of the right arm for taking, changing and putting away a tool. The file moves the upper arm, the forearm and the hand
# and says nothing of the rest. Every other joint stands as on the first frame of Lamp_Grip, which is also the pose the three clips
# start from or end in, and the Lamp joint rides on the hand as it does there. The game lays them over the right arm alone.
ARM = ('Bicep_R', 'Forearm_R', 'Hand_R', 'Lamp')
TOOLS = {'Tool_Take': 23, 'Tool_Swap': 37, 'Tool_Stow': 19}          # frames at 60 a second, as the delivery's README gives them
again, rest_again, tool = clips(Glb('Equipment/Handling/Handling.glb'), first(diver, 'Lamp_Grip'))
tool = sorted(tool, key=lambda c: list(TOOLS).index(c[0]) if c[0] in TOOLS else -1)
if again != names or list(rest_again) != list(rest) or [(c[0], c[1]) for c in tool] != list(TOOLS.items()):
    raise RuntimeError('Art/Equipment/Handling/Handling.glb is not three clips of the lengths approved on the diver\'s joints: {}'.format([(c[0], c[1]) for c in tool]))
hold = next(c for c in full if c[0] == 'Lamp_Grip')[2][:16 * len(names)]
wide = 16 * len(names)
for name, frames, data in tool:
    for f in range(frames):
        for k, joint in enumerate(names):
            at = f * wide + k * 16
            if joint not in ARM:
                if max(abs(a - b) for a, b in zip(data[at:at + 16], hold[k * 16:k * 16 + 16])) > 1e-3:
                    raise RuntimeError('{} moves {}, which is not one of the right arm'.format(name, joint))
                data[at:at + 16] = hold[k * 16:k * 16 + 16]             # to the last bit, so nothing outside the arm can shift
    # Where the clip meets the grip: its last frame when it raises the tool, its first when it lowers one.
    meet = (frames - 1 if name == 'Tool_Take' else 0) * wide
    gap = max(abs(data[meet + names.index(joint) * 16 + i] - hold[names.index(joint) * 16 + i]) for joint in ARM for i in range(3))
    lamp, hand = names.index('Lamp') * 16, names.index('Hand_R') * 16
    loose = max(abs(data[f * wide + lamp + i] - data[f * wide + hand + i] - hold[lamp + i] + hold[hand + i]) for f in range(frames) for i in range(7))
    if gap > .05 or loose > 1e-3:
        raise RuntimeError('{} does not meet Lamp_Grip: {:.3f} cm apart, the lamp {:.4f} off the hand'.format(name, gap, loose))
    u.log('P02 art tool clip {}  {} frames  meets Lamp_Grip within {:.4f} cm'.format(name, frames, gap))

# Four clips for a diver with nothing in the right hand (Art/Equipment/Handling, Free hand): the two fin beats and both ways through the
# hatch, each as long as the clip it stands in for and the same outside the right arm. So the game can change from one to the other at
# any moment without the legs losing their beat.
FREE = ('Fin_Cruise', 'Fin_Sprint', 'Hatch_Dive', 'Hatch_Return')
again, rest_again, free = clips(Glb('Equipment/Handling/Free.glb'))
free = sorted(free, key=lambda c: FREE.index(c[0][5:]) if c[0][5:] in FREE else -1)
based = [next(c for c in full if c[0] == name) for name in FREE]
if again != names or list(rest_again) != list(rest) or [(c[0], c[1]) for c in free] != [('Free_' + c[0], c[1]) for c in based]:
    raise RuntimeError('Art/Equipment/Handling/Free.glb is not the four free-hand clips at the lengths of the clips they replace: {}'.format([(c[0], c[1]) for c in free]))
for (name, frames, data), (_, _, base) in zip(free, based):
    moved = 0
    for f in range(frames):
        for k, joint in enumerate(names):
            at = f * wide + k * 16
            if joint not in ARM:
                if max(abs(a - b) for a, b in zip(data[at:at + 16], base[at:at + 16])) > 1e-3:
                    raise RuntimeError('{} moves {}, which is not one of the right arm'.format(name, joint))
                data[at:at + 16] = base[at:at + 16]
            elif joint == 'Hand_R':
                moved = max(moved, sum((a - b) ** 2 for a, b in zip(data[at:at + 3], base[at:at + 3])) ** .5)
    u.log('P02 art free clip {}  {} frames  the right hand up to {:.1f} cm from where it holds the lamp'.format(name, frames, moved))

# The raised pickup (Art/Expedition/Gather, director, 18 December, 23:35): the left hand sweeps across the middle of the view and covers
# the piece as it is taken, 24 frames in. The game lays it over the left arm alone, in place of Inspect, for gathering only. The file
# is not in the delivery's Import.csv, so it is checked by its joints and its length and not by a hash.
again, rest_again, reach = clips(Glb('Expedition/Gather/Gather.glb'))
if again != names or list(rest_again) != list(rest) or [(c[0], c[1]) for c in reach] != [('Gather', 57)]:
    raise RuntimeError('Art/Expedition/Gather/Gather.glb is not the one Gather clip of 57 frames on the diver\'s joints: {}'.format([(c[0], c[1]) for c in reach]))
u.log('P02 art gather clip  57 frames')

# Eating and drinking (Step 07): the left glove at the helmet's seal, 1.5 and 1.8 seconds, laid over the left arm alone like the pickup.
again, rest_again, feed = clips(Glb('Vitals/Consume.glb'))
if again != names or list(rest_again) != list(rest) or sorted((c[0], c[1]) for c in feed) != [('Drink', 109), ('Eat', 91)]:
    raise RuntimeError('Art/Vitals/Consume.glb is not the two clips approved on the diver\'s joints: {}'.format([(c[0], c[1]) for c in feed]))

# ------------------------------------------------------------------------------------------------ expedition

# What the diver finds under the ice (Step 04). Each ore comes loose, with its origin at its centre, and as the bed it leaves in the
# ice, whose origin lies on the surface of the ice with Z out into the water. The loose ice has no bed. All of them keep their own
# origin and none collides: the game places them and finds them by its own traces.
def whole(path):
    """The one mesh of a file, which has to stand at the file's origin."""
    glb = Glb('Expedition/' + path)
    (_, node), = glb.meshes()
    if any(key in node for key in ('translation', 'rotation', 'scale')):
        raise RuntimeError('Art/Expedition/{} is not at its origin'.format(path))
    return glb, node

# Step 05, Deposits 10: the Step 04 ores, their beds and the loose ice are no longer brought in. The delivery's list above still holds
# them to their sums. In their place come three beds of rock and three variants of each ore and of the loose ice, at the delivered
# size. A bed's origin lies on the surface of the ice with Z out into the water. A sample's origin is at its middle, and the game
# stands it on the floor of the bed's divot by the lowest point of its shape. Each is held to the delivery's Dimensions.csv.
# A swimmer meets every one of them by its own triangles (director, 22 December), which the import below turns on for this group.
shapes = {}
for name, label in DEPOSITS.items():
    glb = Glb('Deposits/' + name)
    (_, node), = glb.meshes()
    if any(key in node for key in ('translation', 'rotation', 'scale')):
        raise RuntimeError('Art/Deposits/{} is not at its origin'.format(name))
    every = []
    for look, v, n, uv, index in glb.pieces(node):
        shapes.setdefault(label, Shape()).add(look, v, n, uv, index)
        every += v
    row = sizes[name]
    span = [max(p[i] for p in every) - min(p[i] for p in every) for i in range(3)]
    said = [float(row[key]) for key in ('Y_m', 'X_m', 'Z_m')]            # the file's X is the game's Y
    count = sum(len(p[3]) for p in shapes[label].parts.values()) // 3
    if max(abs(a - b) for a, b in zip(span, said)) > 1e-4 or abs(min(p[2] for p in every) + float(row['OriginAboveBase_m'])) > 1e-4 or count != int(row['Triangles']):
        raise RuntimeError('Art/Deposits/{} is not as its Dimensions.csv says: {} m, {} triangles, lowest at {:.4f}'.format(name, span, count, min(p[2] for p in every)))
    u.log('P02 art deposit {}: {:.1f} x {:.1f} x {:.1f} cm, its origin {:.1f} cm above its lowest point'.format(label, *(100 * c for c in span), -100 * min(p[2] for p in every)))
files['Geology'] = shapes

# The four seams of the ceiling route. Each hangs from the underside of the ice, where its origin lies, as teeth to either side of
# a gap the swimmer follows. A tooth is delivered as layers of several materials that meet edge to edge, so the layers are joined
# back into teeth before any is measured. The solid twin holds each tooth of half a metre or more as its own triangles and nothing
# around them, and the gap down the middle is checked: no solid triangle may reach into it or across it.
shapes = {}
for name, gap in SEAMS.items():
    glb, node = whole('Route/{}.glb'.format(name))
    every, corners = [], []
    for look, v, n, uv, index in glb.pieces(node):
        shapes.setdefault('Seam_' + name, Shape()).add(look, v, n, uv, index)
        base = len(every)
        every.extend(v)
        corners.extend(i + base for i in index)
    twin = shapes['Seam_{}_Solid'.format(name)] = Shape()
    teeth = solid(twin, every, corners, .5)
    across = twin.parts['Solid'][0][2::3]                             # metres to the right of the origin, for every corner in turn
    order = twin.parts['Solid'][3]
    crossing = sum(1 for t in range(0, len(order), 3) if min(across[order[t + k]] for k in range(3)) < 0 < max(across[order[t + k]] for k in range(3)))
    nearest = min(abs(c) for c in across)
    if crossing or nearest < gap - .01:
        raise RuntimeError('Seam_{}_Solid closes the gap: {} triangles cross the middle and the nearest comes within {:.2f} m of it, where {:.2f} m has to stay open'.format(name, crossing, nearest, gap))
    u.log('P02 art seam {}: {} of {} teeth are solid, each on its own. Open to {:.1f} cm either side of the middle'.format(name, *teeth, 100 * nearest))
files['Seams'] = shapes

u.log('P02 art mended rotations, frames baked between keys of opposite sign: {}'.format('; '.join(mended) or 'none'))
with open(os.path.join(motion, 'Diver.clips'), 'wb') as f:
    f.write(struct.pack('<4sii12f', b'P02M', len(names), len(full) + len(other[2]) + len(tool) + len(free) + len(reach) + len(feed), *screen))
    for name in names:
        f.write(name.encode().ljust(32, b'\0'))
    for prefix, group in (('', full), ('Empty_', other[2]), ('', tool), ('', free), ('', reach), ('', feed)):
        for name, frames, data in group:
            f.write((prefix + name).encode().ljust(32, b'\0') + struct.pack('<i', frames) + data.tobytes())
            u.log('P02 art clip {}{}  {:.2f} s'.format(prefix, name, (frames - 1) / 60))


# ------------------------------------------------------------------------------------------------ import

def fetch(path, name, where=folder, options=None):
    task = u.AssetImportTask()
    for key, value in (('filename', path), ('destination_path', where), ('destination_name', name), ('replace_existing', True), ('automated', True), ('save', False)):
        task.set_editor_property(key, value)
    if options:
        task.set_editor_property('options', options)
    tools.import_asset_tasks([task])
    return task

def png(path, size, color):
    row = b'\0' + bytes(color) * size
    chunk = lambda tag, data: struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', size, size, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(row * size)) + chunk(b'IEND', b''))

pictures = set()

def picture(path, name, kind):
    fetch(path, name)
    pictures.add(name)
    t = assets.load_asset(folder + '/' + name)
    if not isinstance(t, u.Texture2D):
        raise RuntimeError('Import failed ' + name)
    if kind == 'Normal':
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property('srgb', False)
        t.set_editor_property('flip_green_channel', name != 'T_Flat')     # delivered for OpenGL
        t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
    elif kind == 'Orm':
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property('srgb', False)
    elif kind in ('Sheet', 'Sprite'):
        # Shown for a moment and needed at once: compressed, and always in memory.
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_BC7)
        t.set_editor_property('never_stream', True)
        if kind == 'Sheet':
            t.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
            t.set_editor_property('max_texture_size', 1280)
    elif kind == 'Bump':
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property('srgb', False)
        t.set_editor_property('flip_green_channel', False)                # delivered with green down the image, as Unreal wants it
        t.set_editor_property('never_stream', True)
        t.set_editor_property('max_texture_size', 1024)
    elif kind == 'Mask':
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS)
        t.set_editor_property('srgb', False)
        t.set_editor_property('never_stream', True)
    elif kind == 'Glass':
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property('never_stream', True)
    elif kind == 'Plate':
        # A picture of the inventory, drawn flat on the screen: the colours of the file, its own alpha beside them and not multiplied
        # in, no smaller copies and no block compression. All of it is in memory, and nothing repeats past its edge.
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property('srgb', True)
        t.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property('never_stream', True)
        t.set_editor_property('address_x', u.TextureAddress.TA_CLAMP)
        t.set_editor_property('address_y', u.TextureAddress.TA_CLAMP)
    elif kind in ('Stencil', 'Glyphs'):
        # White, with the ink in its alpha, which the game stamps onto its screens. The alpha stays as delivered: eight bits, no block
        # compression. All of it is in memory, because the screens are drawn at start-up, and nothing repeats past its edge.
        t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
        t.set_editor_property('srgb', False)
        t.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
        t.set_editor_property('never_stream', True)
        t.set_editor_property('address_x', u.TextureAddress.TA_CLAMP)
        t.set_editor_property('address_y', u.TextureAddress.TA_CLAMP)
        if kind == 'Glyphs':
            # Letters 200 pixels high are drawn as small as 37, so the sheet keeps smaller copies. Each is the plain mean of four pixels,
            # with no sharpening. Cells stand 16 pixels apart, so down to the copy a sixteenth the size no letter picks up its neighbour.
            t.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            t.set_editor_property('filter', u.TextureFilter.TF_TRILINEAR)
        else:
            # Drawn larger than it is.
            t.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            t.set_editor_property('filter', u.TextureFilter.TF_BILINEAR)
    else:
        t.set_editor_property('srgb', True)
    if not assets.save_loaded_asset(t, False):
        raise RuntimeError('Save failed ' + name)
    return t

loaded = {}
for name, color, kind in (('T_White', (255, 255, 255), 'Color'), ('T_Plain', (255, 255, 255), 'Orm'), ('T_Flat', (128, 128, 255), 'Normal'), ('T_Unlit', (0, 0, 0), 'Color')):
    path = os.path.join(work, name + '.png')
    png(path, 8, color)
    loaded[name] = picture(path, name, kind)
repaint = {looks['Panel_Plate']['Color']: open(os.path.join(source, 'Step3', 'Pod', 'Plate.png'), 'rb').read()}
for name, data, kind in textures.values():
    if name in repaint:
        data, old = repaint[name], data
        if data[16:24] != old[16:24]:
            raise RuntimeError('Art/Carryover/P01-Step3/Pod/Plate.png is not the size of the plate it replaces')
        u.log('P02 art revision: {} repainted'.format(name))
    path = os.path.join(work, name + '.png')
    with open(path, 'wb') as f:
        f.write(data)
    loaded[name] = picture(path, name, kind)
for name, (part, path, kind) in masks.items():
    t = picture(os.path.join(source, 'Cabin', part, path), name, kind)
    u.log('P02 art mask {}  {} x {}  {}  sRGB {}  {}  {}  {}  never streamed {}'.format(name, t.blueprint_get_size_x(), t.blueprint_get_size_y(),
        *(str(t.get_editor_property(key)).split('.')[-1].split(':')[0] for key in ('compression_settings', 'srgb', 'mip_gen_settings', 'filter', 'address_x')), t.get_editor_property('never_stream')))
for name, path in plates.items():                                    # the inventory's items, cells and keys (Step 03)
    t = picture(os.path.join(source, 'Equipment', *path.split('/')), name, 'Plate')
    u.log('P02 art plate {}  {} x {}  {}  sRGB {}  {}  never streamed {}'.format(name, t.blueprint_get_size_x(), t.blueprint_get_size_y(),
        *(str(t.get_editor_property(key)).split('.')[-1].split(':')[0] for key in ('compression_settings', 'srgb', 'mip_gen_settings')), t.get_editor_property('never_stream')))
def told(t, *keys):
    return [str(t.get_editor_property(key)).split('.')[-1].split(':')[0] for key in keys]
for name, path in stencils.items():                                  # the plates of the screens (Step 04): white, the ink in the alpha, like the masks
    t = picture(os.path.join(source, 'Expedition', *path.split('/')), name, 'Stencil')
    u.log('P02 art plate {}  {} x {}  {}  sRGB {}  {}  {}  {}  never streamed {}'.format(name, t.blueprint_get_size_x(), t.blueprint_get_size_y(),
        *told(t, 'compression_settings', 'srgb', 'mip_gen_settings', 'filter', 'address_x'), t.get_editor_property('never_stream')))
for name, path in cutouts.items():                                   # the damage and the four pictures of what is found: colour with its own alpha
    t = loaded[name] = picture(os.path.join(source, 'Expedition', *path.split('/')), name, 'Plate')
    u.log('P02 art plate {}  {} x {}  {}  sRGB {}  {}  never streamed {}'.format(name, t.blueprint_get_size_x(), t.blueprint_get_size_y(),
        *told(t, 'compression_settings', 'srgb', 'mip_gen_settings'), t.get_editor_property('never_stream')))
for name, path in MADE.items():                                      # the fabricator's service tray, lever and parts (Step 05): colour with its own alpha
    t = loaded[name] = picture(os.path.join(source, 'Fabrication', path), name, 'Plate')
    u.log('P02 art plate {}  {} x {}  {}  sRGB {}  {}  never streamed {}'.format(name, t.blueprint_get_size_x(), t.blueprint_get_size_y(),
        *told(t, 'compression_settings', 'srgb', 'mip_gen_settings'), t.get_editor_property('never_stream')))
for name, path in symbols.items():                                   # the new dials' symbols (Step 07): white, the ink in the alpha
    picture(os.path.join(source, 'Vitals', *path.split('/')), name, 'Stencil')
for name, path in supplies.items():                                  # and the pictures of the meal, the water and the ice: colour with its own alpha
    loaded[name] = picture(os.path.join(source, 'Vitals', path), name, 'Plate')
for name in ('Seal', 'Scuffs'):
    picture(os.path.join(source, 'Glass', name + '.png'), 'Glass_' + name, 'Glass')

# The water of a crossing (P01-C, hatch impact). Only the listed files, each checked: 48 pictures of the glass, the bubbles, the ring
# the boots make and the mask of the wet deck.
impact = os.path.join(project, '..', 'Art', 'Carryover', 'P01-Impact')
listed = {}
for i in range(24):
    listed['Water/Plunge/PNG/Sheet-{:02d}.png'.format(i)] = 'Glass_Plunge_{:02d}'.format(i), 'Sheet'
    listed['Water/Exit/PNG/Sheet-{:02d}.png'.format(i)] = 'Glass_Exit_{:02d}'.format(i), 'Sheet'
for i in range(16):
    listed['Water/Trunk/Boot-{:02d}.png'.format(i)] = 'Water_Ring_{:02d}'.format(i), 'Sprite'
for what, count in (('Cluster', 3), ('Single', 4)):
    for i in range(count):
        listed['Water/Plume/{}-{}.png'.format(what, i)] = 'Water_{}_{}'.format(what, i), 'Sprite'
        listed['Water/Plume/{}-{}-N.png'.format(what, i)] = 'Water_{}_{}_N'.format(what, i), 'Bump'
listed['Water/Deck-Wetness.png'] = 'Water_Deck', 'Mask'
rows = {r['Asset']: r for r in csv.DictReader(open(os.path.join(impact, 'Import.csv'))) if r['Asset'].startswith('Water/')}
if set(rows) != set(listed):
    raise RuntimeError('Impact manifest lists other water files than expected: {}'.format(sorted(set(rows) ^ set(listed))))
checked = {}
for asset in listed:                                                  # all of them before the first is used, so no import mixes two versions
    checked[asset] = open(os.path.join(impact, asset), 'rb').read()
    if hashlib.sha256(checked[asset]).hexdigest().upper() != rows[asset]['SHA256']:
        raise RuntimeError('Impact manifest mismatch ' + asset)
for asset, (name, kind) in listed.items():
    copy = os.path.join(work, name + '.png')
    with open(copy, 'wb') as f:
        f.write(checked.pop(asset))
    loaded[name] = picture(copy, name, kind)
u.log('P02 art hatch water: {} pictures match the impact manifest'.format(len(listed)))
water = os.path.join(project, '..', 'Art', 'Carryover', 'Instruments')

# P01-D exposure art: frost and heat on the glass, and the dark that closes in when there is no air. Then the type for the dials.
for name in ('Frost-Rime', 'Frost-Spread', 'Heat-Edge', 'Heat-Rise', 'Breath-Peripheral', 'Breath-Narrow'):
    copy = os.path.join(work, 'Glass_' + name.replace('-', '_') + '.png')
    shutil.copyfile(os.path.join(water, 'PNG', name + '.png'), copy)
    picture(copy, 'Glass_' + name.replace('-', '_'), 'Glass')
kind = os.path.join(project, 'Content', 'P02Type')
os.makedirs(kind, exist_ok=True)
for name in ('IBMPlexMono-Medium.ttf', 'OFL.txt'):
    shutil.copyfile(os.path.join(project, '..', 'Art', 'Carryover', 'Fonts', 'IBM-Plex-Mono', name), os.path.join(kind, name))

def phosphor():
    """Adds the approved bleed and raster to a picture of sharp marks. Works in the colours of the files, as they do."""
    path = folder + '/M_Phosphor'
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset('M_Phosphor', folder, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('material_domain', u.MaterialDomain.MD_UI)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    code = lib.create_material_expression(m, u.MaterialExpressionCustom, -400, 0)
    code.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
    code.set_editor_property('description', 'Phosphor')
    code.set_editor_property('code', PHOSPHOR)
    marks = lib.create_material_expression(m, u.MaterialExpressionTextureObjectParameter, -900, 0)
    marks.set_editor_property('parameter_name', 'Marks')
    marks.set_editor_property('texture', loaded['T_White'])
    marks.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    units = lib.create_material_expression(m, u.MaterialExpressionVectorParameter, -900, 250)
    units.set_editor_property('parameter_name', 'Units')
    units.set_editor_property('default_value', u.LinearColor(320, 192, 1, 0))
    where = lib.create_material_expression(m, u.MaterialExpressionTextureCoordinate, -900, 500)
    inputs = []
    for name in ('Marks', 'Units', 'UV', 'Less'):
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        inputs.append(pin)
    code.set_editor_property('inputs', inputs)
    clear = lib.create_material_expression(m, u.MaterialExpressionComponentMask, -150, 200)
    solid = lib.create_material_expression(m, u.MaterialExpressionComponentMask, -150, 0)
    for c in 'rgba':
        clear.set_editor_property(c, c == 'a')
        solid.set_editor_property(c, c != 'a')
    for a, b, pin in ((marks, code, 'Marks'), (units, code, 'Units'), (where, code, 'UV'), (code, clear, ''), (code, solid, '')):
        if not lib.connect_material_expressions(a, '', b, pin):
            raise RuntimeError('M_Phosphor: ' + pin)
    if not lib.connect_material_expressions(units, 'A', code, 'Less'):     # the parameter's plain output has three channels only
        raise RuntimeError('M_Phosphor: Less')
    if not lib.connect_material_property(solid, '', u.MaterialProperty.MP_EMISSIVE_COLOR) or not lib.connect_material_property(clear, '', u.MaterialProperty.MP_OPACITY):
        raise RuntimeError('M_Phosphor: output')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Phosphor')

# Units.xy is the size of the picture in pixels of the approved layout. Units.z is 0 for the visor, 1 for the wrist screen, which has its own
# glass, and 2 for the pod's panels, whose glass is flat and darker. Less, the alpha of Units, is the share of the bleed taken away: 0 for the instruments of
# Prototype 01, more for the terminals selected in Step 02, whose reversed labels the full bleed fills in.
PHOSPHOR = """
float2 step_ = fwidth(UV);
float3 sharp = 0;
for (int i = 0; i < 4; i++) sharp += Texture2DSampleLevel(Marks, MarksSampler, UV + step_ * (float2(i & 1, i >> 1) - .5) * .5, 0).rgb * .25;
float4 tight = 0, wide = 0;
for (int k = 0; k < 40; k++)
{
    float r = sqrt((k + .5) / 40) * 2.3, w = exp(-r * r / 2);          // in units of the blur radius
    float2 d = float2(cos(k * 2.399963), sin(k * 2.399963)) * r / Units.xy;
    tight += float4(Texture2DSampleLevel(Marks, MarksSampler, UV + d * 1.15, 0).rgb, 1) * w;
    wide += float4(Texture2DSampleLevel(Marks, MarksSampler, UV + d * 3.7, 0).rgb, 1) * w;
}
tight.rgb /= tight.a;
wide.rgb /= wide.a;
#define COVER(c) saturate(c.g / .957)
float3 halo = (tight.rgb + wide.rgb * (1 - COVER(tight))) * .7 * (1 - Less);
float3 glow = sharp + halo * (1 - COVER(sharp));
float cover = COVER(sharp) + COVER(halo) * (1 - COVER(sharp));
float foot = step_.y * Units.y / 3, row = UV.y * Units.y / 3;           // one row in three is dark, faded out before it can shimmer
float line_ = saturate((1. / 6 - abs(frac(row + 1. / 3) - .5)) / max(foot, .001) + .5);
line_ = lerp(line_, 1. / 3, smoothstep(.45, .8, foot));
float3 color;
if (Units.z > .5)
{
    float3 back = lerp(float3(.0235, .161, .043), float3(.008, .063, .02), saturate(length(UV - .5) / .72));
    if (Units.z > 1.5) back = float3(.012, .09, .0235);
    color = (back * (1 - cover) + glow) * (1 - .54 * line_) + float3(0, .035, 0) * .54 * line_;
    cover = 1;
}
else
{
    color = cover > .001 ? glow / cover : glow;
    cover *= 1 - .467 * line_;
}
color = saturate(color);
if (Units.z < .5) return float4(color, cover);                         // the visor is drawn straight onto the finished picture
// The wrist screen is a light in the scene. Film tone washes bright colours out, so it starts with more colour than the files have.
color = color < .04045 ? color / 12.92 : pow((color + .055) / 1.055, 2.4);
return float4(max(0, lerp(dot(color, float3(.2126, .7152, .0722)), color, 1.2)), 1);
"""
phosphor()

def visor():
    """Gives the world the color and softness of the water in front of it, lays the arms over it, then bends both through the
    water on the glass. Runs before bloom and tone."""
    path = folder + '/M_Visor'
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset('M_Visor', folder, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
    m.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
    code = lib.create_material_expression(m, u.MaterialExpressionCustom, -400, 0)
    code.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    code.set_editor_property('description', 'Arms and water')
    code.set_editor_property('code', VISOR)
    world = lib.create_material_expression(m, u.MaterialExpressionSceneTexture, -900, -300)
    world.set_editor_property('scene_texture_id', u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    depth = lib.create_material_expression(m, u.MaterialExpressionSceneTexture, -900, -600)
    depth.set_editor_property('scene_texture_id', u.SceneTextureId.PPI_SCENE_DEPTH)
    pins = [('World', world, 'Color'), ('Deep', depth, 'Color')]
    for i, (name, default) in enumerate((('Arms', 'T_White'), ('Sheet', 'Glass_Exit_23'), ('Next', 'Glass_Exit_23'))):
        t = lib.create_material_expression(m, u.MaterialExpressionTextureObjectParameter, -900, 200 * i)
        t.set_editor_property('parameter_name', name)
        t.set_editor_property('texture', loaded[default])
        t.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        pins.append((name, t, ''))
    for i, (name, value) in enumerate((('Frame', -1), ('Sink', 0), ('Lift', 0), ('Mix', 0), ('Murk', 0), ('Pale', 0), ('Glare', 0), ('ArmPale', 0))):
        t = lib.create_material_expression(m, u.MaterialExpressionScalarParameter, -900, 1200 + 100 * i)
        t.set_editor_property('parameter_name', name)
        t.set_editor_property('default_value', value)
        pins.append((name, t, ''))
    for i, name in enumerate(('Absorb', 'Soften', 'ArmTint', 'ArmHaze', 'LampAt', 'Abyss', 'LampEye', 'AimEye', 'Shaft', 'ShaftTint', 'Port', 'Starboard', 'Home', 'Lens', 'Rim', 'Glint')):   # what each holds is said where Visor.cpp sets it
        t = lib.create_material_expression(m, u.MaterialExpressionVectorParameter, -900, 2000 + 200 * i)
        t.set_editor_property('parameter_name', name)
        t.set_editor_property('default_value', u.LinearColor(0, 0, 0, 0))
        pins.append((name, t, ''))
    inputs = []
    for name, _, _ in pins:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        inputs.append(pin)
    code.set_editor_property('inputs', inputs)
    for name, node, out in pins:
        if not lib.connect_material_expressions(node, out, code, name):
            raise RuntimeError('M_Visor: ' + name)
    if not lib.connect_material_property(code, '', u.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('M_Visor: emissive')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Visor')

VISOR = """
struct FWater
{
    float Dot(float2 p)                                               // whole numbers only, so neighbours agree exactly
    {
        uint2 v = uint2(int2(p) + 4096);
        uint h = (v.x * 1664525u) ^ (v.y * 1013904223u);
        h = (h ^ (h >> 15)) * 2246822519u;
        h = (h ^ (h >> 13)) * 3266489917u;
        return float((h ^ (h >> 16)) & 65535u) / 65535.;
    }
    float Soft(float2 p)
    {
        float2 i = floor(p), f = frac(p);
        f = f * f * (3 - 2 * f);
        return lerp(lerp(Dot(i), Dot(i + float2(1, 0)), f.x), lerp(Dot(i + float2(0, 1)), Dot(i + 1), f.x), f.y);
    }
    float Wave(float2 p) { return Soft(p) * .6 + Soft(p * 2.1 + 17) * .3 + Soft(p * 4.3 + 41) * .1; }
    // Warm light nearly keeps its color. By the physics the pod's amber would turn green on the way, and it is the way home.
    float3 Through(float3 c, float metres, float3 absorb, float pale, float murk)
    {
        float warm = smoothstep(1.2, 2.5, c.r / (c.b + .0005));
        c *= exp(-float3(absorb.xy, 0) * (1 - .8 * warm) * min(metres, absorb.z) * murk);
        return lerp(c, dot(c, float3(.25, .6, .15)) * float3(.45, 1.05, 1.6), pale * murk * (1 - warm));
    }
    // Light of the lamp that the water between here and the thing in view sends to the eye, summed along the line of sight at
    // equal angles seen from the lamp. The renderer's own fog shows the beam's first metres and its shadows, and only at high settings.
    float Beam(float3 ray, float metres, float3 lamp, float3 aim, float outer, float longest)
    {
        float closest = dot(lamp, ray) / dot(ray, ray), away = max(length(ray * closest - lamp), .06), stretch = length(ray);
        float from = atan(-closest * stretch / away), to = atan((min(metres, 40) - closest) * stretch / away), sum = 0;
        for (int i = 0; i < 18; i++)
        {
            float along = away * tan(lerp(from, to, (i + .5) / 18));
            float3 off = ray * (closest + along / stretch) - lamp;
            float gone = length(off), inside = saturate((dot(off / gone, aim) - outer) / (1 - outer));
            sum += inside * inside * exp(-.05 * (gone + max(closest + along / stretch, 0))) / (gone + .5) * (1 - smoothstep(.75, 1.1, gone / longest)) * (away * away + along * along) / away;
        }
        return sum * max(to - from, 0) / 18;
    }
    // A small lamp far off spreads into a soft spot in the water. It is thinner than a pixel by itself and would be lost.
    float Spot(float2 at, float3 lamp, float shown)
    {
        return lamp.x > .5 ? shown * (exp(-dot(at, at) / .000036) + .22 / (1 + dot(at, at) / .00016) * exp(-dot(at, at) / .002)) : 0;
    }
    // A lamp in one sample of many would print the pattern of the samples. It counts for little here and has its own spot below.
    // The amber of the recovery lamps is held back sooner: its half covered edge pixels would each leave a faint ring.
    float3 Even(float3 c) { return c / (1 + 8 * max(max(c.r, max(c.g, c.b)) - lerp(1, .2, smoothstep(1.2, 2.5, c.r / (c.b + .0005))), 0)); }
    float2 Bend(float2 px) { return float2(Wave(px * float2(.012, .007)), Wave(px * float2(.012, .007) + 93)) - .5; }
};
// The lens asks for a little more than the picture holds at its corners. The picture is folded back there, under the rim, rather than drawn out in streaks.
#define EDGE(at) clamp(1 - abs(1 - abs(at)), .0015, .9985)
#define DEEP(at) (SceneTextureLookup(ViewportUVToSceneTextureUV(EDGE(at), 1), 1, false).r * .01)
#define WORLD(at) SceneTextureLookup(ViewportUVToSceneTextureUV(EDGE(at), 14), 14, true).rgb
// Mix is only used while the glass is getting wet, so the last dry patches close instead of vanishing.
#define FILM(at) (Mix > 0 ? lerp(Texture2DSampleLevel(Sheet, SheetSampler, at, 0), Texture2DSampleLevel(Next, NextSampler, at, 0), Mix) : Texture2DSampleLevel(Sheet, SheetSampler, at, 0))
FWater Water;
float2 uv = GetViewportUV(Parameters);
// The faceplate is glass whose rim turns back toward the face (director, 18 December, concept B of Verification/Step-02/LensConcepts):
// the middle is not bent at all, and a thin band along the rim is. The band lies inside the rim's own inner outline, a rounded rectangle
// Rim.y half heights of the view in from the edge of the picture with corners of the radius Rim.x, and is Lens.y half heights wide. The
// view is taken from further out, straight out through the rim, by the square of the depth into the band: nothing where the band
// begins, so there is no line to see, and the full way at the outline, where it is as much as the eye's camera sees wider than usual
// (1 / Lens.z - 1 half heights, Visor.cpp). Red and blue part by Rim.z of that way, as light does in the turn of thick glass. The sea,
// the arms and the water on the glass bend together. The band rides on the glass: where the faceplate has left the view, only the
// wider picture is brought back to size, and the middle keeps its place and size all the way down.
float edge = 0;                                                       // the share of the full way a place is bent by: 0 inside the band, 1 at the rim
float glow = 0;                                                       // the same for the light the turn of the glass catches, which reaches further in
float2 out_way = 0;                                                   // straight out through the rim, down the picture counted as more
float2 red = uv, blue = uv;
{
    float2 lens = uv * 2 - 1;
    float2 push = 0;
    if (uv.y + Lift < 1)
    {
        float2 half_view = float2(View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w, 1);
        float2 glass = (lens + float2(0, 2 * Lift)) * half_view;      // from the middle of the glass, in half heights
        float2 corner = abs(glass) - (half_view - Rim.y - Rim.x);
        float beyond = length(max(corner, 0)) + min(max(corner.x, corner.y), 0) - Rim.x;   // 0 on the rim's inner outline, less inside
        out_way = (corner.x > 0 && corner.y > 0 ? normalize(max(corner, 1e-5)) : corner.x > corner.y ? float2(1, 0) : float2(0, 1)) * sign(glass);
        float share = saturate(1 + beyond / max(Lens.y, .001));
        edge = share * share;
        glow = pow(saturate(1 + beyond / max(Lens.y * 1.6, .001)), 1.6);
        push = out_way * (1 / max(Lens.z, .1) - 1) * edge / half_view;
    }
    uv = (lens + push) * Lens.z * .5 + .5;
    red = (lens + push * (1 - Rim.z)) * Lens.z * .5 + .5;
    blue = (lens + push * (1 + Rim.z)) * Lens.z * .5 + .5;
}
float2 bend = 0;
float4 film = 0;
if (Frame >= 0)
{
    float2 on = uv + float2(0, Lift);                                 // the place on the glass, which may be on its way up
    if (on.y < 1)
    {
        film = FILM(on);
        // The picture's own coverage says where water is and how thick, so nothing bends where there is none.
        float2 d = float2(1.5 / 1280, 1.5 / 720);
        float2 slope = float2(FILM(on + float2(d.x, 0)).a - FILM(on - float2(d.x, 0)).a, FILM(on + float2(0, d.y)).a - FILM(on - float2(0, d.y)).a);
        slope *= smoothstep(.08, .3, length(slope));                  // outlines bend, the grain of the compressed picture does not
        float there = smoothstep(.02, .16, film.a);
        float2 px = float2(on.x * 1280, on.y * 720 - (Sink > .5 ? -Frame : Frame) * 9);
        bend = (Water.Bend(px) * float2(85. / 1280, 85. / 720) - slope * float2(14. / 1280, 14. / 720)) * there;
    }
}
float2 at = uv + bend;
float3 world = WORLD(at);
if (edge > 0)
{
    world.r = WORLD(red + bend).r;
    world.b = WORLD(blue + bend).b;
    // The turn of the glass also softens what is seen through it. Glint.x: the share of the softened picture at the rim.
    float2 wide = 1.5 * max(View.ViewSizeAndInvSize.y / 720, 1) * View.ViewSizeAndInvSize.zw;
    float3 around = (WORLD(at + wide) + WORLD(at - wide) + WORLD(at + wide * float2(1, -1)) + WORLD(at + wide * float2(-1, 1))) * .25;
    world = lerp(world, around, saturate(Glint.x * edge));
}
if (Murk > 0)
{
    // Water scatters light a little on its way to the eye, so outlines soften with distance. Nearer things are left out of the
    // blur of what lies behind them, or their outlines would bleed into open water.
    float far = DEEP(at), soft = smoothstep(Soften.x, Soften.y, far);
    float reach = soft * Murk * Soften.z * View.ViewSizeAndInvSize.y / 1080;
    if (reach > .25)
    {
        float3 centre = world;
        float count = 1;
        for (int n = 0; n < 12; n++)
        {
            float turn = n * 2.39996;
            float2 to = at + float2(cos(turn), sin(turn)) * sqrt((n + .5) / 12) * reach * View.ViewSizeAndInvSize.zw;
            float weight = smoothstep(.6, .85, DEEP(to) / far);
            world += Water.Even(WORLD(to)) * weight;
            count += weight;
        }
        world = lerp(world / count, centre, saturate(max(centre.r, centre.b) - 1));   // a lamp stays a point. Its softness comes from its own spot
    }
    // Light from far things also strays widely. It lowers their contrast and takes the edge off whatever is lit. Near things do
    // not give any, and no single lamp may print its own pattern.
    float share = Glare * soft * Murk;
    float3 stray = 0;
    for (int m = 0; m < 16; m++)
    {
        float turn = m * 2.39996 + 1;
        float2 to = at + float2(cos(turn), sin(turn)) * sqrt((m + .5) / 16) * .034 * float2(View.ViewSizeAndInvSize.y * View.ViewSizeAndInvSize.z, 1);
        stray += Water.Even(WORLD(to)) * smoothstep(Soften.x, Soften.y, DEEP(to)) / 16;
    }
    world = world * (1 - share) + stray * Glare * Murk * smoothstep(Soften.x * .5, Soften.x, far);
    world = Water.Through(world, far, Absorb, Pale * soft, Murk) + Abyss * Murk * (1 - exp(-far * .6));
}
float2 half_ = .25 / View.ViewSizeAndInvSize.xy;
float4 arms = 0;
for (int k = 0; k < 4; k++) arms += Texture2DSampleLevel(Arms, ArmsSampler, uv + bend + half_ * float2(k & 1 ? 1 : -1, k & 2 ? 1 : -1), 0) * .25;
if (Murk > 0)
{
    // The lamp lights the water in front of the eye as well. This thin veil lies over the arms and the sea alike, thickest around
    // the lamp and gone before the edges of the view, so the arms are in the water rather than in front of it.
    float2 off = (at - LampAt.xy) * float2(View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w, 1);
    float near = dot(off, off) / (LampAt.z * LampAt.z + .0001);
    float3 veil = ArmHaze * Murk * (1 / (1 + pow(near, 1.5)) + 1.4 * exp(-near * 5));
    // Cooler and paler, all but what glows by itself: the charge marks and the screen are far from warm.
    float own = smoothstep(1.35, 1.8, arms.g / (arms.r + .0005));
    float3 cool = lerp(arms.rgb, dot(arms.rgb, float3(.3, .6, .1)) * float3(.75, 1.02, 1.2), ArmPale) * ArmTint;
    arms.rgb = lerp(arms.rgb, lerp(cool, arms.rgb, own), Murk) + veil * saturate(1 - arms.a);
    float3 ray = float3(1, (at.x * 2 - 1) / View.ViewToClip[0][0], (1 - at.y * 2) / View.ViewToClip[1][1]);
    world += veil * (1 - exp(-DEEP(at) * 1.5)) * 1.15 + ShaftTint * Water.Beam(ray, DEEP(at), LampEye, AimEye, Shaft.x, Shaft.y) * Shaft.z * Murk;
    // The recovery lamps. What stands before them covers their glow as well.
    for (int side = 0; side < 2; side++)
    {
        float3 lamp = side ? Starboard : Port;
        float2 there = float2(.5 + .5 * lamp.y / max(lamp.x, .5) * View.ViewToClip[0][0], .5 - .5 * lamp.z / max(lamp.x, .5) * View.ViewToClip[1][1]);
        float shown = 0;
        for (int tap = 0; tap < 5; tap++) shown += step(lamp.x - 1.5, DEEP(there + float2((tap == 1) - (tap == 2), (tap == 3) - (tap == 4)) * 3 * View.ViewSizeAndInvSize.zw)) / 5;
        world += Home * Water.Spot((at - there) * float2(View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w, 1), lamp, shown * all(abs(there - .5) < .5)) * Murk;
    }
}
float3 color = world * saturate(arms.a) + arms.rgb;
if (film.a > 0)
{
    // Water has no light of its own. It carries what the room and the lamp give it.
    float3 room = 0;
    // Many places, none of which may count for much: one that lands on a lamp must not light the whole glass.
    for (int i = 0; i < 25; i++) room += min(WORLD(float2(.1 + .2 * (i % 5), .1 + .2 * (i / 5))), .5) / 25;
    float3 lit = lerp(room, dot(room, float3(.3, .6, .1)) * float3(.72, 1.02, 1.2), .65) * 1.7 + .012;
    // Air close to the eye gathers light from all around, and it is what hides the passage through the hatch.
    if (Sink > .5) lit = lit * 1.6 + float3(.16, .2, .22);
    color = lerp(color, film.rgb * lit * 1.6, film.a);
}
// The turn of the glass holds back a little of what is seen through it (Glint.z) and catches a little light from above and to the
// left (Glint.y), both strongest at the rim and reaching 1.6 times as far in as the bend.
if (glow > 0)
{
    color *= 1 - Glint.z * glow;
    color += Glint.y * glow * (.3 + .7 * saturate(dot(out_way, float2(-.45, -.89)))) * float3(.55, .78, .9);
}
return color;
"""
visor()

# What is drawn on the faceplate itself: its scratches, frost and the amber edge (director, 18 December: the band should bend the visor's
# own overlay too). The rule is M_Visor's, so the band along the rim reads as one piece of glass: unbent in the middle, and in the band
# taken from further out by the square of the depth into it. Beyond its own edge the picture is carried on, folded back on itself.
# Lens.x: how much further out the picture is taken from at the rim, in half heights. Lens.y: the width of the band. Pane.x: width
# over height. Pane.y: the radius of the rim's corners. Pane.z: how far the rim's inner outline lies in from the edge. The strength of
# the ink comes from the canvas, and the colours leave as the file has them, as the canvas draws any picture.
PANE = """
float2 lens = UV * 2 - 1;
float2 half_view = float2(Pane.x, 1);
float2 glass = lens * half_view;
float2 corner = abs(glass) - (half_view - Pane.z - Pane.y);
float beyond = length(max(corner, 0)) + min(max(corner.x, corner.y), 0) - Pane.y;
float2 outward = (corner.x > 0 && corner.y > 0 ? normalize(max(corner, 1e-5)) : corner.x > corner.y ? float2(1, 0) : float2(0, 1)) * sign(glass);
float share = saturate(1 + beyond / max(Lens.y, .001));
lens += outward * Lens.x * share * share / half_view;
float2 at = 1 - abs(1 - abs(lens * .5 + .5));
float4 c = Texture2DSampleGrad(Still, StillSampler, at, ddx(UV), ddy(UV));
// The canvas takes the colours of the file as they are, and the sampler has made them linear: put them back.
float3 shown = c.rgb <= .0031308 ? c.rgb * 12.92 : 1.055 * pow(max(c.rgb, 1e-6), 1 / 2.4) - .055;
return float4(shown, c.a * Ink);
"""

def pane():
    path = folder + '/M_Pane'
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset('M_Pane', folder, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('material_domain', u.MaterialDomain.MD_UI)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    code = lib.create_material_expression(m, u.MaterialExpressionCustom, -400, 0)
    code.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
    code.set_editor_property('description', 'Faceplate band')
    code.set_editor_property('code', PANE)
    still = lib.create_material_expression(m, u.MaterialExpressionTextureObjectParameter, -900, 0)
    still.set_editor_property('parameter_name', 'Still')
    still.set_editor_property('texture', loaded['T_White'])
    still.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    pins = [('Still', still, '')]
    for i, (name, value) in enumerate((('Lens', u.LinearColor(0, .139, 0, 0)), ('Pane', u.LinearColor(16 / 9, .267, .033, 0)))):
        t = lib.create_material_expression(m, u.MaterialExpressionVectorParameter, -900, 250 + 200 * i)
        t.set_editor_property('parameter_name', name)
        t.set_editor_property('default_value', value)
        pins.append((name, t, ''))
    pins.append(('UV', lib.create_material_expression(m, u.MaterialExpressionTextureCoordinate, -900, 700), ''))
    pins.append(('Ink', lib.create_material_expression(m, u.MaterialExpressionVertexColor, -900, 900), 'A'))
    inputs = []
    for name, _, _ in pins:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        inputs.append(pin)
    code.set_editor_property('inputs', inputs)
    for name, node, out in pins:
        if not lib.connect_material_expressions(node, out, code, name):
            raise RuntimeError('M_Pane: ' + name)
    clear = lib.create_material_expression(m, u.MaterialExpressionComponentMask, -150, 200)
    solid = lib.create_material_expression(m, u.MaterialExpressionComponentMask, -150, 0)
    for c in 'rgba':
        clear.set_editor_property(c, c == 'a')
        solid.set_editor_property(c, c != 'a')
    if not lib.connect_material_expressions(code, '', clear, '') or not lib.connect_material_expressions(code, '', solid, ''):
        raise RuntimeError('M_Pane: mask')
    if not lib.connect_material_property(solid, '', u.MaterialProperty.MP_EMISSIVE_COLOR) or not lib.connect_material_property(clear, '', u.MaterialProperty.MP_OPACITY):
        raise RuntimeError('M_Pane: output')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Pane')

pane()

def graph(name, **settings):
    """An empty material with short ways to add nodes and connect them."""
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    for key, value in settings.items():
        m.set_editor_property(key, value)
    def node(cls, x, y, **values):
        n = lib.create_material_expression(m, getattr(u, 'MaterialExpression' + cls), x, y)
        for key, value in values.items():
            n.set_editor_property(key, value)
        return n
    def join(a, out, b, into):
        if not lib.connect_material_expressions(a, out, b, into):
            raise RuntimeError('{}: {} {}'.format(name, out, into))
    def finish(a, out, prop):
        if not lib.connect_material_property(a, out, getattr(u.MaterialProperty, prop)):
            raise RuntimeError('{}: {}'.format(name, prop))
    def code(text, kind, x, y, pins):
        c = node('Custom', x, y, code=text, output_type=getattr(u.CustomMaterialOutputType, kind))
        inputs = []
        for key, _, _ in pins:
            pin = u.CustomInput()
            pin.set_editor_property('input_name', key)
            inputs.append(pin)
        c.set_editor_property('inputs', inputs)
        for key, a, out in pins:
            join(a, out, c, key)
        return c
    return m, node, join, finish, code

def water_card():
    """Bubbles and the ring on the surface: pictures on cards, lit by the cabin and the lamp like anything else."""
    m, node, join, finish, code = graph('M_Water', blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True, used_with_instanced_static_meshes=True,
                                        translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    cell = node('PerInstanceCustomData', -1500, 0, data_index=0)
    shown = node('PerInstanceCustomData', -1500, 500, data_index=1)
    uv = code('float c = floor(Cell + .5), pad = Grid > 1.5 ? 4. / 256 : 0;\nreturn (UV * (1 - 2 * pad) + pad + float2(fmod(c, Grid), floor(c / Grid))) / Grid;', 'CMOT_FLOAT2', -1200, 0,
              [('UV', node('TextureCoordinate', -1500, -200), ''), ('Cell', cell, ''), ('Grid', node('ScalarParameter', -1500, 200, parameter_name='Grid', default_value=1), '')])
    color = node('TextureSampleParameter2D', -900, -100, parameter_name='Color', texture=loaded['Water_Single_0'], sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    bump = node('TextureSampleParameter2D', -900, 250, parameter_name='Normal', texture=loaded['Water_Single_0_N'], sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    for t in (color, bump):
        join(uv, '', t, 'Coordinates')
    bright = node('Multiply', -500, -100)
    join(color, 'RGB', bright, 'A')
    join(node('ScalarParameter', -900, -300, parameter_name='Bright', default_value=1.6), '', bright, 'B')
    finish(bright, '', 'MP_BASE_COLOR')
    # Fill: the little light that air gathers from all around in the sea. The same colour as the bubbles on the glass.
    fill = code('return C * Fill * float3(.72, 1.02, 1.2);', 'CMOT_FLOAT3', -500, -300,
                [('C', color, 'RGB'), ('Fill', node('ScalarParameter', -900, -450, parameter_name='Fill', default_value=0), '')])
    finish(fill, '', 'MP_EMISSIVE_COLOR')
    finish(bump, 'RGB', 'MP_NORMAL')
    finish(node('ScalarParameter', -500, 100, parameter_name='Rough', default_value=.3), '', 'MP_ROUGHNESS')
    # A card right at the glass would be a blur across the whole view.
    cover = code('return saturate(A * Shown * smoothstep(14, 40, Depth));', 'CMOT_FLOAT1', -500, 400,
                 [('A', color, 'A'), ('Shown', shown, ''), ('Depth', node('PixelDepth', -900, 600), '')])
    finish(cover, '', 'MP_OPACITY')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Water')

def wet_deck():
    """Water left on the deck: smoother and a little darker where the mask is white."""
    m, node, join, finish, code = graph('M_Wet', material_domain=u.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
    mask = node('TextureSampleParameter2D', -800, 0, parameter_name='Mask', texture=loaded['Water_Deck'], sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    cover = code('return Mask * Wet * Most;', 'CMOT_FLOAT1', -400, 200,
                 [('Mask', mask, 'R'), ('Wet', node('ScalarParameter', -800, 300, parameter_name='Wet', default_value=0), ''), ('Most', node('ScalarParameter', -800, 400, parameter_name='Most', default_value=.85), '')])
    finish(node('Constant3Vector', -400, -200, constant=u.LinearColor(.012, .016, .018, 1)), '', 'MP_BASE_COLOR')
    finish(node('Constant', -400, -50, r=0), '', 'MP_METALLIC')
    finish(node('Constant', -400, 50, r=.05), '', 'MP_ROUGHNESS')
    finish(cover, '', 'MP_OPACITY')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Wet')

water_card()
wet_deck()

SILT = """
struct FSilt
{
    float3 Place(float3 seed, float3 eye, float3 flow, float room) { return eye + (frac((seed + flow - eye) / room) - .5) * room; }
    float Half(float2 luck, float far, float2 sizes)                  // cm. Close to the eye nothing is in focus
    {
        return lerp(sizes.x, sizes.y, luck.x * luck.x * luck.x) + .0035 * max(60 - far, 0);
    }
    float Least(float far) { return far * 1.5 / (View.ViewToClip[0][0] * View.ViewSizeAndInvSize.x); }   // three quarters of a pixel
};
FSilt Silt;
float3 at = Silt.Place(Seed, Eye, Flow, Range.z);
float far = length(at - Eye), base = lerp(Sizes.x, Sizes.y, Luck.x * Luck.x * Luck.x), size = max(Silt.Half(Luck, far, Sizes.xy), Silt.Least(far));
"""

def silt():
    """Fine matter hanging in the water. Cards that always surround the eye, wrapped from a box of seeds, and lit by the lamp alone.

    The light is worked out here rather than by the renderer, so a speck outside the beam is as good as dark. They are drawn after
    the anti-aliasing, which would otherwise smear them when the view turns, and so they test the depth themselves."""
    m, node, join, finish, code = graph('M_Silt', blend_mode=u.BlendMode.BLEND_ADDITIVE, two_sided=True, shading_model=u.MaterialShadingModel.MSM_UNLIT,
                                        translucency_pass=u.MaterialTranslucencyPass.MTP_AFTER_MOTION_BLUR, use_translucency_vertex_fog=False)
    vec = lambda name, value, y: node('VectorParameter', -1500, y, parameter_name=name, default_value=u.LinearColor(*value, 0))
    seed, eye = node('WorldPosition', -1500, -800, world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), node('CameraPositionWS', -1500, -650)
    luck, corner = node('TextureCoordinate', -1500, -500, coordinate_index=1), node('TextureCoordinate', -1500, -350, coordinate_index=0)
    pins = [('Seed', seed, ''), ('Eye', eye, ''), ('Luck', luck, ''), ('Flow', vec('Flow', (0, 0, 0), -200), ''), ('Range', vec('Range', (45, 450, 1000), 0), ''),
            ('Sizes', vec('Sizes', (.05, .3, 0), 200), '')]
    finish(code(SILT + """
float turn = Luck.y * 6.2832;
float2 c = (Corner * 2 - 1) * float2(1, lerp(.45, 1, frac(Luck.y * 7.3)));
c = float2(c.x * cos(turn) - c.y * sin(turn), c.x * sin(turn) + c.y * cos(turn)) * size;
return at + View.ViewRight * c.x + View.ViewUp * c.y - Seed;
""", 'CMOT_FLOAT3', -900, -600, pins + [('Corner', corner, '')]), '', 'MP_WORLD_POSITION_OFFSET')
    lit = code(SILT + """
float3 ray = at - Lamp;
float gone = length(ray), cone = saturate((dot(ray / max(gone, 1), Aim) - Cone.x) / (Cone.y - Cone.x));
float seen = smoothstep(Range.x, Range.x * 1.4, far) * (1 - smoothstep(Range.y * .6, Range.y, far));
return (cone * cone * Cone.z / (1 + gone * gone / 22500) + Sizes.z) * lerp(.45, 1, frac(Luck.x * 11.7)) * seen * base * base / (size * size) * step(1, dot(at - Eye, View.ViewForward));
""", 'CMOT_FLOAT1', -900, 0, pins + [('Lamp', vec('Lamp', (0, 0, 0), 400), ''), ('Aim', vec('Aim', (1, 0, 0), 600), ''), ('Cone', vec('Cone', (.91, 1, 0), 800), '')])
    carried = node('VertexInterpolator', -600, 0)
    join(lit, '', carried, '')
    finish(code("""
float2 c = Corner * 2 - 1;
float disc = saturate(1 - dot(c, c));
return Tint * Lit * disc * disc * saturate((Behind - Depth) / 12);
""", 'CMOT_FLOAT3', -300, 0, [('Corner', corner, ''), ('Lit', carried, ''), ('Tint', vec('Tint', (.6, .9, 1), 1000), ''), ('Behind', node('SceneDepth', -600, 300), ''), ('Depth', node('PixelDepth', -600, 450), '')]), '', 'MP_EMISSIVE_COLOR')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Silt')

silt()

def scan():
    """The scanner's light on what it is held at (Step 04), laid over the thing's own materials, so its shading stays. A line sweeps
    along Axis, and what it has passed keeps a rim of light and fine lines across its facets.

    From: a place in the world, cm. Axis: a direction in the world, one long. With h the cm from From along Axis:
    Sweep.r the line's place in h, .g how far h is revealed, .b half the line's width in cm, .a the line's brightness.
    Levels.r the brightness of the revealed part, .g of a flash over the whole thing. Tint colours all of it."""
    m, node, join, finish, code = graph('M_Scan', blend_mode=u.BlendMode.BLEND_ADDITIVE, shading_model=u.MaterialShadingModel.MSM_UNLIT, use_translucency_vertex_fog=False)
    vec = lambda name, value, y: node('VectorParameter', -900, y, parameter_name=name, default_value=u.LinearColor(*value))
    sweep = vec('Sweep', (0, 0, 1, 1), 200)
    finish(code("""
float h = dot(Pos - From, Axis);
float foot = max(fwidth(h), 1e-4);                                    // cm of h in one pixel, so every edge is one pixel soft
float shown = saturate((Sweep.y - h) / foot + .5);
float fine = smoothstep(.7, .9, abs(frac(h / .6) - .5) * 2);          // a line every 0.6 cm, a fifth of it lit
fine = lerp(fine, .2, smoothstep(.25, .6, foot / .6));                // from afar their mean, before they can shimmer
float line_ = saturate((Sweep.z - abs(h - Sweep.x)) / foot + .5);
return Tint * (Levels.x * shown * (Rim + fine) + Sweep.w * line_ + Levels.y);
""", 'CMOT_FLOAT3', -400, 0, [('Pos', node('WorldPosition', -900, -400), ''), ('From', vec('From', (0, 0, 0, 0), -200), ''), ('Axis', vec('Axis', (0, 0, 1, 0), 0), ''),
                               ('Sweep', sweep, 'RGBA'), ('Levels', vec('Levels', (1, 0, 0, 0), 400), ''), ('Tint', vec('Tint', (.117, .905, 1, 1), 600), ''),
                               ('Rim', node('Fresnel', -900, 800, exponent=3.0), '')]), '', 'MP_EMISSIVE_COLOR')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Scan')

def ray():
    """The thin fan of light from the scanner to what it reads: one triangle the game draws, v 0 at the emitter and 1 along the line
    of contact, u from 0 to 1 across. Faint where it leaves the tool and stronger toward the contact. Both sides fade to nothing with no
    edge (director, 18 December, R2). Toward the contact it shows only just before a surface, so no end of it hangs in open water beside
    the piece or between its blades. The piece itself hides what would pass into it."""
    m, node, join, finish, code = graph('M_Ray', blend_mode=u.BlendMode.BLEND_ADDITIVE, shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True, use_translucency_vertex_fog=False)
    finish(code("""
float u = (UV.x - .5) / max(UV.y, .001) + .5;                         // across the fan at this distance: on a triangle UV.x itself narrows to .5 at the emitter
float s = saturate(4 * u * (1 - u));
float side = s * s * (3 - 2 * s);                                     // level at the middle, zero and flat at both sides, along its whole length
float met = saturate(1 - (Behind - Here - 3) / 8);                    // 1 within 3 cm before a surface, gone 11 cm before it
return Tint * side * lerp(.12, 1, UV.y * UV.y) * lerp(1, met, smoothstep(.55, .95, UV.y));
""", 'CMOT_FLOAT3', -400, 0,
                [('UV', node('TextureCoordinate', -900, 0), ''), ('Tint', node('VectorParameter', -900, 200, parameter_name='Tint', default_value=u.LinearColor(.117, .905, 1, 1)), ''),
                 ('Behind', node('SceneDepth', -900, 400), ''), ('Here', node('PixelDepth', -900, 600), '')]), '', 'MP_EMISSIVE_COLOR')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Ray')

def damage():
    """The broken casing around the fabricator's screen: a picture with its own alpha on a quad the game lays there, lit by the cabin."""
    m, node, join, finish, code = graph('M_Damage', blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True,
                                        translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    still = node('TextureSampleParameter2D', -600, 0, parameter_name='Still', texture=loaded['Plate_Damage'], sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    finish(still, 'RGB', 'MP_BASE_COLOR')
    finish(node('Constant', -600, 300, r=0), '', 'MP_METALLIC')
    finish(node('Constant', -600, 400, r=.8), '', 'MP_ROUGHNESS')
    finish(still, 'A', 'MP_OPACITY')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed M_Damage')

scan()
ray()
damage()

def master(name, kind):
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    node = lambda cls, y, x=-900: lib.create_material_expression(m, cls, x, y)
    def join(a, out, b, into):
        if not lib.connect_material_expressions(a, out, b, into):
            raise RuntimeError('{}: {} {}'.format(name, out, into))
    def finish(a, out, prop):
        if not lib.connect_material_property(a, out, getattr(u.MaterialProperty, prop)):
            raise RuntimeError('{}: {}'.format(name, prop))
    def sample(key, default, sampler, y):
        s = node(u.MaterialExpressionTextureSampleParameter2D, y)
        s.set_editor_property('parameter_name', key)
        s.set_editor_property('texture', loaded[default])
        s.set_editor_property('sampler_type', sampler)
        return s
    def number(key, value, y):
        s = node(u.MaterialExpressionScalarParameter, y)
        s.set_editor_property('parameter_name', key)
        s.set_editor_property('default_value', value)
        return s
    def color(key, value, y):
        s = node(u.MaterialExpressionVectorParameter, y)
        s.set_editor_property('parameter_name', key)
        s.set_editor_property('default_value', u.LinearColor(*value))
        return s
    def times(a, aout, b, bout, y, x=-420):
        t = node(u.MaterialExpressionMultiply, y, x)
        join(a, aout, t, 'A')
        join(b, bout, t, 'B')
        return t
    base = times(sample('Color', 'T_White', u.MaterialSamplerType.SAMPLERTYPE_COLOR, 0), 'RGB', color('Tint', (1, 1, 1, 1), 220), '', 60)
    finish(base, '', 'MP_BASE_COLOR')
    orm = sample('Orm', 'T_Plain', u.MaterialSamplerType.SAMPLERTYPE_MASKS, 460)
    finish(times(orm, 'G', number('Rough', 1, 660), '', 460), '', 'MP_ROUGHNESS')
    finish(times(orm, 'B', number('Metal', 1, 760), '', 620), '', 'MP_METALLIC')
    if kind == 'suit':
        # A pose shears some parts, and Unreal drops shear from every transform it sends to the graphics card.
        # So the part arrives unstretched, its three axes come as primitive data (less the identity), and the vertices move here.
        def link(cls, y, x, **pins):
            t = node(cls, y, x)
            for pin, (a, out) in pins.items():
                join(a, out, t, pin)
            return t
        def mix(v, rows, y):
            part = []
            for k, out in enumerate('RGB'):
                pick = node(u.MaterialExpressionComponentMask, y + 120 * k, -1500)
                for c in 'rgba':
                    pick.set_editor_property(c, c == out.lower())
                join(v, '', pick, '')
                part.append(link(u.MaterialExpressionMultiply, y + 120 * k, -1300, A=(pick, ''), B=(rows[k], '')))
            return link(u.MaterialExpressionAdd, y + 60, -900, A=(link(u.MaterialExpressionAdd, y, -1100, A=(part[0], ''), B=(part[1], '')), ''), B=(part[2], ''))
        def turned(v, kind, source, target, y, x):
            t = node(u.MaterialExpressionTransform, y, x)
            t.set_editor_property('transform_source_type', getattr(u.MaterialVectorCoordTransformSource, source))
            t.set_editor_property('transform_type', getattr(u.MaterialVectorCoordTransform, target))
            join(v, '', t, '')
            return t
        extra, whole = [], []
        for k in range(3):
            row = node(u.MaterialExpressionVectorParameter, 2300 + 200 * k, -2300)
            row.set_editor_property('parameter_name', 'Axis' + 'XYZ'[k])
            row.set_editor_property('default_value', u.LinearColor(0, 0, 0, 0))
            row.set_editor_property('use_custom_primitive_data', True)
            row.set_editor_property('primitive_data_index', 4 * k)
            three = node(u.MaterialExpressionComponentMask, 2300 + 200 * k, -2100)
            for c in 'rgba':
                three.set_editor_property(c, c != 'a')
            join(row, '', three, '')
            unit = node(u.MaterialExpressionConstant3Vector, 2380 + 200 * k, -2100)
            unit.set_editor_property('constant', u.LinearColor(*[float(i == k) for i in range(3)], 0))
            extra.append(three)
            whole.append(link(u.MaterialExpressionAdd, 2300 + 200 * k, -1900, A=(three, ''), B=(unit, '')))
        finish(turned(mix(node(u.MaterialExpressionPreSkinnedPosition, 2300, -1700), extra, 2300), '', 'TRANSFORMSOURCE_LOCAL', 'TRANSFORM_WORLD', 2300, -500), '', 'MP_WORLD_POSITION_OFFSET')
        # Surface directions turn with the stretch too, or the light would fall on the unstretched shape.
        m.set_editor_property('tangent_space_normal', False)
        faces = [link(u.MaterialExpressionCrossProduct, 2900 + 120 * k, -1700, A=(whole[(k + 1) % 3], ''), B=(whole[(k + 2) % 3], '')) for k in range(3)]
        bump = times(sample('Normal', 'T_Flat', u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 900), 'RGB', color('Relief', (1, 1, 1, 1), 1120), '', 940)
        flat = turned(bump, '', 'TRANSFORMSOURCE_TANGENT', 'TRANSFORM_LOCAL', 940, -250)
        finish(link(u.MaterialExpressionNormalize, 2900, -300, VectorInput=(turned(mix(flat, faces, 2900), '', 'TRANSFORMSOURCE_LOCAL', 'TRANSFORM_WORLD', 2900, -500), '')), '', 'MP_NORMAL')
    elif kind != 'glass':
        finish(times(sample('Normal', 'T_Flat', u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 900), 'RGB', color('Relief', (1, 1, 1, 1), 1120), '', 940), '', 'MP_NORMAL')
    finish(times(sample('Shine', 'T_White', u.MaterialSamplerType.SAMPLERTYPE_COLOR, 1320), 'RGB', color('Glow', (0, 0, 0, 1), 1540), '', 1360), '', 'MP_EMISSIVE_COLOR')
    if kind == 'ice':
        # The approved ice passes a little blue light through its thin edges.
        m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_SUBSURFACE)
        finish(color('Within', (.012, .05, .082, 1), 1760), '', 'MP_SUBSURFACE_COLOR')
        finish(number('Body', .75, 1900), '', 'MP_OPACITY')
    if kind == 'glass':
        m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        rim = node(u.MaterialExpressionFresnel, 1760)
        blend = node(u.MaterialExpressionLinearInterpolate, 1800, -420)
        join(number('Body', .1, 1900), '', blend, 'A')
        join(number('Edge', .5, 2000), '', blend, 'B')
        join(rim, '', blend, 'Alpha')
        finish(blend, '', 'MP_OPACITY')
    if not assets.save_loaded_asset(m, False):     # shaders compile at cook time
        raise RuntimeError('Save failed ' + name)
    return m

def worn_glass(asset, span, size, seed, scratches, scuffs, tilt):
    """Wear for a window, drawn here: red holds scratches and scuffs, green grime, blue the ragged edge of the ground border.
    Span is in cm, so a mark keeps its width both ways. The picture repeats without a seam."""
    dice = random.Random(seed)
    worn = bytearray(size[0] * size[1])
    def mark(x, y, way, long, wide, deep, bow):
        for k in range(int(long / .05)):
            at = k * .05 / long
            fade = deep * min(1, 6 * at, 6 * (1 - at)) * (.65 + .35 * math.sin(k * .9 + x))
            turn = way + bow * (at - .5)
            x, y = x + .05 * math.cos(turn), y + .05 * math.sin(turn)
            i, j = x / span[0] * size[0], y / span[1] * size[1]
            ri, rj = wide / span[0] * size[0], wide / span[1] * size[1]
            for b in range(int(j - rj - 1), int(j + rj + 2)):
                for a in range(int(i - ri - 1), int(i + ri + 2)):
                    near = 1 - math.hypot((a - i) / (ri + .5), (b - j) / (rj + .5))
                    if near > 0:
                        c = (b % size[1]) * size[0] + a % size[0]
                        worn[c] = max(worn[c], int(255 * min(1, fade * near * 1.6)))
    for _ in range(scratches):                                       # boots and gloves cross the pane mostly along the cabin
        mark(dice.uniform(0, span[0]), dice.uniform(0, span[1]), dice.gauss(0, tilt), dice.uniform(3, 22), dice.uniform(.03, .07), dice.uniform(.3, .9), dice.gauss(0, .5))
    for _ in range(scuffs):                                          # a scuff is many fine marks side by side
        x, y, way, long = dice.uniform(0, span[0]), dice.uniform(0, span[1]), dice.gauss(0, .9), dice.uniform(4, 11)
        for _ in range(26):
            off = dice.gauss(0, 1.1)
            mark(x - off * math.sin(way) + dice.gauss(0, 1.5), y + off * math.cos(way), way + dice.gauss(0, .06), long * dice.uniform(.3, 1), .035, dice.uniform(.12, .5), .1)
    def cloud(down):
        across = round(down * size[0] / size[1])
        grid = [[dice.random() for _ in range(across)] for _ in range(down)]
        ease = lambda cells, long: [(int(k * cells / long), (lambda t: t * t * (3 - 2 * t))(k * cells / long % 1)) for k in range(long)]
        columns = ease(across, size[0])
        for j, t in ease(down, size[1]):
            one, two = grid[j], grid[(j + 1) % down]
            row = [a + (b - a) * t for a, b in zip(one, two)]
            yield [row[i] + (row[(i + 1) % across] - row[i]) * f for i, f in columns]
    raw = bytearray()
    for j, (a, b, c, d) in enumerate(zip(cloud(5), cloud(17), cloud(61), cloud(190))):
        raw.append(0)
        for i in range(size[0]):
            raw += bytes((worn[j * size[0] + i], int(255 * (.45 * a[i] + .3 * b[i] + .15 * c[i] + .1 * d[i])), int(255 * (.3 * b[i] + .35 * c[i] + .35 * d[i]))))
    path = os.path.join(work, asset + '.png')
    chunk = lambda tag, data: struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', *size, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(bytes(raw))) + chunk(b'IEND', b''))
    loaded[asset] = picture(path, asset, 'Orm')

PANE = """
// How pale, how rough and how solid the glass is here. P is in cm from the open corner. Into points to the cabin.
float2 P = UV * Size.xy, far = min(P, Size.xy - P);
float in_ = min(far.x, far.y);
float faces = dot(Up, Into.xyz);
float flat_ = smoothstep(.8, .98, abs(faces));                         // the buried sides lie against the hull and stay out of it
float top = step(0, faces);
float ragged = Wear.b - .5;
float ground = 1 - smoothstep(Border - .25, Border + .25, in_ + ragged * .9);     // a ground border where the pane is seated
float haze = exp(-max(in_ - Border, 0) / 3.5) * (.4 + .9 * Wear.g);     // dirt gathers beside it
float film = smoothstep(.42, .75, Wear.g);
float middle = smoothstep(6, 24, in_);                                // what is looked through is kept cleaner than the edges
film *= 1 - Clear * middle;
haze += Settle * exp(-max(P.y - Border, 0) / 6) * (.2 + Wear.g);      // and on an upright pane it settles toward the sill
float under = step(0, -dot(Eye, Into.xyz));                                        // seen from the water, against the lit cabin, wear needs more body
float marks = Wear.r * (top > .5 ? 1 : lerp(.35, .8, under)) * (1 - .75 * Clear * middle);
haze *= 1 + .6 * under;
film *= 1 + 1.2 * under;
float seat = ground * (.35 + .75 * smoothstep(.2, .7, Wear.g) + .5 * ragged) * lerp(1, .55, smoothstep(0, -1, in_));   // dirtier beyond the seals
float pale = saturate(seat + haze * Dirt + film * Film + marks * Marks);
float graze = pow(1 - saturate(abs(dot(Up, Eye))), 4);
float solid = saturate(max(ground * .8, max(haze * Dirt, max(film * Film, marks * Marks))) + lerp(Body * (1 + under), Edge, graze));
return float3(pale, lerp(.16, .55, saturate(ground + film * .4 + marks)), solid * flat_);
"""

def pane_glass(name):
    """Thick worn glass, in the deck and in the walls. All of it is light the cabin or the lamp throws on it; it has none of its own."""
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    # Each face keeps its own side, so light from the cabin shows in the wear to someone under the pane as well.
    m.set_editor_property('tangent_space_normal', False)
    node = lambda cls, x, y: lib.create_material_expression(m, cls, x, y)
    def join(a, out, b, into):
        if not lib.connect_material_expressions(a, out, b, into):
            raise RuntimeError('{}: {}'.format(name, into))
    def finish(a, out, prop):
        if not lib.connect_material_property(a, out, getattr(u.MaterialProperty, prop)):
            raise RuntimeError('{}: {}'.format(name, prop))
    def value(key, default, y):
        s = node(u.MaterialExpressionScalarParameter, -1200, y)
        s.set_editor_property('parameter_name', key)
        s.set_editor_property('default_value', default)
        return s
    def color(key, default, x, y):
        s = node(u.MaterialExpressionVectorParameter, x, y)
        s.set_editor_property('parameter_name', key)
        s.set_editor_property('default_value', u.LinearColor(*default))
        return s
    wear = node(u.MaterialExpressionTextureSampleParameter2D, -1200, 0)
    wear.set_editor_property('parameter_name', 'Wear')
    wear.set_editor_property('texture', loaded['T_Floor_Wear'])
    laid = node(u.MaterialExpressionCustom, -1450, 0)                 # Lay: share of the picture this pane takes and which way round, then where from
    laid.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT2)
    laid.set_editor_property('code', 'return UV * Lay.xy + Lay.zw;')
    both = []
    for key in ('UV', 'Lay'):
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        both.append(pin)
    laid.set_editor_property('inputs', both)
    lay = color('Lay', (1, 1, 0, 0), -1700, 100)
    join(node(u.MaterialExpressionTextureCoordinate, -1700, -100), '', laid, 'UV')
    join(lay, 'RGBA', laid, 'Lay')
    join(laid, '', wear, 'UVs')
    wear.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    up = node(u.MaterialExpressionVertexNormalWS, -1200, 300)
    size = color('Size', (*panes['Floor port']['span'], 0, 0), -1200, 450)
    pins = [('UV', node(u.MaterialExpressionTextureCoordinate, -1200, -200), ''), ('Wear', wear, 'RGB'), ('Up', up, ''), ('Size', size, ''),
            ('Eye', node(u.MaterialExpressionCameraVectorWS, -1200, 650), ''), ('Into', color('Into', (0, 0, 1, 0), -1200, 1600), '')]
    for i, (key, default) in enumerate(GLASS.items()):
        pins.append((key, value(key, default, 800 + 100 * i), ''))
    code = node(u.MaterialExpressionCustom, -700, 0)
    code.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    code.set_editor_property('description', 'Worn glass')
    code.set_editor_property('code', PANE)
    inputs = []
    for key, _, _ in pins:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        inputs.append(pin)
    code.set_editor_property('inputs', inputs)
    for key, a, out in pins:
        join(a, out, code, key)
    part = []
    for i, c in enumerate('rgb'):
        mask = node(u.MaterialExpressionComponentMask, -450, 150 * i)
        for k in 'rgba':
            mask.set_editor_property(k, k == c)
        join(code, '', mask, '')
        part.append(mask)
    base = node(u.MaterialExpressionLinearInterpolate, -200, -200)
    join(color('Deep', (.004, .016, .019, 1), -450, -500), '', base, 'A')
    join(color('Pale', (.27, .36, .33, 1), -450, -300), '', base, 'B')
    join(part[0], '', base, 'Alpha')
    finish(base, '', 'MP_BASE_COLOR')
    finish(part[1], '', 'MP_ROUGHNESS')
    finish(part[2], '', 'MP_OPACITY')
    finish(up, '', 'MP_NORMAL')
    if not assets.save_loaded_asset(m, False):
        raise RuntimeError('Save failed ' + name)
    return m

# Border in cm. Then how strongly each kind of wear shows, the clear glass seen straight on and at a slant, how much cleaner the
# middle is, and how much dirt has settled along the lower edge. These are the floor window's. The upright panes differ in WINDOW.
GLASS = {'Border': 1.1, 'Dirt': .42, 'Film': .16, 'Marks': .75, 'Body': .12, 'Edge': .55, 'Clear': 0, 'Settle': 0}
WINDOW = {'Body': .07, 'Edge': .45, 'Clear': .8, 'Settle': .5}
SHEET = (160, 84)                                                     # cm of wear drawn for the upright panes, at the floor's scale

worn_glass('T_Floor_Wear', panes['Floor port']['span'], (1024, 1024), 7, 90, 16, .5)
worn_glass('T_Window_Wear', SHEET, (2048, 1024), 23, 170, 24, .8)

def window(mi, name, turn):
    """One upright pane: its size, the way into the cabin, and its own piece of the wear, the other way round than its neighbours'."""
    pane = panes[name]
    share = [s / long * way for s, long, way in zip(pane['span'], SHEET, ((1, 1), (-1, -1), (-1, 1), (1, -1))[turn % 4])]
    lib.set_material_instance_texture_parameter_value(mi, 'Wear', loaded['T_Window_Wear'])
    lib.set_material_instance_vector_parameter_value(mi, 'Size', u.LinearColor(*pane['span'], 0, 0))
    lib.set_material_instance_vector_parameter_value(mi, 'Lay', u.LinearColor(*share, (.11 + .37 * turn) % 1, (.23 + .29 * turn) % 1))
    lib.set_material_instance_vector_parameter_value(mi, 'Into', u.LinearColor(*pane['into'], 0))
    for key, value in WINDOW.items():
        lib.set_material_instance_scalar_parameter_value(mi, key, value)

masters = {kind: master(name, kind) for kind, name in (('worn', 'M_Worn'), ('ice', 'M_Rift'), ('glass', 'M_Port'), ('suit', 'M_Suit'))}
masters['pane'] = pane_glass('M_Pane_Glass')
windows = {pane['look']: name for name, pane in panes.items()}
made = {}
worn_by = {slot for shape in files['Diver'].values() for slot in shape.parts}
for name, look, suit in [(n, l, False) for n, l in looks.items()] + [(n, looks[n], True) for n in sorted(worn_by)]:
    path = folder + ('/MI_Suit_' if suit else '/MI_') + name
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mi = tools.create_asset(path.rsplit('/', 1)[1], folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(mi, masters['pane' if name in windows else 'glass' if look['clear'] else 'suit' if suit else 'ice' if name == 'Rift' else 'worn'])
    if name in windows:
        if name != 'floor_glass':
            window(mi, windows[name], list(windows).index(name))
        if not assets.save_loaded_asset(mi, False):
            raise RuntimeError('Save failed ' + name)
        made[name, suit] = mi
        continue
    for key, param in (('Color', 'Color'), ('Orm', 'Orm'), ('Normal', 'Normal'), ('Glow', 'Shine')):
        if look[key]:
            lib.set_material_instance_texture_parameter_value(mi, param, loaded[look[key]])
    lib.set_material_instance_vector_parameter_value(mi, 'Tint', u.LinearColor(*look['tint'], 1))
    lib.set_material_instance_vector_parameter_value(mi, 'Glow', u.LinearColor(*look['glow'], 1))
    lib.set_material_instance_vector_parameter_value(mi, 'Relief', u.LinearColor(look['relief'], look['relief'], 1, 1))
    lib.set_material_instance_scalar_parameter_value(mi, 'Rough', look['rough'])
    lib.set_material_instance_scalar_parameter_value(mi, 'Metal', look['metal'])
    if look['clear']:
        lib.set_material_instance_scalar_parameter_value(mi, 'Body', 1 - look['clear'])
        lib.set_material_instance_scalar_parameter_value(mi, 'Edge', .45 if name == 'port_glass' else .75)
    if not assets.save_loaded_asset(mi, False):
        raise RuntimeError('Save failed ' + name)
    made[name, suit] = mi

for label, shapes in files.items():
    path = os.path.join(work, label + '.glb')
    write(path, shapes)
    pipe = u.InterchangeGenericAssetsPipeline()
    pipe.set_editor_property('use_source_name_for_asset', False)
    common = pipe.get_editor_property('common_meshes_properties')
    common.set_editor_property('recompute_normals', False)
    common.set_editor_property('recompute_tangents', True)
    common.set_editor_property('force_all_mesh_as_type', u.InterchangeForceMeshType.IFMT_STATIC_MESH)
    mesh = pipe.get_editor_property('mesh_pipeline')
    mesh.set_editor_property('combine_static_meshes_behavior', u.InterchangeCombineStaticMeshesBehavior.DO_NOT_COMBINE)
    mesh.set_editor_property('collision', False)
    mesh.set_editor_property('build_nanite', False)
    mesh.set_editor_property('generate_lightmap_u_vs', False)
    mesh.set_editor_property('import_skeletal_meshes', False)
    paintwork = pipe.get_editor_property('material_pipeline')
    paintwork.set_editor_property('import_materials', False)
    paintwork.get_editor_property('texture_pipeline').set_editor_property('import_textures', False)
    pipe.get_editor_property('animation_pipeline').set_editor_property('import_animations', False)
    stack = u.InterchangePipelineStackOverride()
    stack.add_pipeline(pipe)
    for name in shapes:
        if assets.does_asset_exist(folder + '/' + name):
            assets.delete_asset(folder + '/' + name)
    fetch(path, '', options=stack)
    for name, shape in shapes.items():
        m = assets.load_asset(folder + '/' + name)
        if not isinstance(m, u.StaticMesh):
            raise RuntimeError('Import failed ' + name)
        slots = [str(s.get_editor_property('imported_material_slot_name')) for s in m.get_editor_property('static_materials')]
        if sorted(slots) != sorted(shape.parts):
            raise RuntimeError('{}: slots {} for {}'.format(name, slots, list(shape.parts)))
        for i, slot in enumerate(slots):
            if slot != 'Solid':
                m.set_material(i, made[slot, label == 'Diver'])
        if name.endswith('_Solid') or name == 'Loose_Silicate' or label == 'Geology':
            m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        if not assets.save_loaded_asset(m, False):
            raise RuntimeError('Save failed ' + name)
        box = m.get_bounding_box()
        # The size must survive the trip exactly: the same corner in the file and in Unreal, in cm.
        lo = [min(min(p[0][i::3]) for p in shape.parts.values()) * 100 for i in (0, 2, 1)]
        hi = [max(max(p[0][i::3]) for p in shape.parts.values()) * 100 for i in (0, 2, 1)]
        low, high = (box.min.x, box.min.y, box.min.z), (box.max.x, box.max.y, box.max.z)
        if max(abs(a - b) for a, b in zip(lo + hi, low + high)) > .1:
            raise RuntimeError('{}: bounds {} {} expected {} {}'.format(name, low, high, lo, hi))
        u.log('P02 art {}  {} triangles  {} materials  ({:.0f} {:.0f} {:.0f}) to ({:.0f} {:.0f} {:.0f}) cm'.format(
            name, sum(len(p[3]) for p in shape.parts.values()) // 3, len(slots), *low, *high))
        if label in ('Geology', 'Seams'):                             # the game places these by their size, so to the millimetre
            u.log('P02 art bounds {}  ({:.1f} {:.1f} {:.1f}) to ({:.1f} {:.1f} {:.1f}) cm'.format(name, *low, *high))
# Anything an earlier delivery had and this one does not would still be cooked.
wanted = {n for shapes in files.values() for n in shapes} | {m.get_name() for m in made.values()} | {m.get_name() for m in masters.values()} | {'M_Visor', 'M_Pane', 'M_Phosphor', 'M_Water', 'M_Wet', 'M_Silt', 'M_Scan', 'M_Ray', 'M_Damage'} | pictures
for path in assets.list_assets(folder, recursive=False):
    name = path.rsplit('.', 1)[1]
    if name not in wanted:
        assets.delete_asset(path)
        u.log('P02 art retired ' + name)
if os.path.exists(os.path.join(motion, 'Runoff.edge')):
    os.remove(os.path.join(motion, 'Runoff.edge'))
with open(os.path.join(work, 'Imported.txt'), 'w') as f:
    f.write('Art/Carryover, Art/Cabin, Art/Equipment, Art/Expedition, Art/Fabrication, Art/Vitals\n')     # no full path: the folder may move
u.log('P02 art import complete: {} materials, {} textures'.format(len(made), len(pictures)))
