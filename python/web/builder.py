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
from fnmatch import fnmatch
from ion.web import render_markdown
from jsonargparse import ArgumentParser
from inotify_simple import INotify, flags as INotifyFlags
from jinja2 import Environment, FileSystemLoader, DictLoader, select_autoescape

from ion import (logging, pformat, deepcopy, time, to_list,  
                 NamedDict, PACKAGE_DIR, PACKAGE_NAME, VERSION)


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
                 outputs: str | dict = None, 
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
        build_output = {}

        #for output in self.outputs.values():
        #    os.makedirs(output, exist_ok=True)

        for ext in self.EXTENSIONS:
            if ext not in self.sources or not self.sources[ext]: 
                continue

            outputs = self.build_sources(
                sources=self.sources[ext], 
                outputs=self.output_path(ext=ext),
                filters=self.filters + [f'=*.{ext}'],
                **build_context
            )

            build_output.update(outputs)

            if ext != 'md':
                continue

            for resource, path in outputs.items():
                log.debug(f"Rendering:  {resource}")
                md = render_markdown(path)
                #log.debug(f"Markdown:  {resource} 🡪 \n\n{pformat(md)}\n\n")

                context = build_context | {
                    'DOC_NAME': md.doc.name,
                    'DOC_TITLE': md.doc.title,
                    'BODY_HTML': md.body,
                    'NAV_HTML': md.nav,
                    'TOC_HTML': md.toc
                }

                templates = to_list(md.doc.meta.get('templates', 
                    md.doc.meta.get('template', 'ion/web.html')))

                for template in templates: 
                    if template not in self.sources.html:
                        raise ValueError(f"Template '{template}' for {resource} was not found in the site sources")

                    output_path = self.output_path(resource=md.doc.name, ext='html')
                    output_html = self.build_sources(
                        sources=self.sources.html,
                        outputs={template : output_path},
                        filters=f"={template}",
                        **context)

                    for k,v in output_html.items():
                        build_output[resource] = to_list(build_output[resource]) + [{k:v}]

        log.info(f"Done building, generated {len(self.flatten(build_output))} files:\n\n{pformat(build_output)}\n")
        return build_output

    def build_sources(self, sources: dict={}, outputs: str|dict=None, filters: list[str]=[], **kwargs):
        """
        Apply jinja templates to build sources and generate outputs for distribution.
        Any kwargs are forwarded to template parameters referenced by project configs. 
        Returns a mapping from the built sources to their final output destinations.
        """
        source_map = {}
        output_map = {}

        for resource, path in sources.items():
            path = Path(path) #name = path.stem
            source_map[resource] = path.read_text(encoding='utf-8')

        env = jinja2.Environment(
            loader = DictLoader(source_map),
            #loader=jinja2.FileSystemLoader(source),
            autoescape=jinja2.select_autoescape()
        )

        templates = env.list_templates(filter_func=lambda x: self.filter(x, to_list(filters)))

        if not templates:
            return output_map

        if isinstance(outputs, str):
            outputs = {'*' : outputs}
        elif not isinstance(outputs, dict):
            raise TypeError(f"Build output were expected to be str or dict (was {type(outputs)})")

        log.info(f"Sources:  {pformat(templates)} 🡪  {pformat(outputs)}")
        
        for template in templates:
            path = self.output_path(template, outputs=outputs)
            log.info(f"Building: {template} 🡪  {path}")
            text = env.get_template(template).render(**kwargs)
            os.makedirs(str(Path(path).parent), exist_ok=True)
            with open(path, 'w') as f: f.write(text)
            output_map[template] = path

        return output_map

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
                    if gate == '=' and not matched:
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

            elif rpath.is_file() and rpath.suffix[1:] in ext:
                name = os.path.join(resource, path) if resource and resource != path else str(rpath.name)
                output.setdefault(str(rpath.suffix[1:]), {})[name] = path
                self.glob(rpath.parent, ext=ext, filters=filters, output=output)

        return output

    def output_path(self, resource: str=None, ext: str=None, outputs: dict=None):
        """
        Construct the output path for a resource or the directory for an extension type.
        """
        if outputs is None:
            outputs = self.outputs

        def match_output(name, outputs):
            if name in outputs: return outputs[name]
            for k,v in outputs.items():
                if fnmatch(name, k): 
                    return v

        if resource:
            matched = match_output(resource, outputs)
            if matched:
                if Path(matched).suffix: return matched
                return os.path.join(matched, resource)
            if not ext: ext = str(Path(resource).suffix)
            ext_dir = self.output_path(ext=ext)
            return os.path.join(ext_dir, resource)
        elif ext:
            return self.outputs.get(ext, self.outputs.get(
                    self.EXTENSIONS_MAP.get(ext, 'root')))
        else:
            raise ValueError(f"output_path() expects 'resource' or 'ext' to be specified")

    def flatten(self, outputs: dict[str | list[str|dict]] = None):
        """
        Given a mapping from sources 🡪 outputs (like what the build() functions return),
        return a flat list of just the output paths with the source information dropped.
        """
        paths = []

        for x in outputs.values():
            if isinstance(x, str):
                paths.append(x)
            elif isinstance(x, list):
                for y in x:
                    if isinstance(y, str):
                        paths.append(y)
                    elif isinstance(y, dict):
                        paths.extend(y.values())
                    else:
                        raise ValueError(f"flatten() expects a list with str or dict entries at the lower dimension (was {type(y)})")
            else:
                raise ValueError(f"flatten() expects a dict with str or list entries at the top dimension (was {type(x)})")

        return paths

    def unwrap(self, config):
        """
        Combine multiple sets of input/output directories into one merged dict[list] structure,
        organized by resource type with default specifications & subdirectory mappings applied.
        """
        struct = NamedDict()
        rooted = ['root', 'html', 'css', 'js']
        nested = ['assets', 'content']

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


log = logging.getLogger('ion.web.builder')