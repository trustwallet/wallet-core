// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

package wallet.core.java;

import com.google.protobuf.MessageLite;
import com.google.protobuf.Parser;

import wallet.core.jni.CoinType;
import wallet.core.jni.StoredKey;
import wallet.core.jni.StoredKeyResultData;

public class AnySigner {
    public static <T extends MessageLite> T sign(MessageLite input, CoinType coin, Parser<T> parser) throws Exception {
        byte[] data = input.toByteArray();
        byte[] outputData = nativeSign(data, coin.value());
        T output = parser.parseFrom(outputData);
        outputData = null;
        return output;
    }
    public static native byte[] nativeSign(byte[] data, int coin);

    public static native String signJSON(String json, byte[] key, int coin);

    /**
     * Signs a transaction with the key of a StoredKey account; the key never leaves the library.
     * The input must not carry a private key of its own.
     *
     * @return the result: an error (see StoredKeyError) or the serialized SigningOutput, whose own
     *         error field must be checked as for {@link #sign}.
     */
    public static StoredKeyResultData signWithStoredKey(MessageLite input, CoinType coin, StoredKey key, String address, byte[] password) {
        return nativeSignWithStoredKey(input.toByteArray(), coin.value(), key, address, password);
    }
    public static native StoredKeyResultData nativeSignWithStoredKey(byte[] data, int coin, StoredKey key, String address, byte[] password);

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
