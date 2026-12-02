# Camera Stage 1 Development Packages

Status: **BUILD SUCCESSFUL / READY FOR DEVICE TESTING only as a synthetic-root AVStream load test. Camera capture is BLOCKED and no physical test has been performed.**

| Package | SYS bytes | SYS SHA-256 | CAT SHA-256 |
|---|---:|---|---|
| `drivers/camera/packages/Lumia950XLCamera-Stage1-Debug-ARM64` | 11,872 | `7CC55B106502F8A1C13D0E3143263FD356290A3BB75141651D43BF37DE52904B` | `ED2FE6FCB3FF1A92C2BCC10F61C1B50657AAAAED7BEFE66494D5832D9B312A0F` |
| `drivers/camera/packages/Lumia950XLCamera-Stage1-Release-ARM64` | 10,336 | `0583460E62C4C67FCADEE46603AE0B8320DF239B0FBB85238852219F0CA99AF4` | `D096BF65974EF88AA719F80C860C120F51B00B51F6CA8C87987418BCC630E4F4` |

Both packages include matching PDB, root-only INF, signed CAT, public test certificate, manifest, README, and testing/recovery instructions. Static package verification passed. The test certificate SHA1 thumbprint is `2D1DABBC8F0E77B2E9B6A144D6AE638D1B4F7AAB`.

Do not deploy without explicit approval. Do not bind either INF to the physical camera. See `testing/device/STAGE1_TESTING.md`.
