"""Package version and module metadata detection"""
import importlib.metadata
import warnings

def get_package_version(name, default='0.0.0'):
  """ Attempt to read the version of a module from package metadata """
  try:    
    version = importlib.metadata.version(name)
  except Exception as error:
    
    version = default
    warnings.warn(f"Missing package metadata for '{name}' (reporting default version of {default})\nTo fix the version and avoid this warning, install the project with pip.\nThe error message from importlib is:  '{error}'")
  return version

PACKAGE_NAME = 'ion'
VERSION = get_package_version(PACKAGE_NAME)

__version__ = VERSION
__all__ = ['__version__', 'VERSION', 'PACKAGE_NAME', 'get_package_version']