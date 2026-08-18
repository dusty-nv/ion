""" 
Site builder that applies HTML Jinja templates, bundles CSS and Javascript,
and prepares contents for distribution with live refresh in the background.
""" 
import os
import json
import jinja2
import threading

from pathlib import Path
from jsonargparse import ArgumentParser
from inotify_simple import INotify, flags as INotifyFlags

from ion import logging, time, pformat, deepcopy, PACKAGE_NAME


class SiteBuilder:
    """
    Bundles site contents for distribution by concatenating CSS and JS files 
    into the static serving directory, along with templated HTML with Jinja.  
    Source directories can be watched by the builder for modifications to the 
    files, with live refresh using the watch() or watch_async() functions.
    """
    def __init__(self, sources={}, outputs={}, search=True, domain=PACKAGE_NAME):
        self.domain = domain
        self.thread = None
        self.inotify = None
        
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

        log.info("Site bundler configuration:\n\n" + \
            f"{pformat(dict(sources=self.sources, outputs=self.outputs))}\n")

    def bundle(self):
        """
        Run the bundling process on the source files and generate the outputs.
        """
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

    def build_html(self, inputs: list[str]=None, output: str=None, filter: list[str]=[]):
        """
        Apply jinja HTML templates and generate the static files that get served.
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
        Merge together all the javascript files from the source inputs into the output.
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

    def glob(self, dirs, ext='.js', blacklist=[]):
        """
        Recursively find files with matching extensions under a directory.
        """
        files = []

        if isinstance(dirs, str):
            dirs = [dirs]

        for path in dirs:
            path = Path(path)

        if path.is_dir():
            subdirs = path.rglob(f'*{ext}')

            for s in subdirs:
                if s.name not in blacklist: #s.parent != path:
                    files.append(str(s))

        elif path.is_file() and path.suffix == ext:
            files.append(str(path))

        return sorted(files)

    def search(self, subdirs, paths=['cwd', 'domain', PACKAGE_NAME]):
        """
        Locate a given subdirectory or file under common search paths, returning the
        concatenated path if it is found. Substitution is applied to the search paths.
        """
        if not instanceof(subdirs, list):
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

    def wrap(self, *args, copy=True, overwrite=False):
        """
        Combine multiple sets of source/output directories into dict[list] structure.
        """
        merged = {}

        for arg in args:
            if not arg: continue
            for k,v in args.items():
                if not v: continue
                if copy: v = deepcopy(v)
                if not instanceof(v,list): v = [v]
                merged.setdefault(k, [])
                if overwrite: merged[k] = v
                else: merged[k].extend(v)
            
        return merged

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
                self.bundle()

            if timeout is not None:
                return

    def watch_async(self):
        """
        Run the watch loop in another thread without blocking the calling thread.
        """
        if self.thread is not None:
            raise RuntimeError("Bundler watch thread already started")

        self.thread = threading.Thread(target=self.watch, daemon=True)
        self.thread.start()

    @staticmethod
    def arg_parser(parser=None, **kwargs):
        if parser is None:
            parser = ArgumentParser(description="Bundle site contents", **kwargs)

        return parser

    @staticmethod
    def main(args):
        bundler = SiteBuilder()
        bundler.watch()


log = logging.getLogger('uvicorn.error')