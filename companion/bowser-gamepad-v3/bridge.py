"""Compatibility shim exporting exact v1 protocol/bridge symbols for check_layout.py & fake_dolphin_test.py."""
from core.protocol import *  # noqa: F401, F403
from core.controllers import ControllerManager, PadConfig, PageLinks, PagePads, RemotePads, pad_test  # noqa: F401
from core.dolphin_link import DolphinGame, MockGame  # noqa: F401
from core.ws_server import Handler, QuietServer, StateHub, start_https_server  # noqa: F401
from bowser_app import main  # noqa: F401

if __name__ == "__main__":
    main()
