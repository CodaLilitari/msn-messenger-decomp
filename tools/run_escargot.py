#!/usr/bin/env python3
"""Run a private copy of the Escargot messaging server for the live checks.

    python tools/run_escargot.py SOURCE DATA_FOLDER

with_msn_server.sh starts this. SOURCE is an unmodified checkout of
https://gitlab.com/escargot-chat/server. Accounts come from MSN_NAMES (separated by commas), all with
MSN_PASSWORD. The ports come from MSN_SERVER, MSN_ROOMS and MSN_PASSPORT_HOST, each host:port.

Escargot listens on fixed ports of every network interface and always names an https password page.
Here it listens on this computer only, on the given ports. The password page uses plain http, or https
when MSN_CERTIFICATE names a PEM file with a certificate for "localhost" and its key.
"""
import asyncio
import os
import ssl
import sys
import types


def port(name):
    host, number = os.environ[name].rsplit(":", 1)
    assert host == "127.0.0.1", "The test server must stay on this computer."
    return int(number)


class HyperLogLog:
    """Stands in for the package HLL, which counts active people for the statistics and needs a C compiler."""

    def __init__(self, k):
        self.seen = set()

    def add(self, value):
        self.seen.add(value)

    def cardinality(self):
        return len(self.seen)

    def registers(self):
        return bytearray(1)

    def set_registers(self, registers):
        pass


class Address(str):
    """The server adds its fixed conversation port to this host name. Give clients the real one."""

    def __add__(self, other):
        return f"127.0.0.1:{port('MSN_ROOMS')}" if other == ":1864" else str.__add__(self, other)


def main():
    source, data = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    # The server prints what it receives. On Windows a letter missing from the code page stopped it.
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8")
    sys.path.insert(0, source)
    local = types.ModuleType("settings_local")
    local.DB = f"sqlite:///{data}/escargot.sqlite"
    local.STATS_DB = f"sqlite:///{data}/stats.sqlite"
    local.DEBUG = local.DEBUG_MSNP = True
    local.TARGET_HOST = Address("127.0.0.1")
    local.LOGIN_HOST = local.STORAGE_HOST = "127.0.0.1"
    sys.modules["settings_local"] = local
    sys.modules["HLL"] = types.ModuleType("HLL")
    sys.modules["HLL"].HyperLogLog = HyperLogLog
    os.chdir(source)  # Templates are found relative to the source

    from core import db, stats
    from core.conn import Conn
    import settings
    import util.misc
    from script.user import set_passwords

    ports = {1863: port("MSN_SERVER"), 1864: port("MSN_ROOMS"), 8081: port("MSN_PASSPORT_HOST")}
    certificate = os.environ.get("MSN_CERTIFICATE")
    start = util.misc.Runner.__init__

    def local_only(self, host, number, **options):
        if certificate and number == 8081:
            options["ssl_context"] = ssl.create_default_context(ssl.Purpose.CLIENT_AUTH)
            options["ssl_context"].load_cert_chain(certificate)
            options["ssl_only"] = True
        start(self, "127.0.0.1", ports.get(number, 0), **options)

    util.misc.Runner.__init__ = local_only

    accounts = Conn(settings.DB)
    db.Base.metadata.create_all(accounts.engine)
    stats.Base.metadata.create_all(Conn(settings.STATS_DB).engine)
    with accounts.session() as session:
        for email in os.environ["MSN_NAMES"].split(","):
            user = db.User(uuid=util.misc.gen_uuid(), email=email, username=email.split("@")[0], verified=True,
                           friendly_name=email, groups={}, settings={})
            set_passwords(user, os.environ["MSN_PASSWORD"])
            session.add(user)

    from aiohttp import web
    from front.msn.http import other

    # Without a scheme, as the original page had it, the address means https.
    where = f"localhost:{port('MSN_PASSPORT_HOST')}" if certificate else "http://" + os.environ["MSN_PASSPORT_HOST"]

    async def password_page(request):
        return web.Response(headers={"PassportURLs": f"DALogin={where}{other.LOGIN_PATH}"})

    other.handle_nexus = password_page
    # The usual event loop of Windows hands over received data in a type that the server takes for text.
    asyncio.set_event_loop(asyncio.SelectorEventLoop())
    import run_all
    run_all.main()


if __name__ == "__main__":
    main()
