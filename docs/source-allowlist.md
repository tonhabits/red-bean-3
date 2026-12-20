# Local source allowlist (RBAL1)

The allowlist is an optional, manually curated local policy for reviewing exact block payloads. It is **not** a digital signature, certificate authority, source-quality score, or proof that a proposition is true. Inference remains logical support from explicit rules; allowlisting is displayed as a separate review signal.

## Canonical text format

UTF-8/ASCII text with LF newlines, at most 1 MiB and 10,000 entries:

```text
RBAL1
<lowercase SHA-256 payload digest>
...
```

Every digest is exactly 64 lowercase hexadecimal characters. Entries must be strictly lexicographically sorted and unique. An empty policy is just `RBAL1` followed by LF. The digest to review is the block's `payload_hash`, shown by `vault-list`; inspect the payload and source independently before adding the hash to this file.

Example generation from a known digest (verify it yourself first):

```sh
printf 'RBAL1\n%s\n' '<verified-lowercase-sha256>' > sources.rba
```

For multiple digests, sort the digest lines lexicographically and keep them unique. The program never auto-adds hashes to this file.

## Query statuses

```sh
redbean knowledge-query facts.rbn biology:bird [sources.rba]
```

- `SUPPORTED` means the explicit rules derive or directly contain the exact proposition. It is not a truth guarantee.
- `source_review=LOCAL_ALLOWLISTED` means every supporting block's payload hash is in the supplied local allowlist; `PARTIAL_OR_UNREVIEWED` means one or more are absent; `NOT_CONFIGURED` means no policy was supplied.
- `NULL` is emitted only after the complete inference closure does not contain the proposition. `INCOMPLETE` means the configured inference limit prevents a negative conclusion.

The `.rba` file itself is ordinary local mutable text. A hostile local writer can change it, and there is no signature protecting the policy. The next planned step is a detached signed manifest with explicit key management; its threat model and acceptance tests are in `docs/source-signature-design.md`. This version does not provide that guarantee.
