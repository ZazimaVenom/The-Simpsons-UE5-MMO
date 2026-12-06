#pragma once

// Shared by the UE Windows crypto adapter and the standalone test executable.
// The proof uses the client-key and stored-key construction from SCRAM, with
// an application-specific transcript. This is not a SASL implementation.
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace DreamProof
{
using Bytes = std::array<std::uint8_t, 32>;
using Salt = std::array<std::uint8_t, 16>;
constexpr std::uint64_t Iterations = 600000;

inline void WipeMemory(void* Data, std::size_t Count)
{
    auto* Cursor = static_cast<volatile std::uint8_t*>(Data);
    while (Count > 0)
    {
        *Cursor++ = 0;
        --Count;
    }
}

struct Secret
{
    Bytes Value{};
    ~Secret() { WipeMemory(Value.data(), Value.size()); }
};

inline std::string Transcript(std::string_view Name, bool Create, std::string_view SaltHex,
                              std::string_view Nonce, std::string_view ClientPublic)
{
    std::string Message("SimpsonsUE5-v1|");
    Message.append(Create ? "create|" : "login|");
    Message.append(Name).append("|").append(SaltHex).append("|").append(Nonce).append("|").append(ClientPublic);
    return Message;
}

inline void Combine(const Bytes& A, const Bytes& B, Bytes& Result)
{
    for (std::size_t Index = 0; Index < Result.size(); ++Index)
        Result[Index] = A[Index] ^ B[Index];
}

template<class Provider>
bool Prove(std::string_view Password, const Salt& SaltBytes, std::string_view Message,
           Bytes& Proof, Bytes& StoredKey)
{
    Secret Derived, ClientKey, Signature;
    if (!Provider::Pbkdf2(Password, SaltBytes, Iterations, Derived.Value) ||
        !Provider::Hmac(Derived.Value, "Client Key", ClientKey.Value) ||
        !Provider::Hash(ClientKey.Value, StoredKey) ||
        !Provider::Hmac(StoredKey, Message, Signature.Value))
        return false;
    Combine(ClientKey.Value, Signature.Value, Proof);
    return true;
}

template<class Provider>
bool Verify(const Bytes& Proof, const Bytes& StoredKey, std::string_view Message)
{
    Secret Signature, ClientKey, Candidate;
    if (!Provider::Hmac(StoredKey, Message, Signature.Value))
        return false;
    Combine(Proof, Signature.Value, ClientKey.Value);
    if (!Provider::Hash(ClientKey.Value, Candidate.Value))
        return false;
    std::uint32_t Difference = 0;
    for (std::size_t Index = 0; Index < StoredKey.size(); ++Index)
        Difference |= Candidate.Value[Index] ^ StoredKey[Index];
    return Difference == 0;
}

// Used once per fresh P-256 key pair. Bind both public keys and the challenge
// to the mask. Verify the resulting stored key against the proof before saving.
template<class Provider>
bool Wrap(const Bytes& Agreement, std::string_view Message, const Bytes& Input, Bytes& Output)
{
    Secret Mask;
    std::string Label("Registration envelope|");
    Label.append(Message);
    if (!Provider::Hmac(Agreement, Label, Mask.Value))
        return false;
    Combine(Mask.Value, Input, Output);
    return true;
}
}
