# CKBuildingBlocks for reCK2

`reck2/pending` supports repeated loads and headless replays in reCK2. We compared it with doyaGu/CKBuildingBlocks `sdl` at [`c7b0dbea30be`](https://github.com/doyaGu/CKBuildingBlocks/commit/c7b0dbea30be09adee6f1a3c1f2986eb92b19120) on 2026-12-30. Our understanding is that upstream focuses on matching the original game. We keep extra host options and performance changes here.

| Change | Use and effect on game results | Upstream status |
| --- | --- | --- |
| Unseen particles below a sprite | Hosts can request motion, lifetime and the two endpoints used for the bounding box. With view updates off the default lifetime path is unchanged. The box can change when its parent turns and when a score ball is picked up. Other independent emitters still use the compact lifetime path. | Downstream view support. |
| World snapshots | The timer and motor settings belong to the existing toolbox manager. Capture active particles in list order. Initialize missing live fields at birth and record inactive fields as zero on save. Use the ordinary raw frame delta and the existing Extra and Simple Shadow locals. | Local integration. |
| Collision and floor parameters | Converting legacy values only on new parameters saves load time. Later loads preserve script edits that a full scan could overwrite. | [#8](https://github.com/doyaGu/CKBuildingBlocks/pull/8) merged, then removed on 2026-12-29. |
| Particle interactors | When visibility stays the same, skip older systems and preserve their local edits. A toggle still updates all systems. | [#9](https://github.com/doyaGu/CKBuildingBlocks/pull/9) merged, then removed on 2026-12-29. |
| Mouse picking | Picking is on by default. A headless player can skip the font manager's 2D hit test, leaving no entity under the cursor. | We closed [#10](https://github.com/doyaGu/CKBuildingBlocks/pull/10) on 2026-12-30 because it adds a switch. |
| TT Sky | Zero the entire local record, including padding, so snapshots before the first draw are repeatable. Rendering still saves and restores the projection. | [#11](https://github.com/doyaGu/CKBuildingBlocks/pull/11) is under review upstream. |
| TT Simple Shadow | Store material, texture and floor IDs with the scale in the local buffer. Loading an old pointer local starts with no shadow. Switching off still removes the material and its channels. | Kept here for reCK2 snapshots. The original DLL allocates the record separately. |
| TT Extra orbit | On x64 the 24-bit movement kernel checks all three coordinates of each ball in parallel. The order of operations within a coordinate and the scalar fallback stay the same. | Kept here for reCK2 performance. |
| TT Extra state | Keep up to nine balls in the local buffer with object IDs, lifetimes, previous positions and rotation caches. Read each child directly from its checked object slot once per update. A reused ID cannot redirect a pickup. Restoring the parameter preserves flight and pickup order. | Kept here for reCK2 snapshots. The original DLL uses a linked list. |
| TT Extra | Reuse each idle ball's rotation in x87 mode when its index, angle bits and control word match. This saves work without changing its path. | We closed [#12](https://github.com/doyaGu/CKBuildingBlocks/pull/12) on 2026-12-30 as a performance change. |
| Unseen particles | Optional modes preserve lifetimes and random draws for independent particles but skip motion and bounds. Compact storage keeps only lifetimes for supported emitters. Full updates remain the default. | We closed [#13](https://github.com/doyaGu/CKBuildingBlocks/pull/13) on 2026-12-30 because it adds host options. |
| Movement math | `CKBB_X87_KERNELS` lets TT Extra and TT Set Dynamic Position use faster math only when rounding or the comparison is certain. Otherwise they use VxScalar, the default, to preserve movement and pickup timing. | [#14](https://github.com/doyaGu/CKBuildingBlocks/pull/14) is under review upstream. This branch has its first revision. |
| Visible particles | Track bounds in vector registers to save copying. Ties and unordered comparisons still keep the previous bound. | We closed [#15](https://github.com/doyaGu/CKBuildingBlocks/pull/15) on 2026-12-30 as a performance change. |

## Upstream changes missing here

Upstream restored full scans for parameters and interactors. It uses newer VxScalar expressions in both movement blocks and VxMath axis rotations in TT Extra. It added motion tests and DoOp tests for swapped operands and result sizes, and advanced `physics_RT` from `65042a7` to `4949f07`.
