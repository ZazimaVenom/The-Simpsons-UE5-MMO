// Build instructions in README.md. No Unreal headers, Windows SDK or real accounts required.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/DreamProofCore.h"
#include <cassert>
#include <cstdio>
#include <openssl/evp.h>
#include <openssl/hmac.h>

using namespace DreamProof;
struct OpenSsl
{
    static bool Pbkdf2(std::string_view P, const Salt& S, std::uint64_t Rounds, Bytes& Out)
    {
        return PKCS5_PBKDF2_HMAC(P.data(), int(P.size()), S.data(), int(S.size()), int(Rounds), EVP_sha256(),
                                 int(Out.size()), Out.data()) == 1;
    }
    static bool Hash(const Bytes& B, Bytes& Out)
    {
        unsigned L = 0;
        return EVP_Digest(B.data(), B.size(), Out.data(), &L, EVP_sha256(), nullptr) == 1 && L == Out.size();
    }
    static bool Hmac(const Bytes& Key, std::string_view Data, Bytes& Out)
    {
        unsigned L = 0;
        return HMAC(EVP_sha256(), Key.data(), int(Key.size()), reinterpret_cast<const unsigned char*>(Data.data()),
                    Data.size(), Out.data(), &L) && L == Out.size();
    }
};
std::string Hex(const Bytes& B)
{
    const char* Alphabet = "0123456789ABCDEF";
    std::string Result;
    for (const auto Value : B)
    {
        Result += Alphabet[Value >> 4];
        Result += Alphabet[Value & 15];
    }
    return Result;
}

int main()
{
    Salt S{};
    for (std::size_t I = 0; I < S.size(); ++I) S[I] = static_cast<std::uint8_t>(I);
    const std::string Name = "test_user", Password = "Springfield test 42!";
    const std::string SaltHex = "000102030405060708090A0B0C0D0E0F";
    const std::string Nonce = SaltHex + "101112131415161718191A1B1C1D1E1F";
    const auto Login = Transcript(Name, false, SaltHex, Nonce, "");
    Bytes Proof{}, Key{}, WrongProof{}, OtherKey{};
    assert(Prove<OpenSsl>(Password, S, Login, Proof, Key));
    // Independent Python hashlib/hmac reference values.
    assert(Hex(Key) == "0B145D294C8B3AD8B97024F620BD5BEB90D7E26E4DF2D2F4715030199F1AD135");
    assert(Hex(Proof) == "5812CCC4EDE55DB2F917956B362887CAEED32FA042169685BE3C4C2B1EAED3B9");
    assert(Verify<OpenSsl>(Proof, Key, Login));
    assert(Prove<OpenSsl>("wrong password", S, Login, WrongProof, OtherKey));
    assert(!Verify<OpenSsl>(WrongProof, Key, Login));
    assert(!Verify<OpenSsl>(Proof, OtherKey, Login));
    for (std::size_t I = 0; I < Proof.size(); ++I)
    {
        Proof[I] ^= 1;
        assert(!Verify<OpenSsl>(Proof, Key, Login));
        Proof[I] ^= 1;
    }
    assert(!Verify<OpenSsl>(Proof, Key, Transcript("test_user_2", false, SaltHex, Nonce, "")));
    assert(!Verify<OpenSsl>(Proof, Key, Transcript(Name, false, SaltHex, std::string(64, '1'), "")));
    assert(!Verify<OpenSsl>(Proof, Key, Transcript(Name, true, SaltHex, Nonce, "")));

    const std::string Registration = Transcript(Name, true, SaltHex, Nonce + std::string(144, '2'), std::string(144, '3'));
    Bytes KdfOutput{}, Wrapped{}, Unwrapped{}, CreateProof{}, CreateKey{};
    // The fake shared result isolates envelope tests from the OS-specific ECDH adapter.
    KdfOutput.fill(0x31);
    assert(Prove<OpenSsl>(Password, S, Registration, CreateProof, CreateKey));
    assert(CreateKey == Key && CreateProof != Proof);
    assert(Wrap<OpenSsl>(KdfOutput, Registration, Key, Wrapped));
    assert(Wrapped != Key);
    assert(Wrap<OpenSsl>(KdfOutput, Registration, Wrapped, Unwrapped));
    assert(Verify<OpenSsl>(CreateProof, Unwrapped, Registration));
    Wrapped[2] ^= 1;
    assert(Wrap<OpenSsl>(KdfOutput, Registration, Wrapped, Unwrapped));
    assert(!Verify<OpenSsl>(CreateProof, Unwrapped, Registration));
    Wrapped[2] ^= 1;
    KdfOutput[5] ^= 1;
    assert(Wrap<OpenSsl>(KdfOutput, Registration, Wrapped, Unwrapped));
    assert(!Verify<OpenSsl>(CreateProof, Unwrapped, Registration));
    WipeMemory(Key.data(), Key.size());
    assert(Key == Bytes{});
    std::puts("PASS: password vector, login, rejection, 32 proof mutations, replay, registration envelope and wipe.");
}
