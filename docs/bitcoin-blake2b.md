# Bitcoin Blake2b (XBT)

Select `TWCoinTypeBitcoinBlake2b` for derivation, planning, signing and external
compilation. The default receive path is `m/84'/0'/0'/0/0` (native SegWit).
Bitcoin Blake2b shares Bitcoin's address prefixes and pre-fork history.
The Wallet Core identifier 961640 is a proposed internal identifier named for
the fork height. The derivation coin type remains 0.

## Sending

Pass a serialized `Bitcoin.Proto.SigningInput` to `TWAnySignerPlan` or
`TWAnySignerSign`. Set the destination, change address, amount in satoshis
and fee per virtual byte. Supply the actual previous output script, amount,
transaction hash and output index for every input. Use locally verified UTXOs
or check them against your own XBT node. Fees, change, transaction serialization
and txids use the existing Bitcoin code paths.

Omit the hash type or set it to `0x21` (ALL | UNIFIED). Each signature commits
to the values and scripts of every selected input. The native signer supports
legacy and SegWit v0 ECDSA inputs. The Bitcoin V2/PSBT and Taproot input
paths are unsupported for this integration. For external keys, use the
transaction compiler's preimage and compile APIs with the same coin and input.

## Network access

Wallet Core signs offline. Applications can run Bitcoin Knots on the XBT chain,
use their own XBT Electrum server, or use the TLS servers below. Negotiate
Electrum protocol 1.8 and check the fork header at height 961640 before
querying balances or sending transactions. The genesis block alone is shared
with Bitcoin. A checkpoint identifies the chain. It does not authenticate all
subsequent headers or the server's claims about UTXOs.

| Priority | Electrum TLS endpoint |
| --- | --- |
| Primary | electrum.lazarus-xbt.xyz:50002 |
| Secondary | pool.paperclip-xbt.xyz:50002 |

The [Electrum example](../samples/python/xbt_electrum.py) lists UTXOs by
output script or broadcasts a signed transaction. Use `--server HOST:PORT`
to select your own TLS server. Run `--help` for usage.
View a transaction at `https://mempool.guide/tx/<txid>`.
