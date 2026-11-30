# HQC 5.1 KAT

The three files are unchanged PQCkemKAT_32.rsp files from the official v5.1.0
release, commit 06567ccbad10580d78dd7863b15d23f41076d57f. Each contains
100 complete records. The test replays the submission harness's AES-256 CTR_DRBG
from each record's seed and compares pk, sk, ct, ss and decapsulation.

| Local file | Archive path | SHA-256 |
|---|---|---|
| hqc-1.rsp | kats/ref/hqc-1/PQCkemKAT_32.rsp | c3f6ce304a00685e3aa356ef7cd81dbb35d985a1ff7123610bed9582e3638c1e |
| hqc-3.rsp | kats/ref/hqc-3/PQCkemKAT_32.rsp | 7dcb2b670d1e108c0d7dc0c88b466c63c121de5ac4f96fd2e868c7040065a4ff |
| hqc-5.rsp | kats/ref/hqc-5/PQCkemKAT_32.rsp | e5066df4ec3dbe012d60a4a66ce5e0c2f1996d11af8a8eb66333f15b51095edb |

[Official KAT directory](https://gitlab.com/pqc-hqc/hqc/-/tree/06567ccbad10580d78dd7863b15d23f41076d57f/kats/ref)
