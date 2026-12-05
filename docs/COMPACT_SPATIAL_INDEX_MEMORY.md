# Compact spatial-index memory path

Status: compact CPU-side section storage, single-index reuse, and reduced coordinate staging implemented in the branch; device RAM savings are not yet measured.

## Change

ObjectSectionIndex previously retained one std::vector<std::size_t> per X section. Each section therefore carried a vector control block and, when non-empty, its own allocation. The compact implementation uses a CSR-style layout:
- sectionOffsets: one contiguous array with sectionCount + 1 size_t values.
- objectIndices: one contiguous array of indices for finite-X objects.
- No per-section vector objects or per-section heap allocations.
- The scene uses its persistent GdLevelSpatialIndex for both render culling and gameplay candidate queries. This removes the second, duplicate ObjectSectionIndex previously built from the same X-coordinate buffer.
- Level preprocessing no longer keeps a full Y-coordinate vector. Y is read from immutable object properties for bounds and visible draw-record preparation; the temporary X vector is released immediately after the persistent index is built.
- The level loader releases the encoded Base64 payload immediately after decompression, before object parsing, then releases the decoded text immediately after parsed objects own their values. This shortens the overlap between large text buffers and the per-object map allocations.
- Section membership and original object order are preserved.

## Memory accounting

The old retained container payload was at least:
sectionCount * sizeof(std::vector<size_t>) + finiteObjectCount * sizeof(size_t), plus allocator metadata and per-section allocation slack.

The new retained vector payload is:
(sectionCount + 1 + finiteObjectCount) * sizeof(size_t), plus any capacity slack.

On a 64-bit ABI, the vector-control-block term alone falls from typically 24 bytes per section to 8 bytes per section offset, a nominal reduction of 16 bytes per section before allocator overhead. For 500 sections that is 8,000 bytes of vector metadata, excluding allocator savings. The object-index payload remains one size_t per indexed object. Reusing the same persistent index for render and collision also avoids retaining a second copy of the offsets and object-index arrays; its nominal additional saving is another (sectionCount + 1 + finiteObjectCount) * 8 bytes on a 64-bit ABI, excluding vector capacity slack. Removing the full-size Y-coordinate staging vector saves another 8 * objectCount bytes during preprocessing on a 64-bit ABI; the X staging vector is released immediately after the persistent index is built.

estimatedStorageBytes() reports the actual retained vector capacities and is exposed in the scene diagnostics as Spatial index bytes. It does not include allocator metadata, object storage, process PSS, or GPU heap usage.

## Correctness and limits

- Render and collision queries use the same persistent spatial index and retain independent camera/player windows.
- Invalid/non-finite X coordinates remain excluded from buckets, as before.
- Sparse-coordinate rejection remains in place.
- This is a CPU index-storage optimization, not a claim about Vulkan allocations or total Android RAM reduction.
- Android process PSS/RSS and Vulkan heap usage still need before/after measurement on the target phone.
