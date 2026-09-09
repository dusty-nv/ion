#!/usr/bin/env python3
"""Attribute-based name dictionaries and various helper functions."""
import pprint

from pathlib import Path
from copy import deepcopy
from .string import String


class NamedDict(dict):
    """
    A dict where keys are available as named attributes:
    
        https://stackoverflow.com/a/14620633
      
    This enables element access patterns with dot notation,
    while maintaining existing bracket-based indexing:
    
      x = NamedDict(a=1, b=2, c=3)
      x.d = x.c - x['b']
      x.e = 'abc'
      
    This is using the __getattr__ / __setattr__ implementation
    because of memory leaks encountered without it:
    
        https://bugs.python.org/issue1469629
    """
    def __init__(self, *args, **kwargs):
        dict.__init__(self, *args, **kwargs)

        for k,v in self.items():
            if isinstance(v, dict) and not isinstance(v, NamedDict):
                self[k] = NamedDict(v)
                
    def __getattr__(self, key):
        if key and key.startswith('__'):
            return super().__getattr__(key)
        try:
            return self[key]
        except KeyError:
            raise AttributeError(f"NamedDict has no key {key!r}")

    def __setattr__(self, key, value):
        self[key] = value

    def __getstate__(self):
        return self.__dict__

    def __setstate__(self, value):
        self.__dict__ = value

    def __str__(self):
        try:
            return pprint.pformat(self, indent=2, sort_dicts=False)
        except Exception as error:
            return super().__str__()
        
    def deepcopy(self):
        return copy.deepcopy(self)

    def filter(self, **kwargs):
        return filter_keys(self, **kwargs)

    def parse(self, **kwargs):
        for k,v in self.items():
            if isinstance(v, str):
                self[k] = String.parse(v, default=v, **kwargs)
        return self


def merge_dict(src, dst, recursive=True, replace=True):
    """
    Recursively merge the source dictionary into the destination.
    """
    for key, value in src.items():
        if isinstance(value, dict):
            node = dst.setdefault(key, {})
            if recursive:
                merge_dict(value, node)
        else:
            if not replace or key not in dst:
                dst[key] = copy.deepcopy(value)

    return dst


def filter_dict(src, dst=None, include=[], exclude=[], inplace=False):
    """
    Remove keys from a dict by either a list of keys to keep or remove.
    """
    include = to_list(include)
    exclude = to_list(exclude)
    
    if inplace:
        if dst:
            raise ValueError(f"filter_dict() should only have one of 'inplace' or 'dst' set")
        else:
            dst = src
    else:
        if dst is None:
            dst = src.__class__()
            
    if isinstance(src, list):
        for idx, obj in enumerate(src):
            res = filter_dict(obj, include=include, exclude=exclude, inplace=inplace)
            if idx < len(dst):
                dst[idx] = res
            else:
                dst.append(res)
        return dst
        
    for key in list(src.keys()):
        if (include and key not in include) or (exclude and key in exclude):
            if inplace:
                del src[key]
        elif not inplace:
            dst[key] = src[key]

    return dst


def remap_dict(src, map={}, keep=False, inplace=False):
    """
    Remap keys from the `src` dict to new names from key/value pair mappings in `map`.
    If `keep=True`, then existing keys from `src` not subject to remapping will be kept.
    Keys from `map` that are not found in `src` will be skipped and left unpopulated.
    """
    if inplace:
        dst = src
        src = src.copy()
    else:
        dst = copy.deepcopy(src)

    for k,v in src.items():
        if k in map:
            dst[map[k]] = v
            del dst[k]
        elif not keep:
            del dst[k]

    return dst


def dict_substitution(src, sub={}, recursive=True, reflexive=False, inplace=False):
    """
    Substitute string variables from the `sub` dict into the values of the `src` dict.
    See the `ion.String.sub()` function for rules on variable substitution, e.g. `$my_var`
    If `reflexive=True` then keys from `src` with string vars will also be added to `sub`.
    If `inplace=True` then a copy is returned, otherwise the operation is performed on `src`.
    """
    if not inplace:
        src = copy.deepcopy(src)

    if reflexive:
        sub = sub.copy()

        for k,v in src.items():
            if isinstance(v, str):
                sub.setdefault(k,v)

    def sub_recursive(x):
        for k,v in x.items():
            if isinstance(v, str):
                x[k] = String.sub(v, **sub)
            elif isinstance(v, dict) and recursive:
                x[k] = sub_recursive(v)
        return x

    return sub_recursive(src)


def as_list(obj, *default):
    """
    Convert strings, tuples, ect to a list, or return the specified default if the input
    object type is unrecognized. An exception is raised in that case if no default is given.
    """
    if obj is None: return []
    if isinstance(obj, list): return obj
    if isinstance(obj, (str, Path)): return [obj]
    if isinstance(obj, tuple): 
        if len(obj) == 1 and isinstance(obj[0], list): return obj[0]
        else: return list(obj)
    if len(default) != 0: return default[0]
    raise TypeError(f"Could not convert type '{type(obj)}' to list, and no default was provided.")


def to_list(obj, *default, copy=False):
    """
    Convert strings, tuples, ect to a list, or return the specified default if the input
    object type is unrecognized. An exception is raised in that case if no default is given.
    The difference between to_list() and as_list() is this version can return a deep copy.
    """
    return deepcopy(as_list(obj, *default)) if copy else as_list(obj, *default)


def pformat(obj, indent=2, sort_dicts=False, **kwargs):
    """
    Pretty-print object formatting with preset default options.
    """
    return pprint.pformat(obj, indent=indent, sort_dicts=sort_dicts, **kwargs)



__all__ = [
    'merge_dict', 'filter_dict', 'remap_dict', 'dict_substitution', 
    'deepcopy', 'pformat', 'as_list', 'to_list', 'NamedDict'
]
