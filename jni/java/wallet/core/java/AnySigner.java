// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package wallet.core.java;

import com.google.protobuf.MessageLite;
import com.google.protobuf.Parser;

import wallet.core.jni.CoinType;
import wallet.core.jni.PrivateKey;

public class AnySigner {
    public static <T extends MessageLite> T sign(MessageLite input, CoinType coin, Parser<T> parser) throws Exception {
        byte[] data = input.toByteArray();
        byte[] outputData = nativeSign(data, coin.value());
        T output = parser.parseFrom(outputData);
        outputData = null;
        return output;
    }
    public static native byte[] nativeSign(byte[] data, int coin);

    /** @return the JSON representation of a SigningOutput, or null if the input cannot be signed. */
    public static native String signJSON(String json, byte[] key, int coin);

    /**
     * Signs a transaction with {@code key}, so the key bytes never have to be copied into the input.
     * The input must not carry a private key of its own.
     *
     * @return the SigningOutput, whose own error field must be checked as for {@link #sign}, or null
     *         if the coin is not supported, the input does not parse or it carries a private key.
     */
    public static <T extends MessageLite> T signWithPrivateKey(MessageLite input, CoinType coin, PrivateKey key, Parser<T> parser) throws Exception { // NOSONAR(java:S112): same contract as sign and plan
        byte[] outputData = nativeSignWithPrivateKey(input.toByteArray(), coin.value(), key);
        if (outputData == null) {
            return null;
        }
        return parser.parseFrom(outputData);
    }
    public static native byte[] nativeSignWithPrivateKey(byte[] data, int coin, PrivateKey key);

    public static native boolean supportsJSON(int coin);

    public static <T extends MessageLite> T plan(MessageLite input, CoinType coin, Parser<T> parser) throws Exception {
        byte[] data = input.toByteArray();
        byte[] outputData = nativePlan(data, coin.value());
        T output = parser.parseFrom(outputData);
        outputData = null;
        return output;
    }
    public static native byte[] nativePlan(byte[] data, int coin);
}
