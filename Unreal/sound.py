"""Run by the UE Python commandlet before cooking. Imports GPT's Prototype 01 sounds from Art/Audio/P01,
the eleven supplemental cues from Art/P01-Final/Audio, the hatch cues from Art/P01-Impact/Audio and the three
helmet warnings from Art/P01-Step3/Audio. The folders P01-Final and P01-Impact also hold retired takes, so only what their Import.csv lists comes in, checked against its SHA-256.

The WAV files stay the source of truth. The imported copies are generated, so they are not tracked.
Unreal stores 16-bit samples. Sample rate and channels are kept, and nothing is compressed, so the
first listening review hears the delivered sound rather than a codec.
"""
import csv
import hashlib
import os
import unreal as u

root = os.path.normpath(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), '..', 'Art', 'Audio', 'P01'))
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
folder = '/Game/P01/Sound'
loops = ['Depth', 'Current', 'Drift', 'Cabin-Air-v01', 'Hull']
events = ['IceShift', 'FarStrain', 'Distant-Call']
shorts = ['Pod-Beacon-v01', 'Inhale-v02', 'Exhale-v02', 'Inhale-B-v02', 'Exhale-B-v02', 'Helmet-Seal-v01',
          'Helmet-Release-v01', 'Lamp-Switch-v01', 'Wrist-Raise-v01',
          'Wrist-Alert', 'Low-Air', 'Effort-In-A', 'Effort-Out-A', 'Effort-In-B', 'Effort-Out-B', 'Stroke-A', 'Stroke-B', 'Stroke-C'] + spoken + hatch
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
    wave.set_editor_property('looping', name in loops)
    if name in loops:
        # A silent bed keeps running. Otherwise each one restarts on its own and the approved alignment is lost.
        wave.set_editor_property('virtualization_mode', u.VirtualizationMode.PLAY_WHEN_SILENT)
    wave.set_editor_property('sound_asset_compression_type', u.SoundAssetCompressionType.PCM)
    # Short cues must start on time, so they live in memory. Beds keep their first chunk ready.
    wave.set_editor_property('loading_behavior', u.SoundWaveLoadingBehavior.FORCE_INLINE if name in shorts else u.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
    if not u.EditorAssetLibrary.save_loaded_asset(wave, False):
        raise RuntimeError('Save failed ' + asset)
    u.log('P01 sound {}  {:.3f} s  {} ch'.format(asset, wave.get_editor_property('duration'), wave.get_editor_property('num_channels')))
# The folder is generated. A cue that is no longer asked for must not reach a build.
wanted = {name.replace('-', '_') for name, _ in tasks}
made = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()), 'P01', 'Sound')
for name in os.listdir(made):
    if name.endswith('.uasset') and name[:-7] not in wanted:
        os.remove(os.path.join(made, name))
        u.log('P01 sound removed ' + name[:-7])
