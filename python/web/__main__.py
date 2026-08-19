""" ion.web command-line entrypoint """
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
    logging.arg_parser(parser, prefix='log.')

    cfg = parser.parse_args()

    log = logging.config(
        **vars(cfg.log), name='ion.web', 
        format='[{asctime}] {levelname}: {message}')

    log.info(f"Gamma Ray Labs – Ion (version {VERSION})")
    log.info(f"Site configuration: \n\n{pformat(cfg.as_dict())}\n")

    builder = SiteBuilder(**vars(cfg.build))
    #bundler.watch()


if __name__ == "__main__":
    main()