# Account tests and host operations

## Standalone proof test

Run from this directory on a machine with a C++20 compiler and OpenSSL development headers.

```sh
g++ -std=c++20 -Wall -Wextra -Werror -pedantic -O2 auth_test.cpp -lcrypto -o /tmp/dream_auth_test
/tmp/dream_auth_test
```

This compiles the same proof, verification, transcript and registration masking functions used by the game. The test adapter uses OpenSSL and independent password vectors. It also exercises rejected passwords, tampering, a changed challenge and a wrong shared secret. It does not run Unreal, save slots or Windows CNG. OpenSSL is only a standalone test dependency.

## Windows tests to run after building

Run `Automation RunTests TheSimpsonsUE5.Accounts.Credentials` in the UE editor console. This checks Windows CNG, the independent proof vector and a registration key agreement, and the player town migration and round trip in memory. Run `Automation RunTests TheSimpsonsUE5.Towns.BotData` for bot JSON validation. It writes no files.

For integration checks use a disposable save directory and separate host and client machines or Windows profiles.

1. Start the host. Create a new account from the remote machine. Check for `SimpsonAccounts_A.sav` or `SimpsonAccounts_B.sav` on the host. A joining client should have neither.
2. Try creating the same account with different capitalization. Reject it. Check that wrong credentials and a second simultaneous login cannot gain control.
3. Complete a level or a ranked match, disconnect and restart the host. Confirm that the account and earned stats persist. Verify login with the same spelling and a different case.
4. After at least two successful saves, stop the host and back up both files. Truncate the newer test copy. Check that the previous generation opens and a warning appears. With both copies damaged the store should refuse to start. Restore the backups with the host stopped.
5. Confirm a write failure during registration prevents login. Verify the client gets an error and the host logs the write or readback failure.

## Boundaries

Account names are case-insensitive and stored lowercase. Use 3–20 ASCII letters, digits or underscores. The prefix `bot_` belongs to rivals. The supplied client accepts passwords of 8–128 UTF-16 code units. A custom client can bypass its own password-length checks.

The host writes a versioned UE SaveGame payload with a trailing SHA-256 digest to alternating A/B slots. It reads back each write and selects the highest valid revision on boot. Losing the newest generation can roll back recent progress and registrations. Keep backups and restrict access to the host's save directory. The digest detects accidental damage and cannot prevent a malicious host from modifying its own files. Only one host process may write a given save directory.

The client derives a key with 600,000 rounds of PBKDF2-HMAC-SHA256, a 16-byte random salt and UTF-8 password bytes. Login proofs use a one-use random challenge with a 30-second lifetime. Registration uses a fresh P-256 key agreement to mask the verifier. No plaintext password is sent to the host over RPC. The protocol is specific to this project, has no independent security review, and does not authenticate the host or encrypt gameplay traffic. Active interception, offline password guessing and compromised host files are material risks. Use unique game credentials and a trusted network or authenticated private tunnel for testing. Avoid public deployment until transport security and abuse handling have been independently reviewed.

## References

- [Epic Games UE 5.8 save data API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/UGameplayStatics?application_version=5.8)
- [Microsoft CNG PBKDF2](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptderivekeypbkdf2)
- [Microsoft CNG secret derivation](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptderivekey)
- [OWASP password storage recommendations](https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html)
