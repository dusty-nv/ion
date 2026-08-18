""" ion.web command-line entrypoint """
from jsonargparse import ArgumentParser
from ion import logging, pformat
from ion.web import SiteBuilder, Webserver


def main():
    """
    Gather command-line options from different submodules, and route invoked
    commands appropriately.  Launch this entrypoint like below:

        > python -m ion.web builder --source ./src --output ./dist
        > python -m ion.web server --host 0.0.0.0 --port 8000

    These submodules can also be integrated directly into applications as needed.
    """   
    parser = ArgumentParser(description="Web services & site builder")
    subparsers = parser.add_subcommands(dest='cmd', required=True)
    
    subcommands = {
        'builder': (SiteBuilder, "Bundle & deploy websites"),
        'server': (Webserver, "Run uvicorn webserver")
    }

    for subcommand, (subclass, help) in subcommands.items():
        subparser = subclass.arg_parser()
        logging.arg_parser(subparser)
        subparsers.add_subcommand(subcommand, subparser, help=help)

    args = parser.parse_args()
    subargs = args.get(args.cmd)

    log = logging.config(
        **vars(subargs), name='ion.web', 
        format='[{asctime}] {levelname}: {message}')

    try:
        subcommands[args.cmd][0].main(subargs)
    except Exception as err:
        log.error(err)
        raise err


if __name__ == "__main__":
    main()