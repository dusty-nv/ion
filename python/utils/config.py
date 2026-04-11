import os
import json


CONFIG_TYPES = (dict, list)
CONFIG_EXTENSIONS = ('.json', '.yml', '.yaml')


def load_config(path):
    """
    Load a config file from JSON or YAML
    """
    if isinstance(path, CONFIG_TYPES):
        return path
    elif not isinstance(path, str):
        raise ValueError(f"load_config() expected path argument to be str, or {CONFIG_TYPES} (was {type(path)})")
        
    ext = path.lower()

    if ext.endswith('.json'):
        with open(path) as f:
            return json.load(f)
    elif ext.endswith('.yml') or ext.endswith('.yaml'):
        return {}  # TODO YAML support
    else:
        raise ValueError(f"load_config() expected path to have one of these file extensions {CONFIG_EXTENSIONS} (path='{path}')")


def is_config(path, ext=CONFIG_EXTENSIONS, types=CONFIG_TYPES):
    """
    Returns true if the string contains the path of a config file, otherwise False.
    """
    if types and isinstance(path, types):
        return True
    elif not isinstance(path, str):
        return False

    if not ext:
        return False
        
    path = path.lower()

    for e in ext:
        if path.endswith(e):
            return True

    return False