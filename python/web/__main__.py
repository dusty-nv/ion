""" ion.web command-line entrypoint """
from pathlib import Path
from jsonargparse import ArgumentParser
from ion import logging, pformat, VERSION
from ion.web import SiteBuilder, Webserver


def main():
    """
    Gather command-line options from different submodules, and route invoked
    commands appropriately.  Launch this entrypoint like below:

        > python -m ion.web builder --source ./src --output ./dist
        > python -m ion.web server --host 0.0.0.0 --port 8000

    These submodules can also be integrated directly into applications as needed.
    """   
    parser = ArgumentParser(description="Deploy web services & site builder")
    parser.add_argument('--config', action='config')
    parser.add_class_arguments(SiteBuilder, 'build')
    parser.add_class_arguments(Webserver, 'server')
    logging.arg_parser(parser, prefix='log.')

    cfg = parser.parse_args()

    if not cfg.build.workdir and cfg.config:
        cfg.build.workdir = cfg.config[0].cwd

    log = logging.config(**vars(cfg.log), name='ion.web', 
            format='[{asctime}] {levelname}: {message}',
            datefmt='%H:%M:%S', ignore='markdown_it')

    log.info(f"Gamma Ray Labs – Ion (version {VERSION})")
    log.info(f"Launch parameters: \n\n{pformat(cfg.as_dict())}\n")

    if cfg.build.mode != SiteBuilder.OFF:
        builder = SiteBuilder(**vars(cfg.build))
        builder.build()

        if cfg.build.mode == SiteBuilder.WATCH: 
            builder.watch_async()

    if cfg.server.mode != Webserver.OFF:
        cfg.server.mounts.setdefault('/', builder.outputs['root'])
        server = Webserver(**vars(cfg.server))
        server.run()

if __name__ == "__main__":
    main()