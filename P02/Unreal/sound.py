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
folder = '/Game/P02/Sound'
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
    if name in loops:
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
