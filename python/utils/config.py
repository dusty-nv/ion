""" Loading config files and environment variables """
import os
import json
import copy

from .dict import dict_substitution, remap_dict

CONFIG_TYPES = (dict, list)
CONFIG_EXTENSIONS = ('.json', '.yml', '.yaml')


def load_config(path, sub={}, env={}):
    """
    Load a config file from JSON or YAML, optionally applying variable substitution
    and remapping environment variables before returning the configuration dict.
    """
    if isinstance(path, CONFIG_TYPES):
        return path
    elif not isinstance(path, str):
        raise ValueError(f"load_config() expected path argument to be str, or {CONFIG_TYPES} (was {type(path)})")
        
    ext = path.lower()

    if ext.endswith('.json'):
        with open(path) as f:
            config = json.load(f)
    elif ext.endswith('.yml') or ext.endswith('.yaml'):
        config = {}  # TODO YAML support
    else:
        raise ValueError(f"load_config() expected path to have one of these file extensions {CONFIG_EXTENSIONS} (path='{path}')")

    # variable substitutions
    if sub:
        dict_substitution(config, sub, reflexive=True, inplace=True)

    return config


def load_env(env: str | dict = None, map={}, defaults=True, inplace=False ):
    """
    Load a .env file or accept a dict of environment variables, optionally remapping 
    its keys and applying defaults from the system `os.environ` (if `defaults=True`)
    """
    if isinstance(env, dict) and not inplace:
        env = copy.deepcopy(env)

    if env is None:
        env = {}

    if defaults:
        env.update(os.environ)

    if map:
        remap_dict(env, map, inplace=True)

    return env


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


__all__ = ['CONFIG_TYPES', 'CONFIG_EXTENSIONS', 'load_config', 'load_env', 'is_config']