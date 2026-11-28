"""Copy a complete plugin fixture, including its private modules."""
from pathlib import Path
import shutil

def copy_bundle(plugin, target):
    plugin, target = Path(plugin), Path(target)
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(plugin, target)
    existing = target.parent / 'winixdesktop'
    if existing.resolve() == (plugin.parent / 'winixdesktop').resolve():
        raise ValueError('A QA bundle must be copied to its own directory')
    if existing.is_symlink(): existing.unlink()
    elif existing.exists(): shutil.rmtree(existing)
    shutil.copytree(plugin.parent / 'winixdesktop', target.parent / 'winixdesktop',
                    symlinks=True, dirs_exist_ok=True)
