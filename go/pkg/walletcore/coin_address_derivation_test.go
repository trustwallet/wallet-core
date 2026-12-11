// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package walletcore_test

import (
	"testing"

	"trustwallet.ghe.com/trustwallet/wallet-core-go/pkg/walletcore"
)

// Same mnemonic and expected addresses as the Kotlin, Android and iOS CoinAddressDerivationTests.
const derivationMnemonic = "shoot island position soft burden budget tooth cruel issue economy destroy above"

const evmAddress = "0x8f348F300873Fd5DA36950B2aC75a26584584feE"

// expectedAddresses must contain every coin: a new coin without an entry fails the test.
var expectedAddresses = map[walletcore.CoinType]string{
	walletcore.CoinTypeBinance:              "bnb12vtaxl9952zm6rwf7v8jerq74pvaf77fcmvzhw",
	walletcore.CoinTypeTBinance:             "tbnb12vtaxl9952zm6rwf7v8jerq74pvaf77fkw9xhl",
	walletcore.CoinTypeBitcoin:              "bc1quvuarfksewfeuevuc6tn0kfyptgjvwsvrprk9d",
	walletcore.CoinTypeBitcoinDiamond:       "1KaRW9xPPtCTZ9FdaTHduCPck4YvSeEWNn",
	walletcore.CoinTypeBitcoinCash:          "bitcoincash:qpzl3jxkzgvfd9flnd26leud5duv795fnv7vuaha70",
	walletcore.CoinTypeBitcoinGold:          "btg1qwz9sed0k4neu6ycrudzkca6cnqe3zweq35hvtg",
	walletcore.CoinTypeCallisto:             "0x3E6FFC80745E6669135a76F4A7ce6BCF02436e04",
	walletcore.CoinTypeDash:                 "XqHiz8EXYbTAtBEYs4pWTHh7ipEDQcNQeT",
	walletcore.CoinTypeDigiByte:             "dgb1qtjgmerfqwdffyf8ghcrkgy52cghsqptynmyswu",
	walletcore.CoinTypeEthereum:             evmAddress,
	walletcore.CoinTypeSmartChain:           evmAddress,
	walletcore.CoinTypePolygon:              evmAddress,
	walletcore.CoinTypeOptimism:             evmAddress,
	walletcore.CoinTypeZksync:               evmAddress,
	walletcore.CoinTypeArbitrum:             evmAddress,
	walletcore.CoinTypeArbitrumNova:         evmAddress,
	walletcore.CoinTypeECOChain:             evmAddress,
	walletcore.CoinTypeAvalancheCChain:      evmAddress,
	walletcore.CoinTypeXDai:                 evmAddress,
	walletcore.CoinTypeFantom:               evmAddress,
	walletcore.CoinTypeCelo:                 evmAddress,
	walletcore.CoinTypeCronosChain:          evmAddress,
	walletcore.CoinTypeSmartBitcoinCash:     evmAddress,
	walletcore.CoinTypeKuCoinCommunityChain: evmAddress,
	walletcore.CoinTypeBoba:                 evmAddress,
	walletcore.CoinTypeMetis:                evmAddress,
	walletcore.CoinTypeAurora:               evmAddress,
	walletcore.CoinTypeEvmos:                evmAddress,
	walletcore.CoinTypeMoonriver:            evmAddress,
	walletcore.CoinTypeMoonbeam:             evmAddress,
	walletcore.CoinTypeKavaEvm:              evmAddress,
	walletcore.CoinTypeKaia:                 evmAddress,
	walletcore.CoinTypeMeter:                evmAddress,
	walletcore.CoinTypeOKXChain:             evmAddress,
	walletcore.CoinTypePolygonzkEVM:         evmAddress,
	walletcore.CoinTypeScroll:               evmAddress,
	walletcore.CoinTypeConfluxeSpace:        evmAddress,
	walletcore.CoinTypeAcalaEVM:             evmAddress,
	walletcore.CoinTypeOpBNB:                evmAddress,
	walletcore.CoinTypeNeon:                 evmAddress,
	walletcore.CoinTypeBase:                 evmAddress,
	walletcore.CoinTypeLinea:                evmAddress,
	walletcore.CoinTypeGreenfield:           evmAddress,
	walletcore.CoinTypeMantle:               evmAddress,
	walletcore.CoinTypeZenEON:               evmAddress,
	walletcore.CoinTypeMantaPacific:         evmAddress,
	walletcore.CoinTypeZetaEVM:              evmAddress,
	walletcore.CoinTypeMerlin:               evmAddress,
	walletcore.CoinTypeLightlink:            evmAddress,
	walletcore.CoinTypeBlast:                evmAddress,
	walletcore.CoinTypeBounceBit:            evmAddress,
	walletcore.CoinTypeZkLinkNova:           evmAddress,
	walletcore.CoinTypeSonic:                evmAddress,
	walletcore.CoinTypePlasma:               evmAddress,
	walletcore.CoinTypeMonad:                evmAddress,
	walletcore.CoinTypeMegaETH:              evmAddress,
	walletcore.CoinTypeSeiEVM:               evmAddress,
	walletcore.CoinTypeHyperEVM:             evmAddress,
	walletcore.CoinTypeRobinhoodChain:       evmAddress,
	walletcore.CoinTypeArc:                  evmAddress,
	walletcore.CoinTypeRonin:                "ronin:8f348F300873Fd5DA36950B2aC75a26584584feE",
	walletcore.CoinTypeEthereumClassic:      "0x078bA3228F3E6C08bEEac9A005de0b7e7089aD1c",
	walletcore.CoinTypeGoChain:              "0x5940ce4A14210d4Ccd0ac206CE92F21828016aC2",
	walletcore.CoinTypeGroestlcoin:          "grs1qexwmshts5pdpeqglkl39zyl6693tmfwp0cue4j",
	walletcore.CoinTypeICON:                 "hx18b380b53c23dc4ee9f6666bc20d1be02f3fe106",
	walletcore.CoinTypeLitecoin:             "ltc1qhd8fxxp2dx3vsmpac43z6ev0kllm4n53t5sk0u",
	walletcore.CoinTypeOntology:             "AHKTnybvnWo3TeY8uvNXekvYxMrXogUjeT",
	walletcore.CoinTypePOANetwork:           "0xe8a3e8bE17E172B6926130eAfB521e9D2849aca9",
	walletcore.CoinTypeXRP:                  "rPwE3gChNKtZ1mhH3Ko8YFGqKmGRWLWXV3",
	walletcore.CoinTypeTezos:                "tz1acnY9VbMagps26Kj3RfoGRWD9nYG5qaRX",
	walletcore.CoinTypeThunderCore:          "0x4b92b3ED6d8b24575Bf5ce4C6a86ED261DA0C8d7",
	walletcore.CoinTypeViction:              "0xC74b6D8897cBa9A4b659d43fEF73C9cA852cE424",
	walletcore.CoinTypeTron:                 "TQ5NMqJjhpQGK7YJbESKtNCo86PJ89ujio",
	walletcore.CoinTypeVeChain:              "0x1a553275dF34195eAf23942CB7328AcF9d48c160",
	walletcore.CoinTypeWanchain:             "0xD5ca90b928279FE5D06144136a25DeD90127aC15",
	walletcore.CoinTypeKomodo:               "RCWJLXE5CSXydxdSnwcghzPgkFswERegyb",
	walletcore.CoinTypeZcash:                "t1YYnByMzdGhQv3W3rnjHMrJs6HH4Y231gy",
	walletcore.CoinTypeZen:                  "znUmzvod1f4P9LYsBhNxjqCDQvNSStAmYEX",
	walletcore.CoinTypeFiro:                 "aEd5XFChyXobvEics2ppAqgK3Bgusjxtik",
	walletcore.CoinTypeNimiq:                "NQ76 7AVR EHDA N05U X7SY XB14 XJU7 8ERV GM6H",
	walletcore.CoinTypeStellar:              "GA3H6I4C5XUBYGVB66KXR27JV5KS3APSTKRUWOIXZ5MVWZKVTLXWKZ2P",
	walletcore.CoinTypeAion:                 "0xa0629f34c9ea4757ad0b275628d4d02e3db6c9009ba2ceeba76a5b55fb2ca42e",
	walletcore.CoinTypeNano:                 "nano_39gsbcishxn3n7wd17ono4otq5wazwzusqgqigztx73wbrh5jwbdbshfnumc",
	walletcore.CoinTypeNebulas:              "n1ZVgEidtdseYv9ogmGz69Cz4mbqmHYSNqJ",
	walletcore.CoinTypeNEAR:                 "0c91f6106ff835c0195d5388565a2d69e25038a7e23d26198f85caf6594117ec",
	walletcore.CoinTypeTheta:                "0x0d1fa20c218Fec2f2C55d52aB267940485fa5DA4",
	walletcore.CoinTypeThetaFuel:            "0x0d1fa20c218Fec2f2C55d52aB267940485fa5DA4",
	walletcore.CoinTypeCosmos:               "cosmos142j9u5eaduzd7faumygud6ruhdwme98qsy2ekn",
	walletcore.CoinTypeDecred:               "DsidJiDGceqHTyqiejABy1ZQ3FX4SiWZkYG",
	walletcore.CoinTypeDogecoin:             "DJRFZNg8jkUtjcpo2zJd92FUAzwRjitw6f",
	walletcore.CoinTypeKin:                  "GBL3MT2ICHHM5OJ2QJ44CAHGDK6MLPINVXBKOKLHGBWQDVRWTWQ7U2EA",
	walletcore.CoinTypeViacoin:              "via1qnmsgjd6cvfprnszdgmyg9kewtjfgqflz67wwhc",
	walletcore.CoinTypeVerge:                "DPb3Xz4vjB6QGLKDmrbprrtv4XzNqkADc2",
	walletcore.CoinTypeQtum:                 "QhceuaTdeCZtcxmVc6yyEDEJ7Riu5gWFoF",
	walletcore.CoinTypeNULS:                 "NULSd6HgU8MoRnNjBgvJpa9tqvGxYdv5ne4en",
	walletcore.CoinTypeEOS:                  "EOS6hs8sRvGSzuQtq223zwJipMzqTJpXUVjyvHPvPwBSZWWrJTJkg",
	walletcore.CoinTypeWAX:                  "EOS6hs8sRvGSzuQtq223zwJipMzqTJpXUVjyvHPvPwBSZWWrJTJkg",
	walletcore.CoinTypeIoTeX:                "io1qw9cccecw09q7p5kzyqtuhfhvah2mhfrc84jfk",
	walletcore.CoinTypeIoTeXEVM:             "0x038B8C633873Ca0f06961100BE5d37676EADDD23",
	walletcore.CoinTypeZilliqa:              "zil1mk6pqphhkmaguhalq6n3cq0h38ltcehg0rfmv6",
	walletcore.CoinTypeZelcash:              "t1UKbRPzL4WN8Rs8aZ8RNiWoD2ftCMHKGUf",
	walletcore.CoinTypeRavencoin:            "RHoCwPc2FCQqwToYnSiAb3SrCET4zEHsbS",
	walletcore.CoinTypeWaves:                "3P63vkaHhyE9pPv9EfsjwGKqmZYcCRHys4n",
	walletcore.CoinTypeAeternity:            "ak_QDHJSfvHG9sDHBobaWt2TAGhuhipYjEqZEH34bWugpJfJc3GN",
	walletcore.CoinTypeTerra:                "terra1rh402g98t7sly8trzqw5cyracntlep6qe3smug",
	walletcore.CoinTypeTerraV2:              "terra1rh402g98t7sly8trzqw5cyracntlep6qe3smug",
	walletcore.CoinTypeMonacoin:             "M9xFZzZdZhCDxpx42cM8bQHnLwaeX1aNja",
	walletcore.CoinTypeFIO:                  "FIO7MN1LuSfFgrbVHmrt9cVa2FYAs857Ppr9dzvEXoD1miKSxm3n3",
	walletcore.CoinTypeHarmony:              "one12fk20wmvgypdkn59n4hq8e3aa5899xfx4vsu09",
	walletcore.CoinTypeSolana:               "2bUBiBNZyD29gP1oV6de7nxowMLoDBtopMMTGgMvjG5m",
	walletcore.CoinTypeAlgorand:             "JTJWO524JXIHVPGBDWFLJE7XUIA32ECOZOBLF2QP3V5TQBT3NKZSCG67BQ",
	walletcore.CoinTypeAcala:                "25GGezx3LWFQj6HZpYzoWoVzLsHojGtybef3vthC9nd19ms3",
	walletcore.CoinTypeKusama:               "G9xV2EatmrjRC1FLPexc3ddqNRRzCsAdURU8RFiAAJX6ppY",
	walletcore.CoinTypePolkadot:             "13nN6BGAoJwd7Nw1XxeBCx5YcBXuYnL94Mh7i3xBprqVSsFk",
	walletcore.CoinTypePolymesh:             "2DHK8VhBpacs9quk78AVP9TmmcG5iXi2oKtZqneSNsVXxCKw",
	walletcore.CoinTypePivx:                 "D81AqC8zKma3Cht4TbVuh4jyVVyLkZULCm",
	walletcore.CoinTypeKava:                 "kava1drpa0x9ptz0fql3frv562rcrhj2nstuz3pas87",
	walletcore.CoinTypeCardano:              "addr1qyr8jjfnypp95eq74aqzn7ss687ehxclgj7mu6gratmg3mul2040vt35dypp042awzsjk5xm3zr3zm5qh7454uwdv08s84ray2",
	walletcore.CoinTypeNEO:                  "AT6w7PJvwPcSqHvtbNBY2aHPDv12eW5Uuf",
	walletcore.CoinTypeFilecoin:             "f1zzykebxldfcakj5wdb5n3n7priul522fnmjzori",
	walletcore.CoinTypeMultiversX:           "erd1jfcy8aeru6vlx4fe6h3pc3vlpe2cnnur5zetxdhp879yagq7vqvs8na4f8",
	walletcore.CoinTypeBandChain:            "band1624hqgend0s3d94z68fyka2y5jak6vd7u0l50r",
	walletcore.CoinTypeSmartChainLegacy:     "0x49784f90176D8D9d4A3feCDE7C1373dAAb5b13b8",
	walletcore.CoinTypeOasis:                "oasis1qzcpavvmuw280dk0kd4lxjhtpf0u3ll27yf7sqps",
	walletcore.CoinTypeTHORChain:            "thor1c8jd7ad9pcw4k3wkuqlkz4auv95mldr2kyhc65",
	walletcore.CoinTypeIOST:                 "4av8w81EyzUgHonsVWqfs15WM4Vrpgox4BYYQWhNQDVu",
	walletcore.CoinTypeSyscoin:              "sys1qkl640se3mwpt666e3lyywnwh09e9jquvx9x8qj",
	walletcore.CoinTypeStratis:              "strax1q0caanaw4nkf6fzwnzq2p7yum680e57pdg05zkm",
	walletcore.CoinTypeBluzelle:             "bluzelle1xccvees6ev4wm2r49rc6ptulsdxa8x8jfpmund",
	walletcore.CoinTypeCryptoOrg:            "cro16fdf785ejm00jf9a24d23pzqzjh2h05klxjwu8",
	walletcore.CoinTypeOsmosis:              "osmo142j9u5eaduzd7faumygud6ruhdwme98qclefqp",
	walletcore.CoinTypeECash:                "ecash:qpelrdn7a0hcucjlf9ascz3lkxv7r3rffgzn6x5377",
	walletcore.CoinTypeNativeEvmos:          "evmos13u6g7vqgw074mgmf2ze2cadzvkz9snlwstd20d",
	walletcore.CoinTypeNervos:               "ckb1qzda0cr08m85hc8jlnfp3zer7xulejywt49kt2rr0vthywaa50xwsqdtyq04tvp02wectaumxn0664yw2jd53lqk4mxg3",
	walletcore.CoinTypeEverscale:            "0:0c39661089f86ec5926ea7d4ee4223d634ba4ed6dcc2e80c7b6a8e6d59f79b04",
	walletcore.CoinTypeTON:                  "UQDgEMqToTacHic7SnvnPFmvceG5auFkCcAw0mSCvzvKUaT4",
	walletcore.CoinTypeAptos:                "0x07968dab936c1bad187c60ce4082f307d030d780e91e694ae03aef16aba73f30",
	walletcore.CoinTypeNebl:                 "NgDVaXAwNgBwb88xLiFKomfBmPkEh9F2d7",
	walletcore.CoinTypeSui:                  "0xada112cfb90b44ba889cc5d39ac2bf46281e4a91f7919c693bcd9b8323e81ed2",
	walletcore.CoinTypeHedera:               "0.0.302a300506032b657003210049eba62f64d0d941045595d9433e65d84ecc46bcdb1421de55e05fcf2d8357d5",
	walletcore.CoinTypeSecret:               "secret1f69sk5033zcdr2p2yf3xjehn7xvgdeq09d2llh",
	walletcore.CoinTypeNativeInjective:      "inj13u6g7vqgw074mgmf2ze2cadzvkz9snlwcrtq8a",
	walletcore.CoinTypeAgoric:               "agoric18zvvgk6j3eq5wd7mqxccgt20gz2w94cy88aek5",
	walletcore.CoinTypeStargaze:             "stars142j9u5eaduzd7faumygud6ruhdwme98qycayaz",
	walletcore.CoinTypeJuno:                 "juno142j9u5eaduzd7faumygud6ruhdwme98qxkfz30",
	walletcore.CoinTypeStride:               "stride142j9u5eaduzd7faumygud6ruhdwme98qn029zl",
	walletcore.CoinTypeAxelar:               "axelar142j9u5eaduzd7faumygud6ruhdwme98q52u3aj",
	walletcore.CoinTypeCrescent:             "cre142j9u5eaduzd7faumygud6ruhdwme98q5veur7",
	walletcore.CoinTypeKujira:               "kujira142j9u5eaduzd7faumygud6ruhdwme98qpvgpme",
	walletcore.CoinTypeNativeCanto:          "canto13u6g7vqgw074mgmf2ze2cadzvkz9snlwqua5pd",
	walletcore.CoinTypeComdex:               "comdex142j9u5eaduzd7faumygud6ruhdwme98qhtgm0y",
	walletcore.CoinTypeNeutron:              "neutron142j9u5eaduzd7faumygud6ruhdwme98q5mrmv5",
	walletcore.CoinTypeSommelier:            "somm142j9u5eaduzd7faumygud6ruhdwme98quc948e",
	walletcore.CoinTypeFetchAI:              "fetch142j9u5eaduzd7faumygud6ruhdwme98qrera5y",
	walletcore.CoinTypeMars:                 "mars142j9u5eaduzd7faumygud6ruhdwme98qdenqrg",
	walletcore.CoinTypeUmee:                 "umee142j9u5eaduzd7faumygud6ruhdwme98qzjhxjp",
	walletcore.CoinTypeCoreum:               "core1rawf376jz2lnchgc4wzf4h9c77neg3zldc7xa8",
	walletcore.CoinTypeQuasar:               "quasar142j9u5eaduzd7faumygud6ruhdwme98q78symk",
	walletcore.CoinTypePersistence:          "persistence142j9u5eaduzd7faumygud6ruhdwme98q7gv2ch",
	walletcore.CoinTypeAkash:                "akash142j9u5eaduzd7faumygud6ruhdwme98qal870f",
	walletcore.CoinTypeNoble:                "noble142j9u5eaduzd7faumygud6ruhdwme98qc8l3wa",
	walletcore.CoinTypeRootstock:            "0xA2D7065F94F838a3aB9C04D67B312056846424Df",
	walletcore.CoinTypeSei:                  "sei142j9u5eaduzd7faumygud6ruhdwme98qagm0sj",
	walletcore.CoinTypeInternetComputer:     "6f8e568160a3c8362789848dc0fa52891964473c045cc25208a305fb35b7c4ab",
	walletcore.CoinTypeTia:                  "celestia142j9u5eaduzd7faumygud6ruhdwme98qpwmfv7",
	walletcore.CoinTypeNativeZetaChain:      "zeta13u6g7vqgw074mgmf2ze2cadzvkz9snlwywj304",
	walletcore.CoinTypeDydx:                 "dydx142j9u5eaduzd7faumygud6ruhdwme98qeayaky",
	walletcore.CoinTypePactus:               "pc1r7ys2g5a4xc2qtm0t4q987m4mvs57w5g0v4pvzg",
}

func TestDeriveAddressesFromMnemonic(t *testing.T) {
	wallet := walletcore.NewHDWalletWithMnemonic(derivationMnemonic, "")
	if wallet == nil {
		t.Fatal("NewHDWalletWithMnemonic returned nil")
	}
	defer wallet.Close()

	coins := walletcore.CoinTypeValues()
	if len(coins) != len(expectedAddresses) {
		t.Errorf("%d coins, %d expected addresses: both lists must cover the same coins", len(coins), len(expectedAddresses))
	}

	for _, coin := range coins {
		want, ok := expectedAddresses[coin]
		if !ok {
			t.Errorf("coin %d: no expected address, add it to expectedAddresses", coin)
			continue
		}
		checkCoinAddress(t, wallet, coin, want)
	}
}

func checkCoinAddress(t *testing.T, wallet *walletcore.HDWallet, coin walletcore.CoinType, want string) {
	t.Helper()

	if got := wallet.GetAddressForCoin(coin); got != want {
		t.Errorf("coin %d: GetAddressForCoin = %q, want %q", coin, got, want)
	}

	// Deriving from the private key must give the same address.
	if key := wallet.GetKeyForCoin(coin); key == nil {
		t.Errorf("coin %d: GetKeyForCoin returned nil", coin)
	} else {
		if got := coin.DeriveAddress(key); got != want {
			t.Errorf("coin %d: DeriveAddress = %q, want %q", coin, got, want)
		}
		key.Close()
	}

	// The address must parse back and render identically.
	addr := walletcore.NewAnyAddressWithString(want, coin)
	if addr == nil {
		t.Errorf("coin %d: address %q does not parse", coin, want)
		return
	}
	defer addr.Close()
	if got := addr.Description(); got != want {
		t.Errorf("coin %d: AnyAddress description = %q, want %q", coin, got, want)
	}
	if !coin.Validate(want) {
		t.Errorf("coin %d: Validate rejects %q", coin, want)
	}
}
