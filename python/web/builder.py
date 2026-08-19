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
from jsonargparse import ArgumentParser
from inotify_simple import INotify, flags as INotifyFlags

from ion import logging, time, pformat, deepcopy, get_package_dir, PACKAGE_NAME


class SiteBuilder:
    """
    Bundles site contents for distribution from directories of HTML, CSS, JS, ect.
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

    def __init__(self, mode: Mode = Mode.on,
                 inputs: str | list[str | dict] = None, 
                 outputs: str | list[str] = None, 
                 exclude: str | list[str] = None,
                 workdir: str=None, **kwargs):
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
            exclude: Source paths or filenames that are to be excluded from the build. 
            workdir: Working directory used to resolve relative paths. If omitted, the config
                     file location is used, otherwise from the current process directory.
            kwargs:  Extra template variables passed to Jinja
        """
        self.mode = mode
        self.thread = None
        self.inotify = None
        self.inputs = inputs
        self.outputs = outputs
        self.exclude = exclude
        self.workdir = workdir
        self.sources = self.glob(self.inputs, exclude=self.exclude)

        log.info(f"Build resources:\n\n{str(self)}\n")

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

    def build(self):
        """
        Run the build process on the source files and generate the outputs.
        Possible build pipeline stages include rendering Markdown to HTML, 
        applying HTML templates, CSS & JS bundles, and copying other assets.
        """
        if self.mode == SiteBuilder.OFF:
            LogWarning(f"Site builder is disabled, skipping build...")
            return

        for output in self.outputs.values():
            os.makedirs(output, exist_ok=True)

        self.build_html(
            inputs = self.sources['html'],
            output = self.outputs['html'],
            filter = ['base.html', 'nav.html']
        )

        self.build_css(
            inputs = self.glob(self.sources['css'], ext='.css'),
            output = os.path.join(self.outputs['css'], f"{PACKAGE_NAME}.css")
        )

        self.build_js(
            inputs = self.glob(self.sources['js'], ext='.js'), 
            output = os.path.join(self.outputs['js'], f"{PACKAGE_NAME}.js")
        )

    def build_html(self, inputs: list[str]=None, output: str=None, filter: list[str]=[], **kwargs):
        """
        Apply jinja HTML templates and generate the static site files that get served.
        Any kwargs are forwarded as template parameters defined by the project. 
        """
        jenv = jinja2.Environment(
            loader=jinja2.FileSystemLoader(inputs),
            autoescape=jinja2.select_autoescape()
        )

        templates = jenv.list_templates(
            filter_func = lambda x: os.path.splitext(x)[1] == '.html' and x not in filter
        )

        log.info(f"Building {len(templates)} HTML files:  {pformat(templates)}")

        for template in templates:
            html = jenv.get_template(template).render()
            path = os.path.join(output, template)

            os.makedirs(str(Path(path).parent), exist_ok=True)

            with open(path, 'w') as f:
                f.write(html)

        return templates

    def build_css(self, inputs: list[str]=None, output: str=None):
        """
        Concatenate all the CSS sources together into one output stylesheet.
        Multiple CSS files from the same project are typically specified 
        in a distinct sequence, as the ordering matters with CSS.
        """
        log.info(f"Bundling {len(inputs)} CSS files: {pformat(inputs)}")

        txt = ''

        for path in inputs:
            with open(path, 'r') as f:
                txt += f"/* {os.path.basename(path)} */\n\n{f.read()}\n\n"

        os.makedirs(str(Path(output).parent), exist_ok=True)

        with open(output, 'w') as f:
            f.write(txt)

        log.info(f"Bundled {len(txt)} bytes to:  {output}")
        return txt
        
    def build_js(self, inputs: list[str]=None, output: str=None):
        """
        Merge together all the JavaScript files from the source inputs into the output.
        This will remove relative import statements since the sources get flattened.
        """
        log.info(f"Bundling {len(inputs)} javascript files:\n\n{pformat(inputs)}\n")

        txt = ''

        for file in inputs:
            with open(file, 'r') as f:
                lines = f.readlines()

            #txt += f"\n/* BEGIN: {file} */\n"
            importing = False
    
            for x in lines:
                if not x:
                    continue

                if x[0] == '#':
                    txt += '/* ' + x + ' */'
                elif x.startswith('import'):
                    if ';' in x:
                        txt += '/* ' + x + ' */'
                    else:
                        importing = True
                        txt += '/* ' + x
                elif importing and ';' in x:
                    importing = False
                    txt += x + ' */'
                else:
                    txt += x

            #txt += f"\n/* END: {file} */\n"

        os.makedirs(str(Path(output).parent), exist_ok=True)

        with open(output, 'w') as f:
            f.write(txt)

        log.info(f"Bundled {len(txt)} bytes to:  {output}")
        return txt

    def glob(self, paths, ext=['html','css','js','md'], exclude=[]):
        """
        Recursively search one or more directories for files with the given extensions
        or wildcard patterns, and return a dictionary of the matching files organized 
        by extension (or with the 'dir' key for paths used by asset directories)
        """
        if not paths:
            return None
            
        if isinstance(paths, str):
            paths = [paths]

        if exclude is None:
            exclude = []

        found = {}

        for path in paths:
            if not isinstance(path, str):
                raise ValueError(f"str path expected (was {type(path)})")

            path = Path(path)

            if path.is_dir():
                for ex in ext:
                    ex = ex if ex.startswith('.') else f'.{ex}'
                    ex = ex if ex.startswith('*') else f'*{ex}'

                    matches = path.rglob(ex)
                    print(ex, matches)

                    for match in matches:
                        print(ex, match)
                        if match.name in exclude: #match.parent != path:
                            log.debug(f"Excluding source from build: {match}")
                            continue
                        if match.is_dir(): # TODO asset dir specification
                            found.setdefault('dir', []).append(match) 
                        else:
                            found.setdefault(match.suffix[1:], []).append(match)
            elif path.is_file(): #and path.suffix == ext:
                found.setdefault(path.suffix[1:], []).append(path)

        return found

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
                exclude=self.exclude, sources=self.sources))


log = logging.getLogger('uvicorn.error')