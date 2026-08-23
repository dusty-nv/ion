""" 
Site builder that applies HTML Jinja templates, bundles CSS and Javascript,
and prepares contents for distribution with live refresh in the background.
""" 
import os
import json
import jinja2
import threading

from enum import Enum
from pathlib import Path
from functools import lru_cache
from jsonargparse import ArgumentParser
from inotify_simple import INotify, flags as INotifyFlags
from jinja2 import Environment, FileSystemLoader, DictLoader, select_autoescape

from ion import (logging, pformat, deepcopy, time, to_list, NamedDict, 
                 get_package_dir, PACKAGE_DIR, PACKAGE_NAME, VERSION)


class SiteBuilder:
    """
    Generates site contents for distribution from directories of HTML, CSS, JS, ect.
    Source files are located from the input paths, with Jinja templating applied to
    HTML, and CSS / JavaScript concatenated into bundles.  The builder also supports
    compiling Markdown text into HTML from .md files, as well as generating PDFs.
    
    External directories of media assets, other files, ect. can be copied or mounted
    into the output destination without the builder needing to scan those resources.
  
    The output path(s) determine the static serving directory for distribution that the
    bundled site contents are populated into.  If specific desination paths are given
    for the bundled CSS & JavaScript files, then all CSS & JavaScript appearing under
    the input directories will be concatenated into those particular output files.
 
    If a working directory is provided, then relative paths will be resolved against it.
    Otherwise the location of the config file will be used as the working directory,
    or the current process directory if no configuration file was loaded.

    The mode flag sets the builder behavior – 'off' for disabled, 'on' for build once,
    and 'watch' to continually rebuild when any of the source directories are modified.
    """
    class Mode(str, Enum):
        off = "off"      # disable building
        on = "on"        # build once at start
        watch = "watch"  # rebuild on changes

    ON = Mode.on
    OFF = Mode.off
    WATCH = Mode.watch

    EXTENSIONS = ['md','html','css','js'] # build order
    EXTENSIONS_MAP = {'md': 'content', 'js': 'javascript'}
        
    def __init__(self, mode: Mode = Mode.on,
                 inputs: str | list[str | dict] = None, 
                 outputs: str | list | dict = None, 
                 filters: str | list[str] = None,
                 workdir: str=None, context: dict=None):
        """
        Configure a site build pipeline for generating structured web resources.
        The input directories are scanned for HTML, CSS, JS, and Markdown sources
        along with media & assets that are prepared for distribution on the server.

        Args:
            mode:    Builder mode — use 'off' to disable, 'on' to build once,
                     or 'watch' to rebuild when source files are modified.
            inputs:  Source directory path(s) or content specifications.
                     HTML, CSS, JS, Markdown, and asset directories may be included.
            outputs: Output destination path(s) for the generated site or bundled assets.
            filters: Source paths or filenames that are to be excluded from the build. 
            workdir: Working directory used to resolve relative paths. If omitted, the config
                     file location is used, otherwise from the current process directory.
            context: Extra template variables forwarded to Jinja as available references.
        """
        self.mode = mode
        self.inputs = to_list(inputs)
        self.thread = None
        self.inotify = None
        self.workdir = workdir if workdir else os.getcwd()
        self.context = self.default_context(context)
        self.outputs = self.unwrap(outputs)
        self.sources = self.gather(self.inputs, filters=filters)
        self.filters = self.exclusions(self.inputs, self.sources, filters)

        log.info(f"Site configuration & build resources:\n\n{str(self)}\n")

        if not self.inputs:
            raise ValueError(f"No inputs specified")

        if not self.outputs:
            raise ValueError(f"No outputs specified")

        if not self.sources:
            log.warning(f"Site builder — no sources found")

        '''
        self.sources = self.wrap(sources, {
            'html': self.search('html'),
            'css': self.search('html/css'),
            'js': self.search('javascript'),
        } if search else {})

        self.outputs = deepcopy(outputs)
        output = self.outputs.get('html', self.search(['static', 'dist']))
        if not output: output = os.path.join(os.getcwd(), 'static')
        self.outputs.setdefault('html', output)

        for ext in ['css', 'js']:
            self.outputs.setdefault(ext, os.path.join(output, ext))
        '''

    def build(self, **kwargs):
        """
        Run the build process on the source files and generate the outputs.
        Possible build pipeline stages include rendering Markdown to HTML, 
        applying HTML templates, CSS & JS bundles, and copying other assets.
        Any provided kwargs will be forwarded to jinja as extra build context.
        """
        if self.mode == SiteBuilder.OFF:
            LogWarning(f"Site builder is disabled, skipping build...")
            return

        build_context = self.context | kwargs

        for output in self.outputs.values():
            os.makedirs(output, exist_ok=True)

        for ext in self.EXTENSIONS:
            if ext not in self.sources or not self.sources[ext]: 
                continue

            self.build_sources(
                sources=self.sources[ext], 
                outputs=self.outputs[ext],
                filters=self.filters + [f'=*.{ext}'],
                **build_context
            )

    def build_sources(self, sources: dict={}, outputs: str=None, filters: list[str]=[], **kwargs):
        """
        Apply jinja templates to build sources and generate outputs for distribution.
        Any kwargs are forwarded to template parameters referenced by project configs. 
        """
        source_map = {}

        for resource, path in sources.items():
            path = Path(path) #name = path.stem
            source_map[resource] = path.read_text(encoding='utf-8')

        jenv = jinja2.Environment(
            loader = DictLoader(source_map),
            #loader=jinja2.FileSystemLoader(source),
            autoescape=jinja2.select_autoescape()
        )

        templates = jenv.list_templates(
            filter_func=lambda x: self.filter(x, to_list(filters))
        )

        if not templates:
            return []

        log.info(f"Building:  {pformat(templates)}")

        for template in templates:
            path = os.path.join(outputs, template)
            log.info(f"Building:  {template} 🡪  {path}")
            html = jenv.get_template(template).render(**kwargs)
            os.makedirs(str(Path(path).parent), exist_ok=True)
            with open(path, 'w') as f: f.write(html)

        return templates

    def default_context(self, context={}):
        """
        Add default arguments to the build context, such as the current date
        and package versions, ect. (these are referenced by the ion templates)
        """
        context = deepcopy(context) if context else {}
        now = time.now() #tz=time.local_tz())

        context.setdefault('BUILD_DATE', time.format(now, '%m/%d/%Y'))
        context.setdefault('BUILD_TIME', time.format(now, '%H:%M:%S'))
        context.setdefault('BUILD_TIMESTAMP', time.format(now))
        context.setdefault('ION_VERSION', VERSION)

        return context

    def exclusions(self, inputs=[], sources=[], blacklist=[]):
        """
        Determine what ancillary and intermediate build sources should be filtered
        from the final output, based on the input specifications and blacklist.
        """
        exclude = to_list(blacklist, copy=True) + [f'-{PACKAGE_NAME}/*']

        # check if this resource resides under a specified input directory
        def is_input(resource, path):
            for input in inputs:
                if os.path.isdir(input) and os.path.commonpath([input, path]) == input:
                    return True

                if not os.path.isfile(input): 
                    continue

                if path.endswith(input) or input.endswith(path):
                    return True

            return False

        # filter all sources by the inputs & blacklist
        for ext, targets in sources.items():
            for resource, path in targets.items():
                if is_input(resource, path): continue
                if resource in exclude or path in exclude: continue
                exclude.append(resource)

        return exclude

    def filter(self, path, filters):
        """
        Apply a set of filters to determine if a path or resource should be
        included or excluded in the build output – the list of filters can
        match wildcards and be prefixed with the logic gate symbols below
        (e.g. +/-) to implement various inclusive or exclusive conditions.
        """
        gates = ('=', '!', '+', '-') # required, req. not, include, exclude

        def filter_gate(filter):
            for gate in gates:
                if filter.startswith(gate): 
                    return gate
            return '-'

        def filter_ops(filters):
            ops = { gate : [] for gate in gates }

            for filter in filters:
                gate = filter_gate(filter)
                if filter.startswith(gate): filter = filter[1:]
                ops[gate].append(filter)

            return ops

        def match_filter(path, filter):
            filter = filter.strip()
            if filter == path:
                return True
            if filter.startswith('*') and path.endswith(filter[1:]):
                return True
            if filter.endswith('*') and path.startswith(filter[:-1]):
                return True
            return False

        def eval_filters(path, filters):
            gated_ops = filter_ops(filters)

            for gate, ops in gated_ops.items():
                for op in ops:
                    matched = match_filter(path, op)
                    if gate == '^' and not matched:
                        return False, gate, op
                    if gate == '!' and matched:
                        return False, gate, op
                    if gate == '+' and matched:
                        return True, gate, op
                    if gate == '-' and matched:
                        return False, gate, op

            return True, None, None

        include, gate, op = eval_filters(path, filters)

        if not include: 
            log.debug(f"Excluding output:  {path}  \t[filter {gate} {op}]")
        elif op:        
            log.debug(f"Including output:  {path}  \t[filter {gate} {op}]")

        return include

    def gather(self, paths, ext=EXTENSIONS, filters=[], builtins=True, **kwargs):
        """
        Collect input specifications from lists of paths, or named resources
        from kwargs, with each path searched for sources in subdirectories.
        """
        sources = NamedDict()
        pkg_dir = str(Path(PACKAGE_DIR).parent)

        for ex in ext:
            resources = deepcopy(kwargs)

            if builtins:
                subdir = os.path.join(pkg_dir, self.EXTENSIONS_MAP.get(ex,ex))
                if os.path.isdir(subdir): 
                    resources[PACKAGE_NAME] = subdir

            found = self.glob(paths, ext=ex, filters=filters, **resources)
 
            for k,v in found.items():
                sources.setdefault(k, {}).update(v)

        return sources

    def glob(self, paths, ext=[], filters=[], output=NamedDict(), **kwargs):
        """
        Recursively search one or more directories for files with the given extensions
        or wildcard patterns, and return a dictionary of the matching files organized 
        by extension (or with the 'dir' key for paths used by asset directories)
        """
        if not paths:
            return None

        ext = to_list(ext)
        paths = to_list(paths, copy=True)
        filters = to_list(filters)

        for resource, path in kwargs.items():
            paths.append((resource, path))

        for entry in paths:
            if isinstance(entry, tuple):
                resource, path = entry
            elif isinstance(entry, (str, Path)):
                path = str(entry)
                resource = '' # unscoped
            else:
                raise TypeError(f"SiteBuilder unrecognized input type {type(entry)} – {entry}")

            path = str(path)
            rpath = Path(path)

            if rpath.is_dir():
                for ex in ext:
                    ex = ex if ex.startswith('.') else f'.{ex}'
                    ex = ex if ex.startswith('*') else f'*{ex}'

                    matches = rpath.rglob(ex)
  
                    for match in matches:
                        if match.name in filters: #match.parent != path:
                            log.debug(f"Excluding source from build: {match}")
                            continue
                        name = os.path.join(resource, match.name) if resource else match.name # f'{resource}::{match.name}'
                        if match.is_dir(): # TODO asset dir specification
                            output.setdefault('dir', {})[name] = str(match)
                        else:
                            output.setdefault(match.suffix[1:], {})[name] = str(match)
            elif rpath.is_file(): #and path.suffix == ext:
                name = os.path.join(resource, path) if resource and resource != path else str(rpath.name)
                output.setdefault(str(rpath.suffix[1:]), {})[name] = path
                self.glob(rpath.parent, ext=ext, filters=filters, output=output)

        return output

    def locate(self, subdirs, paths=['cwd', 'domain', PACKAGE_NAME]):
        """
        Search for a given subdirectory or file under common search paths, returning
        the concatenated path if found. Substitution is applied to the search paths.
        """
        if not isinstance(subdirs, list):
            subdirs = [subdirs]

        def check_path(path, subdir):
            path = os.path.join(path, subdir)
            if os.path.exists(path): return path 

        for subdir in subdirs:
            for path in paths:
                if path.lower() == 'cwd':
                    path = os.getcwd()
                elif path.lower() == 'domain':
                    path = self.domain

                if not os.path.isdir(path):
                    pkg_dir = get_package_dir(path, quiet=True)
                    if not pkg_dir: continue
                    for pkg in [str(Path(pkg_dir).parent), pkg_dir]:
                        found = check_path(pkg_dir, subdir)
                        if found: return found
                else:
                    found = check_path(path, subdir)
                    if found: return found   
        
        return None

    def unwrap(self, config):
        """
        Combine multiple sets of input/output directories into dict[list] structure,
        organized by resource type with default specifications applied.
        """
        struct = NamedDict()
        rooted = ['root', 'html', 'css', 'js']
        nested = ['assets']

        if isinstance(config, list):
            if len(config) != 1:
                raise ValueError(f"Use a dictionary instead of list for specifying build input/output specifications")
            config = config[0]

        if isinstance(config, str):
            for x in rooted:
                struct[x] = config
            
            for y in nested:
                struct[y] = os.path.join(config, y)

        elif isinstance(config, dict):
            struct.update(config)
            root = struct.get('root', struct.get('html', None))

            if not root:
                raise ValueError(f"Missing root or html directory from output specification (keys: {list(struct.keys())})")

            for x in rooted:
                struct.setdefault(x, root)
            
            for y in nested:
                struct.setdefault(y, os.path.join(root, y))
        else:
            raise TypeError(f"SiteBuilder expected input/output specifications of:  str or list[str]  (was {type(config)})")

        return struct

    def watch(self, timeout=None):
        """
        Watch the source directories for changes and refresh the outputs live.
        If a timeout is set, this blocks the calling thread for up to that number
        of seconds, and will return after a rebuild or the timeout occurs.
        By default, no timeout is set and this function will loop forever.
        """
        if timeout is not None:
            timeout *= 1000  # inotify uses milliseconds

        if self.inotify is None:
            self.inotify = INotify()
            
            for source in self.sources.values():
                subdirs = [os.path.join(source, x) for x in os.listdir(source)]
                subdirs = [x for x in subdirs if os.path.isdir(x)] + [source]

                for dir in subdirs:
                    self.inotify.add_watch(dir, 
                        INotifyFlags.CREATE | INotifyFlags.MODIFY | INotifyFlags.DELETE |
                        INotifyFlags.MOVED_TO | INotifyFlags.MOVED_FROM
                    )

            log.info(f"Bundler watching these source directories for changes:\n\n{pformat(list(self.sources.values()))}\n")

        while True:
            events = self.inotify.read(timeout=timeout)

            if events:
                self.build()

            if timeout is not None:
                return

    def watch_async(self):
        """
        Run the watch loop in another thread without blocking the calling thread.
        @see watch() for a description of the monitoring & rebuild behavior.
        """
        if self.thread is not None:
            raise RuntimeError("Bundler watch thread already started")

        self.thread = threading.Thread(target=self.watch, daemon=True)
        self.thread.start()

    def __str__(self):
        """
        Generate string representation of builder configuration state.
        """
        return pformat(dict(mode=self.mode, 
            inputs=self.inputs, outputs=self.outputs, 
            workdir=self.workdir, context=self.context,  
            filters=self.filters, sources=self.sources
        ))


log = logging.getLogger('uvicorn.error')