"""Run by the UE Python commandlet before cooking. Imports GPT's approved sounds from Art/Carryover/Audio/P01,
the eleven supplemental cues from Art/Carryover/P01-Final/Audio, the hatch cues from Art/Carryover/P01-Impact/Audio, the three
helmet warnings from Art/Carryover/P01-Step3/Audio, six cabin cues of Step 02 from Art/Cabin/Audio/Cues, the clock's one warning from
Art/Cabin/Revision3/Audio, the five equipment cues of Step 03 from Art/Equipment/Audio and the three expedition cues of Step 04 from Art/Expedition/Audio. The folders P01-Final and P01-Impact also hold retired takes, so only what their Import.csv lists comes in, checked against its SHA-256.

The WAV files stay the source of truth. The imported copies are generated, so they are not tracked.
Unreal stores 16-bit samples. Sample rate and channels are kept, and nothing is compressed, so the
first listening review hears the delivered sound rather than a codec.
"""
import csv
import hashlib
import os
import unreal as u

root = os.path.normpath(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), '..', 'Art', 'Carryover', 'Audio', 'P01'))
listed = {}      # name -> path
def manifest(part):
    base = os.path.normpath(os.path.join(root, '..', '..', part))
    found = []
    for row in csv.DictReader(open(os.path.join(base, 'Import.csv'))):
        if row['Asset'].startswith('Audio/') and row['Asset'].endswith('.wav'):
            path = os.path.join(base, *row['Asset'].split('/'))
            if hashlib.sha256(open(path, 'rb').read()).hexdigest().upper() != row['SHA256'].upper():
                raise RuntimeError('Manifest mismatch ' + path)
            found.append(os.path.basename(path)[:-4])
            listed[found[-1]] = path
    return found
manifest('P01-Final')
hatch = manifest('P01-Impact')
if len(hatch) != 24:
    raise RuntimeError('The hatch manifest lists {} sounds. ReturnSound.cpp expects 24'.format(len(hatch)))
# The helmet's spoken warnings (Step 3). The Source and Voice files beside them are working material and stay out.
step = os.path.normpath(os.path.join(root, '..', '..', 'P01-Step3'))
sums = {row['Asset']: row['SHA256'] for row in csv.DictReader(open(os.path.join(step, 'Candidates.csv')))}
spoken = ['Helmet-Low', 'Helmet-Critical', 'Helmet-Depleted']
for name in spoken:
    path = os.path.join(step, 'Audio', name + '.wav')
    if hashlib.sha256(open(path, 'rb').read()).hexdigest().upper() != sums['Audio/' + name + '.wav'].upper():
        raise RuntimeError('Manifest mismatch ' + path)
    listed[name] = path
# The cabin's faults, log and locker door (Step 02). The previews beside them are for listening only.
# Two lists give their checksums, the cabin's Import.csv and Cues.csv beside the sounds. Each file has to match both.
# Revision 3 retired the two power relays. Both lists still name them, and they are neither read nor imported.
RETIRED = ('Cues/Relay-15.wav', 'Cues/Relay-05.wav')
step = os.path.normpath(os.path.join(root, '..', '..', '..', 'Cabin', 'Audio'))
pinned = {row['Asset']: row['SHA256'].upper() for row in csv.DictReader(open(os.path.join(step, '..', 'Import.csv'))) if row['Asset'].startswith('Audio/') and row['Asset'][6:] not in RETIRED}
station = []
for row in csv.DictReader(open(os.path.join(step, 'Cues.csv'))):
    if row['Asset'] in RETIRED:
        continue
    path = os.path.join(step, *row['Asset'].split('/'))
    found = hashlib.sha256(open(path, 'rb').read()).hexdigest().upper()
    if found != row['SHA256'].upper() or found != pinned.get('Audio/' + row['Asset']):
        raise RuntimeError('Art/Cabin/Audio/{} does not match its lists: the file is {}, Cues.csv says {}, Import.csv says {}'.format(
            row['Asset'], found[:8], row['SHA256'].upper()[:8], pinned.get('Audio/' + row['Asset'], 'nothing')[:8]))
    station.append(os.path.basename(path)[:-4])
    listed[station[-1]] = path
    u.log('P02 sound cabin {} {}'.format(found, row['Asset']))
if sorted(station) != ['Fabricator-Stall', 'Filter-Seat', 'Locker-Close', 'Locker-Open', 'Log-Close', 'Log-Open'] or len(pinned) != len(station):
    raise RuntimeError('The cabin lists other sounds than expected: Cues.csv {}, Import.csv {}'.format(station, sorted(pinned)))
# The clock's warning (Revision 3), struck once at each threshold in place of the relays. It has one list, which also gives its length.
# The audition beside it, Cabin-preview.wav, is a mix for listening and stays out.
step = os.path.normpath(os.path.join(step, '..', 'Revision3'))
pinned = {row['Asset']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(step, 'Import.csv'))) if row['Asset'].startswith('Audio/')}
if sorted(pinned) != ['Audio/Shutdown-Warning.wav']:
    raise RuntimeError('Revision 3 lists other sounds than expected: Import.csv {}'.format(sorted(pinned)))
for asset, (size, said) in pinned.items():
    path = os.path.join(step, *asset.split('/'))
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Cabin/Revision3/{} does not match its list: the file is {} bytes {}, Import.csv says {} bytes {}'.format(asset, len(data), found[:8], size, said[:8]))
    station.append(os.path.basename(path)[:-4])
    listed[station[-1]] = path
    u.log('P02 sound cabin {} Revision3/{}'.format(found, asset))
# The equipment's cues (Step 03): a tool drawn, changed and put away, an item placed and a placing refused. One list, with lengths.
# They take the names the game asks for. Review.wav beside them is a louder sequence for listening, is not listed and stays out.
GEAR = {'Draw': 'Tool_Draw', 'Swap': 'Tool_Swap', 'Stow': 'Tool_Stow', 'Place': 'Item_Place', 'Blocked': 'Item_Blocked'}
step = os.path.normpath(os.path.join(root, '..', '..', '..', 'Equipment'))
pinned = {row['Asset']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(step, 'Import.csv'))) if row['Asset'].startswith('Audio/')}
if sorted(pinned) != sorted('Audio/{}.wav'.format(name) for name in GEAR):
    raise RuntimeError('The equipment lists other sounds than expected: Import.csv {}'.format(sorted(pinned)))
for asset, (size, said) in pinned.items():
    path = os.path.join(step, *asset.split('/'))
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Equipment/{} does not match its list: the file is {} bytes {}, Import.csv says {} bytes {}'.format(asset, len(data), found[:8], size, said[:8]))
    station.append(GEAR[asset[6:-4]])
    listed[station[-1]] = path
    u.log('P02 sound equipment {} {} as {}'.format(found, asset, station[-1]))
# The expedition's cues (Step 04): the scanner at work, a discovery and a piece taken. One list, with lengths, whose first column is
# File. They take the names the game asks for. The scanner's tone repeats for as long as the game holds it, and is short enough to
# stay in memory like any cue. It is no bed: it stops when it is silent and starts again from its beginning.
FIND = {'ScanLoop': 'Scan_Loop', 'ScanComplete': 'Scan_Complete', 'Pickup': 'Item_Pickup'}
REPEATED = ['Scan_Loop']
step = os.path.normpath(os.path.join(root, '..', '..', '..', 'Expedition'))
pinned = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(step, 'Import.csv'))) if row['File'].startswith('Audio/')}
if sorted(pinned) != sorted('Audio/{}.wav'.format(name) for name in FIND):
    raise RuntimeError('The expedition lists other sounds than expected: Import.csv {}'.format(sorted(pinned)))
for asset, (size, said) in pinned.items():
    path = os.path.join(step, *asset.split('/'))
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Expedition/{} does not match its list: the file is {} bytes {}, Import.csv says {} bytes {}'.format(asset, len(data), found[:8], size, said[:8]))
    station.append(FIND[asset[6:-4]])
    listed[station[-1]] = path
    u.log('P02 sound expedition {} {} as {}'.format(found, asset, station[-1]))
# The fabricator's cues (Step 05, Art/Fabrication): the service handle catching and its lock seating, the six seconds of an assembly
# and a part arriving in the tray, and from interactive review 03 the tick of a recipe chosen and the press of Craft or Collect. One list, with lengths, shared with the pictures art.py brings in. Cycle plays once and is no loop.
MAKE = {'Engage': 'Fab_Engage', 'Lock': 'Fab_Lock', 'Cycle': 'Fab_Cycle', 'Ready': 'Fab_Ready', 'Select': 'Fab_Select', 'Press': 'Fab_Press'}
step = os.path.normpath(os.path.join(root, '..', '..', '..', 'Fabrication'))
pinned = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(step, 'Import.csv'))) if row['File'].endswith('.wav')}
if sorted(pinned) != sorted('{}.wav'.format(name) for name in MAKE):
    raise RuntimeError('The fabrication lists other sounds than expected: Import.csv {}'.format(sorted(pinned)))
for asset, (size, said) in pinned.items():
    path = os.path.join(step, asset)
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Fabrication/{} does not match its list: the file is {} bytes {}, Import.csv says {} bytes {}'.format(asset, len(data), found[:8], size, said[:8]))
    station.append(MAKE[asset[:-4]])
    listed[station[-1]] = path
    u.log('P02 sound fabrication {} {} as {}'.format(found, asset, station[-1]))
# The interaction masters (Step 05, Art/Interaction, Interaction audio 04 and 05, approved by the director on 19 December): one new cue,
# Denied, for a press refused for want of what it takes, and seventeen louder masters that replace the files of the same names from
# Equipment, Expedition, Cabin and Carryover. Each of those is its original at twice the amplitude, so the gains in the game stay as
# they were. One list, with lengths. The four Low and High mixes beside them are for listening, are not listed and stay out.
TOUCH = {'Denied': 'Item_Denied', 'Pickup': 'Item_Pickup', 'ScanComplete': 'Scan_Complete', 'ScanLoop': 'Scan_Loop'}
TOUCH.update({name: made for name, made in GEAR.items()})
SAME = ['Locker-Open', 'Locker-Close', 'Filter-Seat', 'Log-Open', 'Log-Close', 'Lamp-Switch-v01', 'Wrist-Raise-v01', 'Helmet-Seal-v01', 'Helmet-Release-v01']
step = os.path.normpath(os.path.join(root, '..', '..', '..', 'Interaction'))
pinned = {row['File']: (int(row['Bytes']), row['SHA256'].upper()) for row in csv.DictReader(open(os.path.join(step, 'Import.csv')))}
if sorted(pinned) != sorted('{}.wav'.format(name) for name in list(TOUCH) + SAME):
    raise RuntimeError('The interaction lists other sounds than expected: Import.csv {}'.format(sorted(pinned)))
for asset, (size, said) in pinned.items():
    path = os.path.join(step, asset)
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Art/Interaction/{} does not match its list: the file is {} bytes {}, Import.csv says {} bytes {}'.format(asset, len(data), found[:8], size, said[:8]))
    name = TOUCH.get(asset[:-4], asset[:-4])
    if name == 'Item_Denied':
        station.append(name)
    elif name not in listed and not os.path.exists(os.path.join(root, name + '.wav')):
        raise RuntimeError('Art/Interaction/{} replaces {}, which nothing delivered before'.format(asset, name))
    listed[name] = path
    u.log('P02 sound interaction {} {} as {}'.format(found, asset, name))
# The director's picks from fabricator sound study 08c (Step 05, Reports/Step-05, approved on 19 December at 15:56): B, Forge, for the
# assembly, and A, Precision, for every other cue. Each takes the place of the master of the same cue above, at the same length, so the
# triggers and the gains in the game stay as they were. The study has no list of its own and GPT left the masters in Art as they were,
# so the lengths and checksums are pinned here. Voices.py renders the same files again. The other drafts and the mixes stay out.
PICKED = {'B-Cycle': ('Fab_Cycle', 576044, 'F217E196CC16D94579BE5E34AC0DE5BAA81511534C43355626B3A59E595CBB91'),
          'A-Select': ('Fab_Select', 6284, 'A6278C217A433DA48E72AA4A66AF373CE9C4B9D67D02B0ABBCE9C3A81A6ACBD1'),
          'A-Press': ('Fab_Press', 12044, '96982A797FD70252C026F3872EA755EF3A9F2FDEDDAFB32878B618761B14518D'),
          'A-Engage': ('Fab_Engage', 49964, '415564B0162DA9DB1D524B2DEF44A304BB5B8768D7C19464198CAA672BDFF42B'),
          'A-Lock': ('Fab_Lock', 119084, '98E1E4FC1C01F39BDB00984A8834A1A7A956DF85DC2AB585ED1A19526CCD5EA4'),
          'A-Ready': ('Fab_Ready', 87404, '47EEDD76444241A1612C4F3F505B049121F0FDFA145F38060A6B3C2010CB3E4D'),
          'A-Denied': ('Item_Denied', 57644, 'AE768D641F6BDFB6964431C73ED84CEB64C727FF679B5C6D83ECA51C519E1DFE'),
          'A-Blocked': ('Item_Blocked', 15884, '0842377B64F5695ADD6DB6E287E37D0793D5BE7C5C75B8BF7CBF53627BA5E9FA')}
step = os.path.normpath(os.path.join(root, '..', '..', '..', '..', 'Reports', 'Step-05'))
for draft, (name, size, said) in PICKED.items():
    path = os.path.join(step, draft + '.wav')
    data = open(path, 'rb').read()
    found = hashlib.sha256(data).hexdigest().upper()
    if (len(data), found) != (size, said):
        raise RuntimeError('Reports/Step-05/{}.wav is not the file the director chose: it is {} bytes {}, the choice was {} bytes {}'.format(draft, len(data), found[:8], size, said[:8]))
    if name not in listed:
        raise RuntimeError('Reports/Step-05/{}.wav replaces {}, which nothing delivered before'.format(draft, name))
    listed[name] = path
    u.log('P02 sound study {} {}.wav as {}'.format(found, draft, name))
folder = '/Game/P02/Sound'
# Refill 01, approved 21 December. Keep the review mix out of the package.
refill = os.path.join(root, '..', '..', '..', 'Filtration', 'Refill')
for name, digest in {
    'Refill_Start': 'd2d24fbdeef7aafd3bd7b800f6317f0d4874307bcd49244ac3a2dee6cdc7da9c',
    'Refill_Loop': '18e876008acf6e09086162997a5c70c12bab36a11028647091de3e338ac8d78a',
    'Refill_End': '4c49d49cb3a8b8961c1136a05086203c972bf819749a5cdffad0c81e473783d8',
}.items():
    path = os.path.normpath(os.path.join(refill, name + '.wav'))
    with open(path, 'rb') as source:
        if hashlib.sha256(source.read()).hexdigest() != digest:
            raise RuntimeError('Unapproved refill sound ' + name)
    listed[name] = path
    station.append(name)
REPEATED.append('Refill_Loop')
# The two breaths of Vitals 01, approved 22 December (Step 07): a strained one for a weakened diver at work, and one of relief.
for name, digest in {
    'Exert': 'a07c1e296bd41055b9fadbd9377d2f1be2debd7d7fc7553a8d846ea0de03fc5a',
    'Recover': 'c7e1d312a41cdc3aa0fe6b64818d7310ea30bc3cd1df10f19ad373f052647956',
}.items():
    path = os.path.normpath(os.path.join(root, '..', '..', '..', 'Vitals', name + '.wav'))
    with open(path, 'rb') as source:
        if hashlib.sha256(source.read()).hexdigest() != digest:
            raise RuntimeError('Unapproved breath ' + name)
    listed[name] = path
    station.append(name)
# The meal and the drink of Provisions 01, approved 22 December for Step 07. Recordings under CC BY 4.0: their credits ship beside the game.
for name, digest in {
    'Eat': '4a0ae863b3e6240edf880702cfb0557dd5df183427794c3b08fec0232c4df205',
    'Drink': 'e3d7db9c00a66c01cac7b85b22c807f7215dce478bc54e1c7115cbac9ae602e1',
}.items():
    path = os.path.normpath(os.path.join(root, '..', '..', '..', 'Vitals', 'Provisions', name + '.wav'))
    with open(path, 'rb') as source:
        if hashlib.sha256(source.read()).hexdigest() != digest:
            raise RuntimeError('Unapproved ration sound ' + name)
    listed[name] = path
    station.append(name)
# The director's fifteen picks of the sound audit (round three, third.json 89c40f89, asked for in the game on 23 December, Refill_Start revised at 09:42,
# Fab_Engage and Filter_Seat replaced from round five, fifth.json 4e52ddd1, approved at 10:01).
# Each takes the place of the cue of its name. Recordings, some under CC BY 4.0: their credits ship beside the game.
# The earlier pickup stays for a part taken from the fabricator's tray, since the new one is breaking rock.
listed['Part_Pickup'] = listed['Item_Pickup']
station.append('Part_Pickup')
AUDIT = {
    'Fabricator_Stall': 'd76eb91be000eed4f3b01b4d3d14df2ca35bf7bfcbc2c4959dc65dc2ad5010ad',
    'Fab_Cycle': 'edcee3770eebafcc8dd69095b50780b638b4227f059dfeeaa3cf6f7212bd8177',
    'Fab_Engage': '4f2def3b08f9f50c56b37275df18924f5c4ac5f2cf8832197775817498160069',
    'Fab_Lock': '33282e73f613d9254255ea5e9251fe4517d607b4b3d160052e130d1d715b1272',
    'Item_Pickup': '59a088ea4f5179d33cc1d562f802651d1b787b5a7e9d96ebb54f39bd4a98bb6e',
    'Locker_Open': '205ffda08eea4de09096eb848f9266ee329dcefcc3ba1539a0074bae30b27478',
    'Locker_Close': '138fafbe5da17bef15a104f749505a6ca38db54a40948da6b7c2a29e221b276f',
    'Tool_Draw': 'a52db9f16bbc69f5383eaa7c1bac9d468d36dc925b6faa1f5b0347d0a8dac74a',
    'Tool_Stow': '0c5c9481602668b890bd6eb7d29fc6a407ae1eb09f21f1473755ade44b48ba42',
    'Tool_Swap': '5ef3fbfc3cb5174727929e67e2ea75506e1489665652da43e583c4f2f4a6283c',
    'Filter_Seat': 'e5177b539866efb7e0b1341134fb3883852b1bb369ac86343d397d493b636cba',
    'Refill_Start': 'ffc0934f03bde8738cb51fcec73d23a4828823675e2038ec3c94c63b57a0029e',
    'Refill_End': '11cf4535ee549c2e5146b82e00dbef39e95cc17882be1da8ccc739a860a73bce',
    'Shutdown_Warning': '2c8d9722a2f89c65fe73233ab16a3f6472b273973fbdd61b4201a334c49b2822',
    'Wrist_Raise_v01': '26b2e3e8ecbb04cc36dc14e782f67d06eea211cfd93615d2c03a9365279effa7',
}
for name, digest in AUDIT.items():
    path = os.path.normpath(os.path.join(root, '..', '..', '..', 'Audit', name + '.wav'))
    with open(path, 'rb') as source:
        if hashlib.sha256(source.read()).hexdigest() != digest:
            raise RuntimeError('Unapproved audit sound ' + name)
    # The cabin's cues and the wrist keep the hyphens of their first files. Replace that entry, so no name is imported twice.
    asked = [n for n in listed if n.replace('-', '_') == name]
    if len(asked) != 1:
        raise RuntimeError('Art/Audit/{}.wav replaces {}, one cue was expected'.format(name, asked))
    listed[asked[0]] = path
    u.log('P02 sound audit {} {}.wav as {}'.format(digest.upper(), name, asked[0]))
REPEATED += ['Fab_Cycle', 'Fab_Engage']     # the motor for as long as a job runs, and the hand repair for as long as it takes. The game fades both in and out
loops =['Depth', 'Current', 'Drift', 'Cabin-Air-v01', 'Hull']
events = ['IceShift', 'FarStrain', 'Distant-Call']
shorts = ['Pod-Beacon-v01', 'Inhale-v02', 'Exhale-v02', 'Inhale-B-v02', 'Exhale-B-v02', 'Helmet-Seal-v01',
          'Helmet-Release-v01', 'Lamp-Switch-v01', 'Wrist-Raise-v01',
          'Wrist-Alert', 'Low-Air', 'Effort-In-A', 'Effort-Out-A', 'Effort-In-B', 'Effort-Out-B', 'Stroke-A', 'Stroke-B', 'Stroke-C'] + spoken + hatch + station
tasks = []
for name in loops + events + shorts:
    path = listed.get(name) or os.path.join(root, name + '.wav')
    if not os.path.exists(path):
        raise RuntimeError('Missing sound ' + path)
    task = u.AssetImportTask()
    task.set_editor_property('filename', path)
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('destination_name', name.replace('-', '_'))
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('automated', True)
    task.set_editor_property('save', False)
    factory = u.SoundFactory()
    factory.set_editor_property('auto_create_cue', False)
    task.set_editor_property('factory', factory)
    tasks.append((name, task))
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t for _, t in tasks])
for name, _ in tasks:
    asset = folder + '/' + name.replace('-', '_')
    wave = u.EditorAssetLibrary.load_asset(asset)
    if not isinstance(wave, u.SoundWave):
        raise RuntimeError('Import failed ' + asset)
    wave.set_editor_property('looping', name in loops or name in REPEATED)
    if name in loops or name == 'Refill_Loop':
        # A silent bed keeps running. Otherwise each one restarts on its own and the approved alignment is lost.
        wave.set_editor_property('virtualization_mode', u.VirtualizationMode.PLAY_WHEN_SILENT)
    wave.set_editor_property('sound_asset_compression_type', u.SoundAssetCompressionType.PCM)
    # Short cues must start on time, so they live in memory. Beds keep their first chunk ready.
    wave.set_editor_property('loading_behavior', u.SoundWaveLoadingBehavior.FORCE_INLINE if name in shorts else u.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
    if not u.EditorAssetLibrary.save_loaded_asset(wave, False):
        raise RuntimeError('Save failed ' + asset)
    u.log('P02 sound {}  {:.3f} s  {} ch{}'.format(asset, wave.get_editor_property('duration'), wave.get_editor_property('num_channels'), '  looping' if wave.get_editor_property('looping') else ''))
# The folder is generated. A cue that is no longer asked for must not reach a build.
wanted = {name.replace('-', '_') for name, _ in tasks}
made = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()), 'P02', 'Sound')
for name in os.listdir(made):
    if name.endswith('.uasset') and name[:-7] not in wanted:
        os.remove(os.path.join(made, name))
        u.log('P02 sound removed ' + name[:-7])
