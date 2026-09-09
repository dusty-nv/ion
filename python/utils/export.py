"""@export decorator for __all__"""
import sys

def export(f):
    """
    @export decorator to mark a function/object as public in the module's __all__ list.
    https://code.activestate.com/recipes/576993-public-decorator-adds-an-item-to-__all__
    """
    all = sys.modules[f.__module__].__dict__.setdefault('__all__', [])
    if f.__name__ not in all: all.append(f.__name__)
    return f

export(export) # __all__ = ['export']
