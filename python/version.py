"""Package version and module metadata detection"""
import os
import warnings
import importlib.metadata


def get_package_version(name: str, default: str='0.0.0'):
    """ 
    Read the version of a module from package metadata,
    or return the given default version on an error.
    """
    try:    
        version = importlib.metadata.version(name)
    except Exception as error:
        version = default
        warnings.warn(f"importlib could not find package metadata for '{name}' (reporting default version of {default})\nTo fix the version and avoid this warning, install the project with pip.\nThe error message from importlib is:  '{error}'")
    return version


def get_package_dir(name: str, quiet=False):
    """ 
    Find the directory in which a package resides.
    """
    spec = importlib.util.find_spec(name)

    if spec is None or spec.origin is None:
        if not quiet: warnings.warn(f"importlib could not find package path for '{name}'")
        return None

    if spec.origin.endswith('.py'):
        return os.path.dirname(spec.origin)
    
    return spec.origin


PACKAGE_NAME = 'ion'
PACKAGE_DIR = get_package_dir(PACKAGE_NAME)
VERSION = get_package_version(PACKAGE_NAME)

__version__ = VERSION
__all__ = ['__version__', 'VERSION', 'PACKAGE_NAME', 'PACKAGE_DIR', 'get_package_version', 'get_package_dir']