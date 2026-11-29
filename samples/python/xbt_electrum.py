"""Query Bitcoin Blake2b UTXOs or relay an already-signed XBT transaction over TLS."""
import argparse
import hashlib
import json
import socket
import ssl

SERVERS = ("electrum.lazarus-xbt.xyz:50002", "pool.paperclip-xbt.xyz:50002")
FORK_HEIGHT = 961640
# SHA256 of the complete 164-byte header, independent of the block ID algorithm.
HEADER_SHA256 = "b730a8b66cab05e402f3c09d8a55231203353d690282c19958feea2eaea3a8d8"


def request(stream, request_id, method, *params):
    message = {"jsonrpc": "2.0", "id": request_id, "method": method, "params": params}
    stream.write(json.dumps(message).encode() + b"\n")
    stream.flush()
    line = stream.readline(2_000_001)
    if len(line) > 2_000_000 or not line.endswith(b"\n"):
        raise ValueError("Incomplete or oversized Electrum response")
    response = json.loads(line)
    if response.get("id") != request_id or response.get("error") or "result" not in response:
        raise ValueError(f"{method}: invalid response or server error")
    return response["result"]


def query(server, method, param):
    host, port = server.rsplit(":", 1)
    with socket.create_connection((host, int(port)), timeout=10) as conn:
        with ssl.create_default_context().wrap_socket(conn, server_hostname=host) as secure:
            with secure.makefile("rwb") as stream:
                request(stream, 1, "server.version", "wallet-core-xbt", "1.8")
                raw = bytes.fromhex(request(stream, 2, "blockchain.block.header", FORK_HEIGHT))
                if len(raw) != 164 or hashlib.sha256(raw).hexdigest() != HEADER_SHA256:
                    raise ValueError("Server returned the wrong XBT fork checkpoint")
                return request(stream, 3, method, param)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--server", help="Override the public servers with your own TLS host:port")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--script", help="List UTXOs of this hex-encoded output script")
    group.add_argument("--broadcast", help="Broadcast this signed raw transaction")
    args = parser.parse_args()
    if args.script is not None:
        method = "blockchain.scripthash.listunspent"
        param = hashlib.sha256(bytes.fromhex(args.script)).digest()[::-1].hex()
    else:
        method = "blockchain.transaction.broadcast"
        param = bytes.fromhex(args.broadcast).hex()
    errors = []
    for server in ([args.server] if args.server else SERVERS):
        try:
            print(json.dumps(query(server, method, param), indent=2))
            return
        except (OSError, ValueError) as exc:
            errors.append(f"{server}: {exc}")
    parser.exit(1, "\n".join(errors) + "\n")


if __name__ == "__main__":
    main()
